extends "quick_save_tests.gd"

const CHARACTER_TOOLS := "AdminPanel/Body/Rows/CharacterTools/Rows/"
const MAP_TOOLS := "AdminPanel/Body/Rows/MapTools/Row/"
const WHO := CHARACTER_TOOLS + "Recipient/Character"
const ENABLE := CHARACTER_TOOLS + "Actions/EnableSpells"
const ENABLE_PERMANENTLY := CHARACTER_TOOLS + "Actions/EnableSpellsPermanently"
const LEVEL_UP := CHARACTER_TOOLS + "Actions/LevelUp"
const STATUS := "AdminPanel/Body/Rows/Status"


func admin_key(code: Key, unicode := 0) -> void:
    for down in [true, false]:
        var event := InputEventKey.new()
        event.keycode = code
        event.unicode = unicode
        event.pressed = down
        root.push_input(event, true)
    await settle()


func open_sequence() -> void:
    await admin_key(KEY_ASCIITILDE, 126)
    await admin_key(KEY_3)
    await admin_key(KEY_X)
    await admin_key(KEY_Q)


func options(list: OptionButton) -> Array:
    return range(list.item_count).map(func(row): return list.get_item_text(row))


func select_option(list: OptionButton, label: String) -> void:
    var row := options(list).find(label)
    require(row >= 0, "Choose " + label)
    list.select(row)
    list.item_selected.emit(row)
    await settle()


func inventory_names(slot: int) -> Array:
    var card := town().get_node("%%PartyList/Rows/Member%d" % slot)
    card.emit_signal("inventory_requested")
    await settle()
    var inventory := town().get_node("InventoryPanel")
    require(inventory.visible, "Open the recipient's inventory")
    var rows: Array = inventory.get_node("%Items").get("_rows")
    var received := rows.map(func(row): return row[0])
    await press("CampaignTown/InventoryPanel/%Close")
    return received


func check_panel_fit(panel: Window) -> void:
    if DisplayServer.get_name() == "headless":
        return
    var body: MarginContainer = panel.get_node("Body")
    var rows: VBoxContainer = body.get_node("Rows")
    var footer: HBoxContainer = rows.get_node("Actions")
    var below_footer := float(panel.size.y) - rows.position.y - footer.get_rect().end.y
    var padding := float(body.get_theme_constant("margin_bottom"))
    require(absf(below_footer - padding) <= 1.0,
        "Admin Panel ends one normal margin below its footer, got %s for a margin of %s" %
        [below_footer, padding])
    require(rows.get_combined_minimum_size().x <= rows.size.x,
        "The Admin Panel gives the character actions enough room")
    var close: Button = footer.get_node("Close")
    require(absf(close.get_rect().end.x - footer.size.x) <= 1.0,
        "Close sits at the right edge of the bottom row")
    for tools: String in [CHARACTER_TOOLS, MAP_TOOLS]:
        var content: Container = current_scene.get_node(tools.trim_suffix("/"))
        var frame: PanelContainer = content.get_parent()
        var border := frame.get_theme_stylebox("panel") as StyleBoxFlat
        require(border != null and border.border_width_left > 0 and border.border_width_top > 0,
            tools + " has a border around its controls")
        for control: Control in content.find_children("*", "Control", true, false):
            require(not control.is_visible_in_tree() or
                frame.get_global_rect().encloses(control.get_global_rect()),
                "%s lies inside its border" % control.name)
    for path: String in [WHO, ENABLE, ENABLE_PERMANENTLY, LEVEL_UP]:
        require(current_scene.get_node(path).is_visible_in_tree(), path + " is among the character's tools")
    var reveal: Button = current_scene.get_node(MAP_TOOLS + "RevealMap")
    var hide: Button = current_scene.get_node(MAP_TOOLS + "HideMap")
    require(current_scene.get_node(MAP_TOOLS + "ShowAllSecretDoors").is_visible_in_tree() and
        hide.get_index() == reveal.get_index() + 1 and
        hide.position.x >= reveal.get_rect().end.x and is_equal_approx(hide.position.y, reveal.position.y),
        "Hide Entire Map is immediately to the right of Reveal Entire Map")


func admin_shop(panel: Window) -> void:
    const PANEL := "AdminPanel/Body/Rows/"
    await press(PANEL + "Actions/Shop")
    var dialog: Window = panel.get_node("AdminShop")
    require(dialog != null and dialog.visible, "Admin Shop opens a separate list")
    var category: OptionButton = dialog.get_node("Body/Rows/Filters/Category")
    var who: OptionButton = dialog.get_node("Body/Rows/Filters/Character")
    var query: LineEdit = dialog.get_node("Body/Rows/Search/Name")
    var list: ItemList = dialog.get_node("Body/Rows/Items")
    var give: Button = dialog.get_node("Body/Rows/Actions/Give")
    var footer: HBoxContainer = dialog.get_node("Body/Rows/Actions")
    var status: Label = dialog.get_node("Body/Rows/Status")
    var footer_top := footer.get_rect().position.y
    require(category.get_item_text(category.selected) == "All" and list.item_count > 50,
        "Admin Shop opens on the full catalog")
    require(options(category) == ["All Armor", "All Weapons", "Other", "All", "Usable Armor", "Usable Weapons"],
        "The Admin Shop uses the normal category labels")
    await select_option(who, "Corvin Mallory")
    await select_option(category, "All Weapons")
    query.text = "bOw"
    query.text_changed.emit(query.text)
    await settle()
    var all_bows := range(list.item_count).map(func(i): return list.get_item_text(i))
    require(all_bows.any(func(label): return "composite long" in label.to_lower()) and
        all_bows.any(func(label): return "short bow +1" in label.to_lower()),
        "Mixed case substring search finds mundane and magical bows: " + str(all_bows))
    var row := all_bows.find_custom(func(label): return "short bow +1" in label.to_lower())
    list.select(row)
    list.item_selected.emit(row)
    var selected_item = list.get_item_metadata(row)
    await select_option(who, "Hilde Varrow")
    require(list.get_selected_items() == PackedInt32Array([row]) and
        list.get_item_metadata(row) == selected_item and not give.disabled,
        "Changing the recipient keeps the same item selected and ready to give")
    require(dialog.get_node("Body/Rows/Search/Label").text == "Filter",
        "The text field is labeled Filter beside the separate category control")
    require(not status.visible and is_equal_approx(footer.get_rect().position.y - list.get_rect().end.y,
        float(dialog.get_node("Body/Rows").get_theme_constant("separation"))),
        "The list uses the available space down to the footer when there is no status")
    await press("AdminPanel/AdminShop/Body/Rows/Actions/Give")
    require(status.visible and "Hilde Varrow" in status.text, "The grant names the new recipient")
    if DisplayServer.get_name() != "headless":
        require(list.size.y > 0 and is_equal_approx(footer.get_rect().position.y, footer_top),
            "The visible list scrolls above a fixed footer when the grant status appears")
    query.text = "no-such-item-for-this-filter"
    query.text_changed.emit(query.text)
    await settle()
    require(list.item_count == 0 and give.disabled, "No results clears the highlighted item and disables Give")
    query.clear()
    query.text_changed.emit(query.text)
    await settle()
    require(list.item_count > all_bows.size(), "Clearing Name leaves the weapon category active")
    await select_option(category, "Usable Weapons")
    var fighter_count := list.item_count
    list.select(0)
    list.item_selected.emit(0)
    var usable_item = list.get_item_metadata(0)
    await select_option(who, "Corvin Mallory")
    require(list.item_count == fighter_count and list.get_selected_items() == PackedInt32Array([0]) and
        list.get_item_metadata(0) == usable_item and not give.disabled,
        "Changing recipients leaves the current Usable Weapons list and selection alone")
    await select_option(category, "All Weapons")
    await select_option(category, "Usable Weapons")
    require(list.item_count < fighter_count, "Changing category reapplies the usable filter for the current recipient")
    await select_option(category, "Other")
    query.text = "potion"
    query.text_changed.emit(query.text)
    await settle()
    require(list.item_count > 0, "The catalog includes consumables")
    var potion := list.get_item_text(0)
    list.select(0)
    list.item_selected.emit(0)
    await press("AdminPanel/AdminShop/Body/Rows/Actions/Give")
    await press("AdminPanel/AdminShop/Body/Rows/Actions/Close")
    require(not dialog.visible and panel.visible, "Closing Admin Shop returns to Admin Panel")
    check_panel_fit(panel)
    require("5000 GP" in panel.get_node("Body/Rows/PartyGold").text.replace(",", ""), "Giving items did not spend party gold")
    await press(PANEL + "Actions/Close")
    var hilde_names := await inventory_names(1)
    var corvin_names := await inventory_names(3)
    require(hilde_names.any(func(label): return "short bow +1" in label.to_lower()) and
        corvin_names.any(func(label): return potion.to_lower() in label.to_lower()),
        "The magical weapon and the consumable landed in different character inventories")


func party_slot(label: String) -> int:
    for slot in range(8):
        var card := town().get_node_or_null("%%PartyList/Rows/Member%d" % slot)
        if card and card.get("_card").get("name") == label:
            return slot
    require(false, "Find the current party slot for " + label)
    return -1


func character_record(slot: int) -> String:
    var card := town().get_node("%%PartyList/Rows/Member%d" % slot)
    card.emit_signal("opened")
    await settle()
    var record: Window = current_scene.get_node("TownSheet")
    require(record.visible, "Open the character record")
    var sheet: Control = record.get_node("Sheet")
    var details: String = sheet.sheet_text() if sheet.visible else record.get_node("Text").get_parsed_text()
    await press("TownSheet/Close")
    return details


func admin_level_up(panel: Window) -> void:
    const PANEL := "AdminPanel/Body/Rows/"
    var other_before := await character_record(0)
    var before := await character_record(1)
    await open_sequence()
    var status: Label = panel.get_node("Body/Rows/Status")
    await select_option(current_scene.get_node(WHO), "Hilde Varrow")
    await press(LEVEL_UP)
    require(status.text == "Hilde Varrow is now level 2.", "Level Up reports the recipient and new level")
    await press(PANEL + "Actions/Close")
    var after := await character_record(1)
    var first_level := RegEx.create_from_string(r"(?m)(^Fighter 1\b|\bLevel 1 /)")
    var second_level := RegEx.create_from_string(r"(?m)(^Fighter 2\b|\bLevel 2 /)")
    require(first_level.search(before) != null and second_level.search(after) != null,
        "The character record shows Hilde's actual advancement from level one to level two")
    require(await character_record(0) == other_before, "Level Up affects only the selected character")


func original_haste(slot: int, cast_it: bool, stays: bool) -> void:
    town().get_node("%%PartyList/Rows/Member%d" % slot).pressed.emit()
    await settle()
    await press("CampaignTown/%Cast")
    var cast_panel: Control = town().get_node("CastPanel")
    var spells: OptionButton = cast_panel.get_node("%Action")
    var haste := options(spells).find_custom(func(label): return "Haste" in label)
    require(haste >= 0, "The original-rules character can cast a third-level spell in exploration")
    var hover: StyleBoxFlat = spells.get_popup().get_theme_stylebox("panel", "TooltipPanel") as StyleBoxFlat
    require(hover != null and is_equal_approx(hover.bg_color.a, 0.9),
        "Exploration spell tooltips have a 90 percent opaque background")
    if cast_it:
        await select_option(spells, spells.get_item_text(haste))
        await press("CampaignTown/CastPanel/%Use")
        require(options(spells).any(func(label): return "Haste" in label) == stays,
            "Casting Haste through the normal menu uses up only a grant that does not last")
    if cast_panel.visible:
        await press("CampaignTown/CastPanel/%Close")


# Plays on, everyone ending their turn, to the turn of the member named `who`,
# or to any member's turn.
func wait_for_turn(fight: Control, who := "") -> void:
    var end_turn: Button = fight.get_node("%End")
    var initiative: Window = fight.get_node("InitiativeChoice")
    var decline: Button = fight.get_node("%Decline")
    var turn: Label = fight.get_node("StatusStack/Turn")
    for frame in range(1800):
        if initiative.visible:
            initiative.get_node("Keep").pressed.emit()
        elif decline.is_visible_in_tree() and not decline.disabled:
            decline.pressed.emit()
        elif end_turn.is_visible_in_tree() and not end_turn.disabled:
            if who in turn.text:
                return
            end_turn.pressed.emit()
        await settle()
    require(false, "Combat reaches the turn of " + (who if who else "a player") + ": " + turn.text)


# What the member whose turn it is can cast now.
func combat_spells(fight: Control) -> Array:
    await press("CampaignCombat/%Cast")
    var prompt: Window = fight.get_node("CombatChoices")
    require(prompt.visible, "The Cast dialog opens")
    var choices: ItemList = prompt.get_node("%Choices")
    var hover: StyleBoxFlat = choices.get_theme_stylebox("panel", "TooltipPanel") as StyleBoxFlat
    require(hover != null and is_equal_approx(hover.bg_color.a, 0.9)
        and is_equal_approx(choices.get_theme_color("font_color", "TooltipLabel").a, 1.0),
        "Combat spell tooltips have a 90 percent opaque background and fully opaque text")
    var castable := range(choices.item_count).filter(func(row): return not choices.is_item_disabled(row))
    var labels := castable.map(func(row): return choices.get_item_text(row))
    for row in castable:
        if choices.get_item_text(row).begins_with("Prayer"):
            var description := choices.get_item_tooltip(row)
            require("+1" in description and "−1" in description
                and "attack rolls" in description and "saving throws" in description
                and "1 minute per caster level" in description and not "0 minutes" in description,
                "Prayer describes its signed attack and save modifiers and scaling: " + description)
    prompt.hide()
    await settle()
    return labels


func has_spell(spells: Array, spell: String) -> bool:
    return spells.any(func(label): return label.begins_with(spell))


# Casts a spell of the member whose turn it is, on itself when it asks for a
# target, and waits until the fight's log tells of it.
func cast_in_combat(fight: Control, spell: String) -> void:
    var fight_log: RichTextLabel = fight.get_node("%Log")
    var told := func() -> int:
        var text := fight_log.get_parsed_text()
        if spell == "Spirit Guardians":
            return text.count("Spirit guardians flit around")
        return text.count("casts " + spell) + text.count("gains " + spell)
    var before: int = told.call()
    await press("CampaignCombat/%Cast")
    var choices: ItemList = fight.get_node("CombatChoices").get_node("%Choices")
    var row := range(choices.item_count).find_custom(func(at):
        return choices.get_item_text(at).begins_with(spell) and not choices.is_item_disabled(at))
    require(row >= 0, "The character can cast " + spell)
    choices.select(row)
    choices.item_activated.emit(row)
    await settle()
    var visuals: Dictionary = fight.battlefield_visuals()
    var overlays: Array = visuals["overlays"]
    var target := overlays.find_custom(func(entry): return entry["kind"] == "target")
    if target >= 0:
        var cell: Vector2i = overlays[target]["cell"]
        fight.get_node("CombatLayout").call("center_on", cell, visuals["zoom"])
        await settle()
        var canvas: Control = fight.get_node("BattlefieldScroll/Canvas")
        var where: Vector2 = canvas.get_global_transform_with_canvas() * (
            (Vector2(cell) + Vector2(0.5, 0.5)) * fight.cell_pixels())
        for down in [true, false]:
            var click := InputEventMouseButton.new()
            click.button_index = MOUSE_BUTTON_LEFT
            click.pressed = down
            click.position = where
            root.push_input(click, true)
    var end_turn: Button = fight.get_node("%End")
    var decline: Button = fight.get_node("%Decline")
    for frame in range(1800):
        if told.call() > before:
            return
        if rules == "original":
            if decline.is_visible_in_tree() and not decline.disabled:
                decline.pressed.emit()
            elif end_turn.is_visible_in_tree() and not end_turn.disabled:
                end_turn.pressed.emit()
        await settle()
    require(false, "The ordinary combat engine resolves " + spell + ": " + fight_log.get_parsed_text().right(1200))


func check_shortcut_absent_in_combat(fight: Control) -> void:
    await wait_for_turn(fight)
    await open_sequence()
    require(current_scene.get_node_or_null("AdminPanel") == null,
        "The production build also excludes the combat shortcut")


# On a member's turn the tools change the fight itself, and closing the panel
# goes on with the same turn.
func check_admin_in_combat(fight: Control) -> Array:
    var above_her_level := "Prayer" if rules == "original" else "Spirit Guardians"
    await wait_for_turn(fight, "Aveline Harrow")
    require(not has_spell(await combat_spells(fight), above_her_level),
        "Another character's grant gives the cleric nothing")
    var turn: Label = fight.get_node("StatusStack/Turn")
    var turn_before := turn.text.split("\n", false).slice(0, 2)
    var heading: Label = fight.get_node("%LogHeader")
    var before := heading.text.get_slice("\n", 0)
    var board: Dictionary = fight.battlefield_visuals()
    await open_sequence()
    var panel := current_scene.get_node_or_null("AdminPanel") as Window
    require(panel != null and panel.visible, "The hidden key sequence opens the Admin Panel during combat")
    require(not fight.is_processing() and not fight.is_processing_input(), "Combat pauses while the panel is open")
    var amount: LineEdit = panel.get_node("Body/Rows/Gold/Amount")
    var gold: Label = panel.get_node("Body/Rows/PartyGold")
    var balance := RegEx.create_from_string(r"([0-9,]+) GP")
    var prior := int(balance.search(gold.text).get_string(1).replace(",", ""))
    require(amount.editable and not panel.get_node("Body/Rows/Gold/AddGold").disabled,
        "Add Gold is available during paused combat")
    amount.text = "125"
    await press("AdminPanel/Body/Rows/Gold/AddGold")
    require(int(balance.search(gold.text).get_string(1).replace(",", "")) == prior + 125,
        "Add Gold credits the party during paused combat")
    check_panel_fit(panel)

    var status: Label = current_scene.get_node(STATUS)
    await press(MAP_TOOLS + "HideMap")
    var hidden_cells: Array = town().tour_visuals()["cells"]
    await press(MAP_TOOLS + "RevealMap")
    var revealed_cells: Array = town().tour_visuals()["cells"]
    require(status.text == "Map revealed." and hidden_cells.count(-1) > revealed_cells.count(-1),
        "The map reveals authored cells while combat is paused: " + status.text)
    await select_option(current_scene.get_node(WHO), "Aveline Harrow")
    await press(ENABLE_PERMANENTLY)
    require("permanently" in status.text, "The cleric gets her spells during combat: " + status.text)
    await press(LEVEL_UP)
    require(status.text == "Aveline Harrow is now level 2.", "Level Up works during combat: " + status.text)
    await press("AdminPanel/Body/Rows/Actions/Shop")
    var shop: Window = panel.get_node("AdminShop")
    await select_option(shop.get_node("Body/Rows/Filters/Character"), "Sylvaine Ashgrove")
    await select_option(shop.get_node("Body/Rows/Filters/Category"), "All Weapons")
    var query: LineEdit = shop.get_node("Body/Rows/Search/Name")
    query.text = "short bow +1"
    query.text_changed.emit(query.text)
    await settle()
    var items: ItemList = shop.get_node("Body/Rows/Items")
    items.select(0)
    items.item_selected.emit(0)
    await press("AdminPanel/AdminShop/Body/Rows/Actions/Give")
    require("Sylvaine Ashgrove" in shop.get_node("Body/Rows/Status").text,
        "Admin Shop gives an item during combat: " + shop.get_node("Body/Rows/Status").text)
    await press("AdminPanel/AdminShop/Body/Rows/Actions/Close")
    require(panel.visible and not fight.is_processing(), "Closing Admin Shop returns to the paused fight's panel")
    check_panel_fit(panel)

    await admin_key(KEY_LEFT)
    await admin_key(KEY_ESCAPE)
    require(not panel.visible and fight.is_processing() and fight.is_processing_input(),
        "Escape restores the paused combat screen")
    var after: Dictionary = fight.battlefield_visuals()
    var focus := func(entry): return entry["kind"] in ["acting", "selected"]
    var location_of := func(actor): return Vector3i(actor["id"], actor["cell"].x, actor["cell"].y)
    require(heading.text.get_slice("\n", 0) == before and turn.text.split("\n", false).slice(0, 2) == turn_before
        and after["overlays"].filter(focus) == board["overlays"].filter(focus)
        and after["actors"].map(location_of) == board["actors"].map(location_of),
        "The tools preserve the turn, movement budget, selection and combatant positions: " + turn.text)
    await admin_key(KEY_I)
    var gear := fight.get_node_or_null("CombatInventory") as Window
    require(gear != null and gear.visible, "The ordinary Inventory shortcut still works after closing Admin")
    await admin_key(KEY_ESCAPE)
    require(not gear.visible, "Return to the same combat turn")

    var granted := await combat_spells(fight)
    require(has_spell(granted, above_her_level) and not has_spell(granted, "Fireball"),
        "The cleric has her own class's whole list on the same turn: " + str(granted))
    await cast_in_combat(fight, above_her_level)
    return revealed_cells


func finish_fight(fight: Control) -> void:
    for frame in range(3000):
        if fight.can_leave():
            break
        for path in ["InitiativeChoice/Keep", "ContinueBattle/End", "%Decline", "%QuickAll"]:
            var button: Button = fight.get_node_or_null(path)
            if button and button.is_visible_in_tree() and not button.disabled and button.text != "Quick All Off":
                button.pressed.emit()
                break
        await settle()
    require(fight.can_leave() and "Victory" in fight.get_node("StatusStack/Turn").text,
        "The party wins the fight: " + fight.get_node("StatusStack/Turn").text)
    var back: Button = current_scene.get_node("ReturnParty")
    for frame in range(120):
        if back.visible and not back.disabled:
            break
        await process_frame
    require(back.visible and not back.disabled,
        "The completed check fight can return to the party (visible %s, disabled %s)" % [back.visible, back.disabled])
    await press("ReturnParty")
    await press("PartyPanel/ActionRow2/Explore")


func quick_save_and_load() -> void:
    var before := FileAccess.get_file_as_bytes(quick_save_file()) if FileAccess.file_exists(quick_save_file()) else PackedByteArray()
    await press("CampaignTown/%QuickSave")
    require(await SAVE_COMPLETION.wait_for_write(self, quick_save_file(), before), "The game is saved")
    await press("CampaignTown/%QuickLoad")
    await press("QuickLoad/Load")
    require(not town().visible, "A load leaves the party on the party screen")


func experience_total(record: String) -> int:
    var pattern := r"(?m)^([0-9,]+) XP$" if rules == "original" else r"\bXP\s+([0-9,]+)\b"
    var hit := RegEx.create_from_string(pattern).search(record)
    require(hit != null, "The character record includes its experience: " + record)
    return int(hit.get_string(1).replace(",", ""))


func paste_admin_amount(value: String) -> void:
    var previous := DisplayServer.clipboard_get()
    DisplayServer.clipboard_set(value)
    for down in [true, false]:
        var event := InputEventKey.new()
        event.keycode = KEY_V
        event.ctrl_pressed = true
        event.pressed = down
        root.push_input(event, true)
    await settle()
    DisplayServer.clipboard_set(previous)


func check_amount_input(field: LineEdit, submit: String) -> void:
    require(field.text.is_empty(), "The amount field starts empty")
    field.grab_focus()
    await admin_key(KEY_1, 49)
    require(field.text == "1", "Typing a digit updates the amount")
    for pair in [[KEY_A, 97], [KEY_SPACE, 32], [KEY_MINUS, 45], [KEY_PERIOD, 46]]:
        await admin_key(pair[0], pair[1])
        require(field.text == "1", "Typing an invalid character leaves the previous amount")
    if DisplayServer.get_name() != "headless":
        for invalid: String in ["12a", " 12", "-12", "1.2"]:
            await paste_admin_amount(invalid)
            require(field.text == "1", "Pasting an invalid amount leaves the previous amount")
    field.text = "42949672960"
    await press(submit)
    require("too large" in current_scene.get_node(STATUS).text, "An overflowing amount is refused")
    field.text = "0"
    await press(submit)
    require("positive whole number" in current_scene.get_node(STATUS).text, "Zero is refused")
    field.text = ""
    field.text_changed.emit("")


func check_give_experience(panel: Window) -> void:
    await press("AdminPanel/Body/Rows/Actions/Close")
    var first := experience_total(await character_record(party_slot("Aveline Harrow")))
    var second := experience_total(await character_record(party_slot("Hilde Varrow")))
    await open_sequence()
    var field: LineEdit = current_scene.get_node(CHARACTER_TOOLS + "Experience/Amount")
    const GRANT := CHARACTER_TOOLS + "Experience/GiveExperience"
    const ADD_GOLD := "AdminPanel/Body/Rows/Gold/AddGold"
    var gold: LineEdit = panel.get_node("Body/Rows/Gold/Amount")
    var balance_label: Label = panel.get_node("Body/Rows/PartyGold")
    var balance := RegEx.create_from_string(r"([0-9,]+) GP")
    var previous_gold := int(balance.search(balance_label.text).get_string(1).replace(",", ""))
    await check_amount_input(gold, ADD_GOLD)
    require(int(balance.search(balance_label.text).get_string(1).replace(",", "")) == previous_gold,
        "Invalid amounts leave the gold balance unchanged")
    gold.grab_focus()
    await settle()
    if DisplayServer.get_name() == "headless":
        await admin_key(KEY_3, 51)
        await admin_key(KEY_8, 56)
    else:
        await paste_admin_amount("38")
    require(gold.text == "38", "Valid digits fill the amount field")
    await press(ADD_GOLD)
    require(int(balance.search(balance_label.text).get_string(1).replace(",", "")) == previous_gold + 38,
        "A valid amount adds exactly that much gold")
    await check_amount_input(field, GRANT)
    var who: OptionButton = current_scene.get_node(WHO)
    await select_option(who, "Aveline Harrow")
    field.grab_focus()
    await settle()
    await admin_key(KEY_2, 50)
    await admin_key(KEY_1, 49)
    await admin_key(KEY_4, 52)
    require(field.text == "214", "Typing multiple digits fills the XP amount")
    await press(GRANT)
    require("Aveline Harrow gains 214 XP" in current_scene.get_node(STATUS).text,
        "The grant identifies its recipient and amount")
    await press("AdminPanel/Body/Rows/Actions/Close")
    require(experience_total(await character_record(party_slot("Aveline Harrow"))) == first + 214 and
        experience_total(await character_record(party_slot("Hilde Varrow"))) == second, "Only the selected character receives XP")
    await open_sequence()
    await select_option(who, "Hilde Varrow")
    field.text = "315"
    await press(GRANT)
    require("Hilde Varrow gains 315 XP" in current_scene.get_node(STATUS).text,
        "Changing the selected recipient changes who receives the grant")
    await press("AdminPanel/Body/Rows/Actions/Close")
    await quick_save_and_load()
    if not town().visible:
        await press("PartyPanel/ActionRow2/Explore")
    require(experience_total(await character_record(party_slot("Aveline Harrow"))) == first + 214 and
        experience_total(await character_record(party_slot("Hilde Varrow"))) == second + 315, "Both grants survive a save and load")
    await open_sequence()


func check_spells(panel: Window) -> void:
    var who: OptionButton = current_scene.get_node(WHO)
    var status: Label = current_scene.get_node(STATUS)
    await select_option(who, "Hilde Varrow")
    await press(ENABLE_PERMANENTLY)
    require(status.text == "Hilde Varrow has no class spell list.", "A fighter has no spells to grant: " + status.text)
    await select_option(who, "Corvin Mallory")
    await press(ENABLE)
    require(status.text.ends_with("ready to cast."), "The wizard's spell list is ready: " + status.text)
    if rules == "original":
        await press("AdminPanel/Body/Rows/Actions/Close")
        await original_haste(3, true, false)
        await open_sequence()
        await select_option(who, "Sylvaine Ashgrove")
        await press(ENABLE_PERMANENTLY)
        require("permanently" in status.text, "The fighter/magic-user gets her casting class's spells: " + status.text)
        await select_option(who, "Corvin Mallory")
    await press(ENABLE_PERMANENTLY)
    require("permanently" in status.text, "The wizard keeps his spell list: " + status.text)
    await press("AdminPanel/Body/Rows/Actions/Close")
    if rules == "original":
        await original_haste(5, true, true)
        await original_haste(3, true, true)
    await quick_save_and_load()
    if rules == "original":
        await press("PartyPanel/ActionRow2/Explore")
        await original_haste(5, false, true)
        await original_haste(3, true, true)
        await quick_save_and_load()

    current_scene.call("start_check_fight")
    await settle()
    var fight: Control = current_scene.get_node("CampaignCombat")
    var revealed_cells := await check_admin_in_combat(fight)
    await wait_for_turn(fight, "Corvin Mallory")
    await cast_in_combat(fight, "Mirror Image")
    await finish_fight(fight)
    require(town().tour_visuals()["cells"] == revealed_cells, "The map revealed from combat shows in exploration")
    var level := RegEx.create_from_string(r"(?m)(^Cleric 2\b|\bLevel 2 /)")
    var cleric := await character_record(party_slot("Aveline Harrow"))
    require(level.search(cleric) != null, "The level taken in combat is kept after it: " + cleric.left(540))
    var hers := await inventory_names(party_slot("Sylvaine Ashgrove"))
    require(hers.any(func(label): return "short bow +1" in label.to_lower()),
        "The item given in combat is kept after it: " + str(hers))

    # A fight after the save, the load and the casts above starts with the grants.
    await quick_save_and_load()
    current_scene.call("start_check_fight")
    await settle()
    fight = current_scene.get_node("CampaignCombat")
    await wait_for_turn(fight, "Aveline Harrow")
    require(has_spell(await combat_spells(fight), "Prayer" if rules == "original" else "Spirit Guardians"),
        "The cleric's grant from combat is saved after she cast from it")
    await wait_for_turn(fight, "Corvin Mallory")
    # In SRD Mirror Image is still active and cannot be recast until it expires.
    var spell_after_load := "Mirror Image" if rules == "original" else "See Invisibility"
    var recovered := await combat_spells(fight)
    require(has_spell(recovered, spell_after_load),
        "The wizard's higher-level grant is saved after he cast from it: " + str(recovered))


func run_checks() -> void:
    root.gui_embed_subwindows = true
    Engine.time_scale = 8
    change_scene_to_file("res://scenes/startup.tscn")
    await reach_exploring()
    await reach_saving()
    var before := location()
    await admin_key(KEY_ASCIITILDE, 126)
    await admin_key(KEY_3)
    await admin_key(KEY_X)
    var panel := current_scene.get_node_or_null("AdminPanel") as Window
    require(panel == null or not panel.visible, "The partial sequence leaves the test panel closed")
    await admin_key(KEY_R)
    await admin_key(KEY_Q)
    panel = current_scene.get_node_or_null("AdminPanel")
    require(panel == null or not panel.visible, "An incorrect sequence leaves the test panel closed")
    await open_sequence()
    panel = current_scene.get_node_or_null("AdminPanel")
    if OS.get_cmdline_user_args().has("--production-check"):
        require(panel == null, "The production build does not respond to the test shortcut")
        current_scene.call("start_check_fight")
        await settle()
        await check_shortcut_absent_in_combat(current_scene.get_node("CampaignCombat"))
        print("Production test shortcut absent")
        quit(0)
        return
    require(panel != null and panel.visible and location() == before,
        "The complete shortcut opens the test panel without moving the party")
    check_panel_fit(panel)
    if DisplayServer.get_name() != "headless":
        var display := root.get_node("DisplayLayout")
        var original_percent: int = display.percent
        require(display.set_text_size(200), "Enlarge the Admin Panel text")
        await settle()
        check_panel_fit(panel)
        require(display.set_text_size(original_percent), "Restore the test's text size")
        await settle()
    await admin_key(KEY_ESCAPE)
    require(not panel.visible, "Escape closes the Admin Panel immediately")
    await open_sequence()
    var status: Label = panel.get_node("Body/Rows/Status")
    var amount: LineEdit = panel.get_node("Body/Rows/Gold/Amount")
    var gold := panel.get_node_or_null("Body/Rows/PartyGold") as Label
    require(gold != null and gold.visible and gold.text.begins_with("Party gold:") and
        gold.get_index() == amount.get_parent().get_index() + 1,
        "The visible Party gold total sits directly below Add Gold")
    var secret_doors: CheckBox = current_scene.get_node(MAP_TOOLS + "ShowAllSecretDoors")
    require(secret_doors.get_theme_stylebox("normal") is StyleBoxEmpty and
        secret_doors.get_theme_icon("unchecked").get_size().x >= 12.0 and
        secret_doors.size_flags_horizontal == Control.SIZE_SHRINK_BEGIN and
        secret_doors.focus_mode == Control.FOCUS_ALL,
        "Secret Doors is a compact plain checkbox with a visible icon and keyboard focus")
    var balance := RegEx.create_from_string(r"([0-9,]+) GP")
    var prior := int(balance.search(gold.text).get_string(1).replace(",", ""))
    amount.text = "-1"
    await press("AdminPanel/Body/Rows/Gold/AddGold")
    require("positive whole number" in status.text and
        int(balance.search(gold.text).get_string(1).replace(",", "")) == prior,
        "A negative amount shows an error and leaves the gold total visible")
    check_panel_fit(panel)
    amount.text = str(5000 - prior)
    await press("AdminPanel/Body/Rows/Gold/AddGold")
    require(balance.search(gold.text) != null and "5000 GP" in gold.text.replace(",", ""),
        "Add Gold credits the shared balance")
    await admin_shop(panel)
    await admin_level_up(panel)
    await open_sequence()
    require("5000 GP" in gold.text.replace(",", ""), "Level Up does not charge the party")
    await check_give_experience(panel)
    await check_spells(panel)
    print("Admin panel checks passed")
    quit(0)
