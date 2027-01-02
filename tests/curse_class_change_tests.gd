extends SceneTree

const EXPLORATION_INPUT = preload("exploration_test_input.gd")

# Curse's change of class on the real town screen (classcal.pas, ChangeClass,
# the party menu's Human Change Class at a hall): in Tilverton's training
# hall the human fighter is offered its change, picks Cleric among the
# classes it qualifies for and is a level 1 cleric, which its party card then
# shows; it is never offered the change again. Run by
# tests/curse_class_change.cmake with --hall-save=<a Curse save of a human
# fighter of 18s a step from Tilverton's training hall, facing it>.

const SAVE_NAME := "Tilverton hall"

var hall_save := ""

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--hall-save="): hall_save = arg.trim_prefix("--hall-save=")
	call_deferred("run_checks")

func require(condition: bool, message: String) -> void:
	if not condition:
		push_error(message)
		quit(1)
		assert(condition, message)

func settle(frames := 8) -> void:
	for frame in range(frames): await process_frame

func node(path: String) -> Node:
	return current_scene.get_node_or_null(path) if current_scene else null

func town() -> Node:
	return node("CampaignTown")

func press(path: String) -> void:
	var button: Button = node(path)
	require(button != null and button.is_visible_in_tree() and not button.disabled, "Unavailable control: " + path)
	button.pressed.emit()
	await settle()

func dialogue() -> String:
	return str(town().get_node("%Dialogue").call("current_passage")).strip_edges()

func exploring() -> bool:
	return not town().get_node("%Forward").disabled

# A title on screen, OpenGoldBox's or the game's own pictures: a key passes each.
func pass_title() -> void:
	for screen in range(10):
		var scene := current_scene
		if scene == null or scene.name != "Startup": return
		var lettering: TextureRect = scene.get_node("ImageFit/Image/Text")
		if not scene.get_node("GameTitle").visible and not (lettering.visible and lettering.texture != null): return
		var event := InputEventKey.new()
		event.keycode = KEY_SPACE
		event.pressed = true
		Input.parse_input_event(event)
		for frame in range(6): await process_frame

# Startup's menus to Curse's saved game: OpenGoldBox's title, Pick game,
# Curse's button, its title and its menu's Continue.
func continue_curse() -> void:
	await pass_title()
	var menu: Window = current_scene.get_node("MainMenu")
	require(menu.visible, "The main menu must show")
	menu.get_node("Buttons/PickGame").pressed.emit()
	await settle()
	current_scene.get_node("GamePicker/Buttons/Games/CURSE").pressed.emit()
	await settle()
	await pass_title()
	var game_menu: Window = current_scene.get_node("GameMenu")
	require(game_menu.visible and not game_menu.get_node("Buttons/Continue").disabled, "Curse's menu offers its save")
	game_menu.get_node("Buttons/Continue").pressed.emit()
	for wait in range(4): await settle()
	require(current_scene != null and current_scene.name == "CharacterCreation", "Continue opens the game")
	var roster: ItemList = node("PartyPanel/Roster")
	require(roster.item_count == 1, "The saved party loads")
	if not node("PartyPanel").is_visible_in_tree(): await press("Party")
	await press("PartyPanel/ActionRow2/Explore")
	for wait in range(60):
		if town() != null and exploring(): break
		await settle(4)
	require(town() != null and exploring(), "The party explores Tilverton")

func place_save() -> void:
	var saves := ProjectSettings.globalize_path("user://saves/CURSE")
	DirAccess.make_dir_recursive_absolute(saves)
	var file := saves.path_join(SAVE_NAME.to_utf8_buffer().hex_encode() + ".ogs")
	require(DirAccess.copy_absolute(hall_save, file) == OK, "Cannot place the Curse save " + hall_save)

func choices() -> Array:
	var list: ItemList = town().get_node("%Choices")
	var items := []
	if not list.is_visible_in_tree(): return items
	for i in range(list.item_count): items.append(list.get_item_text(i))
	return items

# Picks the choice that is `text` and continues; false if none is.
func choose(text: String) -> bool:
	var list: ItemList = town().get_node("%Choices")
	for i in range(list.item_count):
		if list.get_item_text(i) == text:
			list.select(i)
			list.item_selected.emit(i)
			await press("CampaignTown/%Continue")
			return true
	return false

# Goes on past the hall's words until `text` is among the choices.
func wait_for_choice(text: String) -> void:
	for wait in range(30):
		if choices().has(text): return
		var go_on: Button = town().get_node("%Continue")
		if choices().is_empty() and go_on.is_visible_in_tree() and not go_on.disabled:
			go_on.pressed.emit()
		await settle(4)

func card() -> String:
	var row: Button = town().get_node("%PartyList/Rows/Member0")
	return row.get_node("Detail").text

func run_checks() -> void:
	place_save()
	change_scene_to_file("res://scenes/startup.tscn")
	await settle()
	await continue_curse()
	require(card().contains("Fighter"), "The fighter's card names its class: " + card())

	require(not town().get_node("%Forward").disabled, "The party can move from this save")
	EXPLORATION_INPUT.tap(root, KEY_UP)
	await settle()
	await wait_for_choice("YES")
	require(dialogue().contains("DO YOU WANT TO TRAIN?") and choices().has("YES"), "The hall asks: " + dialogue())
	await choose("YES")
	await wait_for_choice("Gareth: change class")
	require(choices().has("Gareth: change class"), "The hall offers the human its change of class: " + str(choices()))
	await choose("Gareth: change class")
	var offered := choices()
	require(dialogue().contains("Pick a new class for Gareth.") and offered.has("Cleric") and not offered.has("Fighter"),
		"The classes it qualifies for, not its own: " + str(offered))
	await choose("Cleric")
	require(dialogue().contains("Gareth is now a 1st level Cleric."), "It is a cleric now: " + dialogue())
	require(not choices().has("Gareth: change class"), "It is never offered the change again: " + str(choices()))
	var cancel: Button = town().get_node("%LeaveTemple")
	require(cancel.is_visible_in_tree() and cancel.text == "Cancel", "Curse's hall offers Cancel below its list: " + cancel.text)
	await press("CampaignTown/%LeaveTemple")
	require(dialogue().contains("DO YOU WANT TO TRAIN?") and choices() == ["YES", "NO"],
		"Cancel returns to the hall's question: " + dialogue())
	await choose("NO")
	for wait in range(40):
		if exploring(): break
		var go_on: Button = town().get_node("%Continue")
		if go_on.is_visible_in_tree() and not go_on.disabled: go_on.pressed.emit()
		await settle(4)
	require(card().contains("Cleric"), "Its card names its new class: " + card())
	print("Curse class change passed: the hall changes the human fighter into a level 1 cleric.")
	quit(0)
