extends SceneTree

# Play with Default Party: a game begun with its default party
# (data/default_parties) under either rule set goes straight to exploring
# with the file's six members, and the game's opening plays (Curse's
# awakening, Secret's vision). Run by tests/settings_check.cmake with
# --game=<folder>, --rules=original or --rules=srd and --default-party;
# --opening=TEXT is what the opening shows. --save-as=NAME then saves the
# game, and a second run with --load-save=<that save>, as Continue starts it,
# must reach exploring with the same six. --menu=<folder> instead begins the
# game as a player does: OpenGoldBox's title, Pick game, the game's title,
# its menu's Play with Default Party and the original rules. --fight then
# requires the opening's text to lead into its fight. --fault drives the
# opening's Continue button past the window in front of it, which no player can
# do, so the game stops on its own fault: the fault is shown without the advice
# to choose another data folder, which belongs to a game that could not load.

var folder := ""
var opening := ""
var save_name := ""
var loading := false
var from_menu := false
var fight := false
var fault := false
# A failed requirement ends the check: the steps after it must not report it
# passed, which quit(1) alone does not stop.
var failed := false

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--game="): folder = arg.trim_prefix("--game=")
		if arg.begins_with("--menu="):
			folder = arg.trim_prefix("--menu=")
			from_menu = true
		if arg.begins_with("--opening="): opening = arg.trim_prefix("--opening=")
		if arg.begins_with("--save-as="): save_name = arg.trim_prefix("--save-as=")
		if arg.begins_with("--load-save="): loading = true
		if arg == "--fight": fight = true
		if arg == "--fault": fault = true
	call_deferred("run_checks")

func require(condition: bool, message: String) -> void:
	if not condition and not failed:
		failed = true
		push_error(message)
		quit(1)

func settle() -> void:
	for frame in range(8): await process_frame

func town() -> Control:
	return current_scene.get_node_or_null("CampaignTown") if current_scene else null

func party_names() -> Array:
	var names := []
	for slot in range(8):
		var row: Button = town().get_node_or_null("%PartyList/Rows/Member" + str(slot))
		if row and row.visible: names.append(row.tooltip_text.split("\n")[0].trim_prefix("★ ").strip_edges())
	return names

func game_files_here() -> bool:
	if folder == "POOLRAD": return true
	# Gateway names its item types' file ITEMS.1; The Dark Queen keeps its
	# files in disk folders beside DQK.EXE.
	var here := StartupView.game_folder(folder)
	return not here.is_empty() and (FileAccess.file_exists(here.path_join("ITEMS")) or FileAccess.file_exists(here.path_join("ITEMS.1")) or FileAccess.file_exists(here.path_join("DQK.EXE")))

# The names the game's default party file gives its six.
func file_names() -> Array:
	var text := FileAccess.get_file_as_string("res://data/default_parties/" + folder + ".json")
	var names := []
	for member in JSON.parse_string(text)["members"]: names.append(member["name"])
	return names

# Waits for the exploration screen the game began on.
func reach_exploring() -> void:
	for wait in range(600):
		await process_frame
		if town() and town().visible: break
	require(town() != null and town().visible, folder + ": the game must begin exploring, not on the creation screen: " +
		(current_scene.get_node("Status").text if current_scene and current_scene.has_node("Status") else "no scene"))

func press_key() -> void:
	var event := InputEventKey.new()
	event.keycode = KEY_SPACE
	event.pressed = true
	Input.parse_input_event(event)
	await settle()

# From OpenGoldBox's title to the game begun with its default party under the
# original rules, by the menus a player uses.
func play_default_party_from_menu() -> void:
	await press_key()
	current_scene.get_node("MainMenu/Buttons/PickGame").pressed.emit()
	await settle()
	current_scene.get_node("GamePicker/Buttons/Games/" + folder).pressed.emit()
	await settle()
	# Keys pass the game's title; a film's title card waits its seconds.
	var menu: Window = current_scene.get_node("GameMenu")
	for attempt in range(60):
		if menu.visible: break
		await press_key()
		await create_timer(0.5).timeout
	require(menu.visible, folder + "'s menu must follow its title")
	if failed: return
	menu.get_node("Buttons/DefaultParty").pressed.emit()
	await settle()
	var dialog: Window = current_scene.get_node("RulesDialog")
	require(dialog.visible, "Play with Default Party must ask the rules")
	if failed: return
	var rules: OptionButton = dialog.get_node("Rows/Rules")
	rules.select(0)
	rules.item_selected.emit(0)
	dialog.get_node("Rows/Begin").pressed.emit()
	await settle()

func press_enter() -> void:
	for down in [true, false]:
		var event := InputEventKey.new()
		event.keycode = KEY_ENTER
		event.pressed = down
		Input.parse_input_event(event)
		await process_frame
	await settle()

# Plays the opening on until it shows `opening`, as a player does with Enter:
# a window the opening opens (a rest's spell choices) takes the key first, as
# it takes the player's, and the text behind it waits.
func see_opening() -> String:
	var shown := ""
	for wait in range(600):
		await process_frame
		shown = town().find_child("Dialogue", true, false).get_parsed_text() + "\n" + town().get_node("%Location").text
		if shown.contains(opening): return shown
		var continue_button: Button = town().get_node("%Continue")
		if continue_button.visible and not continue_button.disabled:
			await press_enter()
	return shown

# The opening's text goes on into its fight, as a player's Enter takes it.
func begin_fight() -> void:
	var combat: Control = null
	for attempt in range(20):
		await press_enter()
		combat = current_scene.get_node_or_null("CampaignCombat")
		if combat and combat.visible: break
	var shown: String = town().find_child("Dialogue", true, false).get_parsed_text()
	require(combat != null and combat.visible, folder + "'s opening must begin its fight: " + shown)

# Presses Continue itself, behind any window in front of it, until the game
# stops on the fault that leaves.
func see_fault() -> void:
	var progress: Label = town().get_node("%Progress")
	for attempt in range(600):
		await process_frame
		if progress.text == "Stopped": break
		var continue_button: Button = town().get_node("%Continue")
		if continue_button.visible and not continue_button.disabled:
			continue_button.pressed.emit()
			await settle()
	var shown: String = town().find_child("Dialogue", true, false).get_parsed_text()
	require(progress.text == "Stopped", folder + " must stop on its fault: " + shown)
	require(not shown.contains("--reset-game-path"),
		"A loaded game's fault must not send the player to choose a data folder: " + shown)

# Saves from exploring once the opening's text allows it (the save screen
# does not open during an event), continuing the text until then.
func save_as(name: String) -> void:
	var dialog: Window = current_scene.get_node("SaveSlots")
	for attempt in range(60):
		town().emit_signal("save_requested", true)
		await settle()
		if dialog.visible: break
		var continue_button: Button = town().get_node("%Continue")
		if continue_button.visible and not continue_button.disabled:
			continue_button.pressed.emit()
			await settle()
	require(dialog.visible, "The save screen must open from exploring")
	if failed: return
	var field: LineEdit = dialog.get_node("Name")
	field.text = name
	field.text_changed.emit(name)
	dialog.get_node("Action").pressed.emit()
	await settle()
	require(not dialog.visible, "Saving must close the save screen: " + dialog.get_node("Status").text)

func run_checks() -> void:
	if not game_files_here():
		print("Skipped: " + folder + "'s files are not here.")
		quit(0)
		return
	change_scene_to_file("res://scenes/startup.tscn")
	await settle()
	if from_menu: await play_default_party_from_menu()
	if failed: return
	await reach_exploring()
	if failed: return
	var names := party_names()
	require(names == file_names(), folder + ": the default party's six members explore: " + str(names))
	if failed: return
	if folder.begins_with("buck-rogers-") and not loading:
		var summary: Label = town().get_node("%Party")
		require(summary.text.begins_with(str(names[0]) + " / HP ") and
			summary.text.ends_with("\nPersonal credits 1000 / Pooled credits 0"),
			folder + ": the starting member has personal credits and an empty pool: " + summary.text)
		if failed: return
	if loading:
		print("Default party passed: " + folder + " continued from its save with " + str(names) + ".")
		quit(0)
		return
	if fault:
		await see_fault()
		if failed: return
		print("Default party fault passed: " + folder + " showed its own fault.")
		quit(0)
		return
	var shown := await see_opening()
	require(shown.contains(opening), folder + "'s opening must play: " + shown)
	if failed: return
	if fight: await begin_fight()
	if failed: return
	if not save_name.is_empty():
		await save_as(save_name)
	if failed: return
	print("Default party passed: " + folder + " began with " + str(names) + ".")
	quit(0)
