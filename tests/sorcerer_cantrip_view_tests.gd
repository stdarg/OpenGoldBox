extends SceneTree

var captures := ""

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--sorcerer-capture="):
			captures = arg.trim_prefix("--sorcerer-capture=")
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
	# A step the screen times (the dice roll) can take more than settle()'s
	# frames on a loaded machine: wait for the control to come on.
	for frame in range(300):
		if not button.disabled:
			break
		await process_frame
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

# A Sage also learns Magic Initiate (Wizard): its spellcasting ability, two
# cantrips and a level-one spell, each the first one still offered.
func complete_initiate() -> void:
	for section in current_scene.get_node("SpellChoices/Rows/BookChoices").get_children():
		if not section.visible or not String(section.name).begins_with("feat_magic_initiate_"):
			continue
		for entry in section.get_children():
			if entry is CheckBox and entry.visible and not entry.disabled and not entry.button_pressed:
				entry.set_pressed(true)
				await settle()

func keyboard(key: Key) -> void:
	for down in [true, false]:
		var event := InputEventKey.new()
		event.keycode = key
		event.pressed = down
		root.push_input(event, true)
		await settle()

func run_checks() -> void:
	change_scene_to_file("res://scenes/character_creation.tscn")
	await settle()
	root.size = Vector2i(1120, 800)
	await settle()
	var name: LineEdit = current_scene.get_node("Name")
	name.text = "Cantrip Sorcerer"
	name.text_changed.emit(name.text)
	await settle()
	await press("Next")
	await press("Next")
	await choose("Background", "Sage")
	for attempt in range(100):
		await press("Roll")
		if current_scene.get_node("Dice5").get_parsed_text().to_int() >= 13: break
	for i in range(6):
		await drag(current_scene.get_node("Dice" + str(i)).get_global_rect().get_center(), current_scene.get_node("Score" + str(i)).get_global_rect().get_center())
	await press("Next")
	await preload("creation_points.gd").finish(self)
	await settle()
	await choose("Choices", "Sorcerer")
	await press("Next")
	var fixed: RichTextLabel = current_scene.get_node("TrainingFixed")
	for label in ["Arcana", "History"]:
		require(fixed.get_parsed_text().contains(label), "Sage fixed training is visible: " + label)
	for locale in ["en", "es"]:
		TranslationServer.set_locale(locale)
		await press("Back")
		await press("Next")
		require(fixed.get_parsed_text().contains("Sage background" if locale == "en" else "Trasfondo de sabio"), "Sage source label is human-readable and localized")
		for size in [Vector2i(1120, 800), Vector2i(1920, 1080)]:
			root.size = size
			await settle()
			await capture("sage-training-" + locale + "-" + str(size.x))
	TranslationServer.set_locale("en")
	await press("Back")
	await press("Next")
	root.size = Vector2i(1120, 800)
	await settle()
	await pick(0, "persuasion")
	await pick(0, "deception")
	await press("Next")
	require(current_scene.get_node("PageTitle").text == "Spell Choices", "Spell Choices follows Training")
	var blast: CheckBox = current_scene.get_node("SpellChoices/Rows/fire_bolt")
	require(not blast.button_pressed, "Interactive choice is explicit")
	blast.grab_focus()
	await keyboard(KEY_SPACE)
	require(blast.button_pressed and blast.has_focus(), "Keyboard selection retains focus")
	require(current_scene.get_node("SpellChoices/Rows/Count").text.ends_with("(1 / 4)"), "Four SRD choices")
	# Sorcerers now prepare spells, and a preparing caster must fill every
	# cantrip and preparation before Name.
	var pending: Label = current_scene.get_node("SpellChoices/Rows/Pending")
	require(current_scene.get_node("Next").disabled and pending.visible,
			"Unfilled starting choices stay pending")
	for spell in ["poison_spray", "ray_of_frost", "shocking_grasp"]:
		var choice: CheckBox = current_scene.get_node("SpellChoices/Rows/" + spell)
		choice.grab_focus()
		await keyboard(KEY_SPACE)
		require(choice.button_pressed and choice.has_focus(), "Keyboard selection: " + spell)
	require(current_scene.get_node("SpellChoices/Rows/Count").text.ends_with("(4 / 4)"), "All four starting choices filled")
	var prepared := "SpellChoices/Rows/BookChoices/prepared"
	require(current_scene.get_node(prepared + "/Count").text == "Prepared spells (0 / 2)",
			"Two prepared spells")
	var ready := 0
	for entry in current_scene.get_node(prepared).get_children():
		if entry is CheckBox and entry.visible and not entry.disabled and ready < 2:
			entry.set_pressed(true)
			await settle()
			ready += 1
	require(not current_scene.get_node("SpellChoices/Rows/Pending").visible, "No starting choice pending")
	await complete_initiate()
	await press("Next")
	require(current_scene.get_node("PageTitle").text == "Combat icon", "Combat icon follows choices")
	await press("Back")
	require(blast.button_pressed, "Back retains choice")
	for locale in ["en", "es"]:
		TranslationServer.set_locale(locale)
		await press("Back")
		await press("Next")
		require(blast.button_pressed and current_scene.get_node("SpellChoices/Rows/shocking_grasp").button_pressed, "Back retains both selected cantrips")
		require(blast.text.contains("Fire Bolt" if locale == "en" else "Descarga de fuego"), "Localized cantrip")
		for size in [Vector2i(1120, 800), Vector2i(1920, 1080)]:
			root.size = size
			await settle()
			await capture("sorcerer-choices-" + locale + "-" + str(size.x))
	TranslationServer.set_locale("en")
	await press("Next")
	await press("Next")
	await press("Next")
	await press("Modifiers")
	for spell in ["Fire Bolt", "Poison Spray", "Ray of Frost", "Shocking Grasp"]:
		require(current_scene.get_node("ModifiersModal/Text").text.contains(spell), "Final sheet retains " + spell)
	require(current_scene.get_node("ModifiersModal/Text").text.contains("Sorcerer cantrips: Charisma"), "Casting source and ability visible")
	print("Sorcerer creator checks passed")
	quit(0)
