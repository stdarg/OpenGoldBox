extends SceneTree

const SAVE_COMPLETION := preload("save_completion.gd")

# Quick save and quick load (the user's decision, 2026-11-20), played on the
# exploration screen as a player does: F9 with no quick save says so; F5
# writes the game's quick save, F9 asks before it loads it and puts back what
# changed since; the in-game menu's Quick save and Quick load do the same; and
# the load screen lists the quick save as "Quick save". Where the menu's Save
# is not allowed, neither is a quick save; in a fight the fight's screen says
# so. Run by tests/settings_check.cmake
# with --game=<folder>, --rules=original or --rules=srd and --default-party;
# skipped without the game's files.

var folder := ""
var rules := ""

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--game="): folder = arg.trim_prefix("--game=")
		if arg.begins_with("--rules="): rules = arg.trim_prefix("--rules=")
	call_deferred("run_checks")

func require(condition: bool, message: String) -> void:
	if not condition:
		push_error(folder + ": " + message)
		quit(1)
		assert(condition, message)

func settle() -> void:
	for frame in range(8): await process_frame

func town() -> Control:
	return current_scene.get_node_or_null("CampaignTown") if current_scene else null

func game_files_here() -> bool:
	if folder == "POOLRAD": return true
	var here := StartupView.game_folder(folder)
	return not here.is_empty() and (FileAccess.file_exists(here.path_join("ITEMS")) or FileAccess.file_exists(here.path_join("ITEMS.1")))

# Each game's saves have their own folder; Pool of Radiance's are where they
# always were.
func quick_save_file() -> String:
	var saves := "user://saves" if folder == "POOLRAD" else "user://saves/" + folder
	return ProjectSettings.globalize_path(saves).path_join("Quick save".to_utf8_buffer().hex_encode() + ".ogs")

func key(code: Key) -> void:
	var event := InputEventKey.new()
	event.keycode = code
	event.pressed = true
	Input.parse_input_event(event)
	await settle()

func press(path: String) -> void:
	var button: Button = current_scene.get_node(path)
	require(button.visible and not button.disabled, path + " must be there to press")
	button.pressed.emit()
	await settle()

func note() -> String:
	return town().get_node("%Movement").text

func location() -> String:
	return town().get_node("%Title").text + " " + town().get_node("%Coordinates").text

func quick_dialog() -> Window:
	return current_scene.get_node("QuickLoad")

# Opens the in-game menu with the exploring screen's Menu button.
func open_menu() -> Control:
	await press("CampaignTown/%Menu")
	var menu: Control = current_scene.get_node("GameMenu")
	require(menu.visible, "The Menu button must open the in-game menu")
	return menu

func reach_exploring() -> void:
	for wait in range(600):
		await process_frame
		if town() and town().visible: break
	require(town() != null and town().visible, "The game must begin exploring")

# The opening's text plays on until the game may be saved. While it may not,
# the menu's Quick save and Quick load follow its Save and Load, and F5 saves
# nothing.
func reach_saving() -> void:
	for attempt in range(400):
		var menu := await open_menu()
		var save: Button = menu.get_node("Menu/Save")
		require(menu.get_node("Menu/QuickSave").disabled == save.disabled, "Quick save must be allowed where Save is")
		require(menu.get_node("Menu/QuickLoad").disabled == menu.get_node("Menu/Load").disabled, "Quick load must be allowed where Load is")
		await press("GameMenu/Menu/Resume")
		if not save.disabled: return
		# The warning lasts a few seconds of game time, which slow frames in a run
		# with time sped up can use up before it is read: stop the clock for it.
		var speed := Engine.time_scale
		Engine.time_scale = 0
		await key(KEY_F5)
		require(not FileAccess.file_exists(quick_save_file()), "F5 must not save where Save is not allowed")
		require(note() == "The game cannot be saved now.", "F5 must say the game cannot be saved now: " + note())
		Engine.time_scale = speed
		var continue_button: Button = town().get_node("%Continue")
		if continue_button.visible and not continue_button.disabled:
			continue_button.pressed.emit()
			await settle()
		else:
			# Pool of Radiance's opening walks behind Rolf for some seconds.
			await create_timer(0.25).timeout
	require(false, "The game never allowed saving")

# Loads the quick save through its confirmation, then explores again, where
# the load left the party.
func confirm_quick_load() -> void:
	var dialog := quick_dialog()
	require(dialog.visible, "Quick load must ask first")
	await press("QuickLoad/Load")
	require(not dialog.visible, "Confirming must close the question")
	require(not town().visible, "The quick save loads to the party screen, as a load does")
	await press("PartyPanel/ActionRow2/Explore")
	require(town().visible, "Explore must go back to exploring")

# The fight screen's header, where it says what the player must do now.
func fight_header() -> String:
	return current_scene.get_node("CampaignCombat/%LogHeader").text

# In a fight F5 and F9 neither save nor load, and the fight's own screen says
# so: the exploration screen is not in view then. Every game fights on the
# same combat screen; its check fight's Bandit is the SRD's, so the run under
# the SRD plays it. The fight starts from the party screen, where the quick
# load leaves the party, with the exploration screen put away as a fight
# puts it away.
func check_fight_keys() -> void:
	await key(KEY_F9)
	await press("QuickLoad/Load")
	require(not town().visible, "The quick load must leave the party on the party screen")
	current_scene.call("start_check_fight")
	await settle()
	var fight: Control = current_scene.get_node_or_null("CampaignCombat")
	require(fight != null and fight.is_visible_in_tree(), "The fight must start")
	# Keep the party's Initiative, then wait for a player turn. If the Bandit
	# acts between a key press and the check, its action replaces the warning.
	var initiative: Window = fight.get_node("InitiativeChoice")
	var end_turn: Button = fight.get_node("%End")
	var decline: Button = fight.get_node("%Decline")
	for frame in range(1800):
		if initiative.visible:
			await press("CampaignCombat/InitiativeChoice/Keep")
		elif decline.is_visible_in_tree() and not decline.disabled:
			# A Bandit that hits the wizard before any player turn offers Shield,
			# and the fight waits for the answer; it is declined.
			await press("CampaignCombat/%Decline")
		elif end_turn.is_visible_in_tree():
			break
		else:
			await process_frame
	if initiative.visible or not end_turn.is_visible_in_tree():
		require(false, "The fight never reached a player turn: " + fight_header())
		return
	var saved := FileAccess.get_file_as_bytes(quick_save_file())
	await key(KEY_F5)
	require(FileAccess.get_file_as_bytes(quick_save_file()) == saved, "F5 must not save in a fight")
	require(fight_header().contains("The game cannot be saved now."), "F5 in a fight must say so on the fight's screen: " + fight_header())
	await key(KEY_F9)
	require(not quick_dialog().visible, "F9 must not ask to load in a fight")
	require(fight_header().contains("The game cannot be loaded now."), "F9 in a fight must say so on the fight's screen: " + fight_header())

func turn_right() -> void:
	var before := location()
	await press("CampaignTown/%Right")
	require(location() != before, "Turning must change the view: " + location())

func check_exploration_buttons() -> void:
	var actions: HFlowContainer = town().get_node("%ExplorationActions")
	var order: Array[StringName] = []
	for child in actions.get_children():
		order.append(child.name)
	var start := order.find(&"Search")
	require(start >= 0 and order.slice(start, start + 4) == [&"Search", &"QuickLoad", &"QuickSave", &"Wait"],
		"Exploration controls put Quick Load then Quick Save between Search and Wait")
	var load: Button = town().get_node("%QuickLoad")
	var save: Button = town().get_node("%QuickSave")
	require(load.text == "Quick Load" and save.text == "Quick Save", "Quick buttons have clean action labels")
	require(load.tooltip_text.begins_with("Key: F9") and save.tooltip_text == "Key: F5",
		"The buttons expose the same keys as the game menu")
	require(load.disabled and load.tooltip_text.contains("There is no quick save.") and not save.disabled,
		"Only Quick Load is disabled when there is no quick save, with an explanation")
	var previous_size := root.size
	var display := root.get_node("DisplayLayout")
	root.size = Vector2i(1120, 800)
	display.set_text_size(200)
	await settle()
	require(actions.get_line_count() > 1, "The enlarged action bar wraps")
	for name in ["Search", "QuickLoad", "QuickSave", "Wait"]:
		var button: Button = town().get_node("%" + name)
		require(button.is_visible_in_tree() and root.get_visible_rect().encloses(button.get_global_rect()),
			name + " remains reachable in the wrapped exploration controls")
	display.set_text_size(100)
	root.size = previous_size
	await settle()

func run_checks() -> void:
	if not game_files_here():
		print("Skipped: " + folder + "'s files are not here.")
		quit(0)
		return
	change_scene_to_file("res://scenes/startup.tscn")
	await settle()
	await reach_exploring()
	await reach_saving()
	await check_exploration_buttons()
	# Before any quick save, F9 says there is none.
	await key(KEY_F9)
	require(not quick_dialog().visible, "With no quick save, F9 must not ask to load")
	require(note() == "There is no quick save.", "F9 must say there is no quick save: " + note())
	# The exploration buttons share the slot and confirmation used by the keys.
	var saved_view := location()
	await press("CampaignTown/%QuickSave")
	require(await SAVE_COMPLETION.wait_for_write(self, quick_save_file()), "Quick Save writes the per-game slot")
	require(note() == "Quick saved.", "Quick Save confirms the save: " + note())
	await turn_right()
	var turned_view := location()
	await press("CampaignTown/%QuickLoad")
	require(quick_dialog().visible, "Quick Load asks before it loads")
	await press("QuickLoad/Cancel")
	require(not quick_dialog().visible and town().visible and location() == turned_view, "Cancel must keep the game as it is")
	await press("CampaignTown/%QuickLoad")
	await confirm_quick_load()
	require(location() == saved_view, "Quick Load puts the party back where the button saved: " + location())
	# The menu's Quick save replaces the quick save without asking, and its
	# Quick load loads it.
	await turn_right()
	var menu_view := location()
	await open_menu()
	var before := FileAccess.get_file_as_bytes(quick_save_file())
	await press("GameMenu/Menu/QuickSave")
	require(await SAVE_COMPLETION.wait_for_write(self, quick_save_file(), before), "The menu quick save completes")
	require(not current_scene.get_node("GameMenu").visible, "Quick save must close the menu")
	require(note() == "Quick saved.", "The menu's Quick save must say it saved: " + note())
	await turn_right()
	await open_menu()
	await press("GameMenu/Menu/QuickLoad")
	await confirm_quick_load()
	require(location() == menu_view, "The menu's Quick load must load the menu's quick save: " + location() + " not " + menu_view)
	# The load screen lists it by its name.
	await open_menu()
	await press("GameMenu/Menu/Load")
	var slots: Window = current_scene.get_node("SaveSlots")
	require(slots.visible, "The load screen must open")
	var listed := []
	var list: ItemList = slots.get_node("Slots")
	for i in range(list.item_count): listed.append(list.get_item_text(i))
	require(listed.has("Quick save") and listed.has("Quick save (previous version)"), "The load screen must list the quick save: " + str(listed))
	await press("SaveSlots/Cancel")
	if rules == "srd":
		await check_fight_keys()
		# Let a failed fight check quit before reporting success.
		await process_frame
	print("Quick save passed: " + folder + ", F5 and F9, the menu's Quick save and Quick load, the load screen's Quick save" + (", and the keys refused in a fight." if rules == "srd" else "."))
	quit(0)
