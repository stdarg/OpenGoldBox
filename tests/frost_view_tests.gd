extends "save_fixture.gd"
var fixtures := ""
var captures := ""
var path := ""
func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--frost-fixtures="): fixtures = arg.trim_prefix("--frost-fixtures=")
        if arg.begins_with("--frost-capture="): captures = arg.trim_prefix("--frost-capture=")
    call_deferred("run_checks")
func settle() -> void:
    for frame in range(4): await process_frame
func load_fixture(which: String) -> void:
    var bytes := FileAccess.get_file_as_bytes(fixtures.path_join(which + ".save"))
    require(not bytes.is_empty(), "Native fixture exists")
    var file := FileAccess.open(path, FileAccess.WRITE)
    file.store_buffer(bytes); file.close()
    current_scene.get_node("Load").pressed.emit()
    await settle()
func key(code: Key) -> void:
    for down in [true, false]:
        var event := InputEventKey.new()
        event.keycode = code; event.pressed = down
        root.push_input(event)
    await settle()
func run_checks() -> void:
    path = ProjectSettings.globalize_path("user://checks/combat.save")
    for suffix in ["", ".bak"]:
        originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    for locale in ["en", "es"]:
        TranslationServer.set_locale(locale)
        change_scene_to_file("res://scenes/combat_demo.tscn")
        await settle()
        current_scene.set_process(false)
        await load_fixture("known")
        var spells: OptionButton = current_scene.get_node("%ActionChoices/Spells/Cantrip")
        var cast: Button = current_scene.get_node("%ActionChoices/Spells/CastCantrip")
        require(spells.item_count == 1 and spells.get_item_metadata(0) == "ray_of_frost", "Only the learned Ray is listed")
        require(spells.get_item_text(0) == ("Ray of Frost" if locale == "en" else "Rayo de escarcha"), "Localized spell choice")
        require(not cast.disabled, "Ordinary Wizard can cast its learned cantrip")
        for size in [Vector2i(1120, 800), Vector2i(1920, 1080)]:
            root.size = size; await settle()
            require(cast.get_global_rect().end.x < root.get_visible_rect().size.x - 300, "Translated controls fit")
            if not captures.is_empty():
                DirAccess.make_dir_recursive_absolute(captures)
                await RenderingServer.frame_post_draw
                require(root.get_texture().get_image().save_png(captures.path_join("frost-" + locale + "-" + str(size.x) + ".png")) == OK, "Rendered controls captured")
        await key(KEY_C)
        var modal: Window = current_scene.get_node("CombatChoices")
        var choices: ItemList = modal.get_node("%Choices")
        var frost := spells.get_item_text(0)
        var chosen := -1
        for row in range(choices.item_count):
            if choices.get_item_text(row) == frost and not choices.is_item_disabled(row):
                chosen = row
                break
        require(modal.visible and chosen >= 0,
                "C opens the acting Wizard's spells, including the localized cantrip: " +
                str(range(choices.item_count).map(func(i): return choices.get_item_text(i))))
        await key(KEY_ESCAPE)
        require(not modal.visible and not cast.disabled, "Escape closes the spell list without spending the action")
        current_scene.get_node("%Cast").pressed.emit()
        await settle()
        require(modal.visible, "The Cast button opens the same spell dialog")
        choices.select(chosen)
        choices.grab_focus()
        await key(KEY_ENTER)
        require(not modal.visible and not cast.disabled, "Enter chooses the spell without spending the action before targeting")
        var canvas: Control = current_scene.get_node("BattlefieldScroll/Canvas")
        var tile := canvas.get_combined_minimum_size().x / 20.0
        var point := canvas.get_global_transform_with_canvas() * (Vector2(3.5, 1.5) * tile)
        for down in [true, false]:
            var event := InputEventMouseButton.new()
            event.button_index = MOUSE_BUTTON_LEFT; event.pressed = down; event.position = point
            root.push_input(event, true)
        await settle()
        require(cast.disabled and current_scene.selected_character_id() == 1, "Legal ally click casts without changing selection")
        require(current_scene.get_node("%Log").get_parsed_text().contains("slowed by Ray of Frost" if locale == "en" else "ralentizado por Rayo de escarcha"), "Actual hit reports the slow")
        cast.release_focus()
        await load_fixture("slow")
        current_scene.get_node("%Cast").pressed.emit()
        await settle()
        var unavailable := false
        for row in range(choices.item_count):
            if choices.get_item_text(row).begins_with(frost) and choices.is_item_disabled(row):
                unavailable = true
        require(modal.visible and unavailable,
                "The spent action leaves the known spell visible and unavailable")
        await key(KEY_ESCAPE)
        require(cast.disabled and current_scene.get_node("StatusStack/Roster").get_parsed_text().contains("Ray of Frost" if locale == "en" else "Rayo de escarcha"), "Internal checkpoint retains spent action and visible sourced effect")
        require(not current_scene.get_node("Save").visible and not current_scene.get_node("Load").visible, "No player combat saving")
    restore_files()
    print("Ray of Frost view checks passed")
    quit(0)
