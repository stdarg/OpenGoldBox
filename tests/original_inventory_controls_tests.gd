extends "save_fixture.gd"

const SLOT := "Original inventory control test"
const EXPLORATION_INPUT := preload("exploration_test_input.gd")
const INVENTORY := preload("party_inventory_helpers.gd")
var fixture_dir := ""
var game := ""
var scribe := false
var shop_trade := false
var ua_design := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--inventory-fixtures="): fixture_dir = arg.trim_prefix("--inventory-fixtures=")
        if arg == "--scribe": scribe = true
        if arg == "--shop-trade": shop_trade = true
        if arg.begins_with("--ua-design="): ua_design = arg.trim_prefix("--ua-design=")
        if arg.begins_with("--game="): game = arg.trim_prefix("--game=")
    call_deferred("run_checks")

func settle() -> void:
    for frame in range(5): await process_frame

func press(button: Button) -> void:
    require(button != null and button.is_visible_in_tree() and not button.disabled,
        "The player's control is available: " + str(button))
    button.pressed.emit()
    await settle()

func run_checks() -> void:
    var source := fixture_dir.path_join(game + ("-shop-trade" if shop_trade else "") + ".ogs")
    if not FileAccess.file_exists(source):
        print("Original inventory controls skipped: ", game, " is not installed")
        quit(0)
        return
    var directory := ProjectSettings.globalize_path("user://saves")
    if game != "POOLRAD": directory = directory.path_join(game)
    DirAccess.make_dir_recursive_absolute(directory)
    var slot := directory.path_join(SLOT.to_utf8_buffer().hex_encode() + ".ogs")
    for suffix in ["", ".bak"]:
        originals[slot + suffix] = FileAccess.get_file_as_bytes(slot + suffix) if FileAccess.file_exists(slot + suffix) else null
    require(DirAccess.copy_absolute(source, slot) == OK, "Copy the installed game's fixture")
    root.gui_embed_subwindows = true
    change_scene_to_file("res://scenes/startup.tscn")
    for frame in range(600):
        await process_frame
        if not current_scene: continue
        if current_scene.name == "CharacterCreation": break
        var dialog: Window = current_scene.get_node_or_null("FolderQuestions/PathDialog")
        if dialog and dialog.visible and not ua_design.is_empty():
            dialog.get_node("Path").text = ua_design
            await press(dialog.get_node("Continue"))
            continue
        var menu: Window = current_scene.get_node_or_null("GameMenu")
        if menu and menu.visible: await press(menu.get_node("Buttons/NewParty"))
    require(current_scene.name == "CharacterCreation", "The game reached its party screen")
    await settle()
    await press(current_scene.get_node("Party"))
    await load_fixture_slot(SLOT)
    await settle()
    await press(current_scene.get_node("PartyPanel/ActionRow2/Explore"))
    var town := current_scene.get_node("CampaignTown")
    var rows: Node = town.get_node("%PartyList/Rows")
    if shop_trade:
        await check_shop_trade(town, rows)
        restore_files()
        print("Original shop trade passed")
        quit(0)
        return
    var selected := rows.get_children().filter(func(row: Node) -> bool:
        return row is Button and row.visible and row.theme_type_variation == &"SelectedMemberRow")
    require(selected.size() == 1, "The saved party reopens with its selected member")
    if selected.size() != 1: return
    var record: Window = current_scene.get_node("TownSheet")
    if scribe:
        selected[0].emit_signal("opened")
        await settle()
        await press(record.get_node("Inventory"))
    else:
        selected[0].emit_signal("inventory_requested")
        await settle()
    var panel: Control = town.get_node("InventoryPanel")
    require(panel.visible, "The selected member's inventory opens")
    if not panel.visible: return
    var items: ItemList = panel.get_node("%Items")
    var header: String = panel.get_node("%Header").text
    var fee: String = panel.get_node("%Identify").text
    var unit := "steel" if game in ["COK", "DKK", "DQK"] else "gp"
    var amount := 200
    if game == "DQK":
        amount = 20
    elif game in ["COK", "DKK", "SECRET", "DARKNESS", "TREASURE"]:
        amount = 100
    require(header.ends_with(" " + unit) and not header.to_lower().contains("credits"), game + " inventory funds: " + header)
    require(fee == "ID (%d %s)" % [amount, unit], game + " identification fee: " + fee)
    if scribe:
        await scribe_later_entry(town, panel, items)
        restore_files()
        print("Original linked scroll scribing passed: ", game)
        quit(0)
        return
    require(items.item_count == 1 and items.get_item_tooltip(0) == "Quantity: 5", "The donor carries five units")
    await press(panel.get_node("%Halve"))
    require(items.item_count == 2 and items.get_item_tooltip(0) == "Quantity: 3" and items.get_item_tooltip(1) == "Quantity: 2", "Halve leaves three and makes a separate two")
    items.select(1)
    items.item_selected.emit(1)
    await press(panel.get_node("%Join"))
    require(items.item_count == 1 and items.get_item_tooltip(0) == "Quantity: 5", "Join restores the selected stack")
    await press(panel.get_node("%Halve"))
    items.select(1)
    items.item_selected.emit(1)
    var menu: ItemList = await open_trade(panel)
    require(menu.item_count == 1, "The only other active member is offered")
    await cancel_trade(panel)
    require(not panel.get_node("%TradePopup").visible and items.item_count == 2,
        "Cancel closes the recipient list and retains both stacks with the donor")
    menu = await open_trade(panel)
    EXPLORATION_INPUT.tap(panel.get_node("%TradePopup"), KEY_ENTER)
    await settle()
    require(items.item_count == 1 and items.get_item_tooltip(0) == "Quantity: 3", "Only the selected two units leave the donor")
    await press(panel.get_node("%Close"))
    town.get_node("%PartyList/Rows/Member1").emit_signal("inventory_requested")
    await settle()
    require(items.item_count == 1 and items.get_item_tooltip(0) == "Quantity: 2", "The recipient carries the transferred two units: " + str(items.get_item_text(0) if items.item_count else "empty"))
    restore_files()
    print("Original inventory controls passed: ", game)
    quit(0)

func check_shop_trade(town: Node, rows: Node) -> void:
    var panel: Control = town.get_node("InventoryPanel")
    var items: ItemList = panel.get_node("%Items")
    rows.get_node("Member0").emit_signal("inventory_requested")
    await settle()
    await INVENTORY.check_sort(items, require)
    await press(panel.get_node("%Close"))
    await press(town.get_node("%Forward"))
    for step in range(20):
        if town.get_node("%LeaveShop").is_visible_in_tree(): break
        var choices: ItemList = town.get_node("%Choices")
        if choices.is_visible_in_tree() and choices.item_count:
            choices.select(0)
            choices.item_selected.emit(0)
        var advance: Button = town.get_node("%Continue")
        if advance.is_visible_in_tree() and not advance.disabled:
            await press(advance)
        else:
            await settle()
    require(town.get_node("%LeaveShop").is_visible_in_tree(), "Enter the shop before trading")
    var menu := current_scene.get_node("GameMenu")
    var auto_equip: OptionButton = menu.get_node("Options/Gameplay/Scroll/Page/Choices/AutoEquip")
    var mage: Button = rows.get_node("Member2")
    var units: OptionButton = menu.get_node("Options/Interface/Page/Choices/Units")
    units.select(1)
    units.item_selected.emit(1)
    menu.emit_signal("closed")
    var unarmored_ac := int(mage.get_node("ArmorClass").text.trim_prefix("AC "))
    await check_full_pack_layout(panel, rows.get_node("Member1"))
    rows.get_node("Member0").emit_signal("inventory_requested")
    await settle()
    await INVENTORY.check_sort(items, require, true)
    await check_recipient_colors(panel, items, rows)
    await press(panel.get_node("%Close"))
    for enabled in [false, true]:
        var option := 0 if enabled else 1
        auto_equip.select(option)
        auto_equip.item_selected.emit(option)
        menu.emit_signal("closed")
        rows.get_node("Member0").emit_signal("inventory_requested")
        await settle()
        require(panel.get_node("%Sell").is_visible_in_tree(), "Trade from the shop inventory")
        var bracers := bracers_row(items)
        require(bracers >= 0, "The giver carries the identified Bracers AC 6")
        if not enabled:
            await trade_bracers(panel, items, bracers, 1)
            require(bracers_row(items) >= 0 and panel.get_node("%Status").text.contains("Inventory is full"),
                "A refused trade explains the full pack and keeps the bracers")
        await trade_bracers(panel, items, bracers, 2)
        require(bracers_row(items) == -1, "The bracers leave the giver after a successful trade")
        await press(panel.get_node("%Close"))
        mage.emit_signal("inventory_requested")
        await settle()
        bracers = bracers_row(items)
        require(bracers >= 0 and items.item_count == 16, "The recipient gets the same bracers once")
        var shown: PackedStringArray = items.get("_rows")[bracers]
        require(shown[2] == ("Equipped" if enabled else "Not equipped"),
            "Trade respects the game's Auto-Equip setting: " + shown[2])
        var armor: String = mage.get_node("ArmorClass").text
        require(int(armor.trim_prefix("AC ")) == unarmored_ac - (4 if enabled else 0),
            "Readied Bracers AC 6 improve the unarmored magic-user's Armor Class: %d to %s" % [unarmored_ac, armor])
        if not enabled:
            await trade_bracers(panel, items, bracers, 0)
        await press(panel.get_node("%Close"))
    await check_armor_swap(panel, items, rows.get_node("Member0"))
    mage.emit_signal("inventory_requested")
    await settle()
    var darts := range(items.item_count).filter(func(row: int) -> bool:
        return items.get_item_metadata(row).name == "Dart ×4")
    require(darts.size() == 15, "The magic-user opens fifteen separate stacks of four darts")
    items.select(darts[0])
    items.item_selected.emit(darts[0])
    await press(panel.get_node("%Join"))
    var joined := items.get_selected_items()[0]
    require(items.item_count == 2 and items.get_item_metadata(joined).name == "Dart ×60",
        "One Join combines all fifteen bundles and keeps selection on Dart ×60")
    require(panel.get_node("%Join").disabled, "A lone dart bundle cannot be joined again")
    var mage_summary: Label = panel.get_node("%LoadSummary")
    require(mage_summary.text.begins_with("Carried 30.1 lb") and
        not mage_summary.text.contains("Encumbered"),
        "The summary includes sixty half-pound darts and the equipped bracers: " + mage_summary.text)
    await check_split(panel, items)
    for index in items.item_count:
        if items.get_item_metadata(index).name == "Dart ×47":
            items.select(index)
            items.item_selected.emit(index)
            break
    await press(panel.get_node("%Join"))
    await press(panel.get_node("%Close"))
    rows.get_node("Member1").inventory_requested.emit()
    await settle()
    for row in items.item_count:
        if str(items.get_item_metadata(row).name).contains("Heavy pack filler"):
            items.select(row)
            items.item_selected.emit(row)
            break
    var drop: Button = panel.get_node("%Drop")
    await press(drop)
    await press(drop)
    require(items.item_count == 15 and mage_summary.text.begins_with("Carried 1.5 lb") and
        not mage_summary.text.contains("Encumbered") and not mage_summary.text.contains("carry 0 lb more"),
        "Dropping the heavy item frees capacity and removes the movement penalty: " + mage_summary.text)
    await press(panel.get_node("%Close"))
    await press(town.get_node("%LeaveShop"))

    var save := ProjectSettings.globalize_path("user://saves/" + "Quick save".to_utf8_buffer().hex_encode() + ".ogs")
    for suffix in ["", ".bak"]:
        originals[save + suffix] = FileAccess.get_file_as_bytes(save + suffix) if FileAccess.file_exists(save + suffix) else null
    await press(town.get_node("%QuickSave"))
    require(FileAccess.file_exists(save), "The post-Join campaign was quick saved")
    await press(town.get_node("%QuickLoad"))
    await press(current_scene.get_node("QuickLoad/Load"))
    await press(current_scene.get_node("PartyPanel/ActionRow2/Explore"))
    var reopened: Node = current_scene.get_node("CampaignTown")
    reopened.get_node("%PartyList/Rows/Member2").inventory_requested.emit()
    await settle()
    var pack: ItemList = reopened.get_node("InventoryPanel/%Items")
    var bundles := range(pack.item_count).map(func(row: int) -> String:
        return pack.get_item_metadata(row).name).filter(func(name: String) -> bool:
        return name.begins_with("Dart"))
    require(bundles == ["Dart ×60"], "The reopened post-Join save has a single sixty-dart stack: " + str(bundles))

func check_split(panel: Control, items: ItemList) -> void:
    var split: Button = panel.get_node("%Split")
    require(panel.get_node("%Join").get_index() + 1 == split.get_index() and
        split.get_index() + 1 == panel.get_node("%Trade").get_index(),
        "Split sits between Join and Trade")
    var dialog: ConfirmationDialog = panel.get_node("%SplitConfirmation")
    var slider: HSlider = panel.get_node("%SplitQuantity")
    var original: Label = panel.get_node("%OriginalBundle")
    var added: Label = panel.get_node("%NewBundle")
    var selected: Dictionary = items.selected_entry()
    var inventory_bounds := panel.get_global_rect()
    await press(split)
    require(dialog.visible and slider.has_focus() and slider.value == 60 and
        slider.value == slider.max_value and original.text.ends_with("\n60") and
        added.text.ends_with("\n0") and dialog.get_ok_button().disabled,
        "The modal starts at the full original bundle and a new bundle of zero")
    require(added.get_global_rect().position.x < original.get_global_rect().position.x and
        panel.get_global_rect().is_equal_approx(inventory_bounds),
        "New and original counts are on the left and right, and inventory stays in place")
    await press(dialog.get_cancel_button())
    require(not dialog.visible and items.item_count == 2 and items.selected_entry().id == selected.id and
        items.selected_entry().quantity == 60, "Cancel preserves the stack and its selection")
    await press(split)
    for step in range(13):
        EXPLORATION_INPUT.tap(dialog, KEY_LEFT)
    await settle()
    require(slider.value == 47 and original.text.ends_with("\n47") and
        added.text.ends_with("\n13") and not dialog.get_ok_button().disabled,
        "Thirteen left steps preview forty-seven in the original and thirteen in the new stack")
    await press(dialog.get_ok_button())
    require(items.item_count == 3 and items.selected_entry().id == selected.id and items.selected_entry().quantity == 47 and
        range(items.item_count).any(func(row: int) -> bool:
            return items.get_item_metadata(row).name == "Dart ×13"),
        "Confirm creates exactly one new stack of thirteen and keeps forty-seven in the selected stack")
    for index in items.item_count:
        if items.get_item_metadata(index).quantity == 1:
            items.select(index)
            items.item_selected.emit(index)
            require(split.disabled, "A single item cannot split")
            return
    require(false, "The test player also carries a non-stackable item")


func check_full_pack_layout(panel: Control, member: Button) -> void:
    member.emit_signal("inventory_requested")
    await settle()
    var items: ItemList = panel.get_node("%Items")
    var status: Label = panel.get_node("%Status")
    var summary: Label = panel.get_node("%LoadSummary")
    require(summary.text.contains("Can carry 0 lb more") and summary.text.contains("Encumbered: movement"),
        "A pack at carrying capacity reports zero space and its movement penalty: " + summary.text)
    var actions: Control = panel.get_node("%OriginalActions")
    var drop: Button = panel.get_node("%Drop")
    require(panel.is_visible_in_tree() and items.item_count == 16,
        "Open the character inventory with a full pack")
    var display := root.get_node("DisplayLayout")
    var saved_size := root.size
    var saved_text_size: int = display.percent
    for view in [[Vector2i(1920, 1080), 100], [Vector2i(1120, 800), 200]]:
        root.size = view[0]
        display.set_text_size(view[1])
        await settle()
        var gap: int = items.get_parent().get_theme_constant("separation")
        require(summary.horizontal_alignment == HORIZONTAL_ALIGNMENT_RIGHT and
            absf(summary.get_global_rect().end.x - items.get_global_rect().end.x) <= 1.0 and
            absf(summary.get_global_rect().position.y - items.get_global_rect().end.y - gap) <= 1.0,
            "The load summary sits directly below the grid and aligns to the right at %s%% text" % view[1])
        require(status.text.is_empty() and actions.is_visible_in_tree() and
            absf(actions.get_global_rect().position.y - summary.get_global_rect().end.y - gap) <= 1.0,
            "An empty status leaves exactly one gap below the summary at %s%% text" % view[1])
        if view[1] == 200:
            require(items.get_v_scroll_bar().is_visible_in_tree(),
                "The full inventory scrolls at enlarged text size")
        await press(drop)
        require(status.is_visible_in_tree() and status.text.contains("Press Drop again") and
            status.get_global_rect().end.y <= actions.get_global_rect().position.y and
            root.get_visible_rect().grow(1).encloses(drop.get_global_rect()),
            "Drop confirmation stays readable and the actions fit at %s%% text" % view[1])
        var next_row := 1 if items.get_selected_items()[0] == 0 else 0
        items.select(next_row)
        items.item_selected.emit(next_row)
        await settle()
        require(items.item_count == 16 and status.text.is_empty() and
            absf(actions.get_global_rect().position.y - summary.get_global_rect().end.y - gap) <= 1.0,
            "Selecting another item clears the drop warning and gives its space back to the list")
    root.size = saved_size
    display.set_text_size(saved_text_size)
    await settle()
    await press(panel.get_node("%Close"))

func check_armor_swap(panel: Control, items: ItemList, fighter: Button) -> void:
    fighter.emit_signal("inventory_requested")
    await settle()
    var suits: Array[int] = []
    await INVENTORY.click_sort(items, "name")
    var columns: Array = items.get("_rows")
    for name in ["Leather Armor", "Chain Mail", "Plate Mail"]:
        var row := columns.find_custom(func(entry: PackedStringArray) -> bool: return entry[0].begins_with(name))
        require(row >= 0, "The Original Rules inventory has " + name)
        suits.append(row)
    var count := items.item_count
    var armor_class: Label = fighter.get_node("ArmorClass")
    var leather_ac := int(armor_class.text.trim_prefix("AC "))
    require(columns[suits[0]][2] == "Equipped", "The fighter starts with leather readied")
    for row in [suits[1], suits[2], suits[0]]:
        items.select(row)
        items.item_selected.emit(row)
        await press(panel.get_node("%Equip"))
        require(items.item_count == count, "An armor swap keeps every suit in the pack")
        columns = items.get("_rows")
        var equipped := suits[1] if row == suits[1] else suits[2]
        for suit in suits:
            require(columns[suit][2] == ("Equipped" if suit == equipped else "Not equipped"),
                "Equip changes just the worn suit, and a blocked change keeps the cursed plate")
        require(int(armor_class.text.trim_prefix("AC ")) == leather_ac - (3 if row == suits[1] else 5),
            "The fighter's Armor Class reflects the readied suit: " + armor_class.text)
    require(panel.get_node("%Status").text.contains("Already using another item there"),
        "A blocked swap explains that the current suit still occupies the armor slot")
    await check_inventory_action_layout(panel, fighter)
    await press(panel.get_node("%Close"))

func check_inventory_action_layout(panel: Control, member: Button) -> void:
    var display := root.get_node("DisplayLayout")
    var saved_size := root.size
    var saved_text_size: int = display.percent
    var drop: Button = panel.get_node("%Drop")
    var auto_equip: Control = panel.get_node("%AutoEquipRow")
    require(auto_equip.visible and auto_equip.get_parent() == drop.get_parent() and
        auto_equip.get_index() == drop.get_index() + 1, "Auto Equip immediately follows Drop in the inventory action row")
    for view in [[Vector2i(1920, 1080), 100], [Vector2i(1120, 800), 200]]:
        root.size = view[0]
        display.set_text_size(view[1])
        await settle()
        var close: Button = panel.get_node("%Close")
        var window := root.get_visible_rect()
        var previous_header := Rect2()
        for field in ["name", "value", "status", "weight"]:
            var header := INVENTORY.sort_button(panel.get_node("%Items"), field)
            var header_rect := header.get_global_rect()
            require(header.is_visible_in_tree() and window.encloses(header_rect) and
                (not previous_header.has_area() or previous_header.end.x < header_rect.position.x),
                "Sort controls stay in order and fit the inventory at %s%%" % view[1])
            previous_header = header_rect
        for row in [["Halve", "Join", "Split", "Trade"], ["Close", "Equip", "Unequip", "Identify", "Sell", "UndoSale", "Drop"]]:
            var previous := Rect2()
            for name in row:
                var button: Button = panel.get_node("%" + name)
                var bounds := button.get_global_rect()
                require(button.is_visible_in_tree() and button.size.is_equal_approx(close.size) and
                    window.grow(1).encloses(bounds) and button.size.x >= button.get_minimum_size().x,
                    "Inventory button %s stays the same size and fits at %s%%" % [name, view[1]])
                if previous.has_area() and is_equal_approx(bounds.position.y, previous.position.y):
                    require(absf(bounds.position.x - previous.end.x - 18.0) <= 1.0,
                        "Both inventory rows use the same 18-pixel gap")
                previous = bounds
        require(window.grow(1).encloses(auto_equip.get_global_rect()), "Auto Equip fits after Drop")
    root.size = saved_size
    display.set_text_size(saved_text_size)
    await settle()
    var strategy: OptionButton = panel.get_node("%AutoEquipStrategy")
    var original := strategy.selected
    for choice in [1 - original, original]:
        strategy.select(choice)
        strategy.item_selected.emit(choice)
        await press(panel.get_node("%Close"))
        member.emit_signal("inventory_requested")
        await settle()
        require(strategy.selected == choice, "The chosen Auto Equip strategy is retained when the inventory reopens")

func bracers_row(items: ItemList) -> int:
    var rows: Array = items.get("_rows")
    return rows.find_custom(func(row: PackedStringArray) -> bool: return row[0] == "Bracers AC 6")

func open_trade(panel: Control) -> ItemList:
    var trade: Button = panel.get_node("%Trade")
    require(not trade.disabled and trade.is_visible_in_tree(), "Trade is available")
    EXPLORATION_INPUT.tap(root, KEY_T)
    await settle()
    require(panel.get_node("%TradePopup").visible, "T opens the Trade recipient list")
    return panel.get_node("%TradeRecipients")

func cancel_trade(panel: Control) -> void:
    var popup: Window = panel.get_node("%TradePopup")
    var escape := InputEventKey.new()
    escape.keycode = KEY_ESCAPE
    escape.pressed = true
    popup.window_input.emit(escape)
    await settle()
    require(not popup.visible, "Escape closes the recipient list")

func check_recipient_colors(panel: Control, items: ItemList, rows: Node) -> void:
    var sword := -1
    for row in items.item_count:
        if items.get_item_text(row).contains("Long Sword"):
            sword = row
            break
    require(sword >= 0, "The donor has a longsword")
    for row in [sword, bracers_row(items)]:
        require(row >= 0, "The donor has the selected item")
        items.select(row)
        items.item_selected.emit(row)
        var menu: ItemList = await open_trade(panel)
        var unusable := panel.get_theme_color("shop_item_unusable", "OpenGoldPalette")
        require(menu.item_count == 2, "Both of the other party members are offered")
        for index in menu.item_count:
            var slot := index + 1
            var card: Button = rows.get_node("Member%d" % slot)
            require(menu.get_item_metadata(index) == slot and menu.get_item_text(index) == card.get_node("Name").text,
                "Trade recipients follow front-rank to rear-rank slot order")
        require(not menu.get_item_custom_fg_color(0).is_equal_approx(unusable),
            "The first recipient can use both items even with a full pack")
        var color := menu.get_item_custom_fg_color(1)
        require(color.is_equal_approx(unusable) == (row == sword),
            "The rear-rank magic-user is red for the sword and normal for the bracers: %s uses %s (red %s)" %
            [items.get_item_text(row), color, unusable])
        await cancel_trade(panel)

func trade_bracers(panel: Control, items: ItemList, row: int, recipient_slot: int) -> void:
    items.select(row)
    items.item_selected.emit(row)
    var menu: ItemList = await open_trade(panel)
    var target := range(menu.item_count).find_custom(func(index: int) -> bool:
        return menu.get_item_metadata(index) == recipient_slot)
    require(target >= 0, "The recipient is offered in the Trade list")
    menu.select(target)
    EXPLORATION_INPUT.tap(panel.get_node("%TradePopup"), KEY_ENTER)
    await settle()

func choice_for(actions: OptionButton, entry: String) -> int:
    for index in range(actions.item_count):
        if actions.get_item_metadata(index) == entry:
            return index
    return -1

func scribe_later_entry(town: Node, panel: Node, items: ItemList) -> void:
    require(items.item_count > 0, "The mage carries the linked scroll bundle")
    items.select(items.item_count - 1)
    items.item_selected.emit(items.item_count - 1)
    await press(panel.get_node("%UseItem"))
    var cast := town.get_node("CastPanel")
    var actions: OptionButton = cast.get_node("%Action")
    var chosen := choice_for(actions, "copy:13")
    require(chosen >= 0 and choice_for(actions, "copy:10") >= 0, "Two later scroll entries can be scribed")
    actions.select(chosen)
    actions.item_selected.emit(chosen)
    await press(cast.get_node("%Use"))
    require(cast.get_node("%Status").text.contains("will scribe"), "The mage marks the selected spell for the next rest")
    require(choice_for(actions, "copy:13") == -1 and choice_for(actions, "copy:10") >= 0,
        "Selecting physical slot 13 marks only that spell")
    await press(cast.get_node("%Close"))
    require(current_scene.get_node("TownSheet").visible, "Finishing with the scroll returns to its owner's record")
