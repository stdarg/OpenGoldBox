extends "save_fixture.gd"

const SLOT := "Original inventory control test"
var fixture_dir := ""
var game := ""
var scribe := false
var ua_design := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--inventory-fixtures="): fixture_dir = arg.trim_prefix("--inventory-fixtures=")
        if arg == "--scribe": scribe = true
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
    var source := fixture_dir.path_join(game + ".ogs")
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
    require(fee == "ID (%d %s) [I]" % [amount, unit], game + " identification fee: " + fee)
    if scribe:
        await scribe_later_entry(town, panel, items)
        restore_files()
        print("Original linked scroll scribing passed: ", game)
        quit(0)
        return
    require(items.item_count == 1 and items.get_item_text(0).contains("5"), "The donor carries five units")
    await press(panel.get_node("%Halve"))
    require(items.item_count == 2 and items.get_item_text(0).contains("3") and items.get_item_text(1).contains("2"), "Halve leaves three and makes a separate two")
    items.select(1)
    items.item_selected.emit(1)
    await press(panel.get_node("%Join"))
    require(items.item_count == 1 and items.get_item_text(0).contains("5"), "Join restores the selected stack")
    await press(panel.get_node("%Halve"))
    items.select(1)
    items.item_selected.emit(1)
    var trade: MenuButton = panel.get_node("%Trade")
    require(not trade.disabled and trade.is_visible_in_tree(), "The Trade recipient menu is available")
    trade.show_popup()
    await settle()
    var menu := trade.get_popup()
    require(menu.item_count == 1, "The only other active member is offered")
    menu.hide()
    await settle()
    require(items.item_count == 2, "Cancel retains both stacks with the donor")
    trade.show_popup()
    await settle()
    menu.id_pressed.emit(menu.get_item_id(0))
    menu.hide()
    await settle()
    require(items.item_count == 1 and items.get_item_text(0).contains("3"), "Only the selected two units leave the donor")
    await press(panel.get_node("%Close"))
    town.get_node("%PartyList/Rows/Member1").emit_signal("inventory_requested")
    await settle()
    require(items.item_count == 1 and items.get_item_text(0).contains("2"), "The recipient carries the transferred two units: " + str(items.get_item_text(0) if items.item_count else "empty"))
    restore_files()
    print("Original inventory controls passed: ", game)
    quit(0)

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
