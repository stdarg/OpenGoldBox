extends SceneTree

const TARGET := Vector2(6.5, 2.5)
var fixtures := ""


func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--original-fixtures="):
            fixtures = arg.trim_prefix("--original-fixtures=")
    call_deferred("check_flight")


func require(ok: bool, message: String) -> void:
    if not ok:
        push_error(message)
        quit(1)
        assert(ok, message)


func settle(frames: int) -> void:
    for frame in range(frames):
        await process_frame


func capture() -> Image:
    RenderingServer.force_draw(false)
    return root.get_texture().get_image()


func check_flight() -> void:
    root.size = Vector2i(1920, 1080)
    var preferences := ConfigFile.new()
    var path := OS.get_environment("OPENGOLD_SETTINGS_FILE")
    preferences.load(path)
    preferences.set_value("combat", "combat_zoom", 100)
    require(preferences.save(path) == OK, "Set a stable zoom for the arrow capture")
    DisplayServer.window_set_input_event_callback(func(_event: InputEvent) -> void: pass)
    change_scene_to_file("res://scenes/combat_demo.tscn")
    await settle(8)
    var combat := current_scene
    require(combat.load_original_check(fixtures.path_join("bow_shot.save"), 0), "Load the short bow fixture")
    combat.set_process(false)
    await settle(4)
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    combat.get_node("CombatLayout").call("center_on", Vector2i(TARGET), 1.0)
    await settle(4)
    var tile: float = combat.cell_pixels()
    var aim: Button = combat.get_node("%AimShot")
    require(aim.visible and not aim.disabled,
        "An acting archer can open Aim Shot (visible %s, disabled %s): %s\n%s" % [
            aim.visible, aim.disabled, aim.tooltip_text, combat.get_node("%LogHeader").text])
    require(aim.shortcut != null and aim.tooltip_text.get_slice("\n", 0) == "Key: R",
        "Aim Shot shows its keyboard shortcut")
    for down in [true, false]:
        var key := aim.shortcut.events[0].duplicate() as InputEventKey
        key.pressed = down
        root.push_input(key, true)
    var overlays: Array = combat.battlefield_visuals()["overlays"]
    require(overlays.any(func(entry): return entry.kind == "target" and entry.cell == Vector2i(TARGET)),
        "Aim Shot highlights the legal enemy")
    var escape := InputEventKey.new()
    escape.keycode = KEY_ESCAPE
    escape.pressed = true
    root.push_input(escape, true)
    require(not combat.get_node("%LogHeader").text.contains("Choose an enemy to shoot"),
        "Escape returns from Aim Shot to movement")
    require(not aim.disabled, "Cancelling Aim Shot preserves the shot")
    aim.pressed.emit()
    for pressed in [true, false]:
        var mouse := InputEventMouseButton.new()
        mouse.button_index = MOUSE_BUTTON_LEFT
        mouse.position = canvas.get_global_transform_with_canvas() * (TARGET * tile)
        mouse.pressed = pressed
        root.push_input(mouse, true)
    await settle(4)
    var flights: Array = combat.missiles_in_flight()
    require(flights.size() == 1 and flights[0]["missile"] == "arrow",
        "Shooting a short bow without ammunition launches an arrow: %s\n%s" % [flights,
            combat.get_node("%Log").get_parsed_text()])
    combat.get_node("CombatLayout").call("center_on", Vector2i(4, 2), 1.0)
    await settle(4)
    var before := capture()

    combat.set_process(true)
    await settle(12)
    combat.set_process(false)
    var drawn: Array = combat.battlefield_visuals()["missiles"]
    require(drawn.size() == 1, "The arrow is still in flight halfway to the target")
    var center: Vector2 = drawn[0]["center"]
    require(center.x > 3.5 and center.x < TARGET.x - 0.5, "The arrow is between the two sprites")
    var transform := root.get_final_transform() * canvas.get_global_transform_with_canvas()
    var rect := Rect2i(Rect2(transform * ((center - Vector2.ONE * 0.4) * tile),
        transform.basis_xform(Vector2.ONE * tile * 0.8)))
    var after := capture()
    rect = rect.intersection(Rect2i(Vector2i.ZERO, before.get_size()))
    require(rect.has_area(), "The capture contains the arrow")
    var changed := false
    for y in range(rect.position.y, rect.end.y):
        for x in range(rect.position.x, rect.end.x):
            if before.get_pixel(x, y) != after.get_pixel(x, y):
                changed = true
    require(changed, "The arrow changes rendered pixels between the shooter and target")
    combat.set_process(true)
    var orc_hp: int = target_sprite(combat).get("hit_points", 0)
    for frame in 27:
        if target_sprite(combat).get("hit_points", 0) < orc_hp:
            break
        await process_frame
    combat.set_process(false)
    var next_arrows: Array = combat.battlefield_visuals()["missiles"]
    require(target_sprite(combat).get("hit_points", 0) < orc_hp and
        not next_arrows.is_empty() and next_arrows[0].center.x < TARGET.x,
        "The first hit of a volley appears while the next arrow is still in flight")
    await check_quick_flight(combat, false)
    await check_quick_flight(combat, true)
    await check_impact(combat, true)
    await check_impact(combat, false)
    await check_composite_bow_targeting(combat)
    print("Original bow flight passed")
    quit(0)


func check_quick_flight(combat: Control, magic: bool) -> void:
    require(combat.load_original_check(fixtures.path_join("bow_shot.save"), 0),
        "Quick uses the same Original Rules bow fixture")
    combat.set_process(false)
    combat.get_node("%TakeControl").pressed.emit()
    var magic_toggle: Button = combat.get_node("%QuickMagic")
    if magic_toggle.text.ends_with("On") != magic:
        magic_toggle.pressed.emit()
    combat.get_node("CombatLayout").call("center_on", Vector2i(TARGET), 1.0)
    await settle(4)
    combat.get_node("%Quick").pressed.emit()
    combat.set_process(true)
    for frame in 180:
        if not combat.missiles_in_flight().is_empty():
            break
        await process_frame
    var flights: Array = combat.missiles_in_flight()
    require(not flights.is_empty() and flights[0].missile == "arrow" and
        flights[0].from == Vector2(2.5, 2.5) and flights[0].target == TARGET,
        "Quick bow shots expose their actual origin and target, magic %s" % magic)
    var before := capture()
    await settle(12)
    combat.set_process(false)
    var rendered: Array = combat.battlefield_visuals()["missiles"]
    require(not rendered.is_empty(), "Quick shows the arrow during flight")
    var center: Vector2 = rendered[0].center
    require(center.x > 3.5 and center.x < TARGET.x, "The Quick arrow travels toward its target")
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    var tile: float = combat.cell_pixels()
    var transform := root.get_final_transform() * canvas.get_global_transform_with_canvas()
    var point := Vector2i(transform * (center * tile))
    var sample := Rect2i(point - Vector2i(8, 4), Vector2i(17, 9)).intersection(
        Rect2i(Vector2i.ZERO, before.get_size()))
    require(sample.has_area(), "The Quick arrow is on screen")
    var after := capture()
    var changed := false
    for y in range(sample.position.y, sample.end.y):
        for x in range(sample.position.x, sample.end.x):
            changed = changed or before.get_pixel(x, y) != after.get_pixel(x, y)
    require(changed, "Quick draws real arrow pixels on the battlefield")


func target_sprite(combat: Control) -> Dictionary:
    for actor in combat.battlefield_visuals()["actors"]:
        if actor.cell == Vector2i(TARGET):
            return actor
    return {}


func check_impact(combat: Control, lethal: bool) -> void:
    require(combat.load_original_check(fixtures.path_join(
        "bow_lethal.save" if lethal else "bow_miss.save"), 0), "Load a deterministic bow outcome")
    combat.get_node("%TakeControl").pressed.emit()
    combat.set_process(false)
    combat.get_node("CombatLayout").call("center_on", Vector2i(TARGET), 1.0)
    await settle(4)
    var log: RichTextLabel = combat.get_node("%Log")
    var death_audio: AudioStreamPlayer = combat.get_node("DeathAudio")
    death_audio.stream = null
    var before := log.get_parsed_text()
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    var aim: Button = combat.get_node("%AimShot")
    require(aim.visible and not aim.disabled, "The deterministic shot is legal")
    aim.pressed.emit()
    combat.get_node("CombatLayout").call("center_on", Vector2i(TARGET), 1.0)
    await settle(4)
    var point: Vector2 = canvas.get_global_transform_with_canvas() * (
        TARGET * combat.cell_pixels())
    for down in [true, false]:
        var click := InputEventMouseButton.new()
        click.button_index = MOUSE_BUTTON_LEFT
        click.pressed = down
        click.position = point
        root.push_input(click, true)
    await settle(4)
    require(not combat.missiles_in_flight().is_empty(),
        "The deterministic arrow has launched (lethal %s, click %s): %s" % [
            lethal, point, combat.get_node("%LogHeader").text])
    combat.set_process(true)
    await settle(9)
    combat.set_process(false)
    require(log.get_parsed_text() == before and not target_sprite(combat).has("skull") and
        target_sprite(combat).get("conscious", false) and
        target_sprite(combat).get("hit_points", 0) == 10 and death_audio.stream == null and
        not combat.get_node("ContinueBattle").visible,
        "Mid-flight (lethal %s): same log %s, orc %s, death sound %s, battle question %s" % [
            lethal, log.get_parsed_text() == before, target_sprite(combat),
            death_audio.stream != null, combat.get_node("ContinueBattle").visible])
    require(not combat.can_leave(), "A lethal shot keeps combat open until impact")
    combat.set_process(true)
    for frame in 90:
        if (lethal and target_sprite(combat).has("skull")) or (not lethal and log.get_parsed_text() != before):
            break
        await process_frame
    combat.set_process(false)
    var result := log.get_parsed_text()
    if lethal:
        require(result == before and target_sprite(combat).has("skull") and
            combat.missiles_in_flight().is_empty() and death_audio.stream != null and not combat.can_leave(),
            "Lethal contact removes the arrow and starts the defeat cue before reporting death")
        combat.set_process(true)
        for frame in 120:
            if combat.can_leave():
                break
            await process_frame
        require(combat.can_leave() and not target_sprite(combat).has("skull") and
            log.get_parsed_text().contains("Orc is killed."),
            "The death notice and combat exit follow the final downing cue")
        combat.set_process(false)
    else:
        var arrows: Array = combat.battlefield_visuals()["missiles"]
        require(result.contains("Archer misses Orc.") and not arrows.is_empty() and
            arrows[0].center.x >= TARGET.x and target_sprite(combat).get("conscious", false) and
            target_sprite(combat).get("hit_points", 0) == 10 and
            death_audio.stream == null, "The miss is logged as the arrow flies past the standing orc")


func click_canvas(canvas: Control, point: Vector2) -> void:
    for pressed in [true, false]:
        var mouse := InputEventMouseButton.new()
        mouse.button_index = MOUSE_BUTTON_LEFT
        mouse.position = canvas.get_global_transform_with_canvas() * point
        mouse.pressed = pressed
        root.push_input(mouse, true)


func check_composite_bow_targeting(combat: Control) -> void:
    require(combat.load_original_check(fixtures.path_join("composite_bow_targets.save"), 0),
        "Load the Original Rules composite longbow targeting fixture")
    combat.set_process(false)
    combat.get_node("%TakeControl").pressed.emit()
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    combat.get_node("CombatLayout").call("center_on", Vector2i(4, 2), 1.0)
    await settle(4)
    var tile: float = combat.cell_pixels()
    var aim: Button = combat.get_node("%AimShot")
    aim.pressed.emit()
    var legal: Array = combat.battlefield_visuals()["overlays"].filter(func(entry: Dictionary) -> bool:
        return entry.kind == "target")
    require(legal.any(func(entry: Dictionary) -> bool: return entry.cell == Vector2i(5, 2)) and
        legal.any(func(entry: Dictionary) -> bool: return entry.cell == Vector2i(7, 3)) and
        not legal.any(func(entry: Dictionary) -> bool: return entry.cell == Vector2i(6, 0)),
        "Aim Shot highlights the near and far orcs and excludes the wall-blocked orc: " + str(legal))
    combat.get_node("CombatLayout").call("center_on", Vector2i(6, 0), 1.0)
    await settle(4)
    var wall_target := Vector2(6.5, 0.5) * tile
    var wall_pointer := canvas.get_global_transform_with_canvas() * wall_target
    require(combat.get_node("BattlefieldScroll").get_global_rect().has_point(wall_pointer),
        "The wall-obstructed orc is within the clickable battlefield")
    click_canvas(canvas, wall_target)
    await settle(2)
    require(combat.missiles_in_flight().is_empty() and
        combat.get_node("%LogHeader").text.contains("blocks this shot"),
        "A click on the obstructed orc explains the wall and spends no ammunition: %s / %s"
        % [combat.get_node("%LogHeader").text, combat.get_node("%Log").get_parsed_text()])
    # An orc silhouette is allowed to protrude beyond the occupied square.
    # Set the visible hit bounds directly so the test is independent of installed art.
    combat.get_node("CombatLayout").call("center_on", Vector2i(5, 2), 1.0)
    await settle(4)
    var overhang := Vector2(5.5, 1.9) * tile
    var texture := ImageTexture.create_from_image(Image.create_empty(8, 8, false, Image.FORMAT_RGBA8))
    canvas.call("_remember_sprite", 3, texture, Rect2(0, 0, 8, 8),
        Rect2(overhang - Vector2.ONE * 2, Vector2(4, 4)), 1.0)
    click_canvas(canvas, overhang)
    await settle(4)
    var arrows: Array = combat.missiles_in_flight()
    require(arrows.size() == 1 and arrows[0].missile == "arrow" and
        arrows[0].target == Vector2(5.5, 2.5),
        "Clicking the visible overhang fires at the same orc as its highlighted square")
    require(combat.load_original_check(fixtures.path_join("composite_bow_second.save"), 0),
        "The next fighter sees the same moved orc")
    combat.set_process(false)
    combat.get_node("%TakeControl").pressed.emit()
    combat.get_node("CombatLayout").call("center_on", Vector2i(4, 2), 1.0)
    await settle(4)
    aim.pressed.emit()
    click_canvas(canvas, Vector2(5.5, 2.5) * combat.cell_pixels())
    arrows = combat.missiles_in_flight()
    require(arrows.size() == 1 and arrows[0].from == Vector2(1.5, 5.5) and
        arrows[0].target == Vector2(5.5, 2.5),
        "The second fighter can fire at the orc from a different starting square")
