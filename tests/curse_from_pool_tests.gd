extends SceneTree

# Curse's Add Character to Party, From Where: Pool, on the real party screen:
# a Curse game under the original rules picks a Pool of Radiance save, sees its
# characters with their classes and levels, and brings one in with its levels
# and items, while the party's six PC positions last; From Where: Curse
# brings in a character the original Curse saved (its SAVE folder's saved
# games, found with Curse's files). Run by
# tests/curse_from_pool.cmake with --pool-save=<a Pool of Radiance save under
# the original rules>; --pool-game plays Pool of Radiance instead, whose party
# screen does not offer it.

const SAVE_NAME := "Pool veterans"
const POOL_ORIGINAL := "Saved in the original Pool of Radiance"
const CURSE_ORIGINAL := "Saved in the original Curse of the Azure Bonds"

var pool_save := ""
var pool_game := false

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--pool-save="): pool_save = arg.trim_prefix("--pool-save=")
		if arg == "--pool-game": pool_game = true
	call_deferred("run_checks")

func require(condition: bool, message: String) -> bool:
	if not condition:
		push_error(message)
		quit(1)
		assert(condition, message)
	return condition

func settle() -> void:
	for frame in range(8): await process_frame

func press(node: Node, path: String) -> void:
	var button: Button = node.get_node(path)
	require(button.visible and not button.disabled, "Unavailable control: " + path)
	button.pressed.emit()
	await settle()

func pick(list: ItemList, index: int) -> void:
	list.select(index)
	list.item_selected.emit(index)
	await settle()

func rows(list: ItemList) -> Array:
	var texts := []
	for i in range(list.item_count): texts.append(list.get_item_text(i))
	return texts

# A title on screen, OpenGoldBox's, Pool of Radiance's new one or a game's own
# pictures (TITLE.DAX): a key passes each.
func pass_title() -> void:
	for screen in range(8):
		var scene := current_scene
		if scene == null or scene.name != "Startup": return
		var lettering: TextureRect = scene.get_node("ImageFit/Image/Text")
		if not scene.get_node("GameTitle").visible and not (lettering.visible and lettering.texture != null): return
		var event := InputEventKey.new()
		event.keycode = KEY_SPACE
		event.pressed = true
		Input.parse_input_event(event)
		for frame in range(6): await process_frame

# Startup's menus to the new game's question for the game (the user's design,
# 2026-11-14): OpenGoldBox's title, Pick game, the game's button, its title and
# its menu's Create new party.
func pick_game(folder := "POOLRAD") -> void:
	await pass_title()
	var menu: Window = current_scene.get_node("MainMenu")
	require(menu.visible and menu.exclusive, "The main menu must show")
	menu.get_node("Buttons/PickGame").pressed.emit()
	await settle()
	current_scene.get_node("GamePicker/Buttons/Games/" + folder).pressed.emit()
	await settle()
	await pass_title()
	var game_menu: Window = current_scene.get_node_or_null("GameMenu")
	if game_menu and game_menu.visible:
		game_menu.get_node("Buttons/NewParty").pressed.emit()
		await settle()

# The new game's first question: the rules it plays by; the original's here.
func answer_original_rules() -> void:
	await settle()
	await pass_title()
	var dialog: Window = current_scene.get_node_or_null("RulesDialog") if current_scene else null
	if dialog and dialog.visible:
		var rules: OptionButton = dialog.get_node("Rows/Rules")
		rules.select(0)
		rules.item_selected.emit(0)
		dialog.get_node("Rows/Begin").pressed.emit()
		await settle()
		await settle()

# The save a player left in Pool of Radiance, among the game's own saves.
func place_pool_save() -> void:
	var saves := ProjectSettings.globalize_path("user://saves")
	DirAccess.make_dir_recursive_absolute(saves)
	var file := saves.path_join(SAVE_NAME.to_utf8_buffer().hex_encode() + ".ogs")
	require(DirAccess.copy_absolute(pool_save, file) == OK, "Cannot place the Pool of Radiance save " + pool_save)

# The party screen's sheet: the character sheet of issue 862 for a D&D member
# under the original rules, the text sheet otherwise.
func party_sheet(screen: Node) -> String:
	var page: Control = screen.get_node("PartyPanel/CharacterSheet")
	return page.sheet_text() if page.visible else screen.get_node("PartyPanel/Sheet").get_parsed_text()

func require_readied_sword(screen: Node, character: String) -> void:
	var items := preload("party_inventory_helpers.gd").read(screen)
	require(items.size() == 1 and items[0].contains(" / ") and items[0].to_lower().contains("long sword"),
		character + " brings a readied long sword: " + str(items))

func run_checks() -> void:
	place_pool_save()
	change_scene_to_file("res://scenes/startup.tscn")
	await settle()
	await pick_game("POOLRAD" if pool_game else "CURSE")
	await answer_original_rules()
	require(current_scene != null and current_scene.name == "CharacterCreation", "The game's button must lead on to the party")
	var screen := current_scene
	await press(screen, "Party")
	var from_pool: Button = screen.get_node("PartyPanel/FromPool")
	if pool_game:
		require(not from_pool.visible, "Pool of Radiance's party screen brings no one from Pool of Radiance")
		print("Curse from Pool passed: Pool of Radiance's party screen does not offer it.")
		quit(0)
		return
	require(from_pool.text == "Add from Pool or Curse", "The party screen offers Pool's and Curse's characters: " + from_pool.text)
	await press(screen, "PartyPanel/FromPool")
	var dialog: Window = screen.get_node("FromPoolModal")
	require(dialog.visible, "Add from Pool or Curse opens its dialog")
	var saves: ItemList = dialog.get_node("Margin/Rows/Lists/SaveColumn/Saves")
	require(rows(saves) == [SAVE_NAME, POOL_ORIGINAL, CURSE_ORIGINAL],
		"The dialog lists the Pool of Radiance save and the original games' saves: " + str(rows(saves)))
	await pick(saves, 0)
	var members: ItemList = dialog.get_node("Margin/Rows/Lists/MemberColumn/Members")
	var shown := rows(members)
	require(shown.size() == 7 and shown.slice(0, 2) == ["Gareth / Fighter / Level 2", "Elmira / Cleric / Level 1"],
		"The save's seven characters show with their classes and levels: " + str(shown))
	await pick(members, 0)
	await press(dialog, "Margin/Rows/Buttons/Add")
	var add: Button = dialog.get_node("Margin/Rows/Buttons/Add")
	var status: Label = dialog.get_node("Margin/Rows/Status")
	require(add.disabled and status.text == "Brought into the party.", "A character is brought in once: " + status.text)

	# The party screen shows the fighter as Curse took it in: its levels and
	# experience, and the long sword it had readied, readied still.
	var roster: ItemList = screen.get_node("PartyPanel/Roster")
	require(roster.item_count == 1, "The fighter joins the party")
	var sheet: String = party_sheet(screen)
	require(roster.get_item_text(0).contains("Gareth"), "The roster identifies the fighter")
	for text in ["Fighter 2 ", "2,001 XP"]:
		require(sheet.contains(text), "The fighter's sheet shows " + text + ":\n" + sheet)
	require_readied_sword(screen, "Gareth")
	# Imports cannot bypass the D&D creation budget through Modify.
	var modify: Button = screen.get_node("PartyPanel/ActionRow1/Modify")
	require(not modify.visible, "Imported characters cannot be freely edited")

	# The staged DOS Pool files contain a character saved alone and save A's
	# veteran and NPC. Only the two player characters should be listed.
	await pick(saves, 1)
	var pool_originals := rows(members)
	if not require(pool_originals == ["Dane Backrock / Fighter / Level 1",
			"Dramene / Fighter / Level 6, saved game A"],
			"The DOS Pool characters appear with their classes and levels: " + str(pool_originals)):
		return
	await pick(members, 1)
	await press(dialog, "Margin/Rows/Buttons/Add")
	require(roster.item_count == 2 and status.text == "Brought into the party.", "Dramene joins the party: " + status.text)
	sheet = party_sheet(screen)
	require(roster.get_item_text(1).contains("Dramene"), "The roster identifies the fighter")
	for text in ["Fighter 6 ", "38,512 XP", "13 / 36"]:
		require(sheet.contains(text), "Dramene's sheet shows " + text + ":\n" + sheet)
	require_readied_sword(screen, "Dramene")

	# The staged Curse files have one character in each of saves A and B.
	await pick(saves, 2)
	var originals := rows(members)
	if not require(originals == ["Mathew / Paladin / Level 5, saved game A",
			"Livia / Paladin / Level 1, saved game B"],
			"The DOS Curse characters appear with their classes and levels: " + str(originals)):
		return
	await pick(members, 0)
	require(status.text == "Joins as it was saved: its levels, experience, spells, items and money.",
		"A Curse character joins as it was saved: " + status.text)
	await press(dialog, "Margin/Rows/Buttons/Add")
	require(roster.item_count == 3, "Mathew joins the party")
	sheet = party_sheet(screen)
	require(roster.get_item_text(2).contains("Mathew"), "The roster identifies the paladin")
	for text in ["Paladin 5 ", "25,000 XP", "17 / 49"]:
		require(sheet.contains(text), "Mathew's sheet shows " + text + ":\n" + sheet)
	require_readied_sword(screen, "Mathew")

	# Three more of the Pool save make six player characters; then the
	# cleric cannot come.
	await pick(saves, 0)
	for index in range(2, 5):
		await pick(members, index)
		await press(dialog, "Margin/Rows/Buttons/Add")
	require(roster.item_count == 6, "The party holds six characters: " + str(roster.item_count))
	await pick(members, 1)
	require(add.disabled and status.text == "The party already has six player characters.",
		"No seventh player character comes: " + status.text)
	await press(dialog, "Margin/Rows/Buttons/Close")
	require(not dialog.visible, "Close puts the dialog away")
	print("Curse from Pool passed: the save's characters, their levels, the fighter brought in with its sword, the original games' Dramene and Mathew, and a full party.")
	quit(0)
