extends "save_fixture.gd"

const ORC := Vector2i(5, 2)
const SRD_TARGET := Vector2i(2, 1)
var original_fixtures := ""
var thrown_fixtures := ""
var combat: Control

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--original-fixtures="):
            original_fixtures = arg.trim_prefix("--original-fixtures=")
        if arg.begins_with("--thrown-fixtures="):
            thrown_fixtures = arg.trim_prefix("--thrown-fixtures=")
    call_deferred("run_checks")

func settle(frames: int) -> void:
    for frame in range(frames):
        await process_frame

func aim_at(target: Vector2i) -> void:
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    var point := (Vector2(target) + Vector2.ONE * 0.5) * float(combat.cell_pixels())
    for down in [true, false]:
        var click := InputEventMouseButton.new()
        click.button_index = MOUSE_BUTTON_LEFT
        click.position = canvas.get_global_transform_with_canvas() * point
        click.pressed = down
        root.push_input(click, true)

func missile(kind: String) -> Dictionary:
    var flights: Array = combat.missiles_in_flight()
    require(flights.size() == 1 and flights[0]["missile"] == kind,
        "The targeted attack launches one %s: %s" % [kind, flights])
    return flights[0]

func pixels(flight: Dictionary) -> PackedByteArray:
    var texture: Texture2D = flight["texture"]
    require(texture != null, "The projectile has its texture")
    return texture.get_image().get_data()

func target_sprite() -> Dictionary:
    for actor in combat.battlefield_visuals()["actors"]:
        if actor["cell"] == ORC:
            return actor
    return {}

func log_text() -> String:
    return combat.get_node("%Log").get_parsed_text()

func open_throw(name: String) -> void:
    require(combat.load_original_check(original_fixtures.path_join(name + ".save"), 0),
        "Load the Original Rules %s fixture" % name)
    combat.set_process(false)
    combat.get_node("CombatLayout").call("center_on", ORC, 1.0)
    await settle(4)

func check_srd_dart() -> PackedByteArray:
    var path := ProjectSettings.globalize_path("user://checks/combat.save")
    originals[path] = FileAccess.get_file_as_bytes(path) if FileAccess.file_exists(path) else null
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    var fixture := FileAccess.get_file_as_bytes(thrown_fixtures.path_join("before.save"))
    require(not fixture.is_empty(), "SRD carried-weapon fixture exists")
    var save := FileAccess.open(path, FileAccess.WRITE)
    save.store_buffer(fixture)
    save.close()
    combat.get_node("Load").pressed.emit()
    await settle(6)
    var choices: OptionButton = combat.get_node("%ThrownWeapon")
    for index in range(choices.item_count):
        if choices.get_item_text(index).to_lower() == "dart":
            choices.select(index)
            choices.item_selected.emit(index)
            break
    require(choices.text.to_lower() == "dart", "The throw is selected from actual inventory")
    var button: Button = combat.get_node("%Throw")
    require(not button.disabled, "The dart can be thrown")
    button.pressed.emit()
    aim_at(SRD_TARGET)
    return pixels(missile("dart"))

func check_lethal_dart(dart: PackedByteArray) -> void:
    await open_throw("dart_hit")
    var before := log_text()
    var effect: AudioStreamPlayer = combat.get_node("EffectAudio")
    var death: AudioStreamPlayer = combat.get_node("DeathAudio")
    effect.stream = null
    death.stream = null
    aim_at(ORC)
    var flight := missile("dart")
    require(flight["to"] == flight["target"], "A hit ends at the orc")
    require(pixels(flight) == dart, "Both rulesets use the same east-facing dart art")
    combat.set_process(true)
    await settle(7)
    require(pixels(missile("dart")) == dart and target_sprite().get("hit_points") == 10 and
        not target_sprite().has("skull") and effect.stream == null and death.stream == null and log_text() == before,
        "During flight the dart holds its facing and the orc shows no impact or defeat")
    for frame in range(60):
        if target_sprite().has("skull"):
            break
        await process_frame
    require(target_sprite().has("skull") and combat.missiles_in_flight().is_empty() and
        effect.stream != null and death.stream != null and log_text() == before,
        "The dart disappears at contact, the hit sounds and the skull appears before the death notice")
    for frame in range(90):
        if log_text().contains("Orc is killed."):
            break
        await process_frame
    require(log_text().contains("Orc is killed.") and not target_sprite().has("skull"),
        "The death is announced after the skull animation")

func check_dart_miss() -> void:
    await open_throw("dart_miss")
    var effect: AudioStreamPlayer = combat.get_node("EffectAudio")
    effect.stream = null
    aim_at(ORC)
    var flight := missile("dart")
    var endpoint: Vector2 = flight["to"]
    require(endpoint.is_equal_approx(Vector2(7.0, 2.5)),
        "The missed dart passes the orc and stops on the wall face: %s" % endpoint)
    combat.set_process(true)
    for frame in range(90):
        if combat.missiles_in_flight().is_empty():
            break
        await process_frame
    require(log_text().contains("Thrower misses Orc.") and target_sprite().get("hit_points") == 10 and
        effect.stream == null and combat.missiles_in_flight().is_empty(), "The miss leaves the orc untouched")

func check_tumbling_axe(dart: PackedByteArray) -> void:
    await open_throw("axe_hit")
    aim_at(ORC)
    var axe := pixels(missile("axe"))
    require(axe != dart, "A hand axe has different art from a dart")
    combat.set_process(true)
    await settle(7)
    require(pixels(missile("axe")) != axe, "The hand axe still tumbles")

func check_quick_dart(dart: PackedByteArray) -> void:
    await open_throw("quick_dart")
    combat.get_node("%TakeControl").pressed.emit()
    var quick: Button = combat.get_node("%Quick")
    require(quick.is_visible_in_tree() and not quick.disabled,
        "The player can give the Original Rules magic-user to Quick")
    quick.pressed.emit()
    combat.set_process(true)
    for frame in range(180):
        if not combat.missiles_in_flight().is_empty():
            break
        await process_frame
    var shot := missile("dart")
    require(shot["target"] == Vector2(ORC) + Vector2.ONE * 0.5 and pixels(shot) == dart,
        "Quick readies the packed darts and throws at the orc")
    combat.set_process(false)

# Allies side by side keep the fighter's sword from the orc (#1452).
func check_quick_bow() -> void:
    await open_throw("quick_second_rank")
    for code in [KEY_SPACE, KEY_Q]:
        for down in [true, false]:
            var event := InputEventKey.new()
            event.keycode = code
            event.pressed = down
            root.push_input(event)
        await settle(2)
    combat.set_process(true)
    for frame in range(180):
        if not combat.missiles_in_flight().is_empty():
            break
        await process_frame
    var shot := missile("arrow")
    require(shot["target"] == Vector2(ORC) + Vector2.ONE * 0.5,
        "Quick readies the packed bow and shoots over its front rank at the orc")
    var resolved := RegEx.create_from_string(r"Fighter (hits|misses) Orc")
    for frame in range(600):
        if resolved.search(log_text()):
            break
        await process_frame
    combat.set_process(false)
    require(resolved.search(log_text()) != null and
        not log_text().contains("Fighter takes a defensive stance."),
        "Quick's shot is resolved and the turn is not passed: " + log_text())
    print("Quick behind the front rank: " + resolved.search(log_text()).get_string() + " with an arrow")

func run_checks() -> void:
    require(not original_fixtures.is_empty() and not thrown_fixtures.is_empty(), "Both fixtures are required")
    var settings_path := OS.get_environment("OPENGOLD_SETTINGS_FILE")
    var preferences := ConfigFile.new()
    preferences.load(settings_path)
    preferences.set_value("combat", "combat_zoom", 100)
    require(preferences.save(settings_path) == OK, "Use the isolated combat zoom")
    root.size = Vector2i(1920, 1080)
    change_scene_to_file("res://scenes/combat_demo.tscn")
    await settle(8)
    combat = current_scene
    combat.set_process(false)
    var dart := await check_srd_dart()
    if dart.is_empty():
        return
    await check_lethal_dart(dart)
    await check_dart_miss()
    await check_tumbling_axe(dart)
    await check_quick_dart(dart)
    await check_quick_bow()
    restore_files()
    print("Dart flight checks passed")
    quit(0)
