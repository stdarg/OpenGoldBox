extends "save_fixture.gd"

# A real Original rules party opens its character sheet and moves equipment
# in the roster's inventory modal. The same modal also serves SRD characters.
const INVENTORY = preload("party_inventory_helpers.gd")
const SLOT = "Sheet fixture"
var fixture := ""

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--sheet-fixture="): fixture = arg.trim_prefix("--sheet-fixture=")
	call_deferred("run_checks")

func settle(frames := 8) -> void:
	for frame in range(frames): await process_frame

func press(path: String) -> void:
	var b: Button = current_scene.get_node(path)
	require(b.is_visible_in_tree() and not b.disabled, "Unavailable control: " + path)
	b.pressed.emit(); await settle()

func tap(key: Key) -> void:
	for pressed in [true, false]:
		var event := InputEventKey.new()
		event.keycode = key
		event.physical_keycode = key
		event.pressed = pressed
		Input.parse_input_event(event)
		await process_frame
	await settle()

func panel() -> Control:
	return current_scene.get_node("PartyPanel")

func page() -> Control:
	return panel().get_node("CharacterSheet")

func section(section_name: String) -> Control:
	return page().get_node("%Body").find_child(section_name, true, false)

func pick(row: int) -> String:
	var roster: ItemList = panel().get_node("Roster")
	roster.select(row); roster.item_selected.emit(row); await settle(12)
	return page().sheet_text()

func resize(width: int, height: int, percent := 100) -> void:
	root.size = Vector2i(width, height)
	require(root.get_node("DisplayLayout").set_text_size(percent), "The text size is set")
	await settle(16)

func open_inventory() -> Window:
	var dialog := INVENTORY.open(current_scene)
	await settle()
	require(dialog.visible, "Inventory opens for the selected member")
	return dialog


func check_strategy() -> void:
	var dialog := await open_inventory()
	var choice: OptionButton = dialog.get_node("%Strategy")
	require(choice.is_visible_in_tree() and choice.item_count == 2 and choice.selected == 0
		and choice.get_item_text(1) == "Maximize damage", "Inventory offers the member's strategy")
	choice.grab_focus(); await settle()
	await tap(KEY_ENTER)
	require(choice.get_popup().visible, "Enter opens the strategies")
	for step in 3:
		if choice.get_popup().get_focused_item() != 1: await tap(KEY_DOWN)
	await tap(KEY_ENTER)
	require(choice.selected == 1, "The keyboard picks Maximize damage")
	dialog.close()
	await pick(1)
	dialog = await open_inventory()
	require(choice.selected == 0, "Another member keeps its own strategy")
	dialog.close()
	await pick(0)
	dialog = await open_inventory()
	require(choice.selected == 1, "The member keeps the strategy chosen")
	choice.select(0); choice.item_selected.emit(0)
	dialog.close()
	await settle()
	var options: OptionButton = current_scene.get_node("GameMenu/Options/Gameplay/Scroll/Page/Choices/AutoEquip")
	options.select(1); options.item_selected.emit(1); await settle()
	dialog = await open_inventory()
	require(not choice.is_visible_in_tree(), "With auto-equip off the modal hides the strategy")
	dialog.close()
	options.select(0); options.item_selected.emit(0); await settle()
	dialog = await open_inventory()
	require(choice.is_visible_in_tree() and choice.selected == 0, "On again, the strategy returns")
	dialog.close()


func rows(list: ItemList) -> Array:
	var texts := []
	for index in list.item_count: texts.append(list.get_item_text(index))
	return texts

# The sheet is shown in place of the text sheet and the panel's portrait.
func check_shown(label: String) -> void:
	require(page().visible and not panel().get_node("Sheet").visible and not panel().get_node("Portrait").visible,
		label + ": a member under the original rules shows on the character sheet, which carries the portrait")
	var identity := section("Identity")
	require(identity.find_child("Portrait", true, false) != null and identity.find_child("CombatIcon", true, false) != null,
		label + ": the sheet shows the member's portrait and combat icon")
	var scrolls := 0
	for area: ScrollContainer in page().find_children("*", "ScrollContainer", true, false):
		if area.is_visible_in_tree(): scrolls += 1
	require(scrolls == (2 if page().inventory_pinned() else 1), label + ": the sheet has one scroll area, and the pinned inventory its own: %d" % scrolls)
	require(not page().inventory_pinned() and page().item_rows().is_empty(),
		label + ": the roster sheet leaves the inventory to the modal")
	var scroll: ScrollContainer = page().get_node("%Scroll")
	require(not scroll.get_h_scroll_bar().visible and page().get_node("%Body").get_combined_minimum_size().x <= scroll.size.x + 1,
		label + ": the sheet never scrolls sideways")
	for text: Label in page().find_children("*", "Label", true, false):
		require(text.get_global_rect().end.x <= scroll.get_global_rect().end.x + 1, label + ": a label runs past the sheet: " + text.text)
		require(text.autowrap_mode == TextServer.AUTOWRAP_OFF or text.autowrap_mode == TextServer.AUTOWRAP_WORD,
			label + ": a number could split: " + text.text)

# The whole stacked page scrolls: the sheet shows every row and has no scroll
# of its own, and the page's bar reaches the actions under it.
func check_stacked(label: String) -> void:
	check_shown(label)
	var scroll: ScrollContainer = page().get_node("%Scroll")
	require(page().host_scrolls and not scroll.get_v_scroll_bar().visible
		and page().size.y + 1 >= page().get_node("%Body").get_combined_minimum_size().y,
		label + ": the sheet takes its full height on the stacked page")
	var bar: VScrollBar = panel().get_node("LargeTextForm/FormScrollBar")
	require(bar.visible, label + ": the page scrolls")
	bar.value = bar.max_value; await settle()
	var view := Rect2(Vector2.ZERO, root.get_visible_rect().size)
	for action in ["ActionRow2/Explore", "ActionRow2/Close"]:
		require(view.grow(1).encloses((panel().get_node(action) as Control).get_global_rect()),
			label + ": the page's end shows " + action)
	bar.value = 0; await settle()

func run_checks() -> void:
	# No check here reads a pixel, and drawing in software takes eight cores.
	RenderingServer.render_loop_enabled = false
	require(not fixture.is_empty(), "--sheet-fixture required")
	var path := ProjectSettings.globalize_path("user://saves/" + SLOT.to_utf8_buffer().hex_encode() + ".ogs")
	DirAccess.make_dir_recursive_absolute(path.get_base_dir())
	var f := FileAccess.open(path, FileAccess.WRITE); f.store_buffer(FileAccess.get_file_as_bytes(fixture)); f.close()
	root.gui_embed_subwindows = true
	root.size = Vector2i(1920, 1080)
	TranslationServer.set_locale("en")
	change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
	await press("Party")

	# An empty roster keeps its guidance; an SRD member keeps the text sheet
	# beside the panel's portrait.
	var text_sheet: RichTextLabel = panel().get_node("Sheet")
	require(text_sheet.visible and not page().visible and text_sheet.get_parsed_text().contains("Create a character"),
		"An empty roster shows its guidance on the text sheet")
	await press("PartyPanel/Pool")
	var pool: Window = current_scene.get_node("PoolModal")
	require(pool.get_node("Text").visible and not pool.get_node("Sheet").visible, "The SRD's pool keeps its text sheet")
	pool.get_node("Add").pressed.emit(); await settle()
	pool.get_node("Close").pressed.emit(); await settle()
	require(text_sheet.visible and not page().visible and panel().get_node("Portrait").visible
		and text_sheet.get_parsed_text().contains("Saving throw"), "An SRD member keeps the text sheet and the panel's portrait")
	var srd_inventory := await open_inventory()
	require(INVENTORY.items(srd_inventory).get_root() != null, "An SRD member uses the inventory modal")
	srd_inventory.close()

	await press("PartyPanel/Load"); await open_slot(SLOT)
	await settle(20)
	var roster: ItemList = panel().get_node("Roster")
	require(not panel().get_node("Status").text.contains("Starting gold depends"),
		"The Pool of Radiance roster leaves the status line available for feedback")
	var order := rows(roster)
	var carried := INVENTORY.read(current_scene)

	# 1920 x 1080: the sheet in its own scroll area beside the roster, its
	# sections paired and room to scroll the record.
	var sheet: String = await pick(0)
	var lines := sheet.split("\n")
	var at := 0
	for shown in ["Age 180 · Chaotic Good", "Hit points 20 / 24", "Armor Class 4", "THAC0 15",
			"Party funds 42 gp", "Advancement", "Fighter 4 18,001 6,751", "Ability scores", "Saving throws", "Combat",
			"Leather armor 8 Dexterity -4 = Armor Class 4", "THAC0 Short sword",
			"Thief skills", "Magic-user spells", "1st Magic Missile 2 3 / 3"]:
		while at < lines.size() and not lines[at].begins_with(shown):
			at += 1
		require(at < lines.size(), "The party's sheet shows, in order, " + shown + ":\n" + sheet)
	check_shown("1920 x 1080")
	require(not page().host_scrolls and page().get_node("%Scroll").get_v_scroll_bar().visible, "At 1920 x 1080 the sheet scrolls in its own area")
	var abilities := section("Abilities")
	var saves := section("SavingThrows")
	require(absf(abilities.global_position.y - saves.global_position.y) <= 1 and saves.global_position.x >= abilities.get_global_rect().end.x - 1,
		"At 1920 x 1080 the saving throws sit beside the ability scores")
	var frame := page().get_global_rect()
	require(frame.position.x >= (roster as Control).get_global_rect().end.x
		and frame.end.y <= (panel().get_node("ActionRow2/Explore") as Control).global_position.y + 1
		and frame.end.x <= root.get_visible_rect().size.x, "The sheet sits beside the roster, above the party controls: " + str(frame))
	require(carried.size() == 4 and carried[1].begins_with("Weapon / "), "The member carries four items: " + str(carried))
	require(not page().get_node("%StripFrame").visible,
		"The roster does not pin an inventory strip under the character sheet")
	await check_strategy()

	# The keyboard reaches the sheet with Tab and scrolls it; the page's
	# buttons keep their arrow keys.
	var scroll: ScrollContainer = page().get_node("%Scroll")
	var bar := scroll.get_v_scroll_bar()
	(panel().get_node("ActionRow1/Create") as Control).grab_focus(); await settle()
	await tap(KEY_END)
	require(bar.value == 0, "A key pressed on a button of the page does not scroll the sheet")
	require(scroll.focus_mode == Control.FOCUS_ALL, "Tab reaches the sheet")
	scroll.grab_focus(); await settle()
	await tap(KEY_DOWN)
	require(bar.value > 0, "Down scrolls the focused sheet")
	await tap(KEY_END)
	var body: Control = page().get_node("%Body")
	require((body.get_child(body.get_child_count() - 1) as Control).get_global_rect().end.y <= scroll.get_global_rect().end.y + 1,
		"End shows the sheet's last row")
	await tap(KEY_PAGEUP)
	require(bar.value < bar.max_value - bar.page, "Page Up scrolls back")
	await tap(KEY_HOME)
	require(bar.value == 0, "Home returns to the sheet's top")

	# Read partway into Combat, then change the available width while
	# this host still owns a scrolling sheet. Resolve the rebuilt row afresh.
	var combat_before: Control = body.find_child("Combat", true, false)
	scroll.scroll_vertical = roundi(combat_before.global_position.y - body.global_position.y + 12)
	await settle()
	require(scroll.scroll_vertical > 0 and scroll.get_global_rect().intersects(combat_before.get_global_rect()),
		"Start reading Combat away from the opening")
	root.size = Vector2i(1720, 1000)
	await settle()
	await settle()
	var combat_after: Control = body.find_child("Combat", true, false)
	require(scroll.scroll_vertical > 0 and scroll.get_global_rect().intersects(combat_after.get_global_rect())
		and not scroll.get_global_rect().intersects(body.find_child("Identity", true, false).get_global_rect()),
		"Resizing keeps Combat in view instead of jumping to the name")
	root.size = Vector2i(1920, 1080)
	await settle()
	await settle()
	scroll.scroll_vertical = 0
	await settle()

	# Another member: every section is that member's.
	var second: String = await pick(1)
	for shown in ["Hit points 27 / 27", "Fighter 3 8,001 4,000", "Shield readied"]:
		require(second.contains(shown), "The second member's sheet shows " + shown + ":\n" + second)
	for other in ["Mira", "Bartholomew", "Human · Male", "Thief skills", "Magic-user spells", "Magic Missile", "per class"]:
		require(not second.contains(other), "Nothing of the first member stays on the second's sheet: " + other + "\n" + second)

	# The panel's actions work as before and the sheet follows them.
	await make_roster_leader(); await settle()
	require(roster.get_item_text(1).begins_with("★ Bartholomew") and page().sheet_text() == second, "Make leader moves the star and keeps the member's sheet")
	sheet = await pick(0)
	await make_roster_leader(); await settle()
	require(rows(roster) == order, "Make leader puts the first member back at the head")
	# Selection and its context action stay in the modal while the sheet updates.
	var dialog := await open_inventory()
	var inventory := INVENTORY.items(dialog)
	var action: Button = dialog.get_node("%Action")
	inventory.grab_focus()
	await tap(KEY_DOWN)
	var chosen := inventory.get_selected()
	require(chosen.get_text(0).begins_with("Short sword") and action.text == "Unequip selected",
		"Down selects the equipped sword without changing it")
	action.pressed.emit(); await settle()
	require(not page().sheet_text().contains("THAC0 Short sword") and INVENTORY.rows(dialog)[1].begins_with("Short sword")
		and action.text == "Equip selected" and inventory.get_selected().get_text(0).begins_with("Short sword"),
		"Unequip retains the selection and updates the sheet and contextual action")
	action.pressed.emit(); await settle()
	require(page().sheet_text() == sheet and INVENTORY.rows(dialog) == carried,
		"Equip restores the sword and the sheet")
	dialog.close(); await settle()
	require(panel().get_node("InventoryAction").has_focus(), "Closing restores focus to Inventory")
	await press("PartyPanel/Pool")
	require(pool.visible and pool.get_node("Sheet").visible, "Character Pool opens the pool, with the character sheet under these rules")
	pool.get_node("Close").pressed.emit(); await settle()

	# Narrower windows and larger text stack the page, which then scrolls.
	await resize(1600, 1000)
	await check_stacked("1600 x 1000")
	abilities = section("Abilities"); saves = section("SavingThrows")
	require(absf(abilities.global_position.y - saves.global_position.y) <= 1, "At 1600 x 1000 the sheet keeps its pairs")
	await resize(1120, 800)
	await check_stacked("1120 x 800")
	require(section("SavingThrows").global_position.y >= section("Abilities").get_global_rect().end.y, "At 1120 x 800 the sections stack")
	await resize(1120, 800, 200)
	await check_stacked("1120 x 800 at 200%")
	var large: String = page().sheet_text()
	require(large.contains("Target AC 10 9 8 7 6 5 4 3 2 1 0\n") and large.count("Roll to hit") == 2, "At 200% the attack chart splits:\n" + large)
	await resize(1920, 1080)
	require(not page().host_scrolls and page().sheet_text() == sheet, "Back at 1920 x 1080 the sheet scrolls itself again and reads the same")

	# Reading the sheets changed nothing.
	require(rows(roster) == order and INVENTORY.read(current_scene) == carried, "The party is as it was loaded")
	restore_files()
	print("Sheet view passed: party")
	quit(0)
