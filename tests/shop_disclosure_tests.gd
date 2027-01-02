extends "save_fixture.gd"

const INPUT := preload("exploration_test_input.gd")

# Original-data integration: OPENGOLD_GAME_DIR must point at the installed game the
# fixture was written for. The fixture is a created party outside the New Phlan
# jeweler at (8,10) (OPENGOLD_SHOP_FIXTURE from opengold_expedition_tests). The
# item's tooltip must say who cannot use it, while the shared stock list shows
# the item's name and price.
const SLOT = "Shop disclosure fixture"
var fixture := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--shop-fixture="): fixture = arg.trim_prefix("--shop-fixture=")
    call_deferred("run_checks")

func slot_path(slot: String) -> String:
    return ProjectSettings.globalize_path("user://saves/" + slot.to_utf8_buffer().hex_encode() + ".ogs")

func settle() -> void:
    for frame in range(5): await process_frame

func press(path: String) -> void:
    var b: Button = current_scene.get_node(path)
    require(not b.disabled, "Disabled control: " + path)
    b.pressed.emit(); await settle()

func town() -> Control:
    return current_scene.get_node("CampaignTown")

func label(name: String) -> String:
    return town().get_node("%" + name).text

func open_shop() -> void:
    await press("CampaignTown/%Forward")
    for prompt in range(40):
        if town().get_node("%LeaveShop").visible: return
        var choices: ItemList = town().get_node("%Choices")
        # As the native route does: accept the shopkeeper's offer, otherwise take the last choice.
        var selection := 0 if str(town().get_node("%Dialogue").call("current_passage")).contains("SHOP") else choices.item_count - 1
        if choices.item_count: choices.select(selection)
        await press("CampaignTown/%Continue")
    require(false, "The jeweler's shop opens")

func click(control: Control) -> void:
    for pressed in [true, false]:
        var event := InputEventMouseButton.new()
        event.button_index = MOUSE_BUTTON_LEFT
        event.position = control.get_global_rect().get_center()
        event.global_position = event.position
        event.pressed = pressed
        root.push_input(event, true)
    await settle()

func check_shopper_record(stock: ItemList) -> void:
    var display := root.get_node("DisplayLayout")
    var original_size := root.size
    var original_text_size: int = display.percent
    var buyer: Button = town().get_node("%PartyList/Rows/Member1")
    var sheet: Window = current_scene.get_node("TownSheet")
    var wealth := label("MapGold")
    var shop := label("Coordinates")
    root.size = Vector2i(1920, 1080)
    for percent in [100, 200]:
        require(display.set_text_size(percent), "Set the text size for the shop Record check")
        await settle()
        await click(buyer)
        require(buyer.theme_type_variation == &"SelectedMemberRow" and not sheet.visible,
            "Left-click changes the shopper and keeps the shop open")
        var row := stock.item_count - 1
        stock.select(row)
        stock.ensure_current_is_visible()
        stock.grab_focus()
        await settle()
        var scroll := stock.get_v_scroll_bar().value
        require(percent != 200 or scroll > 0.0, "The enlarged shop test scrolls to the selected stock")
        var item := stock.get_item_text(row)
        INPUT.tap(root, KEY_V)
        await settle()
        require(sheet.visible and sheet.get_node("Text").get_parsed_text().begins_with(buyer.accessibility_name),
            "V opens the selected shopper's Character Record with focus on stock")
        await press("TownSheet/Close")
        require(stock.has_focus(), "Closing the record from V returns focus to the stock list")
        var record := town().get_node_or_null("%ShopRecord") as Button
        require(record != null and record.is_visible_in_tree() and not record.disabled and
            root.get_visible_rect().grow(1).encloses(record.get_global_rect()) and
            record.get_index() > town().get_node("%Continue").get_index() and "V" in record.tooltip_text,
            "The fixed shop footer includes Record and its V tooltip at %d%% text (%s in %s)" %
                [percent, record.get_global_rect() if record else Rect2(), root.get_visible_rect()])
        await click(record)
        require(sheet.visible and sheet.get_node("Text").get_parsed_text().begins_with(buyer.accessibility_name),
            "Clicking Record opens the same shopper")
        await press("TownSheet/Close")
        require(record.has_focus() and stock.get_selected_items() == PackedInt32Array([row]) and
            is_equal_approx(stock.get_v_scroll_bar().value, scroll) and stock.get_item_text(row) == item and
            buyer.theme_type_variation == &"SelectedMemberRow" and label("Coordinates") == shop and
            label("MapGold") == wealth, "Closing Record restores the shop and makes no purchase or sale")
    root.size = original_size
    display.set_text_size(original_text_size)
    await settle()

func check_admin_purchase(stock: ItemList) -> void:
    var amount_in := RegEx.create_from_string(r"([0-9][0-9,]*)")
    var before := int(amount_in.search(label("MapGold")).get_string(1).replace(",", ""))
    for code in [KEY_ASCIITILDE, KEY_3, KEY_X, KEY_Q]:
        INPUT.tap(root, code)
    await settle()
    var panel: Window = current_scene.get_node("AdminPanel")
    require(panel != null and panel.visible, "The test shortcut also works while the store is open")
    panel.get_node("Body/Rows/Gold/Amount").text = "1000"
    await press("AdminPanel/Body/Rows/Gold/AddGold")
    await press("AdminPanel/Body/Rows/Actions/Close")
    var credited := int(amount_in.search(label("MapGold")).get_string(1).replace(",", ""))
    require(credited == before + 1000, "The shop immediately sees the gold credit")
    stock.select(0)
    stock.item_selected.emit(0)
    await press("CampaignTown/%Continue")
    var after := int(amount_in.search(label("MapGold")).get_string(1).replace(",", ""))
    require(after < credited, "The ordinary shop buys the selected item with shared gold")


func appraisal_action(label_start: String) -> String:
    var choices: ItemList = town().get_node("%Choices")
    for row in range(choices.item_count):
        var label_text := choices.get_item_text(row)
        if label_text.begins_with(label_start):
            choices.select(row)
            choices.item_selected.emit(row)
            await press("CampaignTown/%Continue")
            return label_text
    require(false, "Appraisal offers " + label_start)
    return ""


func check_appraisal() -> void:
    var modal: Window = town().get_node("%ChoiceModal")
    var close: Button = town().get_node("%LeaveTemple")
    var choices: ItemList = town().get_node("%Choices")
    var passage: RichTextLabel = town().get_node("%ChoicePassage")
    var amount := RegEx.create_from_string(r"([0-9][0-9,]*)")
    var gold := int(amount.search(label("MapGold")).get_string(1).replace(",", ""))
    await press("CampaignTown/%Appraise")
    require(modal.visible and close.is_visible_in_tree() and close.text == "Close" and
        close.get_parent() != choices and close.get_global_rect().position.y >= choices.get_global_rect().end.y,
        "The appraisal selection has a visible fixed Close button below its scrollable list")
    require(choices.item_count > 9 and range(choices.item_count).all(
        func(row): return choices.get_item_text(row) not in ["Back", "Close"]),
        "The long list contains no navigation row")
    INPUT.tap(root, KEY_ESCAPE)
    await settle()
    require(not modal.visible and town().get_node("%Appraise").visible, "Escape returns to the jeweler")

    await press("CampaignTown/%Appraise")
    await appraisal_action("Appraise a gem")
    var quote := passage.get_parsed_text()
    require(quote.contains("valued at") and close.is_visible_in_tree(), "The single result displays a value and Close")
    await press("CampaignTown/%LeaveTemple")
    require(not modal.visible, "Close exits the single appraisal result")
    await press("CampaignTown/%Appraise")
    await appraisal_action("Appraise a gem")
    require(passage.get_parsed_text() == quote, "Closing retains the appraisal of the pooled gem")
    INPUT.tap(root, KEY_ESCAPE)
    await settle()
    require(not modal.visible, "Escape exits the single appraisal result")

    await press("CampaignTown/%Appraise")
    await appraisal_action("Appraise All")
    var results := passage.get_parsed_text()
    require(close.is_visible_in_tree() and results.contains("Total value:") and
        results.contains("150 gp") and results.count(" gp") >= 14,
        "The results show each item, the prior appraisal, and the combined total")
    require(int(amount.search(label("MapGold")).get_string(1).replace(",", "")) == gold,
        "Appraise All does not change gold")
    INPUT.tap(root, KEY_ESCAPE)
    await settle()
    require(not modal.visible, "Escape exits Appraise All results")
    await press("CampaignTown/%Appraise")
    await appraisal_action("Appraise All")
    require(passage.get_parsed_text() == results, "A second appraisal preserves every value")
    var sale := await appraisal_action("Sell All Jewelry")
    var proceeds := int(amount.search(sale).get_string(1).replace(",", ""))
    var remaining := passage.get_parsed_text()
    require(int(amount.search(label("MapGold")).get_string(1).replace(",", "")) == gold + proceeds and
        not remaining.contains("Jewelry") and remaining.contains("Gem") and
        choices.item_count == 0, "The sale pays the quoted jewelry total once and leaves all gems")
    await press("CampaignTown/%LeaveTemple")
    require(not modal.visible and town().get_node("%LeaveShop").visible, "Close returns from results to the jeweler")


func shopping() -> bool:
    return town().get_node("%ShopFilter").is_visible_in_tree()


func game_menu_open() -> bool:
    return current_scene.get_node("GameMenu").visible


func escape() -> void:
    INPUT.tap(root, KEY_ESCAPE)
    await settle()


# With a dialog over the shop, Escape goes to that dialog alone: one press
# never closes it and leaves the shop too.
func check_escape_closes_only_the_dialog_on_top() -> void:
    var inventory: Control = town().get_node("InventoryPanel")
    var sheet: Window = current_scene.get_node("TownSheet")
    var filter: OptionButton = town().get_node("%ShopFilter")
    INPUT.tap(root, KEY_I)
    await settle()
    require(inventory.visible, "I opens the shopper's inventory over the shop")
    await escape()
    require(not inventory.visible and shopping() and not game_menu_open(),
        "Escape closes the inventory and the shop stays open")
    INPUT.tap(root, KEY_V)
    await settle()
    require(sheet.visible, "V opens the shopper's Character Record over the shop")
    await escape()
    require(not sheet.visible and shopping() and not game_menu_open(),
        "Escape closes the Character Record and the shop stays open")
    filter.show_popup()
    await settle()
    require(filter.get_popup().visible, "The shop's filter lists its choices")
    await escape()
    require(not filter.get_popup().visible and shopping() and not game_menu_open(),
        "Escape closes the filter's list and the shop stays open")


# Where the party stands once it has left the shop and heard the shopkeeper out.
func left_shop() -> Dictionary:
    var left := {"shop": shopping(), "menu": game_menu_open(), "farewell": town().get_node("%Dialogue").call("current_passage")}
    for prompt in range(10):
        if not town().get_node("%Forward").disabled: break
        await press("CampaignTown/%Continue")
    var view: Dictionary = town().tour_visuals()
    left["exploring"] = not town().get_node("%Forward").disabled
    left["pose"] = view["pose"]
    left["facing"] = view["facing"]
    return left


# With only the shop open, Escape leaves it as L and Leave shop do.
func check_escape_leaves_the_shop() -> void:
    var outcomes := {}
    for way in ["Leave shop", "L", "Escape"]:
        require(shopping(), "The jeweler's shop is open before leaving by " + way)
        if way == "Leave shop":
            await press("CampaignTown/%LeaveShop")
        else:
            INPUT.tap(root, KEY_L if way == "L" else KEY_ESCAPE)
            await settle()
        outcomes[way] = await left_shop()
        require(outcomes[way]["exploring"] and not outcomes[way]["shop"] and not outcomes[way]["menu"],
            "%s leaves the shop for the street: %s" % [way, outcomes[way]])
        require(outcomes[way] == outcomes["Leave shop"],
            "%s leaves the shop as Leave shop does: %s instead of %s" % [way, outcomes[way], outcomes["Leave shop"]])
        if way != "Escape":
            change_scene_to_file("res://scenes/character_creation.tscn")
            await settle()
            await press("Party")
            await press("PartyPanel/Load")
            await open_slot(SLOT)
            await press("PartyPanel/ActionRow2/Explore")
            await open_shop()
    await escape()
    require(game_menu_open(), "On the street Escape opens the in-game menu")
    await escape()
    require(not game_menu_open() and not town().get_node("%Forward").disabled,
        "Escape closes the in-game menu again")


func run_checks() -> void:
    require(not fixture.is_empty(), "--shop-fixture required")
    var path := slot_path(SLOT)
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    for suffix in ["", ".bak"]:
        originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
    var f := FileAccess.open(path, FileAccess.WRITE); f.store_buffer(FileAccess.get_file_as_bytes(fixture)); f.close()
    root.gui_embed_subwindows = true
    for locale in ["en", "es"]:
        TranslationServer.set_locale(locale)
        change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
        await press("Party")
        await press("PartyPanel/Load"); await open_slot(SLOT)
        await press("PartyPanel/ActionRow2/Explore")
        require(label("Coordinates").contains(" 9, 10 "), "The party stands outside the jeweler")
        await open_shop()
        var stock: ItemList = town().get_node("%Choices")
        if locale == "en":
            await check_shopper_record(stock)
            if OS.get_cmdline_user_args().has("--check-admin-credit"):
                await check_admin_purchase(stock)
        var marker := "is not usable by" if locale == "en" else "no puede usar este objeto"
        require(stock.item_count == 11, "The jeweler lists its eleven original items")
        require(stock.max_columns == 3, "The jeweler uses the shared three-column stock list")
        for i in range(stock.item_count):
            require(stock.get_item_text(i).count(" / ") == 1, "Jewelry shows its name and price: " + stock.get_item_text(i))
            stock.select(i)
            stock.item_selected.emit(i)
            await settle()
            require(stock.get_item_tooltip(i).split("\n")[-1].contains(marker),
                "Jewelry's tooltip ends with the translated buyer warning")
        if locale == "en":
            await check_appraisal()
            await check_escape_closes_only_the_dialog_on_top()
            await check_escape_leaves_the_shop()
    restore_files()
    print("Shop disclosure checks passed")
    quit(0)
