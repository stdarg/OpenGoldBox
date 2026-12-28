extends SceneTree

# Making a character under the original rules on the real creation screen, as
# a player clicks it: the original's pages in its order, a class its race
# allows, an alignment its class allows, the roll kept or rolled again, and the
# sheet with the original's numbers. Run with --original-rules.

var captures := ""

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--capture-to="):
			captures = arg.trim_prefix("--capture-to=")
	call_deferred("run_checks")

# Saves the screen when run by hand with --capture-to=<folder>.
func capture(name: String) -> void:
	if captures.is_empty(): return
	DirAccess.make_dir_recursive_absolute(captures)
	await RenderingServer.frame_post_draw
	require(root.get_texture().get_image().save_png(captures.path_join(name + ".png")) == OK, "Cannot save screenshot")

func require(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		quit(1)
		assert(condition, message)

func settle() -> void:
	for frame in range(6):
		await process_frame

func press(path: String) -> void:
	var button: Button = current_scene.get_node(path)
	require(button.visible and not button.disabled, "Unavailable control: " + path)
	button.pressed.emit()
	await settle()

func item(text: String) -> int:
	var list: ItemList = current_scene.get_node("Choices")
	for i in range(list.item_count):
		if list.get_item_text(i) == text:
			return i
	return -1

func choose(text: String) -> void:
	var list: ItemList = current_scene.get_node("Choices")
	var found := item(text)
	require(found >= 0 and not list.is_item_disabled(found), "Missing choice: " + text)
	list.select(found)
	list.item_selected.emit(found)
	await settle()

# The sheet's "AC <n>" or "Armor Class <n>", or "" when it shows none.
func armor_class(sheet: String) -> String:
	var found := RegEx.create_from_string("\\b(?:AC|Armor Class) (-?\\d+)").search(sheet)
	return "" if found == null else found.get_string(1)

func page_title() -> String:
	return current_scene.get_node("PageTitle").text

func canvas_page() -> Rect2:
	return current_scene.get_node("CreationCanvas")._page()

# The stacked page (used at 1600 wide and narrower) places this art in its own
# row, inside the page's panel, where the canvas draws it.
func require_placed_in_page(bounds: String) -> void:
	var control: Control = current_scene.get_node(bounds)
	require(control.visible and control.has_meta("scrollable_form_field") and canvas_page().encloses(control.get_rect()),
		"The stacked page places " + bounds + " inside its panel: " + str(control.get_rect()) + " in " + str(canvas_page()))

# At 1120 wide the page stacks its rows. Its panel encloses the title and
# instruction. The original D&D games show no portrait beside the races.
func check_stacked_panel() -> void:
	for text in ["PageTitle", "Instructions"]:
		require(canvas_page().encloses(current_scene.get_node(text).get_rect()),
			"The stacked page's panel encloses its " + text)
	require(not current_scene.get_node("RacePortraitBounds").visible, "No race portrait under the original rules")

# The character's identity stays in the visible progress column.
func check_identity(character_name: String, identity: String) -> void:
	var steps = current_scene.get_node("StepList")
	var title: Control = current_scene.get_node("PageTitle")
	require(steps._name.text == character_name and steps._identity.text == identity,
		"The step list names the character: %s / %s" % [steps._name.text, steps._identity.text])
	require(steps.get_global_rect().end.x < title.get_global_rect().position.x,
		"Wizard progress stays to the left of the form")

# At 1120 wide the title stays as much bigger than the instruction as at
# 1920 x 1080 (25 and 16 px), and the instruction is not under 16 px.
func check_stacked_text_sizes() -> void:
	var title_size: int = current_scene.get_node("PageTitle").get_theme_font_size("font_size")
	var instruction_size: int = current_scene.get_node("Instructions").get_theme_font_size("font_size")
	var scale := root.get_final_transform().get_scale().x
	require(absf(float(title_size) / instruction_size - 25.0 / 16.0) < 0.05 and instruction_size * scale >= 15.5,
		"Text keeps its ratios at 1120 wide: title %d, instruction %d at scale %.3f" % [title_size, instruction_size, scale])

# Below 1920 x 1080 text, rich text included, draws with a distance-field copy
# of the default font, so the scaled-down canvas opens no gaps inside words;
# at 1920 x 1080 it keeps the default font. The theme's bold text always keeps
# the default font, as emboldened distance fields show holes.
func check_distance_field_text() -> void:
	var title: Control = current_scene.get_node("PageTitle")
	var description: Control = current_scene.get_node("Description")
	var bold := title.get_theme_font("font", "CreationStepsTitle") as FontVariation
	for font: Font in [title.get_theme_font("font"), description.get_theme_font("bold_font")]:
		require(font is FontFile and (font as FontFile).multichannel_signed_distance_field,
			"Text draws as distance fields at 1120 wide: " + str(font))
	require(bold.base_font == null, "Bold text keeps the default font at 1120 wide")
	# Without the symbol fallback, each arrow asks the system for a font.
	require((title.get_theme_font("font") as FontFile).get_fallbacks() == ThemeDB.fallback_font.get_fallbacks()
		and not ThemeDB.fallback_font.get_fallbacks().is_empty(), "Distance field text keeps the symbol fallback")
	root.size = Vector2i(1920, 1080)
	await settle()
	require(title.get_theme_font("font") == ThemeDB.fallback_font and description.get_theme_font("bold_font") == ThemeDB.fallback_font
		and not ThemeDB.fallback_font.multichannel_signed_distance_field, "Text keeps the default font at 1920 x 1080")
	root.size = Vector2i(1120, 800)
	await settle()

# The character sheet (issue 862): the sections in their order, each ability
# with only the effects the game applies and none of the paper sheet's other
# columns, the five saving throws by meaning, and the attack chart. Wide, the
# sections pair up beside each other and the sheet scrolls, by keyboard too,
# in the one scroll area it has; at 1120 x 800 and 200% text it stacks, fits
# the page's width, wraps no number, and the page scrolls as a whole.
func check_character_sheet(page: Control) -> void:
	var sheet: String = page.sheet_text()
	var lines := sheet.split("\n")
	var at := 0
	for shown in ["Tordek", "Dwarf · Male · Age ", "Hit points ", "Armor Class ", "THAC0 ", "Movement ", "Money ",
			"Advancement", "Fighter 1 ", "Thief 1 ", "Ability scores", "Strength ", "Dexterity ", "Constitution ",
			"Intelligence ", "Wisdom ", "Charisma ", "Saving throws", "Paralysis, poison or death ", "Rod, staff or wand ",
			"Petrification or polymorph ", "Breath weapon ", "Spells ", "Combat", "No armor 10 ", "No shield", "THAC0 Unarmed",
			"Base 20 ", "Target AC 10 9 8 7 6 5 4 3 2 1 0 -1 -2 -3 -4 -5 -6 -7 -8 -9 -10", "Roll to hit ",
			"Unarmed Readied 1 ", "Thief skills", "Pick pockets ", "Read languages "]:
		while at < lines.size() and not lines[at].begins_with(shown):
			at += 1
		require(at < lines.size(), "The sheet shows, in order, " + shown + ":\n" + sheet)
	for excluded in ["henchmen", "Loyalty", "Magic defense", "System shock", "Resurrection", "Bend bars", "Open doors",
			"languages:", "Chance to know", "Spell failure", "Training", "Homeland", "Height", "Weight allowance"]:
		require(not sheet.contains(excluded), "The sheet leaves out the paper sheet's " + excluded + ":\n" + sheet)
	# The draft's own data: its starting experience, and no party's funds.
	require(sheet.contains("0 XP per class") and not sheet.contains("Party funds"), "The draft shows its own experience and money:\n" + sheet)
	# Wide, the sections pair up and the sheet has its own portrait.
	root.size = Vector2i(1920, 1080)
	await settle()
	await settle()
	var body: Control = page.get_node("Sheet/%Body")
	var abilities: Control = body.find_child("Abilities", true, false)
	var saves: Control = body.find_child("SavingThrows", true, false)
	require(is_equal_approx(abilities.global_position.y, saves.global_position.y)
		and saves.global_position.x > abilities.get_global_rect().end.x - 1, "Wide, the saving throws sit beside the ability scores")
	var portrait: Control = body.find_child("Portrait", true, false)
	var icon: Control = body.find_child("CombatIcon", true, false)
	require(portrait != null and icon != null and icon.get_global_rect().end.x <= portrait.global_position.x,
		"The sheet shows the portrait with the combat icon at its left")
	require(not current_scene.get_node("PortraitPreview").visible, "The page shows no second portrait")
	var scroll: ScrollContainer = page.get_node("Sheet/%Scroll")
	var bar := scroll.get_v_scroll_bar()
	var form_bar: VScrollBar = current_scene.get_node("LargeTextForm/FormScrollBar")
	require(bar.visible and not form_bar.visible and not scroll.get_h_scroll_bar().visible,
		"The wide sheet has one scroll bar, its own")
	require(body.get_combined_minimum_size().x <= scroll.size.x, "The wide sheet never scrolls sideways")
	current_scene.get_node("AddParty").grab_focus()
	var bottom: float = bar.max_value - bar.page
	for step in [[KEY_DOWN, 1.0, bottom], [KEY_HOME, 0.0, 0.0], [KEY_PAGEDOWN, 1.0, bottom], [KEY_END, bottom, bottom],
			[KEY_PAGEUP, 0.0, bottom - 1.0], [KEY_UP, 0.0, bottom - 1.0], [KEY_HOME, 0.0, 0.0]]:
		await tap(step[0])
		require(bar.value >= step[1] and bar.value <= step[2] and current_scene.get_node("AddParty").has_focus(),
			"%s scrolls the wide sheet: at %d of %d" % [OS.get_keycode_string(step[0]), bar.value, bottom])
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

	await capture("sheet-wide")
	# Stacked at 200% text, the sheet fits the window's width and shows every
	# row; the page scrolls as a whole, by keyboard too.
	root.size = Vector2i(1120, 800)
	root.get_node("DisplayLayout").set_text_size(200)
	await settle()
	await settle()
	await settle()
	abilities = body.find_child("Abilities", true, false)
	saves = body.find_child("SavingThrows", true, false)
	require(saves.global_position.y >= abilities.get_global_rect().end.y, "Stacked, the saving throws follow the ability scores")
	var area: Rect2 = page.get_global_rect()
	require(area.end.x <= current_scene.get_node("PageBounds").get_global_rect().end.x + 1, "The stacked sheet fits the page's width")
	for label: Label in page.find_children("*", "Label", true, false):
		if label.is_visible_in_tree():
			require(label.get_global_rect().end.x <= area.end.x + 1, "A label runs past the stacked sheet: " + label.text)
			# A name or a note wraps between its words; nothing splits inside a number.
			require(label.autowrap_mode == TextServer.AUTOWRAP_OFF or label.autowrap_mode == TextServer.AUTOWRAP_WORD,
				"A number could split: " + label.text)
	require(page.sheet_text().count("Target AC") == 2, "At 200% the attack chart splits in two with its labels repeated:\n" + page.sheet_text())
	require(scroll.vertical_scroll_mode == ScrollContainer.SCROLL_MODE_DISABLED and not bar.visible
		and scroll.size.y >= body.get_combined_minimum_size().y,
		"The stacked sheet shows every row instead of scrolling in a box: %d of %d" % [scroll.size.y, body.get_combined_minimum_size().y])
	require(form_bar.visible, "The stacked page scrolls")
	form_bar.grab_focus()
	var top: float = form_bar.value
	for step in [KEY_DOWN, KEY_PAGEDOWN]:
		await tap(step)
		require(form_bar.value > top and form_bar.has_focus(), "%s scrolls the stacked page and keeps focus on its bar" % OS.get_keycode_string(step))
		top = form_bar.value
	await capture("sheet-stacked-200")
	root.get_node("DisplayLayout").set_text_size(100)
	await settle()

# The Alignment step at 1920 x 1080: the list is just large enough for every
# alignment, the same for every class, and the rest of the page says what the
# highlighted alignment means and how alignment affects play in this game.
func check_alignment_step() -> void:
	root.size = Vector2i(1920, 1080)
	await settle()
	var list: ItemList = current_scene.get_node("Choices")
	var text: RichTextLabel = current_scene.get_node("Description")
	var box := list.get_global_rect()
	require(list.item_count == 9 and not list.get_v_scroll_bar().visible, "All nine alignments show without scrolling")
	for i in list.item_count:
		require(Rect2(Vector2.ZERO, list.size).encloses(list.get_item_rect(i)), "The list cuts off " + list.get_item_text(i))
	require(box.size.x < 400 and box.size.y < 500, "The list of alignments is a small box: %s" % box.size)
	require(list.get_item_rect(8).end.y > list.size.y - 24, "The list is no taller than its rows: %s" % box.size)
	var page: Rect2 = current_scene.get_node("PageBounds").get_global_rect()
	var words := text.get_global_rect()
	require(words.position.x >= box.end.x and page.encloses(words) and words.size.y > box.size.y,
		"The text fills the page beside the list: %s" % words)
	require(text.get_parsed_text().contains("How alignment affects play in Pool of Radiance, original rules")
		and text.get_parsed_text().contains("Alignment has no other effect in this game."), "The page says how alignment affects play: " + text.get_parsed_text())
	await choose("Chaotic Neutral")
	var chaotic := text.get_parsed_text()
	require(chaotic.contains("A chaotic neutral character") and chaotic.contains("never hinder a neutral character")
		and chaotic.contains("a Fighter/Thief can be Lawful Neutral"), "The text is the highlighted alignment's: " + chaotic)
	await choose("Lawful Evil")
	var evil := text.get_parsed_text()
	require(evil != chaotic and evil.contains("A lawful evil character") and evil.contains("under Protection from Evil"),
		"The text changes with the highlighted alignment: " + evil)
	require(not text.get_v_scroll_bar().visible or text.scroll_active, "Text that does not fit scrolls")
	await press("Back")
	await choose("Fighter")
	await press("Next")
	require(list.get_global_rect() == box, "A fighter's list is the size of a fighter/thief's: %s, %s" % [list.get_global_rect(), box])
	require(not list.is_item_disabled(item("Lawful Good")), "A fighter may be lawful good")
	await press("Back")
	await choose("Fighter/Thief")
	await press("Next")
	# Stacked, the list is still as tall as its rows and the text follows it.
	root.size = Vector2i(1120, 800)
	await settle()
	await settle()
	require(not list.get_v_scroll_bar().visible and text.position.y >= list.position.y + list.size.y,
		"Stacked, the text follows a list that does not scroll")
	require(text.size.y + 1 >= text.get_content_height(), "Stacked, the page scrolls, not the text")


func tap(key: Key) -> void:
	for pressed in [true, false]:
		var event := InputEventKey.new()
		event.keycode = key
		event.physical_keycode = key
		event.pressed = pressed
		Input.parse_input_event(event)
		await process_frame
	await settle()

# The forward action and Back stay below the progress, party actions and description.
func check_sidebar_buttons(forward: String) -> void:
	var back: Control = current_scene.get_node("Back")
	var next: Control = current_scene.get_node(forward)
	var steps: Control = current_scene.get_node("StepList")
	var party: Control = current_scene.get_node("Party")
	var restart: Control = current_scene.get_node("Restart")
	var footer: Control = current_scene.get_node("FooterScroll")
	var end: Vector2 = (current_scene as Control).get_viewport_rect().end
	require(party.position.y >= steps.get_rect().end.y and restart.position.y >= party.get_rect().end.y
		and footer.position.y >= restart.get_rect().end.y and back.position.y >= footer.get_rect().end.y,
		"The left margin shows the steps, party actions, description and navigation in order")
	require(next.get_rect().end.x <= steps.get_rect().end.x + 1 and next.get_rect().end.y <= end.y,
		forward + " fits at the bottom of the left margin")
	require(next.size.is_equal_approx(back.size), "Back and " + forward + " have matching sizes")
	require((is_equal_approx(next.position.y, back.position.y) and next.position.x >= back.get_rect().end.x)
		or next.position.y >= back.get_rect().end.y, forward + " follows Back")


func check_status_visible() -> void:
	var status: Label = current_scene.get_node("Status")
	require(not status.text.is_empty() and status.horizontal_alignment == HORIZONTAL_ALIGNMENT_LEFT,
		"The stacked status starts its row")
	root.size = Vector2i(1920, 1080)
	await settle()
	require(not status.text.is_empty() and status.get_rect().end.x <= root.size.x,
		"The status remains readable in the wide layout")
	root.size = Vector2i(1120, 800)
	await settle()


func check_name_tooltip(next: Button) -> void:
	var hover := InputEventMouseMotion.new()
	hover.position = next.get_global_rect().get_center()
	root.push_input(hover, true)
	# The tooltip's delay runs on the game's clock: thirty seconds of its frames.
	var give_up := Engine.get_process_frames() + 30 * 60
	while Engine.get_process_frames() < give_up:
		for label: Label in next.find_children("*", "Label", true, false):
			if label.text == "Enter a character name" and label.is_visible_in_tree():
				return
		await process_frame
	require(false, "Hovering over disabled Next displays the missing-name tooltip")


func type_name(editor: LineEdit) -> void:
	var next: Button = current_scene.get_node("Next")
	require(next.disabled and next.tooltip_text == "Enter a character name"
		and editor.theme_type_variation == &"RequiredLineEdit", "Explain the required name")
	await check_name_tooltip(next)
	editor.grab_focus()
	var expected := ""
	for character in "Robert":
		var key := InputEventKey.new()
		key.keycode = OS.find_keycode_from_string(character.to_upper())
		key.unicode = character.unicode_at(0)
		key.pressed = true
		root.push_input(key, true)
		key.pressed = false
		root.push_input(key, true)
		await settle()
		expected += character
		require(editor.text == expected and editor.caret_column == expected.length(),
			"Name entry keeps the typed order and caret: " + editor.text)
	require(next.tooltip_text.is_empty() and editor.theme_type_variation != &"RequiredLineEdit",
		"Clear the required-name feedback after entering a name")
	await tap(KEY_LEFT)
	await tap(KEY_BACKSPACE)
	require(editor.text == "Robet", "Editing inside a name keeps normal caret behavior")

# In French, the effects' Modifier heading ("Modificateur") and an aside such
# as "(lb)" are never narrower than their longest word, so no word breaks.
func check_whole_words(page: Node, path: String) -> void:
	TranslationServer.set_locale("fr")
	for attempt in 300:
		await press(str(current_scene.get_path_to(page._buttons.Roll)))
		if page._data.effects.any(func(effect: Array) -> bool: return str(effect[1]).ends_with(")")):
			break
	require(page._whole_words.size() >= 2 and page._whole_words[0].text == "Modificateur",
		"French effects with an aside: " + str(page._data.effects))
	for label: Label in page._whole_words:
		var font := label.get_theme_font("font")
		var font_size := label.get_theme_font_size("font_size")
		for word in label.text.split(" ", false):
			require(label.get_combined_minimum_size().x + 1 >= font.get_string_size(word, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x,
				"The column keeps room for '%s': at least %d px" % [word, label.get_combined_minimum_size().x])
	TranslationServer.set_locale("en")
	await press(str(current_scene.get_path_to(page._buttons.Roll)))
func palette(key: String) -> Color:
	return current_scene.get_theme_color(key, "OpenGoldPalette")

# A modifier is yellow when it helps the character and red when it hurts,
# signed either way; no change stays plain (#822, UI style guide 6.2).
func require_tint(label: Label, benefit: int, what: String) -> void:
	if benefit == 0:
		require(not label.has_theme_color_override("font_color"), what + " is plain")
	else:
		require(label.get_theme_color("font_color") == palette("score_positive" if benefit > 0 else "score_negative"), what + " shows whether it helps")
		require(label.text.begins_with("+") or label.text.begins_with("-"), what + " keeps its sign")

func require_effect_tints(page) -> void:
	for entry in page._data.effects:
		var helps: int = -1 if entry[2].begins_with("-") else 1
		if String(entry[1]).begins_with("Armor Class"):
			helps = -helps
		require(entry[3] == helps, "An effect helps by what it does, not its sign: " + str(entry))
	for label in page.get_node("%Effects").find_children("*", "Label", true, false):
		if label.text.begins_with("+") or (label.text.begins_with("-") and label.text.length() > 1):
			require(label.has_theme_color_override("font_color"), "Every modifier is coloured: " + label.text)

# Lowering a score frees a point, counted beside the budget (#822).
func check_moved_point(page) -> void:
	require_tint(page._rows[0].get_child(2), 1, "A spent point")
	require_effect_tints(page)
	var lowered := -1
	for i in [4, 3, 5]:
		if not page._arrow(i, false).disabled:
			lowered = i
			break
	require(lowered >= 0, "A score can be lowered")
	page._arrow(lowered, false).pressed.emit()
	await settle()
	require(page._data.remaining == "3" and page._data.remaining_of == "of 3 + 1 reclaimed", "A freed point is counted beside the budget: " + page._data.remaining_of)
	require_tint(page._rows[lowered].get_child(2), -1, "A reclaimed point")
	page._arrow(lowered, true).pressed.emit()
	await settle()
	require(page._data.remaining_of == "of 3", "Raising it again uses the freed point")
	require_tint(page._rows[lowered].get_child(2), 0, "No points")

func hit_point_bonus(page) -> int:
	for entry in page._data.effects:
		if entry[1] == "Hit point bonus":
			return int(entry[2])
	return 0

# The budget row sits under the scores, before the effects even when the
# tables stack, and shows the hit points, which follow Constitution (#825).
func check_budget_row(page) -> void:
	page._buttons.Roll.grab_focus()
	await settle()
	var budget: Control = page._budget
	var charisma: Control = page._rows[5].get_parent()
	require(page._hit_points.visible and page._hit_points.get_child(1).text == page._data.hp and page._data.hp.is_valid_int(), "The hit points show beside the budget: " + page._data.hp)
	for percent in [100, 200]:
		root.get_node("DisplayLayout").set_text_size(percent)
		await settle()
		var below := charisma.get_global_rect().end.y
		require(budget.get_global_rect().position.y >= below and budget.get_global_rect().position.y - below < 40, "The budget row follows Charisma at %d%%" % percent)
		require(is_equal_approx(budget.get_global_rect().position.x, page.get_node("%ScoresColumn").get_global_rect().position.x), "The budget row starts under the scores")
		require(page._roll_note.get_global_rect().position.y >= budget.get_global_rect().end.y, "Roll again's note is under its row")
		require(page.get_node("%EffectsPanel").get_global_rect().position.y >= page._roll_note.get_global_rect().end.y or percent == 100, "The effects follow the budget when the tables stack")
	root.get_node("DisplayLayout").set_text_size(100)
	await settle()
	for tries in 400:
		if page._data.rows[2][3] == "15" and not page._arrow(2, true).disabled:
			break
		page._buttons.Roll.pressed.emit()
	require(page._data.rows[2][3] == "15", "No Constitution 15 rolled")
	var hit_points := int(page._data.hp)
	var bonus := hit_point_bonus(page)
	page._arrow(2, true).pressed.emit()
	await settle()
	require(hit_point_bonus(page) != bonus, "Constitution 16 changes the hit point bonus")
	require(int(page._data.hp) - hit_points == hit_point_bonus(page) - bonus and page._hit_points.get_child(1).text == page._data.hp, "The hit points follow Constitution")
	page._arrow(2, false).pressed.emit()
	await settle()

# The engine's errors while it is added, such as a signal connected twice.
class RaisedErrors extends Logger:
	var messages: Array[String] = []

	func _log_error(_function: String, _file: String, _line: int, code: String, rationale: String, _editor_notify: bool, _error_type: int, _script_backtraces: Array[ScriptBacktrace]) -> void:
		messages.append(rationale if not rationale.is_empty() else code)

# On the stacked page at 200% text, adjusting a score pins the budget row and
# that score's effects to the bottom of the window, below the score (#824).
func check_pinned_strip(page) -> void:
	var errors := RaisedErrors.new()
	OS.add_logger(errors)
	root.get_node("DisplayLayout").set_text_size(200)
	await settle()
	var strength: Control = page._rows[0].get_child(3)
	strength.grab_focus()
	await settle()
	var strip: Control = page._pinned
	var window: Rect2 = current_scene.get_global_rect()
	require(strip.visible and strip.is_ancestor_of(page._budget), "Adjusting Strength pins the budget row")
	require(page._budget_place.is_visible_in_tree(), "The placeholder fills the pinned budget row's space")
	require(is_equal_approx(strip.get_global_rect().end.y, window.end.y), "The strip sits at the bottom of the window")
	require(strength.get_global_rect().end.y <= strip.get_global_rect().position.y and strength.get_global_rect().position.y >= window.position.y, "The score being adjusted stays in view above the strip")
	var effects: Array = page._effects_by_ability().get(0, [])
	require(page._pinned_effects.get_parent().visible == not effects.is_empty(), "The strip shows Strength's effects when it has any")
	if not effects.is_empty():
		require(page._pinned_effects.get_child(1).get_meta("ability") == 0, "The strip's effects are Strength's")
	page._buttons.Roll.grab_focus()
	await settle()
	require(strip.visible, "Roll again in the strip keeps it pinned")
	page._buttons.Back.grab_focus()
	await settle()
	require(not strip.visible and page._budget.get_parent() == page.get_node("%ScoresColumn") and page._budget.get_index() == 1, "Leaving the scores puts the budget row back under them")
	require(not page._budget_place.is_visible_in_tree(), "Returning the row leaves no extra space")
	OS.remove_logger(errors)
	# The game's action log watches each button once, however often it moves.
	require(errors.messages.is_empty(), "Moving the budget row raises no engine errors: " + str(errors.messages))
	root.get_node("DisplayLayout").set_text_size(100)
	await settle()

func set_difficulty(value: String) -> void:
	var path := OS.get_environment("OPENGOLD_SETTINGS_FILE")
	var settings := ConfigFile.new()
	settings.load(path)
	settings.set_value("game", "difficulty", value)
	require(settings.save(path) == OK, "Cannot set the difficulty")

# A human fighter on a fresh creation screen, rolled at a difficulty.
func roll_fighter(difficulty: String):
	set_difficulty(difficulty)
	var previous_space: WeakRef = weakref(current_scene.get_node("Attributes")._budget_place)
	change_scene_to_file("res://scenes/character_creation.tscn")
	await settle()
	require(previous_space.get_ref() == null, "Changing scenes frees the old budget placeholder")
	var name: LineEdit = current_scene.get_node("Name")
	name.text = "Rowan"
	name.text_changed.emit(name.text)
	await choose("Human")
	await press("Next")
	await choose("Fighter")
	await press("Next")
	await choose("Lawful Good")
	await press("Next")
	var page = current_scene.get_node("Attributes")
	await press("Attributes/Main/Scroll/Body/Tables/ScoresColumn/Budget/Roll")
	return page

# Send both halves of one click through the viewport before another window
# can move the pointer. Check the value after the page has settled (#936).
func click_arrow(button: Button) -> void:
	var center := root.get_final_transform() * button.get_global_rect().get_center()
	for down in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = down
		event.position = center
		event.global_position = center
		root.push_input(event)
	await settle()

# Hard gives no points: the budget says how to free one (#822).
func check_hard() -> void:
	var page = await roll_fighter("hard")
	require(page._data.remaining == "0" and page._data.remaining_of == "(lower a score to free a point)", "Hard says how to get a point: " + page._data.remaining_of)
	var lowered := -1
	for i in 6:
		require(page._arrow(i, true).disabled, "Nothing to spend on Hard yet")
		# Not Strength: a step down from above 18/70 frees two points, and
		# the roll decides whether the fighter has such Strength.
		if lowered < 0 and i > 0 and not page._arrow(i, false).disabled:
			lowered = i
	require(lowered > 0, "A score other than Strength can be lowered on Hard")
	var before := int(page._data.rows[lowered][3])
	page._rows[lowered].get_child(3).grab_focus()
	await settle()
	await click_arrow(page._arrow(lowered, false))
	require(int(page._data.rows[lowered][3]) == before - 1, "One click lowers the score by one step")
	require(page._data.remaining == "1" and page._data.remaining_of == "of 1 reclaimed", "The freed point can be spent: " + page._data.remaining_of)
	await click_arrow(page._arrow(lowered, true))
	require(int(page._data.rows[lowered][3]) == before and page._data.remaining == "0", "One click restores the score and spends the point")

# Nightmare deducts: raising Strength restores a deduction (#822).
func check_nightmare() -> void:
	var page = await roll_fighter("nightmare")
	require(page._data.remaining == "3" and page._data.remaining_of == "of 3", "Three points to deduct, of three")
	await roll_strength(page, 21, 70)
	page._arrow(0, false).pressed.emit()
	await settle()
	require(page._data.remaining_of == "of 3" and page._data.compare[0][0] == "After restoring 1 point", "Raising a deducted score restores it: " + str(page._data.compare))
	require_tint(page._rows[0].get_child(2), -1, "A deducted point")
	var better: Label = page.get_node("%Details").get_child(0).get_child(0).get_child(1).get_child(0).get_child(4)
	require(better.text == page._data.compare[0][4], "The comparison's damage cell")
	var current_damage := int(page._data.compare[1][4])
	require_tint(better, signi(int(better.text) - current_damage), "A better or worse result than the current one")
	# A step down from above 18/70 counts as two of the three points.
	await roll_strength(page, 71, 100)
	require(page._step_costs[0].visible and page._step_costs[0].text == "Next deduction counts as 2 points", "The row says a deduction from above 18/70 counts as 2: " + page._step_costs[0].text)
	require(page._arrow(0, false).tooltip_text == "Strength · Deduct 2 points", "The arrow's tooltip gives the 2 points: " + page._arrow(0, false).tooltip_text)
	page._arrow(0, false).pressed.emit()
	await settle()
	require(page._data.remaining == "1" and page._data.rows[0][2] == "-2" and page._data.compare[0][0] == "After restoring 2 points", "The step deducts 2 points: " + str(page._data.compare))

# Rolls until Strength is 18 with a percentile from `lowest` to `highest`
# (18/00 is 100).
func roll_strength(page, lowest: int, highest: int) -> void:
	for tries in 6000:
		var strength: String = page._data.rows[0][3]
		var percentile := 100 if strength == "18/00" else int(strength.get_slice("/", 1)) if strength.begins_with("18/") else 0
		if percentile >= lowest and percentile <= highest:
			await settle()
			return
		page._buttons.Roll.pressed.emit()
		# Each roll rebuilds the tables; a frame frees the old ones.
		if tries % 20 == 19: await process_frame
	require(false, "No Strength from 18/%d to 18/%d rolled" % [lowest, highest])

# Roll, Store and Restore lead the budget row, left of the attribute total.
# Store keeps the roll with the points spent on it; Restore brings it back
# after another roll.
func check_store_and_restore() -> void:
	var page = await roll_fighter("normal")
	var roll: Button = page._buttons.Roll
	var store: Button = page._buttons.Store
	var restore: Button = page._buttons.Restore
	root.size = Vector2i(1920, 1080)
	await settle()
	require(store.visible and restore.visible and store.text == "Store" and restore.text == "Restore", "Store and Restore are offered")
	var places: Array[Control] = [roll, store, restore, page._total, page._points, page._hit_points]
	# The row wraps between its parts when the column is narrow, so each part
	# is right of the one before it or on a lower line; the buttons and the
	# attribute total share the first line at 1920 x 1080.
	for i in places.size() - 1:
		var before: Rect2 = places[i].get_global_rect()
		var after: Rect2 = places[i + 1].get_global_rect()
		var same_line := absf(before.get_center().y - after.get_center().y) < 1.0
		require((same_line and before.end.x <= after.position.x) or after.position.y >= before.end.y,
			"The budget row reads Roll again, Store, Restore, then the totals: %s then %s" % [before, after])
		require(same_line or i >= 3, "Roll again, Store and Restore sit left of the attribute total: %s then %s" % [before, after])
	root.size = Vector2i(1120, 800)
	await settle()
	require(not store.disabled and restore.disabled, "A roll can be stored; nothing is stored yet")
	# A step that reaches above 18/70 costs two points, shown before it is taken.
	await roll_strength(page, 51, 70)
	require(page._step_costs[0].visible and page._step_costs[0].text == "Next raise costs 2 points", "The row gives the next raise's cost: " + page._step_costs[0].text)
	require(page._arrow(0, true).tooltip_text == "Strength · Spend 2 points" and page._arrow(1, true).tooltip_text == "Dexterity · Spend 1 point", "The arrows' tooltips give each cost: " + page._arrow(0, true).tooltip_text)
	require(page._data.compare[0][0] == "After spending 2 points" and page._data.compare[0][1] == "1" and page._data.note.contains("above 18/70 costs 2 points"), "The comparison gives the cost: " + str(page._data.compare))
	for i in range(1, 6):
		require(not page._step_costs[i].visible, "Only Strength has a step of two points")
	page._arrow(0, true).pressed.emit()
	await settle()
	require(page._data.remaining == "1" and page._data.rows[0][2] == "+2", "The step spent 2 points: " + page._data.remaining)
	require(page._arrow(0, true).disabled and page._step_costs[0].visible, "With 1 point left the next 2-point step is off, and the row says why")
	await press(str(current_scene.get_path_to(store)))
	require(not restore.disabled, "A stored roll can be restored")
	var stored_rows: Array = page._data.rows.duplicate(true)
	var stored := [page._data.total, page._data.remaining, page._data.remaining_of, page._data.hp]
	await press(str(current_scene.get_path_to(roll)))
	require(page._data.remaining == "3" and page._data.rows != stored_rows and not restore.disabled, "Roll again replaces the roll and keeps the stored one")
	await press(str(current_scene.get_path_to(restore)))
	require(page._data.rows == stored_rows and [page._data.total, page._data.remaining, page._data.remaining_of, page._data.hp] == stored,
		"Restore brings back the scores, points and hit points: " + str(page._data.rows))
	# Another class makes the stored roll invalid.
	await press("Back")
	await press("Back")
	await choose("Cleric")
	await press("Next")
	await press("Next")
	require(page.visible and store.disabled and restore.disabled, "Another class drops the stored roll")
	await press(str(current_scene.get_path_to(roll)))
	require(not store.disabled and restore.disabled, "The new roll can be stored")

# The first page says what the game's rules give the highlighted race: its
# ability modifiers and limits, classes and level limits, saving throws and
# resistances, what it does in a fight, its thief skills, and how age works.
# Stacked, the page scrolls and the text shows every line; wide, the text is
# as wide as the race list and scrolls in its own box.
func check_age_spacing(description: RichTextLabel) -> void:
	var contents := description.get_parsed_text()
	require(contents.contains("\n\nAs in the original, the starting age") and
		contents.contains("Growing older after that changes nothing.\n\nAge"),
		"The Age note has one blank line before and after it: " + contents.substr(contents.find("As in the original") - 32, 235).c_escape())


func check_race_facts() -> void:
	var description: RichTextLabel = current_scene.get_node("Description")
	await choose("Elf")
	# A table cell ends in two spaces.
	var elf := description.get_parsed_text().replace("  ", "")
	for fact in ["Dexterity+1719", "Constitution-1618", "Strength0318/00", "5; 6 with Strength 17; 7 with Strength 18",
			"Magic-UserNo limit", "Sleep and charm magic fails against this race 90 times in 100.",
			"+1 to hit with a long sword, a short sword or a bow.", "Fighter/Magic-User/Thief180"]:
		require(elf.contains(fact), "An elf's page shows: " + fact + "\n" + elf)
	await choose("Half-Elf")
	check_age_spacing(description)
	await choose("Dwarf")
	check_age_spacing(description)
	var dwarf := description.get_parsed_text().replace("  ", "")
	for fact in ["Ability scores", "Constitution+11219", "Charisma-1316", "Strength0818/00",
			"Only a fighter, paladin or ranger rolls a Strength above 18.",
			"Fighter7; 8 with Strength 17; No limit with Strength 18", "ThiefNo limit",
			"This race may be: Fighter, Thief, Fighter/Thief.",
			"Saving throws and resistances", "12 to 13+3+3+3", "18 to 19+5+5+5",
			"+1 to hit orcs, goblins and hobgoblins.", "Ogres, trolls and giants hit this race 4 worse.",
			"Movement is 12 for every race", "this game has no infravision",
			"Thief skills", "Open locks+10%", "Climb walls-10%",
			"Fighter45 to 60", "Fighter/Thief60", "As in the original, the starting age changes the scores once",
			"51 to 150+100000", "Each Haste spell or Potion of Speed", "The days of the adventure do not age the character.",
			"No character dies of old age."]:
		require(dwarf.contains(fact), "A dwarf's page shows: " + fact + "\n" + dwarf)
	require(not dwarf.contains("Sleep and charm") and not dwarf.contains("long sword"), "A dwarf's page shows no elf's benefit")
	require(description.text.contains("[color=#" + description.get_theme_color("score_positive", "OpenGoldPalette").to_html(false) + "]+1[/color]")
		and description.text.contains("[color=#" + description.get_theme_color("score_negative", "OpenGoldPalette").to_html(false) + "]-1[/color]"),
		"A bonus and a penalty take the theme's two score colors")
	require(description.size.y >= description.get_content_height() and not description.get_v_scroll_bar().visible,
		"Stacked, the race's text shows every line: %s of %s" % [description.size.y, description.get_content_height()])
	var body_size := description.get_theme_font_size("normal_font_size")
	root.get_node("DisplayLayout").set_text_size(200)
	await settle()
	require(description.get_theme_font_size("normal_font_size") >= body_size * 2 - 1
		and description.size.y >= description.get_content_height(), "At 200% the text doubles and still shows every line")
	check_sidebar_buttons("Next")
	check_race_grid()
	await capture("race-stacked-200")
	root.get_node("DisplayLayout").set_text_size(100)
	root.size = Vector2i(1920, 1080)
	await settle()
	var list: Control = current_scene.get_node("Choices")
	require(absf(description.get_global_rect().end.x - list.get_global_rect().end.x) <= 1
		and absf(description.global_position.x - list.global_position.x) <= 1,
		"Wide, the race's text is as wide as the race list: %s, %s" % [description.get_global_rect(), list.get_global_rect()])
	check_race_grid()
	await capture("race-wide")
	root.size = Vector2i(1120, 800)
	await settle()

func check_race_grid() -> void:
	var list: ItemList = current_scene.get_node("Choices")
	var description: RichTextLabel = current_scene.get_node("Description")
	var first: Rect2 = list.get_item_rect(0)
	var second: Rect2 = list.get_item_rect(1)
	require(is_equal_approx(first.size.x, second.size.x)
		and is_equal_approx(first.position.y, second.position.y)
		and list.size.x - second.end.x < 12, "Two equal race columns use the available width")
	require(description.position.y - list.get_rect().end.y <= 12.5,
		"The race description follows immediately after the choices")


# The class list at 1920 x 1080 is one size for every race: as small as shows
# every class of the race with the most, without scrolling, in whole rows.
func check_class_list() -> void:
	root.size = Vector2i(1920, 1080)
	await settle()
	var choices: ItemList = current_scene.get_node("Choices")
	var description: Control = current_scene.get_node("Description")
	var sizes := {}
	var most := 0
	var fullest := Rect2()
	for race in ["Dwarf", "Elf", "Gnome", "Half-Elf", "Halfling", "Human"]:
		await press("Back")
		await choose(race)
		await press("Next")
		require(page_title() == "Class", "The class follows the race " + race)
		sizes[race] = choices.get_global_rect()
		require(not choices.get_v_scroll_bar().visible, "%s's classes show without scrolling" % race)
		var last := choices.get_item_rect(choices.item_count - 1)
		require(last.end.y <= choices.size.y and last.end.x <= choices.size.x, "%s's last class is inside the list: %s in %s" % [race, last, choices.size])
		for index in choices.item_count:
			require(not choices.is_item_disabled(index), "%s is offered only its own classes" % race)
		if choices.item_count > most:
			most = choices.item_count
			fullest = last
		require(description.get_global_rect().position.y >= choices.get_global_rect().end.y, "The explanation starts under the list")
		if race == "Halfling":
			await choose("Fighter")
			var halfling: String = description.get_parsed_text()
			require(halfling.contains("This race's Strength stops at 17, so it never has exceptional Strength.")
				and not halfling.contains("Rolls exceptional Strength"), "A halfling fighter has no exceptional Strength: " + halfling.left(900))
	for race in sizes:
		require(sizes[race].is_equal_approx(sizes["Dwarf"]), "The class list is one size for every race: %s for %s, %s for Dwarf" % [sizes[race], race, sizes["Dwarf"]])
	require(most == 11, "The half-elf's eleven classes are Pool of Radiance's most: " + str(most))
	# No smaller: the fullest race's last row ends within a row of the list's end.
	require(choices.size.y - fullest.end.y < fullest.size.y, "The list is no taller than its fullest race needs: %s ends at %s" % [choices.size, fullest.end])
	require(description.size.y > choices.size.y, "The explanation has the larger part of the page")
	await press("Back")
	await choose("Dwarf")
	await press("Next")
	root.size = Vector2i(1120, 800)
	await settle()


# The page explains the chosen class with its game's own numbers.
func check_class_explanation() -> void:
	var text: String = current_scene.get_node("Description").get_parsed_text()
	for fact in ["Fighter/Thief", "1d10, and at least 6", "1d6, and at least 4", "divided by 2", "Never for a multi-class character.", "3 in 2 rounds from level 7", "for 1,000 gold", "Every class that is ready trains at the same visit.", "Thief skills", "Classes and multi-classing", "No character changes class in this game.",
			"Constitution adds to each level's Hit Points, before the division: +2 at 15, +4 at 16 to 19.",
			"Rolls exceptional Strength (18/01 to 18/00)", "Sweep: when it attacks a level-0 foe next to it",
			"as many as its Fighter level.", "Armor Class from behind made 2 worse.",
			"Equipment on joining the party", "The Strength spell raises its Strength by 1d8; above 18 each point becomes 10 points of exceptional Strength, to 18/00."]:
		require(text.contains(fact), "The class page says \"%s\": %s" % [fact, text.left(600)])
	require(not text.contains("wears no armor"), "The class page claims nothing the rules do not do")
	require(not text.contains("Spells known at the start"), "A fighter/thief knows no spell")
	await choose("Thief")
	await settle()
	var thief: String = current_scene.get_node("Description").get_parsed_text()
	require(thief.contains("The Strength spell raises its Strength by 1d6, to 18 at most."), "A thief's Strength spell is a d6: " + thief.left(600))
	for fact in ["The kinds of items it may ready, as the game's items name them:", "Leather Armor", "Short Sword"]:
		require(thief.contains(fact), "The thief's class page names the kinds it readies: \"%s\"" % fact)
	require(not thief.contains("Every kind the game has"), "A thief readies only some kinds")
	await choose("Fighter/Thief")


# The party screen's sheet: the character sheet of issue 862 for a D&D member
# under the original rules, the text sheet otherwise.
func party_sheet(screen: Node) -> String:
	var page: Control = screen.get_node("PartyPanel/CharacterSheet")
	return page.sheet_text() if page.visible else screen.get_node("PartyPanel/Sheet").get_parsed_text()

func run_checks() -> void:
	change_scene_to_file("res://scenes/character_creation.tscn")
	await settle()
	root.size = Vector2i(1120, 800)
	await settle()
	var steps: String = current_scene.get_node("PlainSteps/Steps").text
	require(steps.find("2. Class") >= 0 and steps.find("3. Alignment") >= 0 and steps.find("4. Attributes") >= 0 and steps.find("Training") < 0, "The original's pages in its order: " + steps)
	var choices: ItemList = current_scene.get_node("Choices")
	require(choices.item_count == 6 and item("Half-Elf") >= 0, "The original's six races")
	check_stacked_panel()
	check_stacked_text_sizes()
	await check_distance_field_text()
	check_sidebar_buttons("Next")
	var name: LineEdit = current_scene.get_node("Name")
	await type_name(name)
	name.text = "Tordek"
	name.text_changed.emit(name.text)
	await settle()
	await check_race_facts()
	var gender: OptionButton = current_scene.get_node("Gender")
	require(gender.item_count == 3, "Original character creation offers three genders")
	for index in gender.item_count:
		gender.select(index)
		gender.item_selected.emit(index)
		await settle()
		check_identity("Tordek", "Dwarf · " + gender.get_item_text(index))
	gender.select(0)
	gender.item_selected.emit(0)
	await settle()
	check_identity("Tordek", "Dwarf · Male")
	root.size = Vector2i(1920, 1080)
	await settle()
	require(not current_scene.get_node("RacePortraitBounds").visible, "No race portrait at 1920 either")
	check_identity("Tordek", "Dwarf · Male")
	root.size = Vector2i(1120, 800)
	await settle()
	await press("Next")
	require(page_title() == "Class", "The class follows the race")
	await capture("class")
	require(item("Magic-User") < 0 and item("Fighter/Thief") >= 0 and not choices.is_item_disabled(item("Fighter/Thief")), "A dwarf may not be a magic-user, but may be a fighter/thief")
	await check_class_list()
	await choose("Fighter/Thief")
	await check_class_explanation()
	await press("Next")
	require(page_title() == "Alignment", "The alignment follows the class")
	require(choices.is_item_disabled(item("Lawful Good")) and choices.is_item_disabled(item("Chaotic Good")), "A thief is never lawful or chaotic good")
	await check_alignment_step()
	await choose("Chaotic Neutral")
	check_identity("Tordek", "Dwarf Fighter/Thief · Male")
	await press("Next")
	require(page_title() == "Attributes", "The roll follows the alignment")
	var next: Button = current_scene.get_node("Next")
	require(next.disabled, "The character must be rolled first")
	require(not current_scene.get_node("Background").visible and not current_scene.get_node("Dice0").visible, "No background or dice to assign")
	var page = current_scene.get_node("Attributes")
	var path := "Attributes/Main/"
	# The Final score column keeps its place and width through the first roll (#837).
	var final_header: Control = page._score_header.get_child(3)
	var final_before := final_header.get_global_rect()
	await press(str(current_scene.get_path_to(page._buttons.Roll)))
	require(final_header.get_global_rect().is_equal_approx(final_before), "The Final score column moved on the first roll: %s, then %s" % [final_before, final_header.get_global_rect()])
	var strength: Control = page._rows[0].get_child(3)
	require(strength.get_node("Field/Value").text != "—", "The roll shows a final score")
	require(page._buttons.Roll.text == "Roll again", "The character can be rolled again")
	require(not page._buttons.Next.disabled and page._prompt.text == "3 unspent points will be lost.", "Normal points are optional: " + page._prompt.text)
	require(page._roll_note.text.contains("starting money"), "Roll again says what it rerolls")
	require(page._data.effect_header[1] == "Effect", "The effects cover more than combat")
	for entry in page._data.effects:
		require(entry[2] != "0" and entry[2] != "+0", "Only modifiers that change something are listed: " + str(entry))
	# The selected score is marked on its whole row, as a chosen list row is;
	# keyboard focus is a ring on the focused control only (#821).
	var strength_row: Control = page._rows[0].get_parent()
	page._buttons.Roll.grab_focus()
	await settle()
	require(strength_row.get_meta("selected") and not strength.has_focus(), "Strength stays selected while Roll again has focus")
	require(strength.get_node("Field").theme_type_variation == "AttributeField", "The selected field looks like any other field")
	require(strength.get_node("Field").show_behind_parent and strength.get_node("Buttons").show_behind_parent, "The focus ring shows over the field and arrows")
	page._rows[1].get_child(3).grab_focus()
	await settle()
	require(page._rows[1].get_parent().get_meta("selected") and not strength_row.get_meta("selected"), "Focusing Dexterity selects its row")
	var up: Button = strength.get_node("Buttons/Raise")
	# A roll whose next Strength step costs one point: a step above 18/70 costs two.
	for tries in 400:
		if not up.disabled and not page._step_costs[0].visible:
			break
		page._buttons.Roll.pressed.emit()
	await settle()
	require(not up.disabled and not page._step_costs[0].visible, "A fighter can spend a point on Strength")
	up.pressed.emit()
	await settle()
	require(page._data.remaining == "2" and page._data.remaining_of == "of 3", "One point spent")
	await check_moved_point(page)
	strength.grab_focus()
	var down := InputEventKey.new()
	down.keycode = KEY_DOWN
	down.pressed = true
	root.push_input(down)
	await settle()
	require(page._data.remaining == "3", "Down returns the point")
	up.pressed.emit()
	await press(str(current_scene.get_path_to(page._buttons.Roll)))
	require(page._data.remaining == "3", "Reroll restores the budget")
	await check_status_visible()
	await check_whole_words(page, path)
	await check_budget_row(page)
	await check_pinned_strip(page)
	await capture("roll")
	if not captures.is_empty():
		root.size = Vector2i(1920,1080)
		await settle()
		await capture("wide")
		root.size = Vector2i(1120,800)
		await settle()
	for i in 3:
		up.pressed.emit()
		await settle()
	require(not page._buttons.Next.disabled and up.disabled, "Normal uses three points")
	await press("Next")
	require(page_title() == "Portrait", "The portrait follows the roll")
	require(current_scene.get_node("PlainSteps/Steps").text.contains("> 5. Portrait"), "Portrait is numbered fifth")
	var parts: Control = current_scene.get_node("OriginalParts")
	root.size = Vector2i(1920, 1080)
	await settle()
	var instructions: Label = current_scene.get_node("Instructions")
	var original_parts: bool = parts.visible
	var instruction := "Choose a head and a body for your portrait." if original_parts else "Choose a portrait. Change a filter to see others."
	require(instructions.visible and instructions.text == instruction, "The portrait has an instruction: " + instructions.text)
	# The step list names the character, so the page has no identity line.
	require(not current_scene.get_node("PortraitIdentity").visible, "No identity line on the original's portrait page")
	check_identity("Tordek", "Dwarf Fighter/Thief · Male")
	var below: float = instructions.position.y + instructions.get_minimum_size().y
	var portrait_choices: Control = parts if original_parts else current_scene.get_node("PortraitScroll")
	require(portrait_choices.position.y >= below, "The choices follow the instruction")
	await press("Next")
	require(page_title() == "Combat icon", "The icon follows the portrait")
	require(current_scene.get_node("PlainSteps/Steps").text.contains("> 6. Combat icon"), "Combat icon is numbered sixth")
	await press("Back")
	require(page_title() == "Portrait", "Back from Combat Icon returns to Portrait")
	await press("Next")
	root.size = Vector2i(1120, 800)
	await settle()
	for pager in [["CombatHeadPrevious", "HeadPrevious"], ["CombatHeadNext", "HeadNext"], ["BodyPrevious", "BodyPrevious"], ["BodyNext", "BodyNext"]]:
		require(current_scene.get_node(pager[0]).text == parts.get_node(pager[1]).text, "The icon's pager matches the portrait's: " + pager[0])
	require(current_scene.get_node("CombatHeadLabel").text == "Head 1 of 14", "The icon counts heads as the portrait does: " + current_scene.get_node("CombatHeadLabel").text)
	for bounds in ["ReadyBounds", "ActionBounds"]:
		require_placed_in_page(bounds)
	for part in [0, 3]:
		var color: Button = current_scene.get_node("Color0_%d" % part)
		require(not color.disabled and color.tooltip_text.contains("in the combat preview"),
			"The original rules preview both equipment colors")
	var panel: Rect2 = (current_scene.get_node("PageBounds") as Control).get_rect()
	var next_rect: Rect2 = (current_scene.get_node("Next") as Control).get_rect()
	require(next_rect.end.x <= panel.end.x + 1, "Show character sheet stays within the panel")
	await press("Next")
	await capture("sheet")
	check_sidebar_buttons("AddParty")
	var sheet_page: Control = current_scene.get_node("OriginalSheet")
	require(sheet_page.visible and not current_scene.get_node("Description").visible and not current_scene.get_node("Sheet").visible,
		"The sheet is the original rules' character sheet, not the text or the SRD's sheet")
	var sheet: String = sheet_page.sheet_text()
	require(not sheet.contains("Training"), "The original rules have no training:\n" + sheet)
	var created_ac := armor_class(sheet)
	require(not created_ac.is_empty(), "The sheet shows the Armor Class:\n" + sheet)
	await check_character_sheet(sheet_page)
	root.size = Vector2i(1120, 800)
	await settle()
	await press("AddParty")
	var roster: ItemList = current_scene.get_node("PartyPanel/Roster")
	require(roster.item_count == 1, "The character joins the party")
	var party_sheet: String = party_sheet(current_scene)
	require(armor_class(party_sheet) == created_ac, "The party counts the Armor Class the sheet showed: " + created_ac + "\n" + party_sheet)
	require(not party_sheet.contains("Training"), "The party's sheet has no training either:\n" + party_sheet)
	await check_hard()
	await check_nightmare()
	await check_store_and_restore()
	# A last resize can queue a layout just before the wizard is detached.
	var leaving := current_scene
	leaving.get_node("Sidebar").request_layout()
	root.remove_child(leaving)
	await process_frame
	leaving.free()
	print("Original creation view passed")
	quit(0)
