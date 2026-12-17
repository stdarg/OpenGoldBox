extends SceneTree

# D&D creation now uses a limited point budget. Neither the old character
# editor nor Unlimited Adventures' per-roll override may bypass that budget.
# Pool of Radiance opens the creation scene with --original-rules. Another
# game starts from the startup scene with --game=FOLDER and --rules=original
# (Unlimited Adventures with --ua-design=FOLDER too), run by
# tests/settings_check.cmake; --rules=srd checks that the SRD's party screen
# offers no Modify. --shots=DIR saves the screens in a windowed run.

var folder := ""
var srd := false
var ua_design := ""
var shots := ""
var krynn_cleric := false

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--game="): folder = arg.trim_prefix("--game=")
		if arg == "--rules=srd": srd = true
		if arg == "--cleric-deity-check": krynn_cleric = true
		if arg.begins_with("--ua-design="): ua_design = arg.trim_prefix("--ua-design=")
		if arg.begins_with("--shots="): shots = arg.trim_prefix("--shots=")
	call_deferred("run_checks")

func require(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		quit(1)
		assert(condition, message)

func settle(frames := 6) -> void:
	for frame in range(frames): await process_frame

func shot(name: String) -> void:
	if shots.is_empty(): return
	DirAccess.make_dir_recursive_absolute(shots)
	await settle()
	RenderingServer.force_draw(false)
	await process_frame
	root.get_texture().get_image().save_png(shots.path_join(name + ".png"))

func press(node: Node, path: String) -> void:
	var button: Button = node.get_node(path)
	var status: Label = current_scene.get_node_or_null("Status")
	var page: Label = current_scene.get_node_or_null("PageTitle")
	require(button.is_visible_in_tree() and not button.disabled, "Unavailable control: " + path +
		(" on " + page.text if page else "") + (" (" + status.text + ")" if status else ""))
	button.pressed.emit()
	await settle()

func key(code: Key) -> void:
	for down in [true, false]:
		var event := InputEventKey.new()
		event.keycode = code
		event.pressed = down
		Input.parse_input_event(event)
		await process_frame
	await settle()

func choose(text: String) -> void:
	var list: ItemList = current_scene.get_node("Choices")
	for i in range(list.item_count):
		if list.get_item_text(i) == text or list.get_item_text(i) == TranslationServer.translate(text):
			require(not list.is_item_disabled(i), "Disabled choice: " + text)
			list.select(i)
			list.item_selected.emit(i)
			await settle()
			return
	require(false, "Missing choice: " + text)

func game_files_here() -> bool:
	if folder.is_empty() or folder == "POOLRAD": return true
	var here := StartupView.game_folder(folder)
	var game_file: String = {"UA": "CKIT.EXE", "DQK": "DQK.EXE"}.get(folder, "CBODY.DAX")
	if folder == "UA" and not DirAccess.dir_exists_absolute(ua_design): return false
	return not here.is_empty() and FileAccess.file_exists(here.path_join(game_file))

# The startup scene with --game and --rules goes to the creation screen;
# Unlimited Adventures asks for its design first.
func reach_creation() -> void:
	for wait in range(600):
		await process_frame
		var scene := current_scene
		if scene == null: continue
		if scene.name == "CharacterCreation": break
		var dialog: Window = scene.get_node_or_null("FolderQuestions/PathDialog")
		if dialog and dialog.visible and not ua_design.is_empty():
			dialog.get_node("Path").text = ua_design
			dialog.get_node("Continue").pressed.emit()
			await settle()
			continue
		var game_menu: Window = scene.get_node_or_null("GameMenu")
		if game_menu and game_menu.visible:
			game_menu.get_node("Buttons/NewParty").pressed.emit()
			await settle()
	require(current_scene != null and current_scene.name == "CharacterCreation", folder + " must reach the creation screen")
	await settle()

func fill_choices(container: Node) -> void:
	for tick in range(100):
		var next: CheckBox = null
		for box in container.find_children("*", "CheckBox", true, false):
			var check := box as CheckBox
			if check.is_visible_in_tree() and not check.disabled and not check.button_pressed:
				next = check
				break
		if next == null: return
		next.set_pressed(true)
		await settle(2)

func make_character(class_name_shown: String) -> void:
	var name: LineEdit = current_scene.get_node("Name")
	name.text = "Tordek"
	name.text_changed.emit(name.text)
	await settle()
	await choose("Human")
	await press(current_scene, "Next")
	await choose(class_name_shown)
	if krynn_cleric:
		# The Class page names what each deity grants its cleric.
		var page: String = current_scene.get_node("Description").get_parsed_text()
		for fact in ["Its deity grants spells of its own", "Granted spells a day", "Kiri-Jolith", "Remove Curse; Bless; Charm Person", "Spells known at the start", "Cleric scrolls", "Casts their spells every time"]:
			require(page.contains(fact), "The cleric's class page says \"%s\"" % fact)
	if folder == "TREASURE":
		# Treasures keeps helms from its magic-users, and its ring of wizardry
		# from everyone else.
		var page: String = current_scene.get_node("Description").get_parsed_text()
		for fact in ["Helms", "Rings"]:
			require(page.contains(fact), "The magic-user's class page has a row of %s" % fact)
	await press(current_scene, "Next")
	await choose("Neutral Good" if class_name_shown != "Paladin" else "Lawful Good")
	if krynn_cleric:
		var faith: OptionButton = current_scene.get_node("Background")
		require(not faith.get_global_rect().intersects(current_scene.get_node("Choices").get_global_rect()), "Deity and alignment must not overlap")
		require(faith.is_visible_in_tree() and current_scene.get_node("BackgroundLabel").text == "Deity", "The native cleric exposes the existing deity selector")
		var selected := false
		for i in range(faith.item_count):
			if faith.get_item_text(i) == "Mishakal":
				require(not faith.is_item_disabled(i), "Mishakal accepts the good cleric")
				faith.select(i)
				faith.item_selected.emit(i)
				selected = true
				await settle()
				break
		require(selected and faith.get_item_text(faith.selected) == "Mishakal", "The cleric keeps the selected deity")
		root.size = Vector2i(1920, 1080)
		await settle()
		require(not faith.get_global_rect().intersects(current_scene.get_node("Choices").get_global_rect()), "Wide alignment list leaves room for the deity")
		await shot("krynn-cleric-deity")
		root.size = Vector2i(1120, 800)
		await settle()
	await press(current_scene, "Next")
	require(not current_scene.get_node("Background").is_visible_in_tree(), "No deity choice on Attributes")
	if krynn_cleric:
		await press(current_scene, "Back")
		var retained: OptionButton = current_scene.get_node("Background")
		require(retained.is_visible_in_tree() and retained.get_item_text(retained.selected) == "Mishakal", "Back preserves the cleric's deity on Alignment")
		await press(current_scene, "Next")
	await press(current_scene, "Attributes/Main/Scroll/Body/Tables/ScoresColumn/Budget/Roll")
	if folder in ["COK", "DKK"]:
		require(current_scene.get_node("SwapHint").text.contains("Steel"), "Champions creation shows starting steel")
	var on_roll: Button = current_scene.get_node("ModifyRoll")
	require(not on_roll.visible, "No unrestricted editing on the roll")
	await shot("attributes")
	await preload("creation_points.gd").finish(self)
	await settle()
	for page in range(6):
		if current_scene.get_node("AddParty").is_visible_in_tree(): break
		if current_scene.get_node("Training").is_visible_in_tree():
			await fill_choices(current_scene.get_node("Training"))
		await press(current_scene, "Next")
	await press(current_scene, "AddParty")
	require(current_scene.get_node("PartyPanel/Roster").item_count == 1, "The character joins the party")

func run_checks() -> void:
	if not game_files_here():
		print("Skipped: " + folder + "'s files are not here.")
		quit(0)
		return
	if folder.is_empty():
		change_scene_to_file("res://scenes/character_creation.tscn")
		await settle()
	else:
		change_scene_to_file("res://scenes/startup.tscn")
		await settle()
		await reach_creation()
	root.size = Vector2i(1120, 800)
	await settle()
	var screen := current_scene
	var modify: Button = screen.get_node("PartyPanel/ActionRow1/Modify")
	if srd:
		await press(screen, "Party")
		require(not modify.visible, "The SRD's party screen offers no Modify")
		print("Modify view passed: the SRD offers none.")
		quit(0)
		return
	await make_character("Cleric" if krynn_cleric else "Magic-User" if folder == "TREASURE" else "Fighter")
	require(not modify.visible, "No unrestricted editing after joining the party")
	await shot("party-after-creation")
	print("Modify view passed: " + (folder if not folder.is_empty() else "POOLRAD") + ".")
	quit(0)
