extends SceneTree

# Combat equipment and consumables from the inventory modal, followed by
# battlefield targeting when an action needs it.
# Loads saves written by opengold_playtest_fixtures.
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

func key(code: Key) -> void:
    for down in [true, false]:
        var event := InputEventKey.new(); event.keycode = code; event.pressed = down; root.push_input(event)
    await settle()

func load_fixture(name: String) -> void:
    var bytes := FileAccess.get_file_as_bytes(fixtures.path_join(name + ".save"))
    require(not bytes.is_empty(), "Play-test fixture " + name + " exists")
    var file := FileAccess.open(path, FileAccess.WRITE); file.store_buffer(bytes); file.close()
    current_scene.get_node("Load").pressed.emit(); await settle()

func prompt() -> String:
    return current_scene.get_node("Prompt").text

func inventory() -> Window:
    return current_scene.get_node("CombatGear")


func item_row(label: String) -> TreeItem:
    var items: Tree = inventory().get_node("%Items")
    for row in items.get_root().get_children():
        var data: Dictionary = row.get_metadata(1)
        if row.get_text(0).contains(tr(label)) or data.uses.any(func(use): return use.label == tr(label)):
            return row
    return null


func open_inventory(shortcut := false) -> void:
    if shortcut:
        await key(KEY_U)
    else:
        current_scene.get_node("%Inventory").pressed.emit()
        await settle()
    require(inventory().visible, "The combat inventory opened")


func use(label: String, shortcut := false) -> void:
    if not inventory().visible:
        await open_inventory(shortcut)
    var row := item_row(label)
    require(row != null, label + " is listed in Inventory")
    inventory().call("select_inventory_id", row.get_metadata(0))
    if shortcut:
        await key(KEY_ENTER)
    else:
        var button: Button = inventory().get_node("%Use")
        (inventory().get_node("%Action") if button.disabled else button).pressed.emit()
        await settle()


func click_item(window: Window, row: TreeItem, button: MouseButton, double := false) -> void:
    var items: Tree = window.get_node("%Items")
    var point := items.get_global_rect().position + items.get_item_area_rect(row, 0).get_center()
    for down in [true, false]:
        var event := InputEventMouseButton.new()
        event.button_index = button
        event.position = point
        event.pressed = down
        event.double_click = double and down
        window.push_input(event, true)
    await settle()


func check_inventory_gestures() -> void:
    var window: Window = load("res://scenes/party_inventory.tscn").instantiate()
    current_scene.add_child(window)
    var dispatched: Array[int] = []
    window.combat_action_requested.connect(
        func(_member: int, _item: int, index: int) -> void: dispatched.append(index))
    var gear := {"id": 1, "name": "Short Bow", "status": "Equipped", "readied": true,
        "reason": "", "ready_command": 10}
    var blocked := {"id": 2, "name": "Cursed shield", "status": "Equipped", "readied": true,
        "reason": "It is cursed."}
    var scroll := {"id": 3, "name": "Scroll", "status": "Carried", "scroll": true, "reason": "",
        "uses": [{"index": 30, "label": "Cast Fireball"}]}
    window.show_inventory(1, "Hero · Inventory", [gear, blocked, scroll], {}, true)
    window.open_inventory()
    await settle()
    var items: Tree = window.get_node("%Items")
    var heading: Label = window.get_node("%Heading")
    var title_font := heading.get_theme_font("font") as FontVariation
    require(heading.text == "Hero · Inventory" and title_font and title_font.variation_embolden > 0,
        "The entire inventory heading is bold")
    await click_item(window, items.get_root().get_child(0), MOUSE_BUTTON_RIGHT)
    require(dispatched == [10], "Right-click dispatches exactly one unequip command")
    gear.merge({"status": "Carried", "readied": false, "ready_command": 11}, true)
    window.show_inventory(1, heading.text, [gear, blocked, scroll], {}, true)
    await settle()
    await click_item(window, items.get_root().get_child(0), MOUSE_BUTTON_RIGHT)
    await click_item(window, items.get_root().get_child(1), MOUSE_BUTTON_RIGHT)
    require(dispatched == [10, 11] and window.get_node("%Action").disabled,
        "Repeated right-click toggles eligible gear and leaves cursed gear equipped")
    await click_item(window, items.get_root().get_child(2), MOUSE_BUTTON_LEFT)
    require(dispatched == [10, 11] and window.get_node("%Use").text == "Cast Fireball",
        "A single click selects the scroll and labels its available action")
    await click_item(window, items.get_root().get_child(2), MOUSE_BUTTON_LEFT, true)
    require(dispatched == [10, 11, 30], "A single-spell scroll dispatches its cast directly")
    scroll.uses.append({"index": 31, "label": "Cast Hold Person"})
    window.show_inventory(1, heading.text, [gear, blocked, scroll], {}, true)
    await settle()
    await click_item(window, items.get_root().get_child(2), MOUSE_BUTTON_LEFT, true)
    var menu: PopupMenu = window.get_node("%UseMenu")
    require(menu.visible and menu.item_count == 2 and dispatched == [10, 11, 30],
        "A multi-spell scroll opens the picker without spending either spell")
    menu.id_pressed.emit(31)
    require(dispatched == [10, 11, 30, 31], "Choosing a spell dispatches that spell exactly once")
    menu.hide()
    window.free()


func click(cell: Vector2i) -> void:
    var canvas: Control = current_scene.get_node("BattlefieldScroll/Canvas")
    var point: Vector2 = canvas.get_global_transform_with_canvas() * ((Vector2(cell) + Vector2(0.5, 0.5)) * current_scene.cell_pixels())
    for down in [true, false]:
        var event := InputEventMouseButton.new(); event.button_index = MOUSE_BUTTON_LEFT
        event.position = point; event.pressed = down; root.push_input(event, true)
    await settle()

func run_checks() -> void:
    path = ProjectSettings.globalize_path("user://checks/combat.save")
    original = FileAccess.get_file_as_bytes(path) if FileAccess.file_exists(path) else null
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    root.gui_embed_subwindows = true
    for locale in ["en", "es"]:
        TranslationServer.set_locale(locale)
        change_scene_to_file("res://scenes/combat_demo.tscn"); await settle()
        current_scene.set_process(false)
        if locale == "en":
            await check_inventory_gestures()
        for size in [Vector2i(1120, 800), Vector2i(1920, 1080)]:
            root.size = size; await settle()
            await load_fixture("gear-torch")
            require(prompt().contains(tr("Move")), "The fighter is in Move: " + prompt())
            await click(Vector2i(2, 1))
            var sword_hit: String = current_scene.get_node("%Log").get_parsed_text()
            var damage_and_weapon := "13 damage (one-handed) with Longsword" if locale == "en" else "13 de daño (a una mano) con Espada larga"
            require(sword_hit.contains("Hero -> Troll") and sword_hit.contains(damage_and_weapon),
                "Move shows the readied sword and damage dealt: " + sword_hit)
            await load_fixture("gear-flasks")
            await click(Vector2i(4, 1))
            require(prompt() == tr("Enemy out of range or blocked for the equipped weapon."), "Sword cannot reach the troll: " + prompt())
            require(not current_scene.get_node("%Log").get_parsed_text().contains("Hero -> Troll"), "No automatic weapon switch")
            require(current_scene.selected_character_cell() == Vector2i(1, 1), "Out-of-range clicks leave the fighter in place")
            await click(Vector2i(2, 1))
            require(current_scene.selected_character_cell() == Vector2i(2, 1), "A failed attack leaves movement available: " + prompt())
            await load_fixture("readied-bow")
            await click(Vector2i(4, 2)) # The lower square of a two-square monster.
            require(current_scene.selected_character_cell() == Vector2i(1, 1), "The archer shoots from the current square")
            require(current_scene.get_node("%Log").get_parsed_text().contains("Hero -> Troll"), "Move shoots with the readied bow: " + prompt() + " " + current_scene.get_node("%Log").get_parsed_text())
            await load_fixture("gear-torch")
            await open_inventory()
            require(not current_scene.has_node("%ItemAction"), "The mixed Items dropdown is gone")
            require(item_row("Torch attack") != null, "Torch attack is listed beside an adjacent troll")
            var oil := item_row("Throw Oil")
            require(oil != null and oil.get_text(0) == tr("{action} ({count} left)").format(
                {"action": tr("Throw Oil"), "count": 1}), "Flasks show how many are left")
            require(prompt().contains(tr("Move")), "Opening Inventory leaves the movement prompt")
            require(inventory().size.x < root.size.x and inventory().size.y < root.size.y,
                "The inventory modal fits the window")
            inventory().call("close")
            await use("Torch attack", true)
            require(prompt() == tr("Selected: {action}. Click a highlighted creature.").format({"action": tr("Torch attack")}), "A targeted item asks for a creature: " + prompt())
            await key(KEY_ESCAPE)
            for i in range(40):
                if prompt().contains(tr("Dodge")): break
                await key(KEY_A)
            require(prompt() == tr("Selected: {action}. Press Space to use it.").format({"action": tr("Dodge")}), "An untargeted action asks for Space: " + prompt())
            await load_fixture("gear-ally")
            await click(Vector2i(1, 3))
            require(prompt() == tr("It is not {name}'s turn.").format({"name": "Ally"}), "Clicking an ally shows it: " + prompt())
            await open_inventory()
            require(inventory().title.contains("Ally") and inventory().get_node("%Use").disabled,
                "Inventory inspects the selected nonacting ally")
            inventory().call("close")
            await key(KEY_I)
            require(inventory().visible and inventory().title.contains("Ally"),
                "I and Inventory inspect the same selected ally")
            await key(KEY_ESCAPE)
            await open_inventory(true)
            require(inventory().title.contains("Hero"), "U opens the acting character's gear")
            await use("Torch attack")
            await click(Vector2i(2, 1))
            require(current_scene.get_node("%Log").get_parsed_text().contains("Hero -> Troll"), "After looking at an ally, a chosen action still strikes the clicked target")
            await click(Vector2i(1, 3))
            current_scene.get_node("%End").pressed.emit(); await settle()
            require(current_scene.get_node("StatusStack/Turn").text.contains(tr("Troll")), "The troll acts next: " + current_scene.get_node("StatusStack/Turn").text)
            require(prompt() == tr("Enemy turn"), "An enemy's turn says so even with an ally selected: " + prompt())
            await load_fixture("gear-magic")
            await open_inventory()
            require(item_row("Potion of Healing") != null and item_row("Wand of Magic Missiles") != null,
                "Potions and a held wand are listed in Inventory")
            require(current_scene.get_node("%Log").get_parsed_text().find(tr("Potion of Healing")) < 0,
                "Opening Inventory does not drink the potion")
            var potion := item_row("Potion of Healing")
            await click_item(inventory(), potion, MOUSE_BUTTON_LEFT)
            require(inventory().visible and inventory().get_node("%Use").text ==
                tr("Drink {item}").format({"item": tr("Potion of Healing")}),
                "One click selects the named drink action")
            await click_item(inventory(), potion, MOUSE_BUTTON_LEFT, true)
            require(not inventory().visible, "Double-click drinks the potion immediately")
            require(current_scene.get_node("%Log").get_parsed_text().contains(tr("{name} uses the {item}.").format({"name": "Hero", "item": tr("Potion of Healing")})), "Use drinks the potion")
            await load_fixture("gear-bow")
            await open_inventory()
            require(item_row("Shoot") == null, "A shield keeps the bow from being shot")
            await use("Take off shield")
            require(current_scene.get_node("%Log").get_parsed_text().contains(
                tr("{name} takes off a shield to use a bow.").format({"name": "Hero"})),
                "Unequip takes the shield off at once")
    cleanup(); print("Items controls passed"); quit()
