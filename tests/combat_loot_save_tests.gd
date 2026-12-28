extends "weapon_set_tests.gd"

const BEFORE = "Before taking loot"
const AFTER = "After taking loot"
const MIXED = "Mixed loot fixture"
const LIGHT = "Light loot fixture"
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

func count_rows(loot: Tree, item: String) -> int:
    var count := 0
    for row in loot.get_root().get_children():
        if row.get_text(0) == item:
            count += 1
    return count

func check_loot_layout(loot: Tree) -> void:
    root.size = Vector2i(1920, 1080)
    await settle(10)
    var pane: Control = town().get_node("%ServiceLog")
    var text: RichTextLabel = town().get_node("%Dialogue")
    var log_rect := pane.get_global_rect()
    for action in ["%TakeAll", "%LeaveShop", "%Continue"]:
        require(town().get_node(action).get_global_rect().end.y <= log_rect.position.y,
                "The loot log is below every loot action")
    require(pane.is_ancestor_of(text) and text.scroll_active and
            is_equal_approx(log_rect.size.x, pane.get_parent().size.x),
            "An untitled, independently scrolling loot log spans the page")
    var complete_rows := 0
    for row in loot.get_root().get_children():
        var rect := loot.get_item_area_rect(row, 0)
        if rect.position.y >= 0 and rect.end.y <= loot.size.y:
            complete_rows += 1
    require(complete_rows == 2, "The table shows two fewer complete rows than before (%d)" % complete_rows)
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
    var display := root.get_node("DisplayLayout")
    require(display.set_text_size(200), "Enlarge the loot screen text")
    root.size = Vector2i(1120, 800)
    await settle(12)
    for name in ["%LootItems", "%TakeAll", "%LeaveShop", "%Continue", "%ServiceLog"]:
        var control: Control = town().get_node(name)
        require(root.get_visible_rect().encloses(control.get_global_rect()),
                "All loot controls remain reachable with large text: %s %s" % [name, control.get_global_rect()])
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
    var expected := 0
    for row in loot.get_root().get_children():
        if row.get_text(0) == "Heavy ballast" or (strict and row.get_text(2) == "No party member"):
            expected += 1
    restriction.button_pressed = strict
    # Keep publication paused while other controls process events. This works
    # even if the worker returns before the next frame on a fast machine.
    town().set_process(false)
    take_all.pressed.emit()
    require(take_all.disabled and restriction.disabled and loot.call("item_count") == total,
            "Take All returns with the loot transaction still pending")
    take_all.pressed.emit()
    loot.call("select_row", total - 1)
    await press("CampaignTown/%Menu")
    var menu: Control = current_scene.get_node("GameMenu")
    require(menu.is_visible_in_tree() and loot.call("selected_index") == total - 1,
            "Menu and item selection respond while the loot transaction is pending")
    await press("GameMenu/Menu/Resume")
    require(not menu.is_visible_in_tree() and loot.call("item_count") == total,
            "The pending loot batch has not assigned or removed items early")
    town().set_process(true)
    await complete_take_all()
    require(leave.is_visible_in_tree() and loot.call("item_count") == expected,
            "Exactly one valid batch is collected and the loot dialog remains open (%d/%d remaining)" %
            [loot.call("item_count"), expected])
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

func run_checks() -> void:
    require(not fixture.is_empty(), "--slums-fixture required")
    var mixed := mixed_loot_fixture()
    require(FileAccess.file_exists(mixed), "--mixed-loot-fixture required")
    var path := slot_path(SLOT)
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    for slot in [SLOT, BEFORE, AFTER, MIXED, LIGHT, WITH_DIALOGUE, "Quick save"]:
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
    var quick_save := InputEventKey.new()
    quick_save.pressed = true
    quick_save.keycode = KEY_F5
    root.push_input(quick_save, true)
    await settle()
    require(not FileAccess.file_exists(slot_path("Quick save")), "F5 cannot save during combat")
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
    require(loot.call("item_count") > 0, "The defeated orcs leave equipment")
    require(loot.columns == 3 and loot.get_column_title(1) == "Estimated Sale Value" and
            loot.get_column_title(2) == "Usable by", "The loot table has the approved columns")
    var strict: CheckBox = town().get_node("%LootEligibleOnly")
    require(not strict.button_pressed and leave.text == "Finish Looting", "The class restriction starts unchecked")
    await save_at_loot(BEFORE)
    var total: int = loot.call("item_count")
    await press("CampaignTown/%LeaveShop")
    require(leave.is_visible_in_tree() and leave.text == "Leave it behind", "Finish Looting warns about remaining items")
    loot.call("select_row", 0)
    await press("CampaignTown/%Continue")
    require(loot.call("item_count") == total - 1, "The party collected an item")
    await save_at_loot(AFTER)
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
    restore_files()
    print("Loot save UI passed")
    quit(0)
