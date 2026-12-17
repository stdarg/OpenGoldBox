extends SceneTree

# Checks of the SRD character-creation pages around the scores, at the sizes
# and text scales the players use.

func _initialize() -> void:
	call_deferred("run_checks")

func require(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		quit(1)
		assert(condition, message)

func settle(frames := 6) -> void:
	for frame in range(frames):
		await process_frame

func node(path: String) -> Node:
	return current_scene.get_node(path)

func press(path: String) -> void:
	var button: Button = node(path)
	require(not button.disabled, "Disabled control: " + path)
	button.pressed.emit()
	await settle()

func key(code: Key) -> void:
	for down in [true, false]:
		var event := InputEventKey.new()
		event.keycode = code
		event.pressed = down
		Input.parse_input_event(event)
		await settle(2)

func click(control: Control) -> void:
	var at := control.get_global_rect().get_center()
	for down in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = down
		event.position = at
		event.global_position = at
		root.push_input(event, true)
		await settle(2)

func rect(path: String) -> Rect2:
	return (node(path) as Control).get_global_rect()

func dice_value(index: int) -> String:
	return (node("Dice%d" % index) as RichTextLabel).get_parsed_text().strip_edges()

# At 1920 x 1080 and 100% text the dice page keeps the frame of the steps
# beside it: the step list, title, instruction, and Back and Next in place.
func check_frame(alignment: Dictionary) -> void:
	var form := node("LargeTextForm")
	require(not form.handles_layout(), "The dice page stacks its rows at 1920 x 1080")
	for path in ["StepList", "PageTitle", "Instructions", "Back", "Next"]:
		require((node(path) as Control).is_visible_in_tree(), "The dice page hides " + path)
		require(rect(path) == alignment[path], "%s moved between Alignment and the dice page" % path)
	require(not (node("Instructions") as Label).text.is_empty(), "The dice page has no instruction")
	var page := rect("PageBounds")
	for path in ["Background", "Bonus", "DiceHint", "Ability0", "Dice0", "Score5", "BonusScore5",
			"Roll", "SwapHint", "TargetsTitle", "Targets", "TargetHint"]:
		require(page.encloses(rect(path)), "%s lies outside the page" % path)
	for i in 6:
		require(not rect("Ability%d" % i).intersects(rect("DiceHint")), "The dice hint covers a row")
		if i < 5:
			require(not rect("BonusScore%d" % i).intersects(rect("Ability%d" % (i + 1))), "A bonus covers the next row")
	# Like every other step, it stacks in a narrow window and with large text.
	root.size = Vector2i(1600, 1000)
	await settle()
	require(form.handles_layout(), "The dice page does not stack at 1600 wide")
	root.size = Vector2i(1920, 1080)
	root.get_node("DisplayLayout").set_text_size(200)
	await settle()
	require(form.handles_layout(), "The dice page does not stack with large text")
	root.get_node("DisplayLayout").set_text_size(100)
	await settle()

# A die is chosen with Enter (or a click), then the attribute with Enter (or a
# click): the same result as dragging it there.
func check_keyboard_assignment() -> void:
	var values := []
	for i in 6:
		values.append(dice_value(i))
	var die: RichTextLabel = node("Dice2")
	require(die.focus_mode == Control.FOCUS_ALL, "A rolled die cannot take keyboard focus")
	die.grab_focus()
	await key(KEY_ENTER)
	require(dice_value(2) == "> " + values[2], "Enter does not mark the chosen die")
	await key(KEY_ENTER)
	require(dice_value(2) == values[2], "Enter again does not put the die back")
	await key(KEY_ENTER)
	var target: Button = node("Ability4")
	target.grab_focus()
	await key(KEY_ENTER)
	require((node("Score4") as Button).text.to_int() >= values[2].to_int(), "Enter on an attribute does not assign the chosen die")
	require(dice_value(2).is_empty() and die.focus_mode == Control.FOCUS_NONE, "An assigned die stays available")
	node("Dice0").grab_focus()
	await key(KEY_SPACE)
	node("Score0").grab_focus()
	await key(KEY_SPACE)
	require(dice_value(0).is_empty() and not (node("Score0") as Button).text.is_empty(), "Space on a score box does not assign the chosen die")
	# The mouse can do the same without dragging.
	await click(node("Dice1"))
	require(dice_value(1).begins_with("> "), "Clicking a die does not choose it")
	await click(node("Score1"))
	require(dice_value(1).is_empty() and not (node("Score1") as Button).text.is_empty(), "Clicking a score box does not assign the chosen die")
	for pair in [[3, 3], [4, 2], [5, 5]]:
		node("Dice%d" % pair[0]).grab_focus()
		await key(KEY_ENTER)
		node("Ability%d" % pair[1]).grab_focus()
		await key(KEY_ENTER)
	require(not (node("Next") as Button).disabled, "Keyboard assignment of all six dice does not allow Next")
	# Two attributes chosen in turn still swap their scores.
	var first: String = (node("Score0") as Button).text
	var second: String = (node("Score1") as Button).text
	node("Ability0").grab_focus()
	await key(KEY_ENTER)
	node("Ability1").grab_focus()
	await key(KEY_ENTER)
	# Strength and Dexterity take no background bonus, so the scores trade places.
	require((node("Score0") as Button).text == second and (node("Score1") as Button).text == first, "Choosing two attributes in turn no longer swaps their scores")

func focused_name() -> String:
	var owner := root.gui_get_focus_owner()
	return owner.name if owner else ""

# The Adjust scores page says what to do, like the steps beside it, and Tab
# reaches the scores before Back, Next and Start over.
func check_adjust_page() -> void:
	var page = node("Attributes")
	require(page.is_visible_in_tree(), "Adjust scores did not open")
	require((node("Instructions") as Label).is_visible_in_tree() and not (node("Instructions") as Label).text.is_empty(), "The Adjust scores page has no instruction")
	# Tab from nothing focused, as after a closed dialog, starts at the scores.
	root.gui_release_focus()
	await settle()
	var order := []
	for step in 10:
		await key(KEY_TAB)
		order.append(focused_name())
	print("Adjust page Tab order: ", order)
	var first_chrome := 99
	for name in ["Back", "Next", "Restart"]:
		var at := order.find(name)
		if at >= 0: first_chrome = mini(first_chrome, at)
	for i in 6:
		require(order.find("Score%d" % i) >= 0 and order.find("Score%d" % i) < first_chrome, "Tab reaches Back, Next or Start over before the scores: %s" % [order])
	# The effects table names the ability modifier and the background only
	# beside the scores it raises.
	require(page._data.effect_header[2] == "Ability modifier", "The modifier column does not say it is the ability modifier")
	var named := 0
	for entry in page._data.effects:
		require(not String(entry[1]).ends_with(" 0"), "A row repeats a background bonus of 0: " + str(entry))
		if not String(entry[1]).is_empty(): named += 1
	require(named >= 1 and named <= 3, "The background is not named beside the scores it raises")

# A score stops at 3 and at 20 (#815), and the page shows it: that arrow
# is disabled.
func check_score_limits() -> void:
	var page = node("Attributes")
	var lowest: Button = page._arrow(0, false)
	for step in 30:
		if lowest.disabled: break
		lowest.pressed.emit()
		await settle(2)
	require(lowest.disabled and str(page._data.rows[0][3]) == "3", "Strength did not stop at 3: " + str(page._data.rows[0]))
	var best := 1
	for i in range(1, 6):
		if int(page._data.rows[i][3]) > int(page._data.rows[best][3]): best = i
	var highest: Button = page._arrow(best, true)
	for step in 30:
		if highest.disabled: break
		highest.pressed.emit()
		await settle(2)
	require(highest.disabled and str(page._data.rows[best][3]) == "20", "The best score did not stop at 20: " + str(page._data.rows[best]))

# A choice is as wide as its whole name, and a group's title spans the group
# instead of wrapping inside the choices' column (#816).
func require_readable_choices(container: String, context: String) -> void:
	var shown := 0
	for group in node(container + "/Rows").get_children():
		if not group.visible: continue
		var title: Label = group.get_node("TitleSlot/Title")
		require(title.get_line_count() == 1 or title.size.x >= group.size.x - 1, "Group title squeezed into the choices' column: %s %s" % [context, title.text])
		for child in group.get_children():
			if not (child is CheckBox and child.visible): continue
			var font: Font = child.get_theme_font("font")
			var name_width := font.get_string_size(child.text, HORIZONTAL_ALIGNMENT_LEFT, -1, child.get_theme_font_size("font_size")).x
			require(child.size.x >= name_width + child.get_theme_icon("unchecked").get_width(), "Choice collapsed below its name: %s %s (%d px)" % [context, child.text, child.size.x])
			shown += 1
	require(shown > 0, "No choices to check: " + context)

func require_readable_choices_at_every_size(container: String, context: String) -> void:
	for setting in [[Vector2i(1920, 1080), 100], [Vector2i(1600, 1000), 100], [Vector2i(1120, 800), 100], [Vector2i(1120, 800), 200]]:
		root.size = setting[0]
		root.get_node("DisplayLayout").set_text_size(setting[1])
		await settle()
		require_readable_choices(container, "%s %dx%d %d%%" % [context, setting[0].x, setting[0].y, setting[1]])
	root.get_node("DisplayLayout").set_text_size(100)
	root.size = Vector2i(1920, 1080)
	await settle()

func choose(text: String) -> void:
	var list: ItemList = node("Choices")
	for i in list.item_count:
		if list.get_item_text(i) == text:
			list.select(i)
			list.item_selected.emit(i)
			await settle()
			return
	require(false, "Missing choice: " + text)

# Every choice still open on the Training and spell pages, then on to the
# Character sheet.
func to_sheet() -> void:
	for attempt in 64:
		if node("PageTitle").text == "Character sheet":
			return
		if not node("Next").disabled:
			await press("Next")
			continue
		# Learning a spell can add a prepared-spell control. Look up the
		# choices afresh after each selection, as the player reads them.
		var choice: CheckBox
		for path in ["Training/Rows", "SpellChoices/Rows"]:
			for entry in node(path).find_children("*", "CheckBox", true, false):
				if entry.is_visible_in_tree() and not entry.disabled and not entry.button_pressed:
					choice = entry
					break
			if choice:
				break
		if not choice:
			require(false, "The page needs another choice but offers none: " + node("PageTitle").text)
			return
		choice.set_pressed(true)
		await settle()
	require(false, "The Character sheet did not follow: " + node("PageTitle").text)

# The classic SRD sheet: each ability's score, modifier and saving throw,
# proficiency marked; the large boxes; every skill with its modifier; Hit
# Dice and Passive Perception. At 1120 x 800 and 200% text it stacks, fits
# the width and the page scrolls by keyboard.
func check_classic_sheet() -> void:
	var page: Control = node("Sheet")
	require(page.visible and not (node("Description") as Control).visible, "The sheet is the classic sheet")
	var sheet: String = page.sheet_text()
	var lines := sheet.split("\n")
	for ability in ["Strength", "Dexterity", "Constitution", "Intelligence", "Wisdom", "Charisma"]:
		var at := -1
		for i in lines.size():
			if lines[i].begins_with(ability + " "):
				at = i
		require(at >= 0 and lines[at + 1].begins_with("Modifier ") and lines[at + 2].begins_with("Saving throw "),
			ability + "'s row shows its modifier and saving throw:\n" + sheet)
	require(RegEx.create_from_string("Saving throw [+-]\\d+ \\*").search(sheet) != null and sheet.contains("* Proficient saving throw"),
		"Proficient saving throws are marked:\n" + sheet)
	for field in ["Race Human", "Class ", "Level 1", "Background ", "Armor Class ", "Hit points ", "Initiative ",
			"Speed 30 ft", "Proficiency bonus +2", "Hit Dice 1d", "Passive Perception ", "Skills", "Inventory"]:
		require(sheet.contains(field), "The SRD sheet shows " + field + ":\n" + sheet)
	for skill in ["Acrobatics", "Animal Handling", "Arcana", "Athletics", "Deception", "History", "Insight",
			"Intimidation", "Investigation", "Medicine", "Nature", "Perception", "Performance", "Persuasion",
			"Religion", "Sleight of Hand", "Stealth", "Survival"]:
		require(RegEx.create_from_string("(?m)^" + skill + " [+-]?\\d+").search(sheet) != null, "The sheet lists " + skill + ":\n" + sheet)
	require(RegEx.create_from_string("(?m)^\\w[\\w ]* [+-]?\\d+ (Proficient|Expertise)").search(sheet) != null,
		"A proficient skill is marked:\n" + sheet)
	root.size = Vector2i(1120, 800)
	root.get_node("DisplayLayout").set_text_size(200)
	await settle()
	await settle()
	var area: Rect2 = page.get_global_rect()
	for label: Label in page.find_children("*", "Label", true, false):
		if label.is_visible_in_tree():
			require(label.get_global_rect().end.x <= area.end.x + 1, "A label runs past the stacked sheet: " + label.text)
	var inner: ScrollContainer = page.get_node("%Scroll")
	require(inner.get_v_scroll_bar().max_value <= inner.size.y + 1, "The stacked sheet shows every row")
	var form_bar: VScrollBar = node("LargeTextForm/FormScrollBar")
	require(form_bar.visible, "The stacked page scrolls")
	form_bar.grab_focus()
	var top: float = form_bar.value
	await key(KEY_DOWN)
	require(form_bar.value > top and form_bar.has_focus(), "The stacked page scrolls by keyboard and keeps focus on its bar")
	root.get_node("DisplayLayout").set_text_size(100)
	root.size = Vector2i(1920, 1080)
	await settle()

# The SRD Alignment step: a small list that shows all nine alignments, and
# beside it what the highlighted one means and what alignment does.
func check_alignment_step() -> void:
	var list: ItemList = node("Choices")
	var text: RichTextLabel = node("Description")
	require(node("PageTitle").text == "Alignment", "Alignment follows the race")
	require(list.item_count == 9 and not list.get_v_scroll_bar().visible and list.size.x < 400 and list.size.y < 500,
		"The list of alignments is a small box without scrolling: %s" % list.size)
	require(rect("Description").position.x >= rect("Choices").end.x and rect("PageBounds").encloses(rect("Description")),
		"The text fills the page beside the list")
	await choose("Lawful Good")
	var good := text.get_parsed_text()
	require(good.contains("A lawful good character") and good.contains("SRD rules") and good.contains("no class limits alignment")
		and good.contains("Alignment has no other effect in this game."), "The SRD page: " + good)
	await choose("Chaotic Evil")
	require(text.get_parsed_text() != good and text.get_parsed_text().contains("A chaotic evil character"),
		"The text changes with the highlighted alignment")

# The first page says what the rules give the highlighted species: its
# traits, its size and Speed, and that a species changes no ability score and
# that age does nothing.
func check_species_facts() -> void:
	var description: RichTextLabel = node("Description")
	for species in [["Goliath", ["Speed35 feet", "SizeMedium", "Powerful Build: you carry twice the weight."]],
			["Gnome", ["SizeSmall", "Speed30 feet"]],
			["Elf", ["A ghoul's claws cannot paralyze you.", "SizeMedium", "Speed30 feet; 35 feet for a Wood Elf"]],
			["Human", ["SizeMedium or Small, your choice", "Racial traits:", "Size, Speed and age",
				"A species changes no ability score: your background raises them, on the Attributes page.",
				"Age has no effect in this game: a character has no age.",
				"No species has Darkvision: this game has no dark places."]]]:
		await choose(species[0])
		# A table cell ends in two spaces.
		var text := description.get_parsed_text().replace("  ", "")
		for fact in species[1]:
			require(text.contains(fact), species[0] + "'s page shows: " + fact + "\n" + text)

# The Class step at 1920 x 1080: every class shows without scrolling in a
# list no taller than its rows, the same for every species since the SRD
# offers each the same twelve, and the chosen class is explained below it.
func check_class_page(alignment: Dictionary) -> void:
	var choices: ItemList = node("Choices")
	var description: RichTextLabel = node("Description")
	require(choices.item_count == 12, "The SRD's twelve classes: " + str(choices.item_count))
	require(not choices.get_v_scroll_bar().visible, "The classes show without scrolling")
	var last := choices.get_item_rect(choices.item_count - 1)
	require(last.end.y <= choices.size.y and choices.size.y - last.end.y < last.size.y, "The class list is as tall as its rows: %s, the last class %s" % [choices.size, last])
	require(description.get_global_rect().position.y >= choices.get_global_rect().end.y and description.size.y > choices.size.y, "The explanation takes the page under the list")
	for path in ["PageTitle", "Instructions", "Back", "Next"]:
		require(rect(path).position.is_equal_approx(alignment[path].position), "%s keeps its place on the Class step: %s, on Alignment %s" % [path, rect(path), alignment[path]])
	var text := description.get_parsed_text()
	for fact in ["Hit Die", "Saving throw proficiencies", "Armor training", "Weapon training", "Later levels", "Multiclassing: you start in one class."]:
		require(text.contains(fact), "The class page says \"%s\": %s" % [fact, text.left(400)])
	var index := choices.get_selected_items()[0]
	require(text.begins_with(choices.get_item_text(index)), "The explanation is the chosen class's: " + text.left(80))


func run_checks() -> void:
	change_scene_to_file("res://scenes/character_creation.tscn")
	await settle()
	root.size = Vector2i(1920, 1080)
	await settle()
	var name: LineEdit = node("Name")
	name.text = "Dicey"
	name.text_changed.emit(name.text)
	await settle()
	await check_species_facts()
	for species in ["Elf", "Human"]:
		await choose(species)
		await require_readable_choices_at_every_size("SpeciesChoices", species)
	await press("Next")
	var alignment := {}
	for path in ["StepList", "PageTitle", "Instructions", "Back", "Next"]:
		alignment[path] = rect(path)
	await check_alignment_step()
	await press("Next")
	require(node("DiceHint").is_visible_in_tree(), "The dice page did not open")
	await check_frame(alignment)
	await press("Roll")
	await check_keyboard_assignment()
	# Make a Wizard so this check exercises both spell learning and the
	# preparation choices that appear as spells are learned.
	var best := 3
	for i in range(1, 6):
		if (node("Score%d" % i) as Button).text.to_int() > (node("Score%d" % best) as Button).text.to_int():
			best = i
	if best != 3:
		node("Ability%d" % best).grab_focus()
		await key(KEY_ENTER)
		node("Ability3").grab_focus()
		await key(KEY_ENTER)
	await press("Next")
	await check_adjust_page()
	await check_score_limits()
	await preload("creation_points.gd").finish(self)
	await settle()
	await choose("Wizard")
	await check_class_page(alignment)
	await press("Next")
	require((node("Training") as Control).is_visible_in_tree(), "Training did not follow Class")
	await require_readable_choices_at_every_size("Training", "Training")
	await to_sheet()
	await check_classic_sheet()
	print("SRD creation view passed")
	quit(0)
