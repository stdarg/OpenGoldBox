extends "save_fixture.gd"
# The original rules' actions on the combat screen (docs/CAMPAIGN-GUIDE.md):
# a fight saved under the original rules loads under them, the Items list
# offers what a spell asks as it goes off (Fire Shield's flames), and using
# one casts it; the turn's heading counts the movement left in squares.
# Run with --original-fixtures=<folder of fire_shield.save>.
var fixtures := ""
var save_path := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--original-fixtures="): fixtures = arg.trim_prefix("--original-fixtures=")
    call_deferred("run_checks")

func settle() -> void:
    for frame in range(4): await process_frame

func start_choices(uncast: bool) -> Window:
    var button: Button = current_scene.get_node("%CombatActions" if uncast else "%Cast")
    var modal: Window = current_scene.get_node("CombatChoices")
    if button.visible:
        button.pressed.emit()
    return modal


func item_index(label: String) -> int:
    var modal := start_choices(label == tr("Undo move"))
    if not modal.visible:
        return -1
    var items: ItemList = modal.get_node("%Choices")
    var index := -1
    for i in range(items.item_count):
        if items.get_item_text(i) == label:
            index = i
            break
    modal.hide()
    return index


func use(label: String) -> void:
    var index := item_index(label)
    require(index >= 0, label + " is offered in its combat dialog")
    var modal := start_choices(label == tr("Undo move"))
    var items: ItemList = modal.get_node("%Choices")
    items.select(index)
    items.item_activated.emit(index)
    await settle()


func tap(keycode: Key) -> void:
    var focus := root.gui_get_focus_owner()
    if focus: focus.release_focus()
    for down in [true, false]:
        var key := InputEventKey.new()
        key.keycode = keycode
        key.pressed = down
        root.push_input(key)

func saved_combat() -> PackedByteArray:
    current_scene.get_node("Save").pressed.emit()
    return FileAccess.get_file_as_bytes(save_path)

func move_dots() -> Array:
    return current_scene.battlefield_visuals()["overlays"].filter(
        func(mark): return mark["kind"] in ["move_only", "move_attack"])

func check_tactics() -> void:
    var combat := current_scene
    for action in [["Guard", KEY_G], ["Delay", KEY_L]]:
        var outcome := PackedByteArray()
        for keyboard in [false, true]:
            require(combat.load_original_check(fixtures.path_join("move.save"), 0),
                    "Load an active Original Rules turn")
            await settle()
            var button: Button = combat.get_node("%" + action[0])
            require(button.visible and not button.disabled and item_index(action[0]) < 0,
                    action[0] + " has a dedicated control outside Items")
            var before := saved_combat()
            require(not before.is_empty(), "The active turn can be inspected")
            if keyboard:
                var dialog: Window = combat.get_node("InitiativeChoice")
                dialog.show()
                tap(action[1])
                dialog.hide()
                require(saved_combat() == before, "The open dialog blocks " + action[0])
                tap(action[1])
            else:
                button.pressed.emit()
            var after := saved_combat()
            require(after != before, action[0] + " performs the original combat action")
            if keyboard:
                require(after == outcome, "The shortcut and button perform the same " + action[0] + " action")
            else:
                outcome = after

    require(combat.load_original_check(fixtures.path_join("move.save"), 0),
            "Load the movement overlay fixture")
    require(not move_dots().is_empty(), "The movement dots are visible by default")
    tap(KEY_D)
    require(move_dots().is_empty(), "D still hides the movement dots")
    tap(KEY_D)
    require(not move_dots().is_empty(), "D restores the movement dots")

func check_downed_sprite_order() -> void:
    var combat := current_scene
    var tile := Vector2i(3, 2)
    combat.set_process(true)
    for fixture: String in ["downed_high.save", "downed_low.save"]:
        require(combat.load_original_check(fixtures.path_join(fixture), 0), "Load " + fixture)
        await settle()
        var mover: int = combat.selected_character_id()
        var before: Array = figures_at(tile)
        require(before.size() == 1 and not before[0]["conscious"], "Only the downed ally starts on the square")
        require((mover < int(before[0]["id"])) == (fixture == "downed_high.save"),
                "The fixture varies which ally has the smaller ID")
        await move_right_to(tile)
        var together: Array = figures_at(tile)
        require(together.size() == 2 and not together[0]["conscious"] and together[1]["id"] == mover,
                "The battlefield must draw the standing ally last when both share a square: " + fixture)
        await move_right_to(Vector2i(4, 2))
        var after: Array = figures_at(tile)
        require(after.size() == 1 and after[0]["id"] == before[0]["id"] and not after[0]["conscious"],
                "The downed ally remains in place once the standing ally moves away")
    combat.set_process(false)


func figures_at(tile: Vector2i) -> Array:
    return current_scene.battlefield_visuals()["actors"].filter(
        func(figure: Dictionary) -> bool: return figure["cell"] == tile)


func move_right_to(tile: Vector2i) -> void:
    tap(KEY_RIGHT)
    for frame in range(180):
        await process_frame
        if current_scene.selected_character_cell() == tile:
            await settle()
            return
    require(false, "The standing ally finishes moving to " + str(tile))


func check_finish_casting() -> void:
    var combat := current_scene
    require(combat.load_original_check(fixtures.path_join("finish_fireball.save"), 0),
        "Load the delayed Fireball at its casting initiative")
    await settle()
    var heading: String = combat.get_node("%LogHeader").text
    require(heading.contains("Finish casting Fireball") and not heading.contains("Mage turn") and
        not heading.contains("Action ready") and not combat.get_node("%End").visible,
        "Cast completion announces the spell without an empty turn: " + heading)
    var orc := Vector2i(6, 2)
    require(combat.battlefield_visuals()["overlays"].has({"cell": orc, "kind": "target"}) and
        move_dots().is_empty(), "Fireball highlights legal aim squares alone")
    var before := saved_combat()
    tap(KEY_RIGHT)
    tap(KEY_A)
    require(saved_combat() == before and combat.get_node("%LogHeader").text == heading,
        "Movement and regular action cycling cannot consume a pending cast")
    combat.get_node("CombatLayout").call("center_on", orc, combat.battlefield_visuals()["zoom"])
    await settle()
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    for down in [true, false]:
        var click := InputEventMouseButton.new()
        click.button_index = MOUSE_BUTTON_LEFT
        click.pressed = down
        click.position = canvas.get_global_transform_with_canvas() * (
            (Vector2(orc) + Vector2(0.5, 0.5)) * combat.cell_pixels())
        root.push_input(click, true)
    await settle()
    require(combat.get_node("%Log").get_parsed_text().contains("Mage casts Fireball.") and
        not combat.get_node("%LogHeader").text.contains("Finish casting Fireball"),
        "Clicking a target completes Fireball and passes control: %s\n%s" % [
            combat.get_node("%LogHeader").text, combat.get_node("%Log").get_parsed_text()])


func run_checks() -> void:
    save_path = ProjectSettings.globalize_path("user://checks/combat.save")
    for suffix in ["", ".bak"]:
        originals[save_path + suffix] = FileAccess.get_file_as_bytes(save_path + suffix) if FileAccess.file_exists(save_path + suffix) else null
    DirAccess.make_dir_recursive_absolute(save_path.get_base_dir())
    for locale in ["en", "es"]:
        TranslationServer.set_locale(locale)
        change_scene_to_file("res://scenes/combat_demo.tscn")
        await settle()
        var combat := current_scene
        combat.set_process(false)
        root.size = Vector2i(1120, 800)
        await settle()
        var bytes := FileAccess.get_file_as_bytes(fixtures.path_join("fire_shield.save"))
        require(not bytes.is_empty(), "The native fixture exists")
        var file := FileAccess.open(save_path, FileAccess.WRITE)
        file.store_buffer(bytes); file.close()
        combat.get_node("Load").pressed.emit()
        await settle()
        var hot := "Hot flames" if locale == "en" else "Llamas calientes"
        var cold := "Cold flames" if locale == "en" else "Llamas frías"
        require(item_index(hot) >= 0 and item_index(cold) >= 0, "Fire Shield's flames are offered: " + locale)
        require(item_index(tr("Abort the spell")) >= 0, "Aborting is an explicit action")
        require(not combat.get_node("%Guard").visible and not combat.get_node("%Delay").visible,
                "Guard and Delay are unavailable while the Mage chooses Fire Shield's flames")
        tap(KEY_G)
        tap(KEY_L)
        require(item_index(cold) >= 0, "Guard and Delay shortcuts leave a pending spell untouched")
        var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
        for down in [true, false]:
            var click := InputEventMouseButton.new()
            click.button_index = MOUSE_BUTTON_RIGHT
            click.position = canvas.get_global_transform_with_canvas() * (canvas.size * 0.5)
            click.pressed = down
            root.push_input(click, true)
        await settle()
        require(item_index(cold) >= 0, "Right-click keeps the committed spell pending")
        await use(cold)
        var log_text: String = combat.get_node("%Log").get_parsed_text()
        var spell := "Fire Shield" if locale == "en" else "Escudo de fuego"
        require(log_text.contains(spell), "Choosing the flames casts Fire Shield: " + locale)
        require(item_index(hot) < 0, "The flames are no longer asked for: " + locale)
        var undo := "Undo move" if locale == "en" else "Deshacer el movimiento"
        for keyboard in [false, true]:
            require(combat.load_original_check(fixtures.path_join("move.save"), 0), "Load the actual move through the combat screen")
            await settle()
            require(item_index(undo) >= 0, "The restored move offers Undo in " + locale)
            # Walker has moved to (3,2). The kobold is at (7,7).
            var marks: Array = combat.battlefield_visuals()["overlays"]
            require(marks.has({"cell": Vector2i(3, 2), "kind": "acting"}) and
                marks.has({"cell": Vector2i(6, 6), "kind": "move_attack"}) and
                marks.has({"cell": Vector2i(4, 2), "kind": "move_only"}) and
                not marks.any(func(mark): return mark["cell"] == Vector2i(7, 7)),
                "Only legal moves have dots, green beside the kobold and yellow out of reach")
            # The movement left is in squares, as the original counts it.
            var heading: String = combat.get_node("%LogHeader").text
            var squares := RegEx.create_from_string("Move \\d+ squares? \\|" if locale == "en" else "Movimiento \\d+ casillas? \\|")
            require(squares.search(heading) != null and not heading.contains(" ft") and not heading.contains("pies"),
                "The movement left is in squares in " + locale + ": " + heading)
            if keyboard:
                var focus := root.gui_get_focus_owner()
                if focus: focus.release_focus()
                for down in [true, false]:
                    var escape := InputEventKey.new()
                    escape.keycode = KEY_ESCAPE
                    escape.pressed = down
                    root.push_input(escape)
                await settle()
            else:
                await use(undo)
            require(item_index(undo) < 0, "Both Escape and the action undo the restored move")
        if locale == "en":
            await check_tactics()
            require(not combat.has_node("%ItemAction"), "The mixed Items dropdown is removed")
            tap(KEY_C)
            await settle()
            var empty_cast: Window = combat.get_node("CombatChoices")
            require(empty_cast.visible and empty_cast.get_node("%Choices").item_count == 0,
                    "C shows a clear empty spell list for a noncaster")
            tap(KEY_ESCAPE)
            await settle()
            require(not empty_cast.visible, "Escape closes the Cast dialog")
    TranslationServer.set_locale("en")
    await check_finish_casting()
    await check_downed_sprite_order()
    require(current_scene.load_original_check(fixtures.path_join("enemy_hit.save"), 0),
            "Load the combat log of an original enemy attack")
    await settle()
    var log: String = current_scene.get_node("%Log").get_parsed_text()
    require(log.contains("Goblin Guard rolls") and log.contains("on d20 against Gimli") and
            log.contains("Bless modifies the attack roll by +1.") and
            log.contains("Bestow Curse modifies the attack roll by -4.") and
            log.contains("damage from 8 to 6") and log.contains("Goblin Guard hits Gimli for 6 (1d1: 1, + 7 = 8)."),
            "The combat log presents an enemy's roll, modifiers, dice and damage: " + log)
    restore_files()
    print("Original combat view checks passed")
    quit(0)
