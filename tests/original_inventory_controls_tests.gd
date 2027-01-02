extends "save_fixture.gd"

const SAVE_COMPLETION := preload("save_completion.gd")

const SLOT := "Original inventory control test"
const EXPLORATION_INPUT := preload("exploration_test_input.gd")
const INVENTORY := preload("party_inventory_helpers.gd")
var fixture_dir := ""
var game := ""
var scribe := false
var shop_trade := false
var scroll_dialog := false
var drop_warning_restart := false
var ua_design := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--inventory-fixtures="): fixture_dir = arg.trim_prefix("--inventory-fixtures=")
        if arg == "--scribe": scribe = true
        if arg == "--shop-trade": shop_trade = true
        if arg == "--scroll-dialog": scroll_dialog = true
        if arg == "--drop-warning-restart": drop_warning_restart = true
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
    if drop_warning_restart:
        require(not GameLifecycle.warn_before_drop(), "The saved Off preference survives a restart")
        print("Drop warning preference restored")
        quit(0)
        return
    var fixture := "-shop-trade" if shop_trade else "-scroll-dialog" if scroll_dialog else ""
    var source := fixture_dir.path_join(game + fixture + ".ogs")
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
    if scribe or scroll_dialog:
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
    if scroll_dialog:
        await check_scroll_dialog(town, panel, items)
        restore_files()
        print("Original scroll dialog passed")
        quit(0)
        return
    require(items.item_count == 1 and items.get_item_tooltip(0).get_slice("\n", 0) == "Quantity: 5", "The donor carries five units")
    await press(panel.get_node("%Halve"))
    require(items.item_count == 2 and items.get_item_tooltip(0).get_slice("\n", 0) == "Quantity: 3" and items.get_item_tooltip(1).get_slice("\n", 0) == "Quantity: 2", "Halve leaves three and makes a separate two")
    items.select(1)
    items.item_selected.emit(1)
    await press(panel.get_node("%Join"))
    require(items.item_count == 1 and items.get_item_tooltip(0).get_slice("\n", 0) == "Quantity: 5", "Join restores the selected stack")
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
    require(items.item_count == 1 and items.get_item_tooltip(0).get_slice("\n", 0) == "Quantity: 3", "Only the selected two units leave the donor")
    await press(panel.get_node("%Close"))
    town.get_node("%PartyList/Rows/Member1").emit_signal("inventory_requested")
    await settle()
    require(items.item_count == 1 and items.get_item_tooltip(0).get_slice("\n", 0) == "Quantity: 2", "The recipient carries the transferred two units: " + str(items.get_item_text(0) if items.item_count else "empty"))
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
    await check_equipment_hovers(items)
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
    await check_drop_warning(panel, items, menu)
    require(items.item_count == 15 and mage_summary.text.begins_with("Carried 16.5 lb") and
        not mage_summary.text.contains("Encumbered") and not mage_summary.text.contains("carry 0 lb more"),
        "Dropping the heavy item frees capacity and removes the movement penalty: " + mage_summary.text)
    require_movement(mage_summary, 12)
    var shop_load := mage_summary.text
    await press(panel.get_node("%Close"))
    await press(town.get_node("%LeaveShop"))
    await check_weapon_swap(panel, items, rows.get_node("Member0"))
    rows.get_node("Member0").inventory_requested.emit()
    await settle()
    await check_equipment_hovers(items)
    await press(panel.get_node("%Close"))
    rows.get_node("Member1").inventory_requested.emit()
    await settle()
    require(gear_row(items, "Long Bow") < 0 and gear_row(items, "Chain Mail") >= 0,
        "Changing members uses the new inventory rows")
    require(not "Range" in items.get_item_tooltip(gear_row(items, "Chain Mail")),
        "The new character's armor tooltip does not inherit a previous bow's stats")
    require(mage_summary.text == shop_load, "Exploration and shop inventory agree for the same load")
    await press(panel.get_node("%Close"))

    var save := ProjectSettings.globalize_path("user://saves/" + "Quick save".to_utf8_buffer().hex_encode() + ".ogs")
    for suffix in ["", ".bak"]:
        originals[save + suffix] = FileAccess.get_file_as_bytes(save + suffix) if FileAccess.file_exists(save + suffix) else null
    var previous := FileAccess.get_file_as_bytes(save) if FileAccess.file_exists(save) else PackedByteArray()
    await press(town.get_node("%QuickSave"))
    require(await SAVE_COMPLETION.wait_for_write(self, save, previous), "The post-Join campaign was quick saved")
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

func check_drop_warning(panel: Control, items: ItemList, menu: Node) -> void:
    var drop: Button = panel.get_node("%Drop")
    var status: Label = panel.get_node("%Status")
    var count := items.item_count
    var row := items.get_selected_items()[0]
    await press(drop)
    require(status.text.contains("Press Drop again"), "The Drop button warns by default")
    var opt_out := panel.get_node_or_null("%IgnoreDropWarning") as CheckBox
    require(opt_out != null and opt_out.is_visible_in_tree() and not opt_out.button_pressed,
        "The warning has an unchecked opt-out box")
    EXPLORATION_INPUT.tap(root, KEY_ESCAPE)
    await settle()
    require(panel.visible and not opt_out.visible and items.item_count == count, "Escape cancels the warning")
    EXPLORATION_INPUT.tap(root, KEY_D)
    await settle()
    require(opt_out.visible, "D opens the same warning")
    opt_out.button_pressed = true
    await settle()
    require(not opt_out.visible and not status.visible and items.item_count == count and items.is_selected(row),
        "Checking the box dismisses the warning and retains the selected item")
    var persisted := ConfigFile.new()
    require(persisted.load(OS.get_environment("OPENGOLD_SETTINGS_FILE")) == OK and
        persisted.get_value("gear", "warn_before_drop") == "off",
        "The global opt-out is saved to disk immediately")
    EXPLORATION_INPUT.tap(root, KEY_D)
    await settle()
    require(not opt_out.visible and items.item_count == count - 1, "One D drops the item")
    var setting: OptionButton = menu.get_node("Options/Gameplay/Scroll/Page/Choices/WarnBeforeDrop")
    setting.select(0)
    setting.item_selected.emit(0)
    for index in items.item_count:
        items.select(index)
        items.item_selected.emit(index)
        if not drop.disabled:
            break
    await press(drop)
    require(opt_out.visible, "Re-enabling it in Gameplay restores the warning")
    EXPLORATION_INPUT.tap(root, KEY_ESCAPE)
    await settle()
    require(not opt_out.visible and items.item_count == count - 1, "Cancel keeps the next item")
    await press(drop)
    opt_out.button_pressed = true
    await settle()
    require(not opt_out.visible and items.item_count == count - 1, "Opt out again for the restart check")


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


func require_movement(summary: Label, squares: int) -> void:
    require(summary.text.get_slice("\n", 1) == "Movement %d squares/turn" % squares,
        "Movement follows remaining capacity in the inventory summary: %s" % summary.text)


func check_full_pack_layout(panel: Control, member: Button) -> void:
    member.emit_signal("inventory_requested")
    await settle()
    var items: ItemList = panel.get_node("%Items")
    var status: Label = panel.get_node("%Status")
    var summary: Label = panel.get_node("%LoadSummary")
    require(summary.text.contains("Can carry 0 lb more") and summary.text.contains("Encumbered: movement"),
        "A pack at carrying capacity reports zero space and its movement penalty: " + summary.text)
    require_movement(summary, 3)
    var weight_line := summary.text.get_slice("\n", 0)
    var rows: Array = items.get("_rows")
    var chain := rows.find_custom(func(row: PackedStringArray) -> bool: return row[0].begins_with("Chain Mail"))
    require(chain >= 0 and rows[chain][2] == "Equipped", "The full pack starts with readied chain mail")
    items.select(chain)
    items.item_selected.emit(chain)
    await press(panel.get_node("%Unequip"))
    rows = items.get("_rows")
    require(rows[chain][2] == "Not equipped" and summary.text.get_slice("\n", 0) == weight_line,
        "Removing the readied armor keeps its weight in the pack")
    require_movement(summary, 3)
    await press(panel.get_node("%Close"))
    member.emit_signal("inventory_requested")
    await settle()
    var actions: Control = panel.get_node("%OriginalActions")
    var drop: Button = panel.get_node("%Drop")
    require(panel.is_visible_in_tree() and items.item_count == 16,
        "Open the character inventory with a full pack")
    var display := root.get_node("DisplayLayout")
    var saved_size := root.size
    var saved_text_size: int = display.percent
    root.size = Vector2i(1920, 1080)
    for percent in [100, 200]:
        display.set_text_size(percent)
        await settle()
        var gap: int = items.get_parent().get_theme_constant("separation")
        require(summary.horizontal_alignment == HORIZONTAL_ALIGNMENT_RIGHT and
            summary.get_visible_line_count() == summary.get_line_count() and
            absf(summary.get_global_rect().end.x - items.get_global_rect().end.x) <= 1.0 and
            absf(summary.get_global_rect().position.y - items.get_global_rect().end.y - gap) <= 1.0,
            "The load summary sits directly below the grid and aligns to the right at %s%% text" % percent)
        require(status.text.is_empty() and actions.is_visible_in_tree() and
            absf(actions.get_global_rect().position.y - summary.get_global_rect().end.y - gap) <= 1.0,
            "An empty status leaves exactly one gap below the summary at %s%% text" % percent)
        if percent == 200:
            require(items.get_v_scroll_bar().is_visible_in_tree(),
                "The full inventory scrolls at enlarged text size")
        await press(drop)
        require(status.is_visible_in_tree() and status.text.contains("Press Drop again") and
            status.get_global_rect().end.y <= actions.get_global_rect().position.y and
            root.get_visible_rect().grow(1).encloses(drop.get_global_rect()),
            "Drop confirmation and actions fit at %s%%: %s" % [percent, [status.get_global_rect(), actions.get_global_rect(), drop.get_global_rect(), root.get_visible_rect(), status.text]])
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

func gear_row(items: ItemList, name: String) -> int:
    return items.get("_rows").find_custom(func(row: PackedStringArray) -> bool: return row[0].begins_with(name))

func check_equipment_hovers(items: ItemList) -> void:
    for sorting in ["name", "weight"]:
        await INVENTORY.click_sort(items, sorting)
        for entry in [["Shield", "Armor Class modifier: -1"], ["Plate Mail", "Armor Class: 3"],
                      ["Mace", "Damage:"], ["Long Bow", "Range:"]]:
            var row := gear_row(items, entry[0])
            require(row >= 0 and items.get_item_tooltip(row).contains(entry[1]),
                "%s shows its own combat stats after sorting by %s: %s" %
                    [entry[0], sorting, items.get_item_tooltip(row) if row >= 0 else "missing row"])
        var bow := items.get_item_tooltip(gear_row(items, "Long Bow"))
        require(bow.contains("Damage with ordinary ammunition:") and bow.contains("squares"),
            "The bow shows potential damage with ordinary ammunition and its range: " + bow)
        var mace := items.get_item_tooltip(gear_row(items, "Mace")).get_slice("\n", 0)
        var unknown := items.get_item_tooltip(gear_row(items, "Unappraised Mace")).get_slice("\n", 0)
        require(mace == unknown, "The unidentified mace shows the plain mace's damage: " + unknown)

func check_weapon_swap(panel: Control, items: ItemList, fighter: Button) -> void:
    fighter.inventory_requested.emit()
    await settle()
    var gear := ["Long Sword", "Mace", "Long Bow", "Flail", "Shield"]
    for name in gear:
        require(gear_row(items, name) >= 0, "The fighter carries " + name)
    for name in ["Long Sword", "Shield"]:
        var row := gear_row(items, name)
        items.select(row)
        items.item_selected.emit(row)
        await press(panel.get_node("%Equip"))
    var rows: Array = items.get("_rows")
    require(rows[gear_row(items, "Long Sword")][2] == "Equipped" and
        rows[gear_row(items, "Shield")][2] == "Equipped", "The fighter starts with a sword and shield")
    var count := items.item_count
    for step in [["Mace", "Mace", true], ["Long Bow", "Long Bow", false],
                 ["Flail", "Flail", false], ["Shield", "Flail", true],
                 ["Long Bow", "Flail", true]]:
        var picked := gear_row(items, step[0])
        items.select(picked)
        items.item_selected.emit(picked)
        await press(panel.get_node("%Equip"))
        rows = items.get("_rows")
        require(items.item_count == count, "A weapon change keeps all gear in the pack")
        for name in gear:
            var worn: bool = name == step[1] or (name == "Shield" and step[2])
            require(rows[gear_row(items, name)][2] == ("Equipped" if worn else "Not equipped"),
                "Equip %s leaves %s and Shield %s equipped: %s" % [step[0], step[1], step[2], rows])
        require(step[1] in fighter.get_node("Weapon").text and
            (("Shield" in fighter.get_node("Armor").text) == step[2]), "The card agrees with the inventory")
    require(panel.get_node("%Status").text.to_lower().contains("cursed"),
        "A blocked weapon swap explains the curse while keeping the flail and shield")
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
    var summary: Label = panel.get_node("%LoadSummary")
    var weight_line := summary.text.get_slice("\n", 0)
    require_movement(summary, 12)
    for swap in [[suits[1], suits[1], leather_ac - 3, 9], [suits[1], -1, leather_ac + 2, 12],
                 [suits[2], suits[2], leather_ac - 5, 6], [suits[0], suits[2], leather_ac - 5, 6]]:
        items.select(swap[0])
        items.item_selected.emit(swap[0])
        await press(panel.get_node("%Unequip" if swap[1] == -1 else "%Equip"))
        require(items.item_count == count and summary.text.get_slice("\n", 0) == weight_line,
            "Changing readied armor keeps every suit and its weight in the pack")
        columns = items.get("_rows")
        for suit in suits:
            require(columns[suit][2] == ("Equipped" if suit == swap[1] else "Not equipped"),
                "Equip changes just the worn suit, and a blocked change keeps the cursed plate")
        require(int(armor_class.text.trim_prefix("AC ")) == swap[2],
            "The fighter's Armor Class reflects the readied suit: " + armor_class.text)
        require_movement(summary, swap[3])
    require(panel.get_node("%Status").text.to_lower().contains("cursed"),
        "A blocked armor swap explains why the cursed plate must stay equipped")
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
    root.size = Vector2i(1920, 1080)
    for percent in [100, 200]:
        display.set_text_size(percent)
        await settle()
        var close: Button = panel.get_node("%Close")
        var window := root.get_visible_rect()
        var previous_header := Rect2()
        for field in ["name", "value", "status", "weight"]:
            var header := INVENTORY.sort_button(panel.get_node("%Items"), field)
            var header_rect := header.get_global_rect()
            require(header.is_visible_in_tree() and window.encloses(header_rect) and
                (not previous_header.has_area() or previous_header.end.x < header_rect.position.x),
                "Sort controls stay in order and fit the inventory at %s%%" % percent)
            previous_header = header_rect
        for row in [["Halve", "Join", "Split", "Trade"], ["Close", "Equip", "Unequip", "Identify", "Sell", "UndoSale", "Drop"]]:
            var previous := Rect2()
            for name in row:
                var button: Button = panel.get_node("%" + name)
                var bounds := button.get_global_rect()
                require(button.is_visible_in_tree() and button.size.is_equal_approx(close.size) and
                    window.grow(1).encloses(bounds) and button.size.x >= button.get_minimum_size().x,
                    "Inventory button %s stays the same size and fits at %s%%" % [name, percent])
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

func open_scroll(town: Node, items: ItemList, row: int) -> Window:
    items.select(row)
    items.item_selected.emit(row)
    await press(town.get_node("InventoryPanel/%UseItem"))
    var dialog: Window = town.get_node("ScrollDialog")
    require(dialog.visible and town.get_node("InventoryPanel").visible, "Use opens the scroll's dialog over the inventory")
    return dialog

func choose_scroll_spell(dialog: Window, label: String) -> void:
    var spells: OptionButton = dialog.get_node("Content/Spells")
    var row := range(spells.item_count).find_custom(func(index: int) -> bool: return spells.get_item_text(index) == label)
    require(spells.visible and row >= 0, "The scroll offers a choice of " + label)
    spells.select(row)
    spells.item_selected.emit(row)
    await settle()

func scribe_later_entry(town: Node, panel: Node, items: ItemList) -> void:
    require(items.item_count > 0, "The mage carries the linked scroll bundle")
    var row := items.item_count - 1
    var dialog := await open_scroll(town, items, row)
    var spells: OptionButton = dialog.get_node("Content/Spells")
    var write: Button = dialog.get_node("Content/Actions/Write")
    require(spells.item_count == 3, "The chain's five scrolls hold three spells, each offered once")
    var third := spells.get_item_text(2)
    for index in [1, 2]:
        await choose_scroll_spell(dialog, spells.get_item_text(index))
        require(write.visible and not write.disabled, "A later linked scroll's spell can be written")
    await press(write)
    require(not dialog.visible and panel.get_node("%Status").text.contains("will scribe"), "The mage marks the selected spell for the next rest")
    dialog = await open_scroll(town, items, row)
    await choose_scroll_spell(dialog, third)
    require(write.disabled and dialog.get_node("Content/Note").text.contains("already marked"), "The marked spell says it waits for the rest")
    await choose_scroll_spell(dialog, spells.get_item_text(1))
    require(not write.disabled, "Writing one spell marks only that spell")
    await press(dialog.get_node("Content/Actions/Close"))
    require(not dialog.visible and panel.visible and items.get_selected_items() == PackedInt32Array([row]), "Close returns to the same scroll in the inventory")

# The scroll dialog (#1459), played as a player does: a magic-user's Use on
# three scrolls while exploring, through the rests that write a spell into the
# spellbook and memorize it.
func check_scroll_dialog(town: Node, panel: Control, items: ItemList) -> void:
    var dialog: Window = town.get_node("ScrollDialog")
    var spell: Label = dialog.get_node("Content/Spell")
    var spells: OptionButton = dialog.get_node("Content/Spells")
    var note: Label = dialog.get_node("Content/Note")
    var cast: Button = dialog.get_node("Content/Actions/Cast")
    var write: Button = dialog.get_node("Content/Actions/Write")
    var targets: PopupMenu = cast.get_node("Targets")
    var status: Label = panel.get_node("%Status")

    # One spell: named once, with no list, and its actions beside it.
    var single := scroll_row(items, "Scroll of One Spell")
    await open_scroll(town, items, single)
    require(spell.visible and spell.text == "Enlarge" and not spells.visible, "A scroll of one spell names it without a list")
    require(write.visible and not write.disabled and write.text == "Write to Spellbook", "Write to Spellbook is a button of its own")
    require(cast.visible and not cast.disabled, "A scroll in the pack can be cast directly")
    require(note.text.contains("Writing finishes during the next rest."), "Writing says when it is done")
    var actions: Control = cast.get_parent()
    var close: Button = actions.get_node("Close")
    require(close.get_global_rect().end.x > write.get_global_rect().end.x and is_equal_approx(close.get_global_rect().end.x, actions.get_global_rect().end.x), "Close is at the right end of the buttons")

    # Close and Escape leave the scroll as it was, on the same row.
    await press(close)
    require_back(dialog, panel, items, single)
    await open_scroll(town, items, single)
    EXPLORATION_INPUT.tap(root, KEY_ESCAPE)
    await settle()
    require_back(dialog, panel, items, single)

    # From the pack, it asks whom to cast Enlarge on.
    await open_scroll(town, items, single)
    await press(cast)
    await settle()
    require(targets.visible and targets.item_count == 3 and targets.get_item_text(1) == "Reader" and targets.get_item_text(2) == "Companion", "Cast lists the members to cast Enlarge on")
    EXPLORATION_INPUT.tap(root, KEY_ESCAPE)
    await settle()
    require(not targets.visible and dialog.visible, "Escape closes the list of members alone")
    await press(cast)
    await settle()
    for key in [KEY_DOWN, KEY_DOWN, KEY_ENTER]: EXPLORATION_INPUT.tap(root, key)
    await settle()
    require(not dialog.visible and status.text == "Reader reads Enlarge from the scroll.", "Enlarge is cast: " + status.text)
    require(scroll_row(items, "Scroll of One Spell") == -1, "A scroll is gone with its only spell")

    # Several spells: the list decides what the buttons offer.
    var mixed := scroll_row(items, "Scroll of Mixed Spells")
    items.select(mixed)
    items.item_selected.emit(mixed)
    await press(panel.get_node("%Equip"))
    await open_scroll(town, items, mixed)
    var opened := Rect2i(dialog.position, dialog.size)
    require(spells.visible and spells.item_count == 3 and not spell.visible, "A scroll of several spells lists them")
    await choose_scroll_spell(dialog, "Fireball")
    require(not cast.visible and write.visible and write.disabled, "Fireball has no Cast while exploring, and is above the reader")
    require(note.text == "Fireball can be cast only in combat.\nReader cannot learn level 3 spells yet.", "Both are explained: " + note.text)
    await choose_scroll_spell(dialog, "Magic Missile")
    require(not cast.visible and not write.disabled, "Magic Missile has no Cast while exploring, and can be written")
    await choose_scroll_spell(dialog, "Detect Magic")
    require(cast.visible and not cast.disabled and write.disabled and note.text == "Reader already knows Detect Magic.", "Detect Magic can be cast, and is known: " + note.text)
    require(Rect2i(dialog.position, dialog.size) == opened, "The dialog keeps its place and size as the spell changes")
    await press(cast)
    await settle()
    require(not targets.visible and not dialog.visible and status.text == "Reader reads Detect Magic from the scroll.", "Detect Magic is cast without a target: " + status.text)
    mixed = scroll_row(items, "* Scroll of Mixed Spells")
    require(mixed >= 0, "Detect Magic marks the magic scroll in the inventory")

    # Only the spell written leaves the scroll, at the next rest.
    await open_scroll(town, items, mixed)
    require(spells.item_count == 2, "The scroll keeps its other two spells")
    await choose_scroll_spell(dialog, "Magic Missile")
    await press(write)
    require(status.text == "Reader will scribe the spell at the next rest." and items.get_selected_items() == PackedInt32Array([mixed]), "Magic Missile waits for the rest: " + status.text)
    await open_scroll(town, items, mixed)
    await choose_scroll_spell(dialog, "Magic Missile")
    require(write.disabled and note.text.contains("Magic Missile is already marked to be written at the next rest."), "A marked spell is not written twice: " + note.text)
    await press(close)

    # Spells for a fight have no Cast, and can still be written.
    var battle := range(items.item_count).find_custom(func(row: int) -> bool: return inventory_name(items, row).ends_with("Scroll of Battle Spells"))
    await open_scroll(town, items, battle)
    for battle_spell in ["Lightning Bolt", "Haste", "Charm Person"]:
        await choose_scroll_spell(dialog, battle_spell)
        require(not cast.visible and write.visible and write.disabled == (battle_spell != "Charm Person"), battle_spell + " is not cast while exploring")
        var restriction: String = "In exploration, Charm Person requires a shopkeeper." if battle_spell == "Charm Person" else battle_spell + " can be cast only in combat."
        require(note.text.contains(restriction), battle_spell + " says why: " + note.text)
    await press(close)
    await check_scroll_dialog_layout(town, items, battle)

    await press(panel.get_node("%Close"))
    EXPLORATION_INPUT.tap(root, KEY_ESCAPE)
    await settle()
    await rest_at_inn(town)
    await plan_magic_missile(town)
    await press(town.get_node("%TurnAround"))
    await rest_at_inn(town)
    await check_memorized_magic_missile(town)
    town.get_node("%PartyList/Rows/Member0").emit_signal("inventory_requested")
    await settle()
    await open_scroll(town, items, scroll_row(items, "Scroll of Mixed Spells"))
    require(spell.visible and spell.text == "Fireball" and not spells.visible, "Only the spell written has left the scroll")
    await press(close)

func require_back(dialog: Window, panel: Control, items: ItemList, row: int) -> void:
    require(not dialog.visible and panel.visible and items.get_selected_items() == PackedInt32Array([row])
        and inventory_name(items, row).ends_with("Scroll of One Spell"), "Leaving the dialog returns to the same scroll, unused")
    require(panel.is_ancestor_of(root.gui_get_focus_owner()), "The inventory has the keyboard again")

func inventory_name(items: ItemList, row: int) -> String:
    var rows: Array = items.get("_rows")
    return rows[row][0]

func scroll_row(items: ItemList, name: String) -> int:
    return range(items.item_count).find_custom(func(row: int) -> bool: return inventory_name(items, row) == name)

# The dialog fits the screen, and every note and button fits the dialog, in each
# language at the smallest and the largest text.
func check_scroll_dialog_layout(town: Node, items: ItemList, row: int) -> void:
    const BUTTONS := {"Cast": "Cast", "Write": "Write to Spellbook", "Close": "Close"}
    var display := root.get_node("DisplayLayout")
    var percent: int = display.percent
    var locale := TranslationServer.get_locale()
    root.size = Vector2i(1920, 1080)
    for text_size in [100, 200]:
        require(display.set_text_size(text_size), "Set the text size")
        for language in ["en", "es", "fr"]:
            TranslationServer.set_locale(language)
            var content: Node = town.get_node("ScrollDialog/Content")
            # The game names the buttons once, in the language it starts in.
            for button in BUTTONS:
                content.get_node("Actions/" + button).text = TranslationServer.translate(BUTTONS[button])
            await settle()
            var dialog := await open_scroll(town, items, row)
            var where := "at %d%% in %s" % [text_size, language]
            var spells: OptionButton = content.get_node("Spells")
            var note: Label = content.get_node("Note")
            require(root.get_visible_rect().encloses(Rect2(dialog.position, dialog.size)), "The dialog is on the screen " + where)
            for index in spells.item_count:
                spells.select(index)
                spells.item_selected.emit(index)
                await settle()
                for control: Control in [spells, note] + content.get_node("Actions").get_children():
                    require(not control.visible or Rect2(Vector2.ZERO, dialog.size).encloses(control.get_global_rect()),
                        "%s is inside the dialog %s: %s in %s" % [control.name, where, control.get_global_rect(), dialog.size])
                require(note.get_visible_line_count() == note.get_line_count(), "The whole note shows %s: %s" % [where, note.text])
            await press(content.get_node("Actions/Close"))
    TranslationServer.set_locale(locale)
    require(display.set_text_size(percent), "Restore the text size")
    await settle()

# The original rules finish scribing and memorizing at the inn.
func rest_at_inn(town: Node) -> void:
    var dialog: Window = town.get_node("InnRestDialog")
    await press(town.get_node("%Forward"))
    for step in range(100):
        if dialog.visible:
            break
        if EXPLORATION_INPUT.end_close_up(root, town):
            await settle()
            continue
        var choices: ItemList = town.get_node("%Choices")
        if choices.is_visible_in_tree() and choices.item_count:
            for index in range(choices.item_count):
                if choices.get_item_text(index).to_upper() == "YES":
                    choices.select(index)
                    choices.item_selected.emit(index)
                    break
        var advance: Button = town.get_node("%Continue")
        if advance.is_visible_in_tree() and not advance.disabled:
            await press(advance)
        else:
            await settle()
    require(dialog.visible, "The inn offers safe rest")
    var mode: OptionButton = dialog.get_node("Content/Mode")
    mode.select(0)
    mode.item_selected.emit(0)
    dialog.get_node("Content/Duration/Days").value = 1
    await settle()
    await press(dialog.get_node("Content/Actions/Confirm"))
    for step in range(240):
        if not town.get_node("%Forward").disabled:
            return
        var advance: Button = town.get_node("%Continue")
        if advance.is_visible_in_tree() and not advance.disabled:
            await press(advance)
        else:
            await settle()
    require(false, "The inn lets the party leave after resting")


func open_reader_spellbook(town: Node) -> Window:
    town.get_node("%PartyList/Rows/Member0").emit_signal("opened")
    await settle()
    var record: Window = current_scene.get_node("TownSheet")
    await press(record.get_node("Spells"))
    return record.get_node("SpellPreparation")


func spell_row(rows: GridContainer, spell_name: String) -> int:
    for index in range(rows.get_child_count()):
        var entry := rows.get_child(index)
        if entry is Button and entry.text == spell_name:
            return index
    require(false, "The spellbook offers " + spell_name)
    return -1


func plan_magic_missile(town: Node) -> void:
    var book := await open_reader_spellbook(town)
    var rows: GridContainer = book.get_node("%Rows")
    var index := spell_row(rows, "Magic Missile")
    var add: Button = rows.get_child(index + 3).get_node("More")
    if add.disabled:
        for controls in rows.get_children():
            var less := controls.get_node_or_null("Less") as Button
            if less and not less.disabled:
                await press(less)
                break
        index = spell_row(rows, "Magic Missile")
        add = rows.get_child(index + 3).get_node("More")
    await press(add)
    await press(book.get_node("%Close"))
    EXPLORATION_INPUT.tap(root, KEY_ESCAPE)
    await settle()


func check_memorized_magic_missile(town: Node) -> void:
    var book := await open_reader_spellbook(town)
    var rows: GridContainer = book.get_node("%Rows")
    var index := spell_row(rows, "Magic Missile")
    require(rows.get_child(index + 1).text == "1", "Magic Missile is now memorized")
    await press(book.get_node("%Close"))
    EXPLORATION_INPUT.tap(root, KEY_ESCAPE)
    await settle()
