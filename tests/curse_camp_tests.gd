extends SceneTree

# Curse's camp on the real town screen (camp.pas, CampMainMenu): the camp
# dialog offers Fix, and Fix heals the unconscious fighter with the cleric's
# cures, the party exploring again after it (CampFixMenu). Run by
# tests/curse_camp.cmake with --camp-save=<a Curse save of a cleric and a
# fighter in Tilverton, the fighter at 0 Hit Points, camps not interrupted>.

const SAVE_NAME := "Tilverton camp"

var camp_save := ""
var hp_pattern := RegEx.new()

func _initialize() -> void:
	hp_pattern.compile("HP (-?\\d+)/(\\d+)")
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--camp-save="): camp_save = arg.trim_prefix("--camp-save=")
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

func party_hp() -> int:
	var total := 0
	for slot in range(8):
		var row: Button = town().get_node_or_null("%PartyList/Rows/Member" + str(slot))
		if row == null or not row.visible: continue
		var found := hp_pattern.search(row.tooltip_text)
		if found: total += int(found.get_string(1))
	return total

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
	require(roster.item_count == 2, "The saved party loads")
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
	require(DirAccess.copy_absolute(camp_save, file) == OK, "Cannot place the Curse save " + camp_save)

# Plays on after a camp: each key the session waits for, until the party
# explores again.
func play_on() -> void:
	for wait in range(80):
		if exploring(): return
		var go_on: Button = town().get_node("%Continue")
		if go_on.is_visible_in_tree() and not go_on.disabled:
			go_on.pressed.emit()
		await settle(4)

func run_checks() -> void:
	place_save()
	change_scene_to_file("res://scenes/startup.tscn")
	await settle()
	await continue_curse()

	var hurt := party_hp()
	await press("CampaignTown/%Camp")
	var dialog: Window = town().get_node("RestDialog")
	for wait in range(20):
		if dialog.visible: break
		await settle(4)
	require(dialog.visible, "Camp opens the camp dialog")
	for button in ["Start", "Fix", "Finish"]:
		var shown: Button = dialog.get_node(button)
		require(shown.visible and not shown.disabled, "The camp dialog offers " + button)
	await press("CampaignTown/RestDialog/Fix")
	await play_on()
	require(exploring(), "The party explores after the Fix: " + dialogue())
	require(party_hp() > hurt, "The Fix heals the fallen fighter: " + str(hurt) + " -> " + str(party_hp()) + "; " + dialogue())
	print("Curse camp passed: the camp dialog offers Fix, and Fix heals the party.")
	quit(0)
