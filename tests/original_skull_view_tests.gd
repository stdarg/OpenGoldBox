extends SceneTree
# Fixed engine frames make the combat cue advance independently of CPU load.
const ORC := Vector2i(3, 2)
var fixtures := ""


func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--original-fixtures="):
            fixtures = arg.trim_prefix("--original-fixtures=")
    call_deferred("run_checks")


func require(ok: bool, message: String) -> void:
    if not ok:
        push_error(message)
        quit(1)
        assert(ok, message)


func settle(frames := 4) -> void:
    for frame in range(frames):
        await process_frame


func orc_visual(combat: Node) -> Dictionary:
    for actor: Dictionary in combat.battlefield_visuals()["actors"]:
        if actor["cell"] == ORC:
            return actor
    return {}


func has_overlay(combat: Node, kind: String) -> bool:
    return combat.battlefield_visuals()["overlays"].any(
        func(overlay): return overlay["cell"] == ORC and overlay["kind"] == kind)


func red_pixels(origin: Vector2, tile: float) -> int:
    RenderingServer.force_draw(false)
    var frame := root.get_texture().get_image()
    if not Rect2(Vector2.ZERO, Vector2(frame.get_size())).encloses(Rect2(origin, Vector2.ONE * tile)):
        require(false, "The orc's cue is inside the rendered battlefield: %s at size %s" % [origin, tile])
        return 0
    var red := 0
    for y in range(2, 14):
        for x in range(2, 14):
            var point := Vector2i(origin + Vector2(x, y) * (tile / 16.0))
            var color := frame.get_pixelv(point)
            if color.r > 0.53 and color.r > color.g + 0.16 and color.r > color.b + 0.16:
                red += 1
    return red


func can_move_to_orc(combat: Node) -> bool:
    return has_overlay(combat, "move_only") or has_overlay(combat, "move_attack")


func check_cue(combat: Node, lethal: bool, block: bool) -> void:
    var preferences := ConfigFile.new()
    var path := OS.get_environment("OPENGOLD_SETTINGS_FILE")
    preferences.load(path)
    preferences.set_value("combat", "combat_zoom", 100)
    preferences.set_value("combat", "downed_monsters_block", "on" if block else "off")
    require(preferences.save(path) == OK, "Write isolated graphics settings")
    var name := "orc_lethal.save" if lethal else "orc_dying.save"
    require(combat.load_original_check(fixtures.path_join(name), 0), "Load " + name)
    combat.set_process(false)
    await settle()
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    combat.get_node("CombatLayout").call("center_on", ORC, 1.0)
    await settle()
    var tile: float = combat.cell_pixels()
    var origin := canvas.get_global_transform_with_canvas() * (Vector2(ORC) * tile)
    var before := red_pixels(origin, tile)
    var defeat_audio: AudioStreamPlayer = combat.get_node("DeathAudio")
    defeat_audio.stream = null
    combat.get_node("Melee").pressed.emit()
    for down in [true, false]:
        var mouse := InputEventMouseButton.new()
        mouse.button_index = MOUSE_BUTTON_LEFT
        mouse.position = origin + Vector2.ONE * tile / 2.0
        mouse.pressed = down
        root.push_input(mouse, true)
    await settle()
    var log: String = combat.get_node("%Log").get_parsed_text()
    require(log.contains("Orc is killed." if lethal else "Orc is dying."),
        "The requested attack outcome occurred: " + log)
    # Dispatch assigns the sound stream even if audio has already finished.
    require(defeat_audio.stream != null, "The orc's fall dispatches the original sound")
    var expected_skull := lethal or not block
    require(orc_visual(combat).has("skull") == expected_skull,
        "A fallen orc has the skull cue whenever the body should clear")
    require(has_overlay(combat, "downed_monster") == not block,
        "The nonblocking presentation uses the short red flash")
    if expected_skull:
        origin = canvas.get_global_transform_with_canvas() * (Vector2(ORC) * tile)
        require(red_pixels(origin, tile) > before, "The visible cue adds red pixels to the orc's square")
    if block and not lethal:
        require(not orc_visual(combat).is_empty(), "A dying body stays visible with blocking enabled")

    # Let the cue expire using fixed frame steps instead of sleeping.
    combat.set_process(true)
    await settle(72)
    combat.set_process(false)
    await settle()
    require(not orc_visual(combat).has("skull") and not has_overlay(combat, "downed_monster"),
        "Both parts of the short cue expire")
    if not block:
        require(orc_visual(combat).is_empty(), "The expired cue leaves the tile clear")
    require(can_move_to_orc(combat) == (lethal or not block),
        "Only a blocking dying body prevents the follower from entering the tile")
    if not lethal:
        await check_bleed_out(combat, defeat_audio)


func check_bleed_out(combat: Node, defeat_audio: AudioStreamPlayer) -> void:
    defeat_audio.stream = null
    var log: RichTextLabel = combat.get_node("%Log")
    var turn: Label = combat.get_node("StatusStack/Turn")
    combat.set_process(true)
    for frame in range(120):
        if log.get_parsed_text().contains("Orc dies of its wounds."):
            break
        for pressed in [true, false]:
            var enter := InputEventKey.new()
            enter.keycode = KEY_ENTER
            enter.pressed = pressed
            root.push_input(enter)
        await process_frame
    combat.set_process(false)
    require(log.get_parsed_text().contains("Orc dies of its wounds."),
        "The fixture's dying orc bleeds out: %s\n%s" % [turn.text, log.get_parsed_text()])
    require(defeat_audio.stream == null, "Bleeding out does not replay the fall sound")


func tap_key(code: Key) -> void:
    for pressed in [true, false]:
        var event := InputEventKey.new()
        event.keycode = code
        event.physical_keycode = code
        event.pressed = pressed
        root.push_input(event)


func check_melee_audio(combat: Node) -> void:
    var audio: AudioStreamPlayer = combat.get_node("AttackAudio")
    var cues: Array[PackedByteArray] = []
    for route in ["click", "movement", "quick", "hit"]:
        var path := fixtures.path_join("orc_lethal.save" if route == "hit" else "melee_miss.save")
        require(combat.load_original_check(path, 0), "Load the deterministic melee fixture")
        combat.set_process(false)
        await settle()
        audio.stream = null
        # The board edge is empty and too far away to be a melee target.
        await settle()
        if route == "movement":
            tap_key(KEY_RIGHT)
        elif route == "quick":
            combat.get_node("%QuickMagic").pressed.emit()
            combat.get_node("%Quick").pressed.emit()
            combat.set_process(true)
            for frame in range(120):
                if combat.get_node("%Log").get_parsed_text().contains("Striker misses Orc."):
                    break
                await process_frame
            combat.set_process(false)
        else:
            var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
            combat.get_node("CombatLayout").call("center_on", ORC, 1.0)
            await settle()
            var tile: float = combat.cell_pixels()
            combat.get_node("Melee").pressed.emit()
            for cell in [Vector2(ORC) + Vector2(1, 0), Vector2(ORC)]:
                var missed_target: bool = cell.x != ORC.x
                for pressed in [true, false]:
                    var event := InputEventMouseButton.new()
                    event.button_index = MOUSE_BUTTON_LEFT
                    event.pressed = pressed
                    event.position = canvas.get_global_transform_with_canvas() * \
                        ((cell + Vector2.ONE / 2.0) * tile)
                    root.push_input(event, true)
                if missed_target:
                    require(audio.stream == null, "Clicking an empty square plays no miss cue")
        await settle()
        var expected := "Striker hits Orc" if route == "hit" else "Striker misses Orc."
        require(expected in combat.get_node("%Log").get_parsed_text(), route + " resolved " + expected)
        require(audio.stream is AudioStreamWAV, route + " dispatched its attack cue")
        cues.append((audio.stream as AudioStreamWAV).data)
    require(cues[0] == cues[1] and cues[0] == cues[2] and cues[0] != cues[3],
        "All three melee miss paths use the same sound, distinct from a hit")


func run_checks() -> void:
    root.size = Vector2i(1920, 1080)
    var preferences := ConfigFile.new()
    var path := OS.get_environment("OPENGOLD_SETTINGS_FILE")
    preferences.load(path)
    preferences.set_value("combat", "combat_zoom", 100)
    preferences.set_value("combat", "combat_speed", 0)
    require(preferences.save(path) == OK, "Write the isolated initial zoom")
    DisplayServer.window_set_input_event_callback(func(_event: InputEvent) -> void: pass)
    change_scene_to_file("res://scenes/combat_demo.tscn")
    await settle(8)
    for block in [false, true]:
        for lethal in [false, true]:
            await check_cue(current_scene, lethal, block)
    await check_melee_audio(current_scene)
    print("Original skull cue passed")
    quit(0)
