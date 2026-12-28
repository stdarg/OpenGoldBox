extends SceneTree

const EXPLORATION_INPUT = preload("exploration_test_input.gd")

# Treasures' camp on the real town screen (camp.pas, CampMainMenu): as the
# camp opens, the romance's scene is told before the camp dialog shows
# (eclvm.pas, EnterCamp; romance.pas, UpdateRelationship); the dialog names
# the crystals the party holds and offers Fix and, while the party holds
# Amanitas's crown, Crown. Crown tells the luck; Fix heals the wounded member
# as the casters' slots allow. Run by tests/treasure_camp.cmake with
# --camp-save=<a Treasures save of a party in the fortress, a member wounded,
# the crown and the red and blue crystals held, the fighter and the paladin in
# love with their scene due>. With --fight-save=<the party in tunnels where
# monsters wander> it checks instead that the fighter reads both items in the fight.

const SAVE_NAME := "Fortress camp"

var camp_save := ""
var fight_save := false
var hp_pattern := RegEx.new()

func _initialize() -> void:
	hp_pattern.compile("HP (-?\\d+)/(\\d+)")
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--camp-save="): camp_save = arg.trim_prefix("--camp-save=")
		if arg.begins_with("--fight-save="):
			camp_save = arg.trim_prefix("--fight-save=")
			fight_save = true
	call_deferred("run_checks")

func require(condition: bool, message: String) -> bool:
	if not condition:
		push_error(message)
		quit(1)
		assert(condition, message)
	return condition

func settle(frames := 8) -> void:
	for frame in range(frames): await process_frame

func node(path: String) -> Node:
	return current_scene.get_node_or_null(path) if current_scene else null

func town() -> Node:
	return node("CampaignTown")

func press(path: String) -> void:
	var button: Button = node(path)
	require(button != null and not button.disabled, "Unavailable control: " + path)
	if button.is_visible_in_tree():
		button.pressed.emit()
	else:
		require(EXPLORATION_INPUT.move(root, button.name), "Unavailable control: " + path)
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

# Startup's menus to Treasures' saved game: OpenGoldBox's title, Pick game,
# Treasures' button, its title and its menu's Continue.
func continue_treasures() -> void:
	await pass_title()
	var menu: Window = current_scene.get_node("MainMenu")
	require(menu.visible, "The main menu must show")
	menu.get_node("Buttons/PickGame").pressed.emit()
	await settle()
	current_scene.get_node("GamePicker/Buttons/Games/TREASURE").pressed.emit()
	await settle()
	await pass_title()
	var game_menu: Window = current_scene.get_node("GameMenu")
	require(game_menu.visible and not game_menu.get_node("Buttons/Continue").disabled, "Treasures' menu offers its save")
	game_menu.get_node("Buttons/Continue").pressed.emit()
	for wait in range(4): await settle()
	require(current_scene != null and current_scene.name == "CharacterCreation", "Continue opens the game")
	var roster: ItemList = node("PartyPanel/Roster")
	require(roster.item_count == 6, "The saved party loads")
	if not node("PartyPanel").is_visible_in_tree(): await press("Party")
	await press("PartyPanel/ActionRow2/Explore")
	for wait in range(60):
		if town() != null and exploring(): break
		await settle(4)
	require(town() != null and exploring(), "The party explores the fortress")

func place_save() -> void:
	var saves := ProjectSettings.globalize_path("user://saves/TREASURE")
	DirAccess.make_dir_recursive_absolute(saves)
	var file := saves.path_join(SAVE_NAME.to_utf8_buffer().hex_encode() + ".ogs")
	require(DirAccess.copy_absolute(camp_save, file) == OK, "Cannot place the Treasures save " + camp_save)

# Plays on after a camp: each key the session waits for, until the party
# explores again.
func play_on() -> void:
	for wait in range(80):
		if exploring(): return
		var go_on: Button = town().get_node("%Continue")
		if go_on.is_visible_in_tree() and not go_on.disabled:
			go_on.pressed.emit()
		await settle(4)

# The wounded fighter's last two items, a lucky paper and a map, are read from
# the inventory (viewchar.pas, ReadLuckyPaper and ShowItemMap).
func read_items() -> void:
	town().get_node("%PartyList/Rows/Member0").emit_signal("inventory_requested")
	await settle()
	var items: ItemList = town().get_node("InventoryPanel/%Items")
	var page: AcceptDialog = town().get_node("%ItemPage")
	var map: TextureRect = page.get_node("Rows/Map")
	var text: Label = page.get_node("Rows/Text")
	for shows_map in [false, true]:
		var row := items.item_count - (1 if shows_map else 2)
		items.select(row)
		items.item_selected.emit(row)
		await settle()
		await press("CampaignTown/InventoryPanel/%UseItem")
		require(page.visible and map.visible == shows_map and text.visible != shows_map,
			"Use shows " + ("the map" if shows_map else "the lucky paper"))
		if shows_map:
			require(map.texture != null and map.texture.get_size() == Vector2(128, 128), "The map is drawn whole")
		else:
			require(text.text.contains("@"), "The green crystal's letters are hidden: " + text.text)
		page.hide()
		await settle()
	await press("CampaignTown/InventoryPanel/%Close")

func fight() -> Node:
	return node("CampaignCombat")

# Only the acting member can read either item in combat.
func readable() -> Array[TreeItem]:
	var found: Array[TreeItem] = []
	var window: Window = fight().get_node("CombatInventory")
	var items: Tree = window.get_node("%Items")
	for row in items.get_root().get_children():
		var data: Dictionary = row.get_metadata(1)
		if data.uses.any(func(action): return action.label == tr("Read")):
			found.append(row)
	return found

func open_acting_inventory() -> Window:
	for down in [true, false]:
		var event := InputEventKey.new()
		event.keycode = KEY_U
		event.pressed = down
		root.push_input(event)
	await settle()
	return fight().get_node("CombatInventory")

func read_in_a_fight() -> bool:
	var inputs := 0
	while fight() == null and inputs < 80:
		var go_on: Button = town().get_node("%Continue")
		if exploring():
			for step in ["Forward", "TurnAround"]:
				if exploring() and fight() == null:
					inputs += 1
					await press("CampaignTown/%" + step)
		elif go_on.is_visible_in_tree() and not go_on.disabled:
			inputs += 1
			go_on.pressed.emit()
		await settle(4)
	if not require(fight() != null, "Pacing the tunnels meets a fight"):
		return false
	var others := 0
	var fighter_turn := false
	while fight() != null and others < 8:
		var end: Button = fight().get_node("%End")
		if end.is_visible_in_tree() and not end.disabled:
			var party_rows := fight().get_node("PartyRowsBounds")
			var slot: int = party_rows.get("_acting_slot")
			var rows: Array = party_rows.get("_rows")
			if slot >= 0 and String(rows[slot]["name"]).nocasecmp_to("Fighter") == 0:
				fighter_turn = true
				break
			var other_inventory := await open_acting_inventory()
			if not require(readable().is_empty(), "Only the fighter's turn offers the lucky paper and map"):
				return false
			other_inventory.call("close")
			others += 1
			end.pressed.emit()
		await settle(4)
	if not require(fighter_turn, "The fighter has a turn"):
		return false
	var page: AcceptDialog = fight().get_node("%ItemPage")
	for n in range(2):
		var inventory := await open_acting_inventory()
		var documents := readable()
		if not require(documents.size() == 2, "Reading takes no action: both documents can still be read"):
			return false
		inventory.call("select_inventory_id", documents[n].get_metadata(0))
		await press("CampaignCombat/CombatInventory/%Use")
		var shows_map: bool = n == 1
		if not require(page.visible and page.get_node("Rows/Map").visible == shows_map and page.get_node("Rows/Text").visible != shows_map,
			"Use shows " + ("the map" if shows_map else "the lucky paper")):
			return false
		if not shows_map and not require(page.get_node("Rows/Text").text.contains("@"), "The green crystal's letters are hidden"):
			return false
		if OS.get_cmdline_user_args().has("--capture"):
			await settle(20)
			root.get_texture().get_image().save_png(camp_save + (".map.png" if shows_map else ".paper.png"))
		page.hide()
		await settle()
	return true

func run_checks() -> void:
	place_save()
	change_scene_to_file("res://scenes/startup.tscn")
	await settle()
	await continue_treasures()
	if fight_save:
		if await read_in_a_fight():
			print("Treasures fight passed: the lucky paper and the map are read on their bearer's turn, which goes on.")
			quit(0)
		return
	await read_items()

	await press("CampaignTown/%Camp")
	var dialog: Window = town().get_node("RestDialog")
	for wait in range(20):
		if dialogue().contains("PALADIN"): break
		await settle(4)
	var scene := dialogue()
	require(not dialog.visible and scene.contains("PALADIN") and scene.contains("FIGHTER"),
		"The romance's scene comes as the camp opens, before its dialog: " + scene)
	await press("CampaignTown/%Continue")
	for wait in range(20):
		if dialog.visible: break
		await settle(4)
	require(dialog.visible, "Camp opens the camp dialog after the scene")
	for button in ["Start", "Fix", "Crown", "Finish"]:
		var shown: Button = dialog.get_node(button)
		require(shown.visible and not shown.disabled, "The camp dialog offers " + button)
	var info: String = dialog.get_node("Info").get_parsed_text()
	require(info.contains("The party has acquired the...") and info.contains("Red crystal") and info.contains("Blue crystal") and not info.contains("Green crystal"),
		"The camp names the crystals held: " + info)
	await press("CampaignTown/RestDialog/Crown")
	require(not dialog.visible, "Crown puts the dialog away")
	var reading := dialogue()
	require(reading.length() > 40 and reading == reading.to_upper(), "Crown tells Amanitas's luck reading: " + reading)

	var hurt := party_hp()
	await press("CampaignTown/%Camp")
	for wait in range(20):
		if dialog.visible: break
		await settle(4)
	require(dialog.visible and not dialogue().contains("PALADIN"), "Camp opens the camp dialog again, the scene told once")
	await press("CampaignTown/RestDialog/Fix")
	await play_on()
	require(exploring(), "The party explores after the Fix: " + dialogue())
	require(party_hp() > hurt, "The Fix heals the wounded member: " + str(hurt) + " -> " + str(party_hp()) + "; " + dialogue())
	print("Treasures camp passed: the lucky paper and the map are read, the romance's scene as the camp opens, the crystals named, Crown tells the luck, Fix heals the party.")
	quit(0)
