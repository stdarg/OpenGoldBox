extends SceneTree

# What the checks that load many saves into the town screen share: finding and
# pressing its controls, and loading a save.

const EXPLORATION_INPUT = preload("exploration_test_input.gd")
const RAISED_ERRORS = preload("raised_errors.gd")
# Load game opens within a few frames; the rest is room for a busy machine.
const DIALOG_FRAMES := 300

# Each check reports a problem in its own way.
func bug(_kind: String, _detail: String) -> void:
	pass

func settle(frames := 4) -> void:
	for frame in range(frames):
		await process_frame

func node(path: String) -> Node:
	return current_scene.get_node_or_null(path)

func town() -> Node:
	return node("CampaignTown")

func press(path: String) -> bool:
	var button: Button = node(path)
	if button == null or button.disabled:
		return false
	if button.is_visible_in_tree():
		button.pressed.emit()
	elif not EXPLORATION_INPUT.move(root, button.name):
		return false
	await settle()
	return true

func exploring() -> bool:
	return not town().get_node("%Forward").disabled

func slot_path(slot: String) -> String:
	return ProjectSettings.globalize_path("user://saves/" + slot.to_utf8_buffer().hex_encode() + ".ogs")

func showing(path: String) -> bool:
	var shown := node(path)
	return shown != null and shown.visible

# A town and nothing over it: no fight, menu or dialog of the character screen.
func town_on_screen() -> bool:
	if current_scene == null or not showing("CampaignTown"):
		return false
	if node("CampaignCombat") != null or showing("GameMenu"):
		return false
	return not current_scene.get_children().any(func(child): return child is Window and child.visible)

# The town waits for the party's next step, so the game lets the party load: no
# event, shop or treasure is open.
func town_is_idle() -> bool:
	return exploring() and not town().get_node("%LeaveShop").is_visible_in_tree() \
		and not town().get_node("%ChoiceModal").visible

func load_dialog_opens() -> bool:
	var give_up := Engine.get_process_frames() + DIALOG_FRAMES
	while not showing("SaveSlots") and Engine.get_process_frames() < give_up:
		await process_frame
	return showing("SaveSlots")

# Loads the slot picked in the open Load game dialog and goes exploring.
func explore_slot(slot: String) -> bool:
	var list: ItemList = node("SaveSlots/Slots")
	for i in range(list.item_count):
		if list.get_item_text(i) == slot:
			list.select(i)
			list.item_selected.emit(i)
	await press("SaveSlots/Action")
	await press("SaveSlots/Action")
	if not await press("PartyPanel/ActionRow2/Explore") or town() == null:
		return false
	await settle(8)
	return true

# Opens Load game over the town on screen. The game does not load in the middle
# of an event, a shop or a treasure, and they have no way out but their own, so
# such a town is first taken away, as the game takes one away to load another
# game's save (load_campaign_bytes); the load then builds a new one.
func open_load_dialog() -> bool:
	if town_is_idle():
		if not await press("CampaignTown/%Menu") or not await press("GameMenu/Menu/Load"):
			return false
	else:
		var left := town()
		left.get_parent().remove_child(left)
		left.queue_free()
		if not await press("Party") or not await press("PartyPanel/Load"):
			return false
	return await load_dialog_opens()

# Loads a save without building the character screen again. False where that
# cannot be done, or where it does not leave what a newly built screen would:
# the town with its party, waiting for a step.
func load_on_screen(slot: String) -> bool:
	if not town_on_screen() or not await open_load_dialog() or not await explore_slot(slot):
		return false
	return town_on_screen() and town_is_idle() and town().get_node("%PartyList/Rows/Member0").visible

# Building the character screen takes far longer than most checks of a place, so
# it is built only where the save cannot be loaded on the screens already there.
func load_slot(slot: String) -> bool:
	var errors := RAISED_ERRORS.new()
	OS.add_logger(errors)
	var loaded := await load_on_screen(slot)
	OS.remove_logger(errors)
	for message in errors.messages:
		bug("the engine reports an error while a save loads", message)
	if loaded:
		return true
	change_scene_to_file("res://scenes/character_creation.tscn")
	await settle(8)
	await press("Party")
	await press("PartyPanel/Load")
	return await load_dialog_opens() and await explore_slot(slot)
