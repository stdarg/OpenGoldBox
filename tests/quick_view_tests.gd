extends SceneTree

# Quick combat in the combat window (QUICK-1): Quick hands the member whose turn
# it is to the computer, M switches Quick magic, Space takes the party back and
# Q sets Quick for the selected member and Shift+Q for the party. The
# "quick-party" save uses the ally ID range so the UI can report its control.
var fixtures := ""
var path := ""
var original: Variant = null

func _init() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--playtest-fixtures="): fixtures = arg.trim_prefix("--playtest-fixtures=")
    call_deferred("run_checks")

func cleanup() -> void:
    if original == null:
        if FileAccess.file_exists(path): DirAccess.remove_absolute(path)
    else:
        var file := FileAccess.open(path, FileAccess.WRITE); file.store_buffer(original)

func require(ok: bool, message: String) -> void:
    if not ok:
        cleanup(); push_error(message); quit(1); assert(ok, message)

func settle() -> void:
    for frame in range(8): await process_frame

func key(code: Key, shift := false) -> void:
    for down in [true, false]:
        var event := InputEventKey.new()
        event.keycode = code
        event.pressed = down
        event.shift_pressed = shift
        root.push_input(event)
    await settle()

func shown(name: String) -> bool:
    return (current_scene.get_node("%" + name) as Control).visible

func prompt() -> String:
    return current_scene.get_node("Prompt").text

func view_place() -> Vector2i:
    var scroll: ScrollContainer = current_scene.get_node("BattlefieldScroll")
    return Vector2i(scroll.scroll_horizontal, scroll.scroll_vertical)

# Scrolls the battlefield off the fighters on both axes, and says where to.
func scroll_away() -> Vector2i:
    current_scene.set_process(true); await settle(); current_scene.set_process(false)
    var fighters := view_place()
    var scroll: ScrollContainer = current_scene.get_node("BattlefieldScroll")
    scroll.scroll_horizontal = 0 if fighters.x > 100 else fighters.x + 200
    scroll.scroll_vertical = 0 if fighters.y > 100 else fighters.y + 200
    await settle()
    var away := (view_place() - fighters).abs()
    require(away.x > 40 and away.y > 40, "The battlefield scrolls away on both axes: %s from %s" % [view_place(), fighters])
    return view_place()

func load_fixture(name: String) -> void:
    var bytes := FileAccess.get_file_as_bytes(fixtures.path_join(name + ".save"))
    require(not bytes.is_empty(), "Play-test fixture " + name + " exists")
    var file := FileAccess.open(path, FileAccess.WRITE); file.store_buffer(bytes); file.close()
    current_scene.get_node("Load").pressed.emit(); await settle()

func health_at(cell: Vector2i) -> int:
    for actor: Dictionary in current_scene.battlefield_visuals()["actors"]:
        if actor.cell == cell:
            return actor.hit_points
    require(false, "A combatant is shown at " + str(cell))
    return -1

func check_quick_cure(enabled: bool) -> void:
    TranslationServer.set_locale("en")
    current_scene.set_process(false)
    await load_fixture("quick-cure")
    await key(KEY_SPACE)
    await key(KEY_Q)
    var magic: Button = current_scene.get_node("%QuickMagic")
    if magic.text.ends_with("On") != enabled:
        await key(KEY_M)
    var scratched := health_at(Vector2i(2, 1))
    require(health_at(Vector2i(1, 2)) == 1 and scratched > 1,
        "The Quick cleric has a badly wounded and a scratched ally")
    current_scene.set_process(true)
    for frame in range(360):
        await process_frame
        if health_at(Vector2i(1, 2)) > 1 or shown("Quick"):
            break
    current_scene.set_process(false)
    require((health_at(Vector2i(1, 2)) > 1) == enabled,
        "Quick restores the badly wounded ally's HP only with magic enabled: " +
        current_scene.get_node("%Log").get_parsed_text())
    require(health_at(Vector2i(2, 1)) == scratched,
        "Quick chooses the wounded ally over the scratched ally")
    await key(KEY_SPACE)


func run_checks() -> void:
    root.size = Vector2i(1920, 1080)
    path = ProjectSettings.globalize_path("user://checks/combat.save")
    original = FileAccess.get_file_as_bytes(path) if FileAccess.file_exists(path) else null
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    for locale in ["en", "es"]:
        change_scene_to_file("res://scenes/combat_demo.tscn"); await settle()
        TranslationServer.set_locale(locale)
        current_scene.set_process(false)
        await load_fixture("quick-party")
        require(current_scene.ally_controls().size() == 1, "The second party combatant is present")
        var computer := tr("{name} fights under computer control (Quick). Space or Take control: play the party yourself.").format({"name": "Hero"})
        require(shown("Quick") and shown("QuickAll") and not shown("TakeControl") and not shown("QuickMagic"),
            "A member's turn offers Quick: " + locale)
        current_scene.get_node("%Quick").pressed.emit(); await settle()
        require(prompt() == computer and shown("TakeControl") and not shown("Quick") and
            not shown("Flee") and shown("QuickMagic"),
            "Quick hands the member to the computer, with Take control and Quick magic: " + locale)
        require(current_scene.get_node("%QuickMagic").text == tr("Quick magic: Off"), "Quick magic starts off")
        await key(KEY_M)
        require(current_scene.get_node("%QuickMagic").text == tr("Quick magic: On"), "M switches Quick magic on")
        await key(KEY_SPACE)
        require(not shown("TakeControl") and shown("Quick") and not shown("QuickMagic") and prompt() != computer,
            "Space takes the party back on the member's own turn: " + locale)
        await key(KEY_Q)
        require(prompt() == computer and shown("TakeControl") and
            not current_scene.ally_controls()[0]["quick"], "Q puts only the selected member on Quick")
        await key(KEY_Q, true)
        require(shown("TakeControl") and current_scene.ally_controls()[0]["quick"],
            "Shift+Q puts the entire party on Quick")
        await key(KEY_SPACE)
        var quick_all: Button = current_scene.get_node("%QuickAll")
        var quick_key := tr("Key: {binding}").format({"binding": "Shift+Q"})
        require(quick_all.tooltip_text.get_slice("\n", 0) == quick_key and quick_all.text == tr("Quick All"),
            "Quick All explains its keyboard shortcut: label %s; key %s; expected %s; locale %s" % [quick_all.text, quick_all.tooltip_text, quick_key, TranslationServer.get_locale()])
        quick_all.pressed.emit(); await settle()
        require(shown("TakeControl") and current_scene.ally_controls()[0]["quick"],
            "Clicking Quick All matches Shift+Q")
        var log: String = current_scene.get_node("%Log").get_parsed_text()
        var left_at := await scroll_away()
        current_scene.set_process(true)
        for frame in range(240):
            await process_frame
            require(view_place() == left_at, "Quick turns leave the view at %s: %s" % [left_at, view_place()])
        current_scene.set_process(false)
        require(current_scene.get_node("%Log").get_parsed_text() != log, "The computer plays the member on Quick")
        current_scene.get_node("%TakeControl").pressed.emit(); await settle()
        require(not shown("TakeControl") and not current_scene.ally_controls()[0]["quick"],
            "Take control returns the party")
    await check_quick_cure(true)
    await check_quick_cure(false)
    cleanup(); print("Quick combat controls passed"); quit()
