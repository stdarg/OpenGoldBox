extends SceneTree

var captures := ""
var locales := ["en", "es"]

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg == "--training-demo": locales = ["en"]
		if arg.begins_with("--training-capture="):
			captures = arg.trim_prefix("--training-capture=")
	call_deferred("run_checks")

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
	require(not button.disabled, "Disabled control: " + path)
	button.pressed.emit()
	await settle()

func capture(name: String) -> void:
	if captures.is_empty(): return
	DirAccess.make_dir_recursive_absolute(captures)
	await RenderingServer.frame_post_draw
	require(root.get_texture().get_image().save_png(captures.path_join(name + ".png")) == OK, "Cannot save screenshot")

func drag(from: Vector2, to: Vector2) -> void:
	var down := InputEventMouseButton.new()
	down.button_index = MOUSE_BUTTON_LEFT
	down.pressed = true
	down.position = from
	down.global_position = from
	root.push_input(down, true)
	await settle()
	var motion := InputEventMouseMotion.new()
	motion.button_mask = MOUSE_BUTTON_MASK_LEFT
	motion.position = to
	motion.global_position = to
	motion.relative = to - from
	root.push_input(motion, true)
	await settle()
	var up := InputEventMouseButton.new()
	up.button_index = MOUSE_BUTTON_LEFT
	up.position = to
	up.global_position = to
	root.push_input(up, true)
	await settle()

func choose(path: String, text: String) -> void:
	var list = current_scene.get_node(path)
	var found := -1
	for i in range(list.item_count):
		if list.get_item_text(i) == text:
			found = i
			break
	require(found >= 0 and not list.is_item_disabled(found), "Missing eligible choice: " + text)
	list.select(found)
	list.item_selected.emit(found)
	await settle()

func pick(group: int, option: String, selected := true) -> void:
	var check: CheckBox = current_scene.get_node("Training/Rows/Group%d/%s" % [group, option])
	require(check.is_visible_in_tree() and not check.disabled, "Unavailable training: " + option)
	check.set_pressed(selected)
	await settle()

func keyboard(key: Key) -> void:
	for down in [true, false]:
		var event := InputEventKey.new()
		event.keycode = key
		event.pressed = down
		Input.parse_input_event(event)
		await settle()

func background_captures(background: String, translated: String) -> void:
	for locale in locales:
		TranslationServer.set_locale(locale)
		await press("Back")
		await press("Next")
		var fixed: String = current_scene.get_node("TrainingFixed").text
		require(fixed.contains(background + " background" if locale == "en" else translated), "Missing translated fixed background source")
		for size in [Vector2i(1120, 800), Vector2i(1920, 1080)]:
			root.size = size
			await settle()
			await capture(background.to_lower() + "-" + locale + "-" + str(size.x))
	TranslationServer.set_locale("en")
	root.size = Vector2i(1120, 800)
	await press("Back")
	await press("Next")

func all_class_skill_controls() -> void:
	for klass in ["Barbarian", "Bard", "Cleric", "Druid", "Fighter", "Monk", "Paladin", "Ranger", "Sorcerer", "Warlock", "Wizard"]:
		await choose("Choices", klass)
		await press("Next")
		var group := 1 if klass in ["Fighter", "Cleric", "Druid", "Warlock"] else 0
		var count := 3 if klass in ["Bard", "Ranger"] else 2
		var box: GridContainer = current_scene.get_node("Training/Rows/Group%d" % group)
		var checks: Array[CheckBox] = []
		for child in box.get_children():
			if child is CheckBox and child.visible: checks.append(child)
		require(checks.size() >= count and box.get_node("TitleSlot/Title").text == klass + " skills (0 / " + str(count) + ")", "Fresh class skill group: " + klass)
		checks[0].grab_focus()
		await keyboard(KEY_SPACE)
		require(checks[0].button_pressed and checks[0].has_focus(), "Class skill keyboard selection retains focus: " + klass)
		for i in range(1, count):
			checks[i].set_pressed(true)
			await settle()
		require(box.get_node("TitleSlot/Title").text.ends_with("(%d / %d)" % [count, count]) and checks[count].disabled, "Class skill count and selection limit: " + klass)
		await press("Back")
		await press("Next")
		require(checks[0].button_pressed and checks[count - 1].button_pressed, "Back preserves class skills: " + klass)
		if klass == "Fighter": await pick(0, "defense")
		if klass == "Cleric":
			require(current_scene.get_node("Next").disabled, "A Cleric must choose a Divine Order")
			await pick(0, "protector")
		if klass == "Druid":
			require(current_scene.get_node("Next").disabled, "A Druid must choose a Primal Order")
			await pick(0, "warden")
		if klass == "Warlock":
			require(current_scene.get_node("Next").disabled, "A Warlock must choose an Eldritch Invocation")
			for child in current_scene.get_node("Training/Rows/Group0").get_children():
				if child is CheckBox and child.visible and not child.disabled:
					child.set_pressed(true)
					await settle()
					break
		await complete_mastery(klass)
		require(not current_scene.get_node("Next").disabled, "Every class can finish all supported Training choices: " + klass)
		await press("Next")
		require(current_scene.get_node("PageTitle").text == ("Spell Choices" if klass in ["Bard", "Cleric", "Druid", "Paladin", "Ranger", "Sorcerer", "Warlock", "Wizard"] else "Combat icon"), "Completed Training reaches the next creation step: " + klass)
		if current_scene.get_node("PageTitle").text == "Spell Choices": class_cantrips_under_heading(klass)
		await press("Back")
		if klass in ["Bard", "Monk", "Druid", "Wizard", "Barbarian", "Fighter", "Paladin", "Ranger", "Rogue"]:
			for locale in locales:
				TranslationServer.set_locale(locale)
				await press("Back")
				await press("Next")
				require(box.get_node("TitleSlot/Title").text.begins_with(klass + " skills" if locale == "en" else "Habilidades de"), "Class skill heading is translated")
				await complete_mastery(klass)
				for size in [Vector2i(1120, 800), Vector2i(1920, 1080)]:
					root.size = size
					await settle()
					current_scene.get_node("Training").scroll_vertical = int(box.position.y)
					await settle()
					await capture("skills-" + klass.to_lower() + "-" + locale + "-" + str(size.x))
			TranslationServer.set_locale("en")
			root.size = Vector2i(1120, 800)
		for check in checks:
			if check.button_pressed: check.set_pressed(false)
		await settle()
		await press("Back")

# The screen is reused from class to class, so a class's cantrips can be new
# rows after the spell lists an earlier class built; they still sit under their
# heading, above those lists.
func class_cantrips_under_heading(klass: String) -> void:
	var rows: VBoxContainer = current_scene.get_node("SpellChoices/Rows")
	var lists := rows.get_node("BookChoices").get_index()
	var shown := 0
	for child in rows.get_children():
		if child is CheckBox and child.visible:
			shown += 1
			require(child.get_index() < lists, "Class cantrips sit under their heading: " + klass + " " + child.name)
	require(shown > 0 or klass in ["Paladin", "Ranger"], "Class cantrips are offered: " + klass)

func complete_mastery(klass: String) -> void:
	if not klass in ["Barbarian", "Fighter", "Paladin", "Ranger", "Rogue"]: return
	var box: GridContainer
	for candidate in current_scene.get_node("Training/Rows").get_children():
		if candidate.visible and candidate.has_node("dagger") and candidate.get_node("dagger").visible: box = candidate
	require(box != null, "Eligible class has a Weapon Mastery group: " + klass)
	var count := 3 if klass == "Fighter" else 2
	var picked := 0
	for child in box.get_children():
		if child is CheckBox and child.visible and child.button_pressed: picked += 1
	for child in box.get_children():
		if child is CheckBox and child.visible and not child.disabled and not child.button_pressed and picked < count:
			child.grab_focus(); await keyboard(KEY_SPACE)
			require(child.button_pressed and child.has_focus(), "Mastery supports keyboard selection with retained focus")
			picked += 1
	require(box.get_node("TitleSlot/Title").text.ends_with("(%d / %d)" % [count, count]), "Mastery count is complete")
	for child in box.get_children():
		if child is CheckBox and child.visible and not child.button_pressed: require(child.disabled, "Mastery selection cannot exceed entitlement")
	for size in [Vector2i(1120,800), Vector2i(1920,1080)]:
		root.size = size; await settle(); box.get_node("dagger").grab_focus(); await settle()
		await capture("mastery-" + klass.to_lower() + "-" + TranslationServer.get_locale() + "-" + str(size.x))

func run_checks() -> void:
	change_scene_to_file("res://scenes/character_creation.tscn")
	await settle()
	root.size = Vector2i(1120, 800)
	await settle()
	var name: LineEdit = current_scene.get_node("Name")
	name.text = "Trained Rogue"
	name.text_changed.emit(name.text)
	await settle()
	await press("Next")
	await press("Next")
	await choose("Background", "Criminal")
	var qualified := false
	for attempt in range(2000):
		current_scene.get_node("Roll").pressed.emit()
		qualified = true
		for ability in [0, 1, 3, 4, 5]:
			qualified = qualified and current_scene.get_node("Dice" + str(ability)).get_parsed_text().to_int() >= 13
		if qualified: break
	require(qualified, "Fixture needs all twelve classes' primary abilities")
	await settle()
	for i in range(6):
		await drag(current_scene.get_node("Dice" + str(i)).get_global_rect().get_center(), current_scene.get_node("Score" + str(i)).get_global_rect().get_center())
	await press("Next")
	await preload("creation_points.gd").finish(self)
	await settle()
	await all_class_skill_controls()
	await choose("Choices", "Rogue")
	await press("Next")
	require(current_scene.get_node("PageTitle").text == "Training", "Training must follow Class")
	require(current_scene.get_node("Next").disabled, "Incomplete training enables Next")
	require(current_scene.get_node("TrainingFixed").text.contains("Criminal background"), "Fixed source grants are missing")
	var first: CheckBox = current_scene.get_node("Training/Rows/Group0/acrobatics")
	first.grab_focus()
	await keyboard(KEY_SPACE)
	require(first.button_pressed and first.has_focus(), "Keyboard selection lost its choice or focus")
	await keyboard(KEY_TAB)
	require(current_scene.get_node("Training/Rows/Group0/athletics").has_focus(), "Tab navigation did not move to the next checkbox")
	for skill in ["investigation", "perception", "persuasion"]:
		await pick(0, skill)
	require(current_scene.get_node("Training/Rows/Group0/athletics").disabled and current_scene.get_node("Training/Rows/Group0/TitleSlot/Title").text.ends_with("(4 / 4)"), "Class skill limit or selection count missing")
	await capture("training-rogue-skills")
	# Each choice shows what it adds; hovering for a second names its source.
	require(ProjectSettings.get_setting("gui/timers/tooltip_delay_sec") == 1.0, "Tooltips wait one second")
	var chosen: String = current_scene.get_node("Training/Rows/Group0/acrobaticsBenefit").text
	var open: String = current_scene.get_node("Training/Rows/Group0/athleticsBenefit").text
	require(chosen.begins_with("Acrobatics +") and not chosen.contains("if chosen") and open.contains(" if chosen (now "), "Each skill shows its bonus once chosen beside it")
	require(current_scene.get_node("Training/Rows/Group0/athletics").tooltip_text.contains("Rogue class"), "Hovering a skill names who offers it")
	await pick(1, "stealth")
	await pick(1, "perception")
	await complete_mastery("Rogue")
	require(not current_scene.get_node("Next").disabled, "Complete Rogue training cannot continue")
	var dagger: Label = current_scene.get_node("Training/Rows/Group2/daggerBenefit")
	require(dagger.text.begins_with("Nick: The Light weapon's extra attack"), "Each weapon shows what its mastery property does")
	var last: CheckBox
	for child in current_scene.get_node("Training/Rows/Group2").get_children():
		if child is CheckBox and child.visible: last = child
	last.grab_focus()
	await settle()
	require(current_scene.get_node("Training").scroll_vertical > 0, "Focus did not scroll to the last choice")
	await capture("training-last-choice")
	await pick(0, "perception", false)
	require(not current_scene.get_node("Training/Rows/Group1/perception").visible and current_scene.get_node("Next").disabled, "Removing proficiency leaves illegal Expertise")
	await pick(0, "perception")
	require(not current_scene.get_node("Training/Rows/Group1/perception").button_pressed, "Cleared Expertise was silently restored")
	await pick(1, "perception")
	await press("Next")
	await press("Back")
	require(current_scene.get_node("Training/Rows/Group1/perception").button_pressed, "Back loses choices")
	await press("Back")
	await press("Back")
	await press("Back")
	await choose("Background", "Sage")
	await press("Next")
	await preload("creation_points.gd").finish(self)
	await press("Next")
	require(not current_scene.get_node("Training/Rows/Group1/stealth").visible and current_scene.get_node("Training/Rows/Group1/perception").button_pressed, "Background change clears valid Expertise or keeps invalid Expertise")
	await press("Back")
	await press("Back")
	await press("Back")
	await choose("Background", "Acolyte")
	await press("Next")
	await preload("creation_points.gd").finish(self)
	await press("Next")
	require(current_scene.get_node("TrainingFixed").text.contains("Insight") and current_scene.get_node("TrainingFixed").text.contains("Religion"), "Acolyte fixed skills missing")
	await pick(1, "religion")
	require(not current_scene.get_node("Next").disabled, "Background Religion cannot fulfill Rogue Expertise")
	await background_captures("Acolyte", "Trasfondo de acólito")
	await press("Back")
	await press("Back")
	await press("Back")
	await choose("Background", "Soldier")
	await press("Next")
	await preload("creation_points.gd").finish(self)
	await press("Next")
	require(current_scene.get_node("TrainingFixed").text.contains("Athletics") and current_scene.get_node("TrainingFixed").text.contains("Intimidation"), "Soldier fixed skills missing")
	require(not current_scene.get_node("Training/Rows/Group1/religion").visible and current_scene.get_node("Training/Rows/Group1/perception").button_pressed, "Background change must drop lost Religion Expertise and retain Perception")
	await pick(1, "athletics")
	require(not current_scene.get_node("Next").disabled, "Soldier Rogue completes Training with background skills")
	await background_captures("Soldier", "Trasfondo de soldado")
	await press("Back")
	await choose("Choices", "Fighter")
	await press("Next")
	await complete_mastery("Fighter")
	# A single choice is a set of radio buttons, each with its bonus beside it.
	var styles: Control = current_scene.get_node("Training/Rows/Group0")
	var defense: CheckBox = styles.get_node("defense")
	var archery: CheckBox = styles.get_node("archery")
	require(defense.is_visible_in_tree() and archery.button_group != null and archery.button_group == defense.button_group and not defense.button_pressed and not archery.button_pressed and current_scene.get_node("Next").disabled, "Fighter must choose a starting style from radio buttons")
	var benefit: Label = styles.get_node("archeryBenefit")
	require(benefit.text == "+2 to attack rolls with Ranged weapons." and benefit.position.x >= archery.position.x + archery.size.x and archery.size.x < styles.size.x * 0.6, "Choices take only the width they need, with their bonus to the right")
	require(current_scene.get_node("Training/Rows/Group0").get_index() == 0 and not current_scene.get_node("Training/Rows/Group0/acrobatics").visible, "Style must appear first without Rogue controls")
	require(current_scene.get_node("Training/Rows/Group1/acrobatics").button_pressed and current_scene.get_node("Training/Rows/Group1/persuasion").button_pressed, "Fighter keeps compatible Rogue skill selections up to its limit")
	archery.grab_focus()
	await keyboard(KEY_SPACE)
	require(archery.button_pressed and archery.has_focus() and not current_scene.get_node("Next").disabled, "Keyboard Archery choice must complete training and retain focus")
	await press("Next")
	await press("Back")
	require(archery.button_pressed, "Back must preserve the chosen style")
	await pick(0, "great_weapon_fighting")
	require(styles.get_node("great_weapon_fighting").button_pressed and not archery.button_pressed and not current_scene.get_node("Next").disabled, "GWF completes starting style choice")
	await pick(0, "defense")
	require(defense.button_pressed and not styles.get_node("great_weapon_fighting").button_pressed and not current_scene.get_node("Next").disabled, "Changing style must replace its selection")
	for locale in locales:
		TranslationServer.set_locale(locale)
		await press("Back")
		await press("Next")
		require(defense.button_pressed and defense.text == ("Defense" if locale == "en" else "Defensa"), "Translated radio button must keep Defense")
		for size in [Vector2i(1120, 800), Vector2i(1920, 1080)]:
			root.size = size
			await settle()
			current_scene.get_node("Training").scroll_vertical = 0
			await settle()
			await capture("style-" + locale + "-" + str(size.x))
	TranslationServer.set_locale("en")
	root.size = Vector2i(1120, 800)
	await press("Back")
	await press("Next")
	await press("Back")
	await choose("Choices", "Rogue")
	await press("Next")
	require(not defense.visible and current_scene.get_node("Next").disabled and current_scene.get_node("Training/Rows/Group0/acrobatics").button_pressed, "Returning to Rogue keeps valid skills and requires its missing choices")
	for skill in ["acrobatics", "investigation", "perception", "persuasion"]:
		await pick(0, skill)
	await pick(1, "perception")
	await pick(1, "investigation")
	await complete_mastery("Rogue")
	current_scene.get_node("Training/Rows/Group1/perception").grab_focus()
	await settle()
	await capture("training-rogue-expertise")
	await press("Next")
	await press("Next")
	await press("Next")
	var sheet: String = current_scene.get_node("Sheet").sheet_text()
	require(sheet.contains("Supported training choices complete") and sheet.contains("Perception +") and sheet.contains("Rogue Expertise") and sheet.contains("Soldier background") and sheet.contains("Athletics +") and sheet.contains("Intimidation +"), "Sheet lacks bonuses or sources")
	await press("AddParty")
	require(current_scene.get_node("PartyPanel/Sheet").get_parsed_text().contains("Supported training choices complete"), "Adding to party lost training")
	print("Training UI checks passed: all twelve class skill lists, keyboard, limits, dependent Expertise, Back, background/class changes, sheet and party.")
	quit(0)
