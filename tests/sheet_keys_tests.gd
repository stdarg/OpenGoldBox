extends "save_fixture.gd"

# The member's sheet by keyboard on the exploration screen and in a fight
# (the owner's decisions on the shared character sheet, #862): Enter or Space
# on a party row selects that member, and on the selected member opens its
# sheet; V opens the selected member's sheet while exploring and, to read
# only, in a fight, which waits beneath it. Escape closes the sheet, the text
# sheet of the SRD and Buck Rogers as well as the original rules' character
# sheet, and the keyboard goes back to the control that had it.
#
# Run by tests/settings_check.cmake with --game, --rules and --default-party,
# the game begins with its default party; --check-fight then fights the
# checks' Bandit, which is the SRD's, and --opening-fight plays the opening
# on with Enter into its fight (Death Knights of Krynn's). --slums-fixture=
# <orcs.ogs> instead loads the SRD party in the Slums
# (opengold_expedition_tests), free to choose another member, where Enter on
# another member's row selects it. --capture-dir=<folder>
# saves the fight's sheet at 1920 x 1080 and at 1120 x 800 with 200% text.
const SLOT = "Sheet keys fixture"
var fixture := ""
var fight_bandit := false
var opening_fight := false
var capture_dir := ""
var folder := ""

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--slums-fixture="): fixture = arg.trim_prefix("--slums-fixture=")
		if arg == "--check-fight": fight_bandit = true
		if arg == "--opening-fight": opening_fight = true
		if arg.begins_with("--capture-dir="): capture_dir = arg.trim_prefix("--capture-dir=")
		if arg.begins_with("--game="): folder = arg.trim_prefix("--game=")
	call_deferred("run_checks")

func settle(frames := 8) -> void:
	for frame in range(frames): await process_frame

func press(path: String) -> void:
	var b: Button = current_scene.get_node(path)
	require(not b.disabled, "Disabled control: " + path)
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

func town() -> Control:
	return current_scene.get_node_or_null("CampaignTown") if current_scene else null

func combat() -> Control:
	return current_scene.get_node_or_null("CampaignCombat")

func in_combat() -> bool:
	return combat() != null and combat().is_visible_in_tree()

func click_combat_card(card: Button, double_click := false) -> void:
	var point := root.get_final_transform() * card.get_global_rect().get_center()
	for down in [true, false]:
		var event := InputEventMouseButton.new()
		event.position = point
		event.global_position = point
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = down
		event.double_click = down and double_click
		root.push_input(event)
	await settle()

func dialog() -> Window:
	return current_scene.get_node("TownSheet")

func rows() -> Array:
	return town().get_node("%PartyList/Rows").get_children().filter(func(row): return row is Button and row.visible)

func selected_row() -> Button:
	for row: Button in rows():
		if row.theme_type_variation == &"SelectedMemberRow": return row
	require(false, "A party row is selected")
	return null

# The sheet's own words: the character sheet's, or the text sheet's.
func shown_text() -> String:
	var page: Control = dialog().get_node("Sheet")
	return page.sheet_text() if page.visible else dialog().get_node("Text").get_parsed_text()

func member_name(row: Button) -> String:
	return row.tooltip_text.split("\n")[0].trim_prefix("★ ").strip_edges()

func check_escape(opener: Control, label: String) -> void:
	await tap(KEY_ESCAPE)
	require(not dialog().visible, label + ": Escape closes the sheet")
	require(root.gui_get_focus_owner() == opener,
		label + ": Escape gives the keyboard back to " + (str(opener.name) if opener else "nothing") +
		", not " + str(root.gui_get_focus_owner()))

func check_town_inventory() -> void:
	if folder.begins_with("buck-rogers"): return # Gear uses its own campaign menu.
	var panel: Control = town().get_node("InventoryPanel")
	await tap(KEY_I)
	require(panel.visible and panel.get_node("%Header").text.contains(member_name(selected_row())),
		"I opens inventory for the selected member in exploration")
	await tap(KEY_ESCAPE)
	require(not panel.visible, "Escape closes inventory in exploration")

func check_town() -> void:
	var selected := selected_row()
	await check_town_inventory()
	selected.grab_focus(); await settle()
	await tap(KEY_ENTER)
	require(dialog().visible and shown_text().contains(member_name(selected)),
		"Enter on the selected member's row opens that member's sheet: " + member_name(selected))
	if folder.begins_with("buck-rogers"):
		require(dialog().get_node("Text").is_visible_in_tree() and not dialog().get_node("Sheet").visible,
			"Buck Rogers opens the text member sheet in town")
		for fact in ["Level ", "Credits", "Tech", "Saving throw 8", "Skills"]:
			require(shown_text().contains(fact), "The town member sheet includes " + fact)
	await check_escape(selected, "The town's sheet")
	await tap(KEY_SPACE)
	require(dialog().visible, "Space on the selected member's row opens the sheet")
	await check_escape(selected, "The town's sheet opened with Space")
	# V opens the selected member's sheet from anywhere on the screen.
	var menu: Button = town().get_node("%Menu")
	menu.grab_focus(); await settle()
	require(root.gui_get_focus_owner() == menu, "Menu takes the keyboard")
	await tap(KEY_V)
	require(dialog().visible and shown_text().contains(member_name(selected)), "V opens the selected member's sheet")
	require(dialog().get_node("MakeLeader").visible, "The town's sheet offers Make Leader")
	await check_escape(menu, "The sheet V opened")
	# The smallest window with the largest text keeps every control whole.
	await resize(1120, 800, 200)
	await tap(KEY_V)
	require(dialog().visible, "V opens the town's sheet at 1120 x 800 with 200% text")
	await capture("town-sheet-1120x800-200.png")
	check_footer_fits("The town's sheet at 200%")
	await check_escape(menu, "The town's sheet at 200%")
	await resize(1920, 1080)

# The text sheet's controls stand whole inside the dialog, apart from each
# other and under the text. A headless run's windows have no size to check.
func check_footer_fits(context: String) -> void:
	if dialog().get_node("Sheet").visible or DisplayServer.get_name() == "headless": return
	var inside := Rect2(Vector2.ZERO, dialog().size)
	var text_bottom: float = (dialog().get_node("Text") as Control).get_rect().end.y
	var placed: Array[Rect2] = []
	for control_name in ["GearPreferenceLabel", "GearPreference", "CrewGear", "TradeCredits", "ChangePortrait", "MakeLeader", "Inventory", "Close"]:
		var control: Control = dialog().get_node(control_name)
		if not control.visible: continue
		var rect := control.get_rect()
		require(inside.encloses(rect) and rect.position.y >= text_bottom,
			"%s: %s stands whole under the text: %s in %s" % [context, control_name, rect, inside])
		for other in placed:
			require(not rect.intersects(other), "%s: %s overlaps another control" % [context, control_name])
		placed.append(rect)

# Enter on another member's row selects that member, as a click does; Enter
# again opens its sheet.
func check_selection() -> void:
	var other: Button = rows()[1] if rows()[0] == selected_row() else rows()[0]
	other.grab_focus(); await settle()
	await tap(KEY_ENTER)
	require(selected_row() == other and not dialog().visible, "Enter on another member's row selects that member")
	await tap(KEY_ENTER)
	require(dialog().visible and shown_text().contains(member_name(other)), "Enter again opens that member's sheet")
	await check_escape(other, "The other member's sheet")
	await check_town_inventory()
	var first: Button = rows().filter(func(row: Button) -> bool: return row.get_node("Shortcut").text == "1")[0]
	var second: Button = rows().filter(func(row: Button) -> bool: return row.get_node("Shortcut").text == "2")[0]
	await tap(KEY_1)
	require(selected_row() == first, "In exploration, 1 selects the card labeled 1")
	await tap(KEY_2)
	require(selected_row() == second, "In exploration, 2 selects the card labeled 2")

# Enter plays the opening on, as a player's does: a window the opening opens
# (a rest's spell choices) takes the key first.
func play_into_fight() -> void:
	root.gui_release_focus()
	for attempt in range(600):
		if in_combat(): return
		await tap(KEY_ENTER)
	require(in_combat(), "The opening leads into its fight")

func capture(file_name: String) -> void:
	if capture_dir.is_empty(): return
	await settle(4)
	RenderingServer.force_draw(false)
	var saved := root.get_texture().get_image().save_png(capture_dir.path_join(file_name))
	require(saved == OK, "The capture is saved: " + file_name)

func resize(width: int, height: int, percent := 100) -> void:
	root.size = Vector2i(width, height)
	require(root.get_node("DisplayLayout").set_text_size(percent), "The text size is set")
	await settle(12)

func check_fight() -> void:
	var view: Button = combat().get_node("%View")
	var initiative: Window = combat().get_node("InitiativeChoice")
	var end: Button = combat().get_node("%End")
	var decline: Button = combat().get_node("%Decline")
	# View shows for a selected member on any turn, and the next member's turn
	# changes the selection. End shows only on a turn the player controls, when
	# the fight waits. Five minutes of the fight's clock, a sixtieth of a second
	# a frame, lets every enemy act first.
	var give_up := Engine.get_process_frames() + 5 * 60 * 60
	while Engine.get_process_frames() < give_up:
		if initiative.visible: combat().get_node("InitiativeChoice/Keep").pressed.emit()
		elif decline.is_visible_in_tree(): decline.pressed.emit()
		elif end.is_visible_in_tree():
			if view.is_visible_in_tree(): break
			# An ally a leader hands to the player (Death Knights' leadership) is
			# no party member, so it has no sheet: its turn is ended.
			end.pressed.emit()
		await settle(2)
	require(end.is_visible_in_tree() and view.is_visible_in_tree() and not initiative.visible,
		"The fight reaches a party member's turn, which offers View: " + combat().get_node("StatusStack/Turn").text)
	# The first two keys use the number shown on each card, including when the
	# battlefield rank order differs from the campaign slot order.
	var cards := combat().get_node("PartyRowsBounds/Cards").get_children()
	var before: Dictionary = {}
	for number in [1, 2]:
		var found := cards.filter(func(card: Node) -> bool:
			return card is Button and card.visible and card.get_node("Shortcut").text == str(number))
		require(found.size() == 1, "Exactly one combat card shows %d" % number)
		if found.size() != 1: return
		found[0].pressed.emit(); await settle()
		before[number] = combat().selected_character_id()
	for number in [1, 2]:
		await tap(KEY_0 + number)
		require(combat().selected_character_id() == before[number], "Combat number %d selects its card" % number)
	var processing := combat().is_processing()
	var focus := end
	focus.grab_focus(); await settle()
	await tap(KEY_V)
	require(dialog().visible, "V in the fight opens the selected member's sheet")
	var character_sheet: bool = dialog().get_node("Sheet").visible
	require(not combat().is_processing(), "The fight waits while the sheet is open")
	for hidden in ["MakeLeader", "ChangePortrait", "GearPreference", "CrewGear", "TradeCredits"]:
		require(not (dialog().get_node(hidden) as Control).visible, "The fight's sheet has no " + hidden)
	if character_sheet:
		var page: Control = dialog().get_node("Sheet")
		require(page.item_rows().is_empty() and not page.sheet_text().contains("Inventory"),
			"The combat record puts inventory in its dialog")
	await press("TownSheet/Inventory")
	var inventory: Window = dialog().get_node("CombatInventory")
	require(inventory.visible and not combat().is_processing(),
		"Combat Inventory opens for inspection with the fight paused")
	inventory.call("close")
	await settle()
	require(dialog().visible and not combat().is_processing(), "Closing Inventory returns to the record")
	var expected_inventory := inventory.title
	await check_escape(focus, "The fight's sheet")
	await tap(KEY_I)
	var quick_inventory: Window = combat().get_node_or_null("CombatInventory")
	require(quick_inventory != null and quick_inventory.visible and not dialog().visible
		and quick_inventory.title == expected_inventory
		and not combat().is_processing(), "I opens the selected member's inventory directly")
	await tap(KEY_ESCAPE)
	require(not quick_inventory.visible and not dialog().visible and combat().is_processing() == processing,
		"Escape closes the shortcut inventory and resumes the fight")
	focus.grab_focus(); await settle()
	await tap(KEY_V)
	require(dialog().visible, "V reopens the selected member's record")
	await capture("fight-sheet-1920x1080.png")
	await resize(1120, 800, 200)
	await capture("fight-sheet-resized-1120x800-200.png")
	await resize(1920, 1080)
	await check_escape(focus, "The fight's sheet")
	require(in_combat() and combat().is_processing() == processing, "Escape returns to the fight, which goes on")
	# The View button does the same, and Close returns.
	view.grab_focus(); await settle()
	view.pressed.emit(); await settle()
	require(dialog().visible, "View opens the selected member's sheet")
	dialog().get_node("Close").pressed.emit(); await settle()
	require(not dialog().visible and root.gui_get_focus_owner() == view and combat().is_processing() == processing,
		"Close returns to the fight with the keyboard on View")
	var first_card: Button
	for card in cards:
		if card is Button and card.visible and card.get_node("Shortcut").text == "1":
			first_card = card
			break
	require(first_card != null, "The first party card is on the combat roster")
	await click_combat_card(first_card)
	require(not dialog().visible and combat().selected_character_id() == before[1],
		"A single click selects the party member without opening the record")
	await tap(KEY_2)
	await click_combat_card(first_card, true)
	require(dialog().visible and combat().selected_character_id() == before[1]
		and shown_text().contains(first_card.get_node("Name").text),
		"Double-click selects and opens the clicked member's record")
	dialog().get_node("Close").pressed.emit(); await settle()
	# Opened in the smallest window with the largest text.
	await resize(1120, 800, 200)
	view.grab_focus(); await settle()
	await tap(KEY_V)
	require(dialog().visible, "V opens the sheet at 1120 x 800 with 200% text")
	await capture("fight-sheet-1120x800-200.png")
	check_footer_fits("The fight's sheet at 200%")
	await check_escape(view, "The fight's sheet at 200%")
	await resize(1920, 1080)

func reach_exploring() -> void:
	for wait in range(600):
		await process_frame
		if town() and town().visible: break
	require(town() != null and town().visible, "The game begins exploring")

func load_fixture() -> void:
	var path := ProjectSettings.globalize_path("user://saves/" + SLOT.to_utf8_buffer().hex_encode() + ".ogs")
	DirAccess.make_dir_recursive_absolute(path.get_base_dir())
	for suffix in ["", ".bak"]:
		originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
	var f := FileAccess.open(path, FileAccess.WRITE); f.store_buffer(FileAccess.get_file_as_bytes(fixture)); f.close()
	change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
	await press("Party")
	await press("PartyPanel/Load"); await open_slot(SLOT)
	if not town().visible: await press("PartyPanel/ActionRow2/Explore")
	await settle(20)

func run_checks() -> void:
	# Only a capture reads a pixel, and it draws its own frame.
	RenderingServer.render_loop_enabled = false
	if not folder.is_empty() and folder != "POOLRAD" and StartupView.game_folder(folder).is_empty():
		print("Skipped: " + folder + "'s files are not here.")
		quit(0)
		return
	root.gui_embed_subwindows = true
	root.size = Vector2i(1920, 1080)
	TranslationServer.set_locale("en")
	if fixture.is_empty():
		change_scene_to_file("res://scenes/startup.tscn")
		await reach_exploring()
	else:
		await load_fixture()
	await check_town()
	# The default parties' openings keep the selection where it is.
	if not fixture.is_empty():
		await check_selection()
	if fight_bandit:
		current_scene.call("start_check_fight")
		await settle()
		require(in_combat(), "The checks' fight starts")
		await check_fight()
	elif opening_fight:
		await play_into_fight()
		await check_fight()
	restore_files()
	print("Sheet keys passed")
	quit(0)
