extends "save_fixture.gd"

# The character pool's sheet under the original rules (issue 862). A pool
# character is in no party, so its sheet is built from its own data: nothing
# readied, its own money, no party funds. It shows on the shared sheet
# (character_sheet.tscn) beside the list, with both combat poses under the
# list and Add to party and Close under the sheet; in a narrow window with
# large text the list goes above the sheet. Escape and Close return the
# keyboard to Character Pool. The SRD's pool keeps its text sheet and places.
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

func pool() -> Window:
	return current_scene.get_node("PoolModal")

func page() -> Control:
	return pool().get_node("Sheet")

func opener() -> Button:
	return current_scene.get_node("PartyPanel/Pool")

func open() -> void:
	opener().grab_focus()
	await press("PartyPanel/Pool")
	require(pool().visible, "Character Pool opens the pool")

func pick(index: int) -> String:
	var list: ItemList = pool().get_node("List")
	list.select(index); list.item_selected.emit(index); await settle(12)
	return page().sheet_text()

func resize(width: int, height: int, percent := 100) -> void:
	root.size = Vector2i(width, height)
	require(root.get_node("DisplayLayout").set_text_size(percent), "The text size is set")
	await settle(16)

# Everything the pool shows is inside the window and clear of the rest, the
# sheet in one scroll area that never scrolls sideways.
func check_frame(label: String) -> void:
	var window := Rect2(Vector2.ZERO, pool().size)
	var placed: Array[Control] = []
	for control_name in ["Title", "List", "Ready", "Action", "Sheet", "Status", "Add", "Close"]:
		var control: Control = pool().get_node(control_name)
		require(control.visible and window.encloses(control.get_rect()), label + ": " + control_name + " is inside the window: " + str(control.get_rect()))
		require(control.size.x + 0.5 >= control.get_combined_minimum_size().x and control.size.y + 0.5 >= control.get_combined_minimum_size().y,
			label + ": " + control_name + " has room for its content")
		for other in placed:
			require(not other.get_rect().intersects(control.get_rect()), label + ": " + control_name + " overlaps " + other.name)
		placed.append(control)
	require(not pool().get_node("Text").visible and not pool().get_node("Portrait").visible,
		label + ": the character sheet replaces the text sheet and the portrait beside it")
	for label_name in ["Title", "Status"]:
		var text: Label = pool().get_node(label_name)
		require(text.get_line_count() <= text.get_visible_line_count(), label + ": " + label_name + " shows every line")
	for action_name in ["Add", "Close"]:
		require((pool().get_node(action_name) as Control).position.y >= page().get_rect().end.y, label + ": " + action_name + " is under the sheet")
	var scroll: ScrollContainer = page().get_node("%Scroll")
	# A pool character carries nothing, so the inventory's own scroll area stays hidden.
	var scrolls := page().find_children("*", "ScrollContainer", true, false).filter(
		func(area: ScrollContainer): return area.is_visible_in_tree())
	require(scrolls.size() == 1 and not page().inventory_pinned() and not scroll.get_h_scroll_bar().visible
		and page().get_node("%Body").get_combined_minimum_size().x <= scroll.size.x + 1, label + ": one scroll area that never scrolls sideways")
	for text: Label in page().find_children("*", "Label", true, false):
		require(text.get_global_rect().end.x <= scroll.get_global_rect().end.x + 1, label + ": a label runs past the sheet: " + text.text)
		require(text.autowrap_mode == TextServer.AUTOWRAP_OFF or text.autowrap_mode == TextServer.AUTOWRAP_WORD,
			label + ": a number could split: " + text.text)
	var list: ItemList = pool().get_node("List")
	var chosen := list.get_item_rect(list.get_selected_items()[0])
	chosen.position.y -= list.get_v_scroll_bar().value
	require(chosen.position.y >= -1 and chosen.end.y <= list.size.y + 1, label + ": the chosen character stays in view in the list")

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

	# The SRD's pool is as it was: text beside the portrait, in the scene's places.
	await open()
	require(pool().size.x <= 1000 and (pool().get_node("Portrait") as Control).position == Vector2(300, 64)
		and (pool().get_node("Ready") as Control).position == Vector2(300, 270), "The SRD's pool keeps the scene's places")
	require(pool().get_node("Text").visible and pool().get_node("Portrait").visible and not page().visible
		and (pool().get_node("Text") as RichTextLabel).get_parsed_text().contains("Saving throw"), "The SRD's pool shows its text sheet")
	await tap(KEY_ESCAPE)
	require(not pool().visible, "Escape closes the pool")

	# The loaded game plays Pool of Radiance under the original rules.
	await press("PartyPanel/Load"); await open_slot(SLOT)
	await settle(20)
	var roster: ItemList = current_scene.get_node("PartyPanel/Roster")
	require(roster.item_count == 2, "The fixture's party is loaded")
	await open()
	var list: ItemList = pool().get_node("List")
	require(list.item_count > 0 and pool().gui_get_focus_owner() == list, "The pool lists its characters and its list takes the keyboard")
	var multiclass := -1
	var fighter := -1
	for index in list.item_count:
		if multiclass < 0 and list.get_item_text(index).count(" / ") == 3: multiclass = index
		if fighter < 0 and list.get_item_text(index).begins_with("Fighter / "): fighter = index
	require(multiclass >= 0 and fighter >= 0, "The pool has a fighter and a character of three classes")

	# A character of three classes: its own name, sections and money, with
	# nothing readied and nothing of the party's.
	var sheet: String = await pick(multiclass)
	var character_name: String = list.get_item_text(multiclass).get_slice(" / ", 3)
	require(sheet.begins_with(character_name + "\n"), "The sheet is headed by the chosen character's name: " + character_name + "\n" + sheet)
	for shown in ["Hit points ", "Armor Class ", "THAC0 ", "Movement ", "Money ", "Advancement", "0 XP per class", "Ability scores",
			"Strength ", "Charisma ", "Saving throws", "Paralysis, poison or death ", "Spells ", "Combat", "No armor", "No shield",
			"THAC0 Unarmed", "Target AC 10 9 8", "Unarmed Readied", "spells"]:
		require(sheet.contains("\n" + shown) or sheet.contains(shown), "A pool character's sheet shows " + shown + ":\n" + sheet)
	for other in ["Party funds", "Mira", "Carried", "Inventory", "Training"]:
		require(not sheet.contains(other), "A pool character's sheet has nothing of the party's: " + other + "\n" + sheet)
	var identity: Control = page().get_node("%Body").find_child("Identity", true, false)
	require(identity.find_child("Portrait", true, false) != null and identity.find_child("CombatIcon", true, false) != null,
		"The sheet shows the character's portrait and combat icon")
	require((pool().get_node("Ready") as TextureRect).texture != null and (pool().get_node("Action") as TextureRect).texture != null,
		"The pool keeps both combat poses")
	check_frame("1920 x 1080")
	require((pool().get_node("Sheet") as Control).position.x >= (pool().get_node("List") as Control).get_rect().end.x,
		"At 1920 x 1080 the sheet is beside the list")
	var abilities: Control = page().get_node("%Body").find_child("Abilities", true, false)
	var saves: Control = page().get_node("%Body").find_child("SavingThrows", true, false)
	require(absf(abilities.global_position.y - saves.global_position.y) <= 1, "At 1920 x 1080 the saving throws sit beside the ability scores")

	# Another character: every section is that character's.
	var single: String = await pick(fighter)
	require(single.begins_with(list.get_item_text(fighter).get_slice(" / ", 1) + "\n") and not single.contains(character_name)
		and not single.contains("spells") and not single.contains("per class"), "A fighter's sheet keeps nothing of the last character:\n" + single)

	# The keyboard: the arrows choose in the list; from a button they scroll
	# the sheet to its last row.
	await tap(KEY_DOWN)
	require(list.get_selected_items()[0] == fighter + 1 and page().sheet_text().begins_with(list.get_item_text(fighter + 1).get_slice(" / ", 1)),
		"Down in the list shows the next character")
	await pick(multiclass)
	(pool().get_node("Close") as Control).grab_focus(); await settle()
	var scroll: ScrollContainer = page().get_node("%Scroll")
	await tap(KEY_END)
	var body: Control = page().get_node("%Body")
	require(scroll.get_v_scroll_bar().value > 0 and (body.get_child(body.get_child_count() - 1) as Control).get_global_rect().end.y
		<= scroll.get_global_rect().end.y + 1, "End, from a button, shows the sheet's last row")
	await tap(KEY_HOME)

	# This short sheet cannot scroll all the way to the Combat heading.
	# Put the viewport halfway down the identity block and track that point.
	var before: Control = body.find_child("Identity", true, false)
	scroll.scroll_vertical = roundi(before.size.y / 2)
	await settle()
	require(absf(scroll.scroll_vertical - before.size.y / 2) <= 1, "Start halfway through Identity")
	root.size = Vector2i(1720, 1000)
	await settle()
	await settle()
	var after: Control = body.find_child("Identity", true, false)
	require(absf(scroll.scroll_vertical - after.size.y / 2) <= 2,
		"Resizing keeps the same place within Identity")
	root.size = Vector2i(1920, 1080)
	await settle()
	await settle()
	scroll.scroll_vertical = 0
	await settle()

	# The other sizes; at 200% in the small window the list goes above the sheet.
	await resize(1600, 1000)
	check_frame("1600 x 1000")
	await resize(1120, 800)
	check_frame("1120 x 800")
	require((pool().get_node("Sheet") as Control).position.x >= (pool().get_node("List") as Control).get_rect().end.x,
		"At 1120 x 800 the sheet is still beside the list")
	await resize(1120, 800, 200)
	check_frame("1120 x 800 at 200%")
	require((pool().get_node("Sheet") as Control).position.y >= (pool().get_node("List") as Control).get_rect().end.y,
		"At 1120 x 800 and 200% the list is above the sheet")
	var large: String = page().sheet_text()
	require(large.begins_with(character_name + "\n") and large.count("Roll to hit") == 2, "At 200% the attack chart splits and nothing is lost:\n" + large)
	await resize(1920, 1080)
	require(page().sheet_text() == sheet, "Back at 1920 x 1080 the sheet reads as it did")

	# Add to party and Close work as before; Close and Escape return the
	# keyboard to Character Pool.
	var add: Button = pool().get_node("Add")
	require(not add.disabled, "A pool character can be added")
	add.pressed.emit(); await settle()
	require(roster.item_count == 3 and roster.get_item_text(2).contains(character_name) and add.disabled
		and (pool().get_node("Status") as Label).text.begins_with("Already added"), "Add to party adds the character once")
	pool().get_node("Close").pressed.emit(); await settle()
	require(not pool().visible and root.gui_get_focus_owner() == opener(), "Close returns the keyboard to Character Pool")
	var joined: String = current_scene.get_node("PartyPanel/CharacterSheet").sheet_text()
	require(roster.is_selected(2) and not joined.begins_with(character_name + "\n") and joined.contains("Party funds"),
		"The added member is highlighted and the adjacent sheet shows the party record:\n" + joined)
	await open()
	await tap(KEY_ESCAPE)
	require(not pool().visible and root.gui_get_focus_owner() == opener(), "Escape closes the pool and returns the keyboard to Character Pool")

	restore_files()
	print("Sheet view passed: pool")
	quit(0)
