extends "weapon_set_tests.gd"

const BEFORE = "Before taking loot"
const AFTER = "After taking loot"
const MIXED = "Mixed loot fixture"
const LIGHT = "Light loot fixture"
const RANKS = "Both ranks loot fixture"
const REBALANCED = "Rebalanced wizard loot fixture"
const WITH_DIALOGUE = "Saved exploration dialogue"
const SAVED_PASSAGE = "The watchman points toward the gate."

func require_no_rolf_history() -> void:
    var dialogue: RichTextLabel = town().get_node("%Dialogue")
    require("Following Rolf..." not in dialogue.get_parsed_text(),
            "A post-tour save does not introduce Rolf into the dialogue history")

func mixed_loot_fixture() -> String:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--mixed-loot-fixture="):
            return arg.trim_prefix("--mixed-loot-fixture=")
    return ""

func save_at_loot(label: String) -> void:
    await press("CampaignTown/%Menu")
    await press("GameMenu/Menu/Save")
    var dialog: Window = current_scene.get_node("SaveSlots")
    require(dialog.visible, "The normal Save game action opens at the loot pile")
    dialog.get_node("Name").text = label
    await press("SaveSlots/Action")
    require(FileAccess.file_exists(slot_path(label)), "Loot save was written: " + label)

func check_load_from_loot(before: Array[String], after: Array[String]) -> void:
    await press("CampaignTown/%Menu")
    var menu := current_scene.get_node("GameMenu/Menu")
    require(not menu.get_node("Load").disabled and not menu.get_node("QuickLoad").disabled,
            "Both load actions are available from the open post-battle Loot dialog")
    await press("GameMenu/Menu/Load")
    require(current_scene.get_node("SaveSlots").visible, "Load opens the save picker over Loot")
    await press("SaveSlots/Cancel")
    require(town().get_node("%LeaveShop").is_visible_in_tree() and loot_names(town().get_node("%LootItems")) == after,
            "Canceling the save picker leaves the pending loot intact")

    EXPLORATION_INPUT.tap(root, KEY_F9)
    await settle()
    var quick: Window = current_scene.get_node("QuickLoad")
    require(quick.visible, "F9 requests confirmation from the post-battle Loot dialog")
    await press("QuickLoad/Cancel")
    require(town().get_node("%LeaveShop").is_visible_in_tree() and loot_names(town().get_node("%LootItems")) == after,
            "Canceling Quick Load leaves the pending loot intact")
    await press("CampaignTown/%Menu")
    await press("GameMenu/Menu/QuickLoad")
    require(quick.visible, "Quick Load in the game menu uses the same confirmation")
    await press("QuickLoad/Load")
    require(not town().visible, "Quick Load returns to the campaign roster as usual")
    await press("PartyPanel/ActionRow2/Explore")
    require(not in_combat() and town().get_node("%LeaveShop").is_visible_in_tree()
        and loot_names(town().get_node("%LootItems")) == before,
        "Confirming Quick Load restores the full saved pile without replaying combat")

    await press("CampaignTown/%Menu")
    await press("GameMenu/Menu/Load")
    await open_slot(AFTER)
    require(not town().visible, "Regular Load returns to the campaign roster as usual")
    await press("PartyPanel/ActionRow2/Explore")
    require(not in_combat() and town().get_node("%LeaveShop").is_visible_in_tree()
        and loot_names(town().get_node("%LootItems")) == after,
        "Loading the later slot restores exactly the remaining loot")

    var broken := FileAccess.open(slot_path("Quick save"), FileAccess.WRITE)
    broken.store_string("corrupt save for the load rollback check")
    broken.close()
    EXPLORATION_INPUT.tap(root, KEY_F9)
    await settle()
    await press("QuickLoad/Load")
    require(town().get_node("%LeaveShop").is_visible_in_tree() and loot_names(town().get_node("%LootItems")) == after,
            "A rejected load keeps the current pending loot")


func loot_names(loot: Tree) -> Array[String]:
    var names: Array[String] = []
    for row in loot.get_root().get_children():
        for column in range(0, loot.columns, 2):
            var item := row.get_text(column)
            if not item.is_empty():
                names.append(item)
    return names

func count_rows(loot: Tree, item: String) -> int:
    return loot_names(loot).count(item)

func check_loot_pairs(loot: Tree, pairs: int) -> void:
    require(loot.columns == 2 * pairs, "The Loot table has %d Item and Value pairs" % pairs)
    var row := loot.get_root().get_first_child()
    var selection_style := loot.get_theme_stylebox("selected") as StyleBoxFlat
    var gutter := loot.get_column_width(1) - selection_style.expand_margin_right
    require(gutter >= 12.0, "There is visible space after the highlighted value")
    var width := loot.get_column_width(0) + loot.get_column_width(1) - gutter
    for column in range(0, loot.columns, 2):
        var trailing := gutter if column + 2 < loot.columns else 0.0
        require(absf(loot.get_column_width(column) + loot.get_column_width(column + 1) - trailing - width) <= 1.0
                and loot.get_column_width(column + 1) - trailing == loot.get_column_width(1) - gutter,
                "Every item pair occupies the same width, with an even gap between pairs")
        require(not row.get_text(column).is_empty(), "The first row fills every item slot")
    require(not row.get_next().get_text(0).is_empty(), "The next item begins the second row")
    loot.call("select_row", 0)
    await settle()
    for column in [2, 3]:
        loot.call("select_row", 0)
        await settle()
        var at := loot.get_global_transform_with_canvas() * loot.get_item_area_rect(row, column).get_center()
        for pressed in [true, false]:
            var click := InputEventMouseButton.new()
            click.position = at
            click.global_position = at
            click.button_index = MOUSE_BUTTON_LEFT
            click.pressed = pressed
            root.push_input(click, true)
        await settle()
        require(loot.get_selected() == row and loot.get_selected_column() == 2,
                "Clicking column %d selects pair 2 (got %d)" % [column, loot.get_selected_column()])
    loot.call("select_row", pairs - 1)
    loot.grab_focus()
    var right := InputEventKey.new()
    right.pressed = true
    right.keycode = KEY_RIGHT
    root.push_input(right, true)
    await settle()
    require(loot.get_selected() == row.get_next() and loot.get_selected_column() == 0,
            "Right moves from the last pair to the next row")
    loot.call("select_row", 0)


func check_loot_layout(loot: Tree) -> void:
    root.size = Vector2i(1920, 1080)
    await settle(10)
    var overlay: Control = town().get_node("%LootOverlay")
    var text: RichTextLabel = town().get_node("%LootLog")
    var log_rect := text.get_global_rect()
    require(overlay.is_visible_in_tree() and overlay.is_ancestor_of(loot),
            "Post-combat loot uses the shared Loot overlay")
    for action in ["%TakeAll", "%LeaveShop", "%Continue"]:
        require(town().get_node(action).get_global_rect().end.y <= log_rect.position.y,
                "The loot log is below every loot action")
    require(overlay.is_ancestor_of(text) and text.scroll_active and
            is_equal_approx(log_rect.size.x, text.get_parent().size.x),
            "An untitled, independently scrolling loot log spans the page")
    var complete_rows := 0
    for row in loot.get_root().get_children():
        var rect := loot.get_item_area_rect(row, 0)
        if rect.position.y >= 0 and rect.end.y <= loot.size.y:
            complete_rows += 1
    require(complete_rows >= 4, "The table shows at least four complete rows (%d)" % complete_rows)
    var restriction: CheckBox = town().get_node("%LootEligibleOnly")
    var take: Button = town().get_node("%Continue")
    require(restriction.get_parent() == take.get_parent() and
            restriction.get_index() + 1 == take.get_index() and
            restriction.get_global_rect().end.x <= take.get_global_rect().position.x and
            restriction.get_global_rect().end.y > take.global_position.y and
            restriction.global_position.y < take.get_global_rect().end.y,
            "The checkbox is immediately left of Take")
    require(not town().get_node("%DialogueBottom").has_node("LootOptions"),
            "The inventory uses the space freed by the old checkbox and explanation")
    await check_loot_pairs(loot, 4)
    var names := loot_names(loot)
    var sorted := names.duplicate()
    sorted.sort_custom(func(a: String, b: String) -> bool: return a.naturalnocasecmp_to(b) < 0)
    require(names == sorted and names.size() == loot.call("item_count"),
            "Read all four item columns alphabetically from left to right, then down")
    var display := root.get_node("DisplayLayout")
    require(display.set_text_size(200), "Enlarge the loot screen text")
    root.size = Vector2i(1120, 800)
    await settle(12)
    loot.call("select_row", 0)
    await settle()
    var first := loot.get_item_area_rect(loot.get_root().get_first_child(), 0)
    await check_loot_pairs(loot, 3)
    require(first.end.y <= loot.size.y,
        "At 200%% text the grid makes enough room to show a full item row: %s within %s" % [first, loot.size])
    for name in ["%LootItems", "%LootEligibleOnly", "%TakeAll", "%LeaveShop", "%Continue", "%LootLog"]:
        var control: Control = town().get_node(name)
        require(root.get_visible_rect().encloses(control.get_global_rect()),
                "All loot controls remain reachable with large text: %s %s" % [name, control.get_global_rect()])
    for line in range(30):
        text.call("show_passage", "Loot message %d" % line)
    await settle()
    var scroll := text.get_v_scroll_bar()
    require(scroll.max_value > scroll.page, "Older loot messages can scroll out of view")
    scroll.value = 0
    loot.call("select_row", loot.call("item_count") - 1)
    await settle()
    require(loot.get_scroll().y > 0 and is_zero_approx(scroll.value),
            "Scrolling the loot table leaves the log at its independent scroll position")
    require(display.set_text_size(100), "Restore the test text size")
    root.size = Vector2i(1920, 1080)
    await settle(10)


func complete_take_all() -> void:
    var restriction: CheckBox = town().get_node("%LootEligibleOnly")
    var deadline := Time.get_ticks_msec() + 120000
    while restriction.disabled and Time.get_ticks_msec() < deadline:
        await process_frame
    require(not restriction.disabled, "The pending Take All search completes")

func check_take_all(strict: bool, total: int) -> void:
    var loot: Tree = town().get_node("%LootItems")
    var take_all: Button = town().get_node("%TakeAll")
    var restriction: CheckBox = town().get_node("%LootEligibleOnly")
    var leave: Button = town().get_node("%LeaveShop")
    var expected := 16 if strict else 14
    restriction.button_pressed = strict
    # Keep publication paused while other controls process events. This works
    # even if the worker returns before the next frame on a fast machine.
    town().set_process(false)
    take_all.pressed.emit()
    require(take_all.disabled and restriction.disabled and loot.call("item_count") == total,
            "Take All returns with the loot transaction still pending")
    take_all.pressed.emit()
    loot.call("select_row", total - 1)
    var selected: int = loot.call("selected_index")
    await press("CampaignTown/%Menu")
    var menu: Control = current_scene.get_node("GameMenu")
    require(menu.is_visible_in_tree() and selected >= 0 and loot.call("selected_index") == selected,
            "Menu and item selection respond while the loot transaction is pending")
    await press("GameMenu/Menu/Resume")
    require(not menu.is_visible_in_tree() and loot.call("item_count") == total,
            "The pending loot batch has not assigned or removed items early")
    town().set_process(true)
    await complete_take_all()
    require(leave.is_visible_in_tree() and loot.call("item_count") == expected,
            "Exactly one valid batch is collected (%d/%d remaining): %s" %
            [loot.call("item_count"), expected, loot_names(loot)])
    require(count_rows(loot, "Heavy ballast") == 14 and
            count_rows(loot, "Fireball scroll") == (1 if strict else 0),
            "The result leaves the overweight items and respects the class restriction")
    await press("CampaignTown/%TakeAll")
    await complete_take_all()
    var notice: RichTextLabel = town().get_node("%Dialogue")
    require(loot.call("item_count") == expected and
            "No loot fits" in str(notice.call("current_passage")),
            "A pile with no valid pickup stays intact and displays the result")
    await press("CampaignTown/%LeaveShop")
    await press("CampaignTown/%LeaveShop")
    require(not leave.is_visible_in_tree(), "The party can finish looting normally")

func reload_loot(label: String) -> void:
    change_scene_to_file("res://scenes/character_creation.tscn")
    await settle()
    await press("Party")
    await load_fixture_slot(label)
    if not town().visible:
        await press("PartyPanel/ActionRow2/Explore")

func check_right_hand_pickup() -> void:
    await reload_loot(RANKS)
    var loot: Tree = town().get_node("%LootItems")
    var row := loot.get_root().get_first_child()
    require(row.get_text(0) == "Fireball scroll" and row.get_text(2) == "Plain dagger" and
        row.get_text(4) == "Valuable dagger", "Three different items share the first row in alphabetical order")
    loot.grab_focus()
    loot.call("select_row", 0)
    for column in [2, 4, 6, 0]:
        for down in [true, false]:
            var arrow := InputEventKey.new()
            arrow.keycode = KEY_RIGHT
            arrow.physical_keycode = KEY_RIGHT
            arrow.pressed = down
            root.push_input(arrow)
        await settle()
        require(loot.get_selected_column() == column and
            loot.get_selected() == (row if column else row.get_next()),
            "Right steps through whole items in reading order")

    for column in [2, 3]:
        var point := loot.get_global_transform_with_canvas() * loot.get_item_area_rect(row, column).get_center()
        for down in [true, false]:
            var event := InputEventMouseButton.new()
            event.position = point
            event.global_position = point
            event.button_index = MOUSE_BUTTON_LEFT
            event.pressed = down
            root.push_input(event)
        await settle()
        require(loot.get_selected() == row and loot.get_selected_column() == 2 and not row.is_selectable(3),
            "Clicking either half of an Item/Value pair selects the name once")
    var highlight := loot.get_theme_stylebox("selected") as StyleBoxFlat
    require(highlight != null and
        loot.get_column_width(3) - highlight.expand_margin_right >= 12.0 and
        loot.get_theme_constant("inner_item_margin_left") > highlight.get_border_width(SIDE_LEFT),
        "A single highlight reaches across the value and leaves an inset around the item text")
    await press("CampaignTown/%Continue")
    require(loot.call("item_count") == 8 and count_rows(loot, "Plain dagger") == 0 and
            count_rows(loot, "Fireball scroll") == 1,
            "Take collects the selected dagger without collecting the scroll")
    var last := loot.get_root().get_child(loot.get_root().get_child_count() - 1)
    require(not last.get_text(6).is_empty(), "Eight remaining items fill two rows")

func check_take_all_both_ranks(strict: bool) -> void:
    await reload_loot(RANKS)
    var loot: Tree = town().get_node("%LootItems")
    require(loot.call("item_count") == 9, "The value and rank fixture has nine items")
    town().get_node("%LootEligibleOnly").button_pressed = strict
    await press("CampaignTown/%TakeAll")
    await complete_take_all()
    require(loot.call("item_count") == 1 and count_rows(loot, "Plain dagger") == 1,
            "Take All collects the most valuable items and leaves the plain dagger")
    var rows := town().get_node("%PartyList/Rows")
    var panel := town().get_node("InventoryPanel")
    var items: ItemList = panel.get_node("%Items")
    var expected := [1, 0, 0, 2, 2, 2]
    for slot in range(expected.size()):
        var member := rows.get_node("Member%d" % slot)
        require(member.is_visible_in_tree(), "Both ranks have three party members")
        member.emit_signal("inventory_requested")
        await settle()
        require(panel.is_visible_in_tree(), "Open the assigned carrier's inventory")
        var daggers := 0
        var scrolls := 0
        for row: PackedStringArray in items.get("_rows"):
            daggers += int(row[0] == "Valuable dagger")
            scrolls += int(row[0].begins_with("Fireball scroll"))
        require(daggers == expected[slot] and scrolls == int(slot == 5),
                "Member %d received %d daggers and %d scrolls" % [slot + 1, daggers, scrolls])
        await press("CampaignTown/InventoryPanel/%Close")

func check_rebalanced_wizard() -> void:
    await reload_loot(REBALANCED)
    var loot: Tree = town().get_node("%LootItems")
    require(loot.call("item_count") == 4, "The wizard balance fixture has four items")
    await press("CampaignTown/%TakeAll")
    await complete_take_all()
    require(loot.call("item_count") == 1 and count_rows(loot, "Oversized crate") == 1,
            "The same three valuable parcels are taken")
    var wizard := town().get_node("%PartyList/Rows/Member2")
    require(wizard.is_visible_in_tree(), "The rear-rank wizard participates in looting")
    wizard.emit_signal("inventory_requested")
    await settle()
    var panel := town().get_node("InventoryPanel")
    var items: ItemList = panel.get_node("%Items")
    var received := false
    for row: PackedStringArray in items.get("_rows"):
        received = received or row[0].begins_with("Small parcel")
    require(panel.visible and received, "Repacking gives the rear-rank wizard an actual item")
    await press("CampaignTown/InventoryPanel/%Close")


func run_checks() -> void:
    require(not fixture.is_empty(), "--slums-fixture required")
    var mixed := mixed_loot_fixture()
    require(FileAccess.file_exists(mixed), "--mixed-loot-fixture required")
    var path := slot_path(SLOT)
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    for slot in [SLOT, BEFORE, AFTER, MIXED, LIGHT, RANKS, REBALANCED, WITH_DIALOGUE, "Quick save"]:
        for suffix in ["", ".bak"]:
            var saved: String = slot_path(slot) + suffix
            originals[saved] = FileAccess.get_file_as_bytes(saved) if FileAccess.file_exists(saved) else null
            if FileAccess.file_exists(saved):
                DirAccess.remove_absolute(saved)
    var file := FileAccess.open(path, FileAccess.WRITE)
    file.store_buffer(FileAccess.get_file_as_bytes(fixture))
    file.close()
    file = FileAccess.open(slot_path(MIXED), FileAccess.WRITE)
    file.store_buffer(FileAccess.get_file_as_bytes(mixed))
    file.close()
    var light := mixed.get_base_dir().path_join("orcs-light-loot.ogs")
    require(FileAccess.file_exists(light), "The entirely collectible loot fixture is required")
    file = FileAccess.open(slot_path(LIGHT), FileAccess.WRITE)
    file.store_buffer(FileAccess.get_file_as_bytes(light))
    file.close()
    var ranks := mixed.get_base_dir().path_join("orcs-rank-loot.ogs")
    require(DirAccess.copy_absolute(ranks, slot_path(RANKS)) == OK,
            "Load the fixture where the rear rank has carrying capacity")
    var rebalanced := mixed.get_base_dir().path_join("orcs-rebalanced-loot.ogs")
    require(DirAccess.copy_absolute(rebalanced, slot_path(REBALANCED)) == OK,
            "Load the rebalanced wizard loot fixture")
    var dialogue_fixture := fixture.get_base_dir().path_join("orcs-with-dialogue.ogs")
    require(FileAccess.file_exists(dialogue_fixture), "The saved-dialogue fixture is required")
    file = FileAccess.open(slot_path(WITH_DIALOGUE), FileAccess.WRITE)
    file.store_buffer(FileAccess.get_file_as_bytes(dialogue_fixture))
    file.close()
    root.gui_embed_subwindows = true
    TranslationServer.set_locale("en")
    Engine.time_scale = 8.0
    var intro: Control = load("res://scenes/rolf_tour.tscn").instantiate()
    root.add_child(intro)
    var intro_dialogue: RichTextLabel = intro.get_node("%Dialogue")
    require("Following Rolf..." in intro_dialogue.get_parsed_text(),
            "The guide status still appears during new-game tour startup")
    intro.free()
    await reload_loot(WITH_DIALOGUE)
    var passage: RichTextLabel = town().get_node("%Dialogue")
    require(passage.call("current_passage") == SAVED_PASSAGE and passage.get_parsed_text() == SAVED_PASSAGE,
            "A cold load shows the exact passage stored in the save")
    require_no_rolf_history()
    change_scene_to_file("res://scenes/character_creation.tscn")
    await settle()
    await press("Party")
    await load_fixture_slot(SLOT)
    if not town().visible:
        await press("PartyPanel/ActionRow2/Explore")
    require_no_rolf_history()
    await start_the_fight()
    require_no_rolf_history()
    var combat := current_scene.get_node("CampaignCombat")
    combat.set_process(false)
    var quick_path := slot_path("Quick save")
    require(DirAccess.copy_absolute(fixture, quick_path) == OK, "Give the active fight an existing quick save")
    var prior_quick := FileAccess.get_file_as_bytes(quick_path)
    EXPLORATION_INPUT.tap(root, KEY_F5)
    EXPLORATION_INPUT.tap(root, KEY_F9)
    await settle()
    require(FileAccess.get_file_as_bytes(quick_path) == prior_quick, "F5 cannot overwrite a save during combat")
    require(in_combat() and not current_scene.get_node("QuickLoad").visible,
            "F9 cannot load the existing quick save during active combat")
    combat.set_process(true)
    var quick := InputEventKey.new()
    quick.pressed = true
    quick.keycode = KEY_Q
    quick.shift_pressed = true
    root.push_input(quick, true)
    var leave := town().get_node("%LeaveShop") as Button
    # The fight runs on the game's clock, which --fixed-fps and the time scale of
    # eight move on 8/60 of a second each frame: forty minutes of it, on any machine.
    var give_up := Engine.get_process_frames() + 300 * 60
    while not leave.is_visible_in_tree() and Engine.get_process_frames() < give_up:
        if in_combat():
            for control in ["InitiativeChoice/Keep", "StatusStack/Continue", "%Decline", "Continue"]:
                var button := combat.get_node_or_null(control) as Button
                if button and button.is_visible_in_tree() and not button.disabled:
                    button.pressed.emit()
                    break
        await settle()
    require(leave.is_visible_in_tree() and not in_combat(), "The party reaches its post-battle loot")
    require_no_rolf_history()
    var loot: Tree = town().get_node("%LootItems")
    require(loot.call("item_count") > 0 and count_rows(loot, "Gold pieces") == 1,
            "The defeated orcs leave a selectable gold entry alongside equipment")
    require(loot.columns == 8, "The loot table has four Item and Value pairs")
    for column in range(0, loot.columns, 2):
        require(loot.get_column_title(column) == "Item" and loot.get_column_title(column + 1) == "Value",
            "Each loot pair has Item and Value headings")
    var strict: CheckBox = town().get_node("%LootEligibleOnly")
    require(not strict.button_pressed and leave.text == "Finish Looting", "The class restriction starts unchecked")
    await save_at_loot(BEFORE)
    var saved_names := loot_names(loot)
    EXPLORATION_INPUT.tap(root, KEY_F5)
    await settle()
    require(FileAccess.get_file_as_bytes(quick_path) != prior_quick, "F5 saves the open post-battle pile")
    var total: int = loot.call("item_count")
    await press("CampaignTown/%LeaveShop")
    require(leave.is_visible_in_tree() and leave.text == "Leave it behind", "Finish Looting warns about remaining items")
    for row in loot.get_root().get_children():
        for column in range(0, loot.columns, 2):
            if row.get_text(column) == "Gold pieces":
                loot.set_selected(row, column)
    await press("CampaignTown/%Continue")
    require(loot.call("item_count") == total - 1 and count_rows(loot, "Gold pieces") == 0,
            "The party collected the pending gold exactly once")
    await save_at_loot(AFTER)
    await check_load_from_loot(saved_names, loot_names(loot))
    await reload_loot(AFTER)
    loot = town().get_node("%LootItems")
    require(not in_combat() and loot.call("item_count") == total - 1, "Reloading restores exactly the remaining loot")
    await reload_loot(LIGHT)
    loot = town().get_node("%LootItems")
    require(loot.call("item_count") > 0, "The entirely collectible pile opens")
    await press("CampaignTown/%TakeAll")
    await complete_take_all()
    await settle()
    require(not town().get_node("%LeaveShop").is_visible_in_tree() and
            not town().get_node("%Forward").disabled,
            "Take All closes a fully collected pile and restores exploration")
    require("Collected" in town().get_node("%Dialogue").get_parsed_text(),
            "The exploration history retains the Take All result")
    await reload_loot(MIXED)
    loot = town().get_node("%LootItems")
    await check_loot_layout(loot)
    total = loot.call("item_count")
    require(count_rows(loot, "Heavy ballast") == 14 and count_rows(loot, "Fireball scroll") == 1 and
            count_rows(loot, "Loot parcel") == 18 and total > 33,
            "The saved combat loot includes both orc equipment and the mixed-capacity pile")
    town().set_process(false)
    await press("CampaignTown/%TakeAll")
    await press("CampaignTown/%LeaveShop")
    town().set_process(true)
    require(loot.call("item_count") == total and not town().get_node("%TakeAll").disabled,
            "Finish Looting cancels a pending search and leaves the pile intact before confirmation")
    await check_take_all(false, total)
    await reload_loot(MIXED)
    await check_take_all(true, total)
    await check_right_hand_pickup()
    await check_take_all_both_ranks(false)
    await check_take_all_both_ranks(true)
    await check_rebalanced_wizard()
    restore_files()
    print("Loot save UI passed")
    quit(0)
