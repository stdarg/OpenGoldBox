extends "save_fixture.gd"

# The Level up buttons and Escape in the level-up window, under the SRD
# rules, with opengold_advancement_tests' level-3 Fighter who has the XP for
# levels 4 and 5, and a Wizard who has none. The yellow plus is on every
# portrait of the Fighter until its last level is gained, and on none of the
# Wizard's. The party roster shows Level up in the member's row and under the
# roster; the exploration party list shows it beside the name once the town's
# welcome is over, and the member's sheet beside Change portrait. Each is
# reached by the keyboard and opens the level-up window. Escape closes the
# window and discards the choices made in it, and the keyboard returns to the
# button that opened it; the sheet comes back first. Once both levels are
# confirmed the member has no XP for another, and every button is gone.
const SLOT = "Level up buttons fixture"
const BADGE := preload("level_up_badge_pixels.gd")
var fixture := ""

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--level-up-fixture="): fixture = arg.trim_prefix("--level-up-fixture=")
	# The badges are read from single frames (level_up_badge_pixels.gd).
	RenderingServer.render_loop_enabled = false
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

func level_up() -> Window:
	return current_scene.get_node("LevelUp")

func sheet() -> Window:
	return current_scene.get_node("TownSheet")

func panel_button() -> Button:
	return current_scene.get_node("PartyPanel/LevelUp")

func roster_button() -> Button:
	return current_scene.get_node("PartyPanel/Roster/Member1/Advance")

func town() -> Control:
	return current_scene.get_node("CampaignTown")

func row() -> Button:
	return town().get_node("%PartyList/Rows/Member0")

func row_button() -> Button:
	return row().get_node("Advance")

func sheet_button() -> Button:
	return sheet().get_node("LevelUp")

func level_text() -> String:
	return (current_scene.get_node("PartyPanel/Sheet") as RichTextLabel).get_parsed_text()

func require_button(button: Button, label: String) -> void:
	require(button.is_visible_in_tree() and button.text == "Level up" and button.focus_mode == Control.FOCUS_ALL,
		label + " shows Level up, which the keyboard reaches")

# Enter on the focused button opens the window; a choice is made in it, then
# Escape closes it. Nothing is applied, the keyboard is back on the button,
# and the choice is gone when the window opens again.
func check_escape(button: Button, label: String, focus_owner: Callable) -> void:
	button.grab_focus(); await settle()
	require(focus_owner.call() == button, label + " takes the keyboard")
	await tap(KEY_ENTER)
	require(level_up().visible, label + ": Enter opens the level-up window")
	var constitution: OptionButton = level_up().get_node("Ability2")
	require(constitution.selected == 0, label + ": the window opens on its defaults")
	constitution.select(1); constitution.item_selected.emit(1); await settle()
	await tap(KEY_ESCAPE)
	require(not level_up().visible, label + ": Escape closes the level-up window")
	require(level_text().contains("Level 3"), label + ": Escape applies no level")
	require(focus_owner.call() == button,
		label + ": the keyboard returns to Level up, not " + str(focus_owner.call()))
	button.pressed.emit(); await settle()
	require(level_up().visible and constitution.selected == 0,
		label + ": the choices made before Escape are discarded")
	await press("LevelUp/Cancel")

# A left click at a point of the view, as the mouse makes it.
func click(at: Vector2) -> void:
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.position = at
		event.global_position = at
		event.pressed = pressed
		root.push_input(event, true)
	await settle()

# Where a window over the view shows one of its controls.
func shown_at(window: Window, control: Control) -> Rect2:
	var place := control.get_global_rect()
	place.position += Vector2(window.position)
	return place

func roster_card(member: int) -> Button:
	return current_scene.get_node("PartyPanel/Roster/Member%d" % member)

# The party screen's cards and its large portrait of the selected member.
func check_roster_badges(label: String) -> void:
	require(BADGE.marks_card(root, roster_card(1)), label + ": the Fighter's card has the badge")
	require(not BADGE.marks_card(root, roster_card(2)), label + ": the Wizard's card has none")
	var roster: ItemList = current_scene.get_node("PartyPanel/Roster")
	var portrait: TextureRect = current_scene.get_node("PartyPanel/Portrait")
	for row in [1, 0]:
		roster.select(row)
		roster.item_selected.emit(row)
		await settle()
		var area: Rect2 = portrait.call("_shown_picture")
		area.position += portrait.get_global_rect().position
		require(portrait.level_up_badge == (row == 0),
			label + ": the large portrait has the badge state for the Fighter alone")
		if root.get_visible_rect().encloses(area):
			require(BADGE.marks(root, area) == (row == 0),
				label + ": the visible large portrait draws the Fighter's badge alone")

# The Fighter saved to the Character Pool keeps its badge there; the
# ready-made characters have none.
func check_pool_badge() -> void:
	var menu: PopupMenu = (current_scene.get_node("PartyPanel/MemberMenu") as MenuButton).get_popup()
	menu.about_to_popup.emit()
	for index in menu.item_count:
		if menu.get_item_text(index) == "Export character":
			menu.id_pressed.emit(menu.get_item_id(index))
	await settle()
	await press("PartyPanel/Pool")
	var pool: Window = current_scene.get_node("PoolModal")
	var list: ItemList = pool.get_node("List")
	var portrait: TextureRect = pool.get_node("Portrait")
	for index in [0, list.item_count - 1]:
		list.select(index)
		list.item_selected.emit(index)
		await settle()
		var saved: bool = index > 0
		require(pool.get_node("Add").text == ("Import character" if saved else "Add to party"),
			"The pool's last entry is the saved Fighter")
		require(BADGE.marks(root, BADGE.picture_in(shown_at(pool, portrait), portrait.texture)) == saved,
			"In the Character Pool only the saved Fighter has the badge")
	await press("PoolModal/Close")

func root_focus() -> Control:
	return root.gui_get_focus_owner()

func sheet_focus() -> Control:
	return sheet().gui_get_focus_owner()

func check_roster() -> void:
	require_button(panel_button(), "The roster's selected member")
	require_button(roster_button(), "The member's roster row")
	var list: ItemList = current_scene.get_node("PartyPanel/Roster")
	require(Rect2(Vector2.ZERO, list.size).encloses(roster_button().get_rect()),
		"The row's Level up stands inside the roster")
	await check_escape(panel_button(), "Level up under the roster", root_focus)
	await check_escape(roster_button(), "Level up in the roster row", root_focus)

# The town's welcome holds the party where it is, so no Level up shows until
# it ends.
func explore() -> void:
	await press("PartyPanel/ActionRow2/Explore")
	require(town().is_visible_in_tree(), "Begin Adventuring opens the town")
	require(not row_button().visible, "No Level up during the town's welcome")
	# The welcome's script moves on a sixtieth of a second each frame: five minutes.
	var give_up := Engine.get_process_frames() + 5 * 60 * 60
	while not row_button().visible and Engine.get_process_frames() < give_up:
		var next: Button = town().get_node("%Continue")
		if next.is_visible_in_tree() and not next.disabled:
			next.pressed.emit()
		await settle(4)
	require_button(row_button(), "The exploration party row, once the welcome ends,")

func open_sheet() -> void:
	row().grab_focus(); await settle()
	row().emit_signal("opened"); await settle()
	require(sheet().visible and sheet().get_node("Text").visible, "The member's text sheet opens")

# A card's badge is part of its portrait: a click on it opens the record. The
# record's own portrait has it too, and a click there opens the portraits.
func check_town_badges() -> void:
	require(BADGE.marks_card(root, row()), "The Fighter's exploration card has the badge")
	var wizard: Button = town().get_node("%PartyList/Rows/Member1")
	require(not BADGE.marks_card(root, wizard), "The Wizard's exploration card has none")
	var badge_corner: Vector2 = row().get_global_rect().position + row().portrait_rect().position + Vector2(18, 18)
	await click(badge_corner)
	require(sheet().visible, "A click on the card's badge opens the record")
	var text: RichTextLabel = sheet().get_node("Text")
	var badges := BADGE.found(root, shown_at(sheet(), text))
	require(badges.size() == 1, "The record's portrait has the badge: " + str(badges))
	await click(Vector2(badges[0]))
	var picker: Control = current_scene.get_node("PortraitPreview")
	require(picker.visible and not sheet().visible, "A click on the record's badge opens the portraits")
	await press("Back")
	require(sheet().visible and BADGE.found(root, shown_at(sheet(), text)).size() == 1,
		"The record comes back with its badge")
	await press("TownSheet/Close")
	wizard.emit_signal("opened"); await settle()
	require(sheet().visible and BADGE.found(root, shown_at(sheet(), text)).is_empty(), "The Wizard's record has none")
	await press("TownSheet/Close")

func check_town() -> void:
	await check_escape(row_button(), "Level up in the exploration party row", root_focus)
	await open_sheet()
	require_button(sheet_button(), "The member's sheet")
	sheet_button().grab_focus(); await settle()
	await tap(KEY_ENTER)
	require(level_up().visible and not sheet().visible, "The sheet's Level up gives way to the level-up window")
	await tap(KEY_ESCAPE)
	require(not level_up().visible and sheet().visible, "Escape returns to the sheet")
	require(sheet_focus() == sheet_button(), "The keyboard returns to the sheet's Level up")
	await tap(KEY_ESCAPE)
	require(not sheet().visible and root_focus() == row(), "Escape then closes the sheet, back to the member's row")

# The fighter's level-4 entitlement: a weapon mastery and two ability points.
# The experience for level 5 then keeps every button and the badge.
func confirm_level_four() -> void:
	await open_sheet()
	sheet_button().grab_focus(); await settle()
	await tap(KEY_ENTER)
	var mastery: OptionButton = level_up().get_node("AdvancementTraining")
	mastery.select(1); mastery.item_selected.emit(1)
	for ability in range(6):
		var points: OptionButton = level_up().get_node("Ability" + str(ability))
		var chosen := 1 if ability in [2, 3] else 0
		points.select(chosen); points.item_selected.emit(chosen)
	await settle()
	var confirm: Button = level_up().get_node("Confirm")
	require(not confirm.disabled, "The level's choices are complete")
	confirm.grab_focus(); await settle()
	await tap(KEY_ENTER)
	require(not level_up().visible and sheet().visible, "Confirm applies the level and returns to the sheet")
	require((sheet().get_node("Text") as RichTextLabel).get_parsed_text().contains("Level 4"),
		"The sheet shows level 4")
	require(sheet_button().visible and BADGE.found(root, shown_at(sheet(), sheet().get_node("Text"))).size() == 1,
		"With the XP for level 5 the sheet keeps Level up and the badge")
	await tap(KEY_ESCAPE)
	require(row_button().visible and BADGE.marks_card(root, row()), "So does the party row")

# Level 5 asks for no choice, and is the last the experience reaches.
func confirm_level_five() -> void:
	await open_sheet()
	sheet_button().grab_focus(); await settle()
	await tap(KEY_ENTER)
	await press("LevelUp/Confirm")
	require(not level_up().visible and sheet().visible, "Confirm returns to the sheet again")
	require((sheet().get_node("Text") as RichTextLabel).get_parsed_text().contains("Level 5"),
		"The sheet shows level 5")
	require(not sheet_button().visible and BADGE.found(root, shown_at(sheet(), sheet().get_node("Text"))).is_empty(),
		"Without the XP for level 6 the sheet has neither Level up nor the badge")
	require(sheet_focus() == sheet().get_node("Close"), "The keyboard goes to Close once Level up is gone")
	await tap(KEY_ESCAPE)
	require(not row_button().visible and not BADGE.marks_card(root, row()), "Nor has the party row")

func check_roster_after() -> void:
	await press("ReturnParty")
	require(level_text().contains("Level 5"), "The roster shows level 5")
	require(not panel_button().visible and not roster_button().visible
		and not BADGE.marks_card(root, roster_card(1)), "Nor has the roster")

func run_checks() -> void:
	require(not fixture.is_empty(), "Fixture required")
	var slot := ProjectSettings.globalize_path("user://saves/" + SLOT.to_utf8_buffer().hex_encode() + ".ogs")
	DirAccess.make_dir_recursive_absolute(slot.get_base_dir())
	for suffix in ["", ".bak"]:
		originals[slot + suffix] = FileAccess.get_file_as_bytes(slot + suffix) if FileAccess.file_exists(slot + suffix) else null
	var file := FileAccess.open(slot, FileAccess.WRITE); file.store_buffer(FileAccess.get_file_as_bytes(fixture)); file.close()
	TranslationServer.set_locale("en")
	change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
	await press("Party"); await load_fixture_slot(SLOT); await settle()
	require(level_text().contains("Level 3") and level_text().contains("Ready to level up"),
		"The fixture's Fighter is ready for level 4")
	var display := root.get_node("DisplayLayout")
	for percent in [100, 200]:
		require(display.set_text_size(percent), "Set the text size")
		await settle()
		await check_roster_badges("Party screen at %d%% text" % percent)
	display.set_text_size(100)
	await settle()
	await check_pool_badge()
	await check_roster()
	await explore()
	await check_town_badges()
	await check_town()
	await confirm_level_four()
	await confirm_level_five()
	await check_roster_after()
	restore_files()
	print("Level up buttons passed")
	quit(0)
