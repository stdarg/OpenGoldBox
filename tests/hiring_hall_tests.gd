extends "town_screen_check.gd"

# New Phlan's hiring hall with the original game's files (#1458). The save is
# six of the original rules' new fighters inside the training hall, at (8, 1)
# facing north (OPENGOLD_ORIGINAL_HALL_FIXTURE from opengold_expedition_tests).
# With the game's own controls they walk out to the street, come back in and
# step into the arena at (7, 1), where the arena master hires partners out:
#   - six hire two candidates in one visit: at seven members they are still
#     asked whether to consider someone else and are offered one, and the hire
#     that makes eight ends the hiring with no further question;
#   - the eight leave, come back and ask for a partner: they are told that the
#     party is too large and are offered no one.
# A visit's candidates are rolled and a loaded game rolls anew, so a visit that
# names one candidate twice or runs out of them is played again from the save.
# Run with --hall-fixture=<original-hall.ogs>.
const SAVE_COMPLETION := preload("save_completion.gd")
const FORMATION_SLOT := "Hireling formation"
const SLOT := "Hiring hall fixture"
const ATTEMPTS := 12
const STREET := Vector2i(5, 1)
const ENTRANCE := Vector2i(6, 1)
const ARENA := Vector2i(7, 1)

var fixture := ""
var place_pattern := RegEx.create_from_string("(\\d+), (\\d+)\\s+(North|East|South|West)")
var candidate_pattern := RegEx.create_from_string("THERE IS A FINE\\s+(.+?)\\s+WHO WILL JOIN")
# The candidates hired in this visit.
var hired := {}

func _initialize() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--hall-fixture="): fixture = arg.trim_prefix("--hall-fixture=")
	call_deferred("run")

func require(ok: bool, message: String) -> void:
	if not ok:
		push_error(message)
		quit(1)
		assert(ok, message)

func bug(kind: String, detail: String) -> void:
	require(false, kind + ": " + detail)

func dialogue() -> String:
	return str(town().get_node("%Dialogue").call("current_passage")).to_upper()

func choices() -> Array:
	var list: ItemList = town().get_node("%Choices")
	var items := []
	if not list.is_visible_in_tree(): return items
	for i in range(list.item_count): items.append(list.get_item_text(i))
	return items

func choose(text: String) -> void:
	var list: ItemList = town().get_node("%Choices")
	var index := choices().find(text)
	require(index >= 0, "The hall offers " + text + ": " + str(choices()) + " / " + dialogue())
	list.select(index)
	list.item_selected.emit(index)
	require(await press("CampaignTown/%Continue"), "The answer " + text + " can be given")

# The names on the party's cards, in the party's order.
func members() -> Array:
	var names := []
	for slot in range(8):
		var card: Button = town().get_node("%PartyList/Rows/Member" + str(slot))
		if card.visible: names.append(card.get_node("Name").text.trim_prefix("★ "))
	return names

# Where the party stands, and the way it faces.
func place() -> Array:
	var found := place_pattern.search(town().get_node("%Coordinates").text)
	require(found != null, "The screen tells where the party stands: " + town().get_node("%Coordinates").text)
	return [Vector2i(int(found.get_string(1)), int(found.get_string(2))), found.get_string(3)]

# Presses a movement control and answers what the step brings until the party
# may walk again. `answer` picks one of two or more choices from the passage
# above them. Returns each passage the party answered, with the party's size
# as it waited.
func walk(control: String, answer: Callable) -> Array:
	require(await press("CampaignTown/%" + control), "The party can use " + control)
	var prompts := []
	for step in range(300):
		if exploring(): return prompts
		if EXPLORATION_INPUT.end_close_up(root, town()):
			await settle()
			continue
		var offered := choices()
		if offered.is_empty() and town().get_node("%Continue").disabled:
			await settle()
			continue
		prompts.append({"text": dialogue(), "members": members().size()})
		if offered.is_empty(): await press("CampaignTown/%Continue")
		else: await choose(offered[0] if offered.size() == 1 else answer.call(dialogue()))
	require(false, "The hall lets the party walk on: " + dialogue())
	return prompts

func declining(_passage: String) -> String:
	return "NO"

# Takes each candidate the arena master names once, and no duel.
func hiring(passage: String) -> String:
	if passage.contains("DO YOU DUEL"): return "NO"
	if not passage.contains("IS THIS ACCEPTABLE"): return "YES"
	var found := candidate_pattern.search(passage)
	require(found != null, "The offer names its candidate: " + passage)
	# The same candidate again adds no one.
	if hired.has(found.get_string(1)): return "NO"
	hired[found.get_string(1)] = true
	return "YES"

func said(prompts: Array, words: String) -> bool:
	return prompts.any(func(prompt: Dictionary) -> bool: return prompt["text"].contains(words))

func passages(prompts: Array) -> String:
	return " / ".join(prompts.map(func(prompt: Dictionary) -> String: return "%d: %s" % [prompt["members"], prompt["text"]]))

# From inside the hall, facing `facing`: out by its west door to the street,
# where the hall's script ends, and back in to the door of the arena. The
# hall then asks its questions anew.
func leave_and_return(turns: Array) -> void:
	for control in turns: await walk(control, declining)
	for step in range(4):
		if place()[0] == STREET: break
		await walk("Forward", declining)
	require(place() == [STREET, "West"], "The party walks out of the hall to the street: " + str(place()))
	await walk("TurnAround", declining)
	await walk("Forward", declining)
	require(place() == [ENTRANCE, "East"] and exploring(), "The party comes back into the hall: " + str(place()))

# Six hire two in one visit. False when the visit's rolls did not allow it.
func check_hiring() -> bool:
	hired = {}
	var prompts := await walk("Forward", hiring)
	require(place()[0] == ARENA, "The party steps into the arena: " + str(place()))
	require(said(prompts, "SEEK A PARTNER"), "The arena master asks whether the party seeks a partner: " + passages(prompts))
	if members().size() < 8: return false
	require(hired.size() == 2, "Each hire adds a member: " + str(members()) + " after " + passages(prompts))
	var asked := -1
	for n in range(prompts.size()):
		if asked < 0 and prompts[n]["members"] == 7 and prompts[n]["text"].contains("CONSIDER SOMEONE ELSE"): asked = n
	require(asked >= 0 and prompts.slice(asked).any(func(prompt: Dictionary) -> bool:
			return prompt["members"] == 7 and prompt["text"].contains("IS THIS ACCEPTABLE")),
		"A party of seven is asked whether to consider someone else, and offered one: " + passages(prompts))
	require(not prompts.any(func(prompt: Dictionary) -> bool: return prompt["members"] == 8),
		"The hire that makes eight ends the hiring: " + passages(prompts))
	return true

# Eight ask for a partner and are offered none.
func check_full_party() -> void:
	var party := members()
	await leave_and_return(["TurnAround"])
	var prompts := await walk("Forward", hiring)
	require(place()[0] == ARENA, "The party of eight steps into the arena: " + str(place()))
	require(said(prompts, "SEEK A PARTNER") and prompts.back()["text"].contains("YOUR PARTY IS TOO LARGE"),
		"A party of eight that seeks a partner is told it is too large: " + passages(prompts))
	require(not said(prompts, "THERE IS A FINE") and not said(prompts, "CONSIDER SOMEONE ELSE"),
		"A party of eight is offered no candidate: " + passages(prompts))
	require(members() == party and exploring(), "The party of eight leaves the arena as it came: " + str(members()))

# The names on the party screen's roster, in its order.
func roster_names() -> Array:
	var roster: ItemList = node("PartyPanel/Roster")
	return range(roster.item_count).map(func(row: int) -> String: return roster.get_item_text(row).trim_prefix("★ "))

func require_order(order: Array, expected: Array, what: String) -> void:
	require(order == expected, "%s: %s instead of %s" % [what, order, expected])

func mouse_button(at: Vector2, pressed: bool) -> void:
	var button := InputEventMouseButton.new()
	button.button_index = MOUSE_BUTTON_LEFT
	button.position = at
	button.global_position = at
	button.pressed = pressed
	root.push_input(button, true)

# Picks `card` up by its portrait, as the mouse does, and returns what is
# dragged: null where the card stays put.
func pick_up(card: Button) -> Variant:
	var from: Vector2 = card.get_global_transform_with_canvas() * card.portrait_rect().get_center()
	mouse_button(from, true)
	var motion := InputEventMouseMotion.new()
	motion.position = from + Vector2(0, 30)
	motion.global_position = motion.position
	motion.relative = Vector2(0, 30)
	motion.button_mask = MOUSE_BUTTON_MASK_LEFT
	root.push_input(motion, true)
	return root.gui_get_drag_data()

# Drags the member in slot `from` onto the card in slot `to`. Headless Godot
# drops where its own pointer is, which pushed events do not move, so the drop
# goes to the card itself.
func drag_member(from: int, to: int) -> void:
	var rows := town().get_node("%PartyList/Rows")
	var card: Button = rows.get_node("Member%d" % from)
	town().get_node("%PartyList").ensure_control_visible(card)
	await settle()
	var data: Variant = pick_up(card)
	require(data != null, "The mouse picks up the member in slot %d: %s" % [from, members()])
	var target: Button = rows.get_node("Member%d" % to)
	require(target._can_drop_data(Vector2.ZERO, data), "The member in slot %d may drop on slot %d" % [from, to])
	target._drop_data(Vector2.ZERO, data)
	root.gui_cancel_drag()
	mouse_button(Vector2.ZERO, false)
	await settle()

# Both hirelings move with the roster's own drag (#1461), from the last two
# places of the rear rank: between the ranks, and within each. Of eight, slots
# 0 to 3 are the front rank. Dropping on a taken place moves the member there
# and those between one place along, as for any member. The order holds when
# the menu opens over the roster, and through a save, which the party screen's
# roster shows too; there the mouse picks a hireling up as well.
func check_formation() -> void:
	var fighters := members().slice(0, 6)
	var first: String = members()[6]
	var second: String = members()[7]
	await drag_member(6, 1)
	require_order(members(), [fighters[0], first] + fighters.slice(1) + [second],
		"A hireling takes the second place in front, and the fighter who stood there the third")
	await drag_member(7, 5)
	require_order(members(), [fighters[0], first] + fighters.slice(1, 4) + [second] + fighters.slice(4),
		"The other hireling moves within the rear rank")
	await drag_member(5, 3)
	await drag_member(1, 2)
	var chosen: Array = fighters.slice(0, 2) + [first, second] + fighters.slice(2)
	require_order(members(), chosen, "The other moves to the front rank, and the first within it")
	require(await press("CampaignTown/%Menu") and await press("GameMenu/Menu/Resume"), "The menu opens and closes")
	require_order(members(), chosen, "The roster keeps the order under the menu")
	require(await press("CampaignTown/%Menu") and await press("GameMenu/Menu/Save"), "Save game opens")
	node("SaveSlots/Name").text = FORMATION_SLOT
	require(await press("SaveSlots/Action"), "The game saves")
	require(await SAVE_COMPLETION.wait_for_write(self, slot_path(FORMATION_SLOT)), "The save completes")
	require(await open_load_dialog(), "Load game opens")
	var slots: ItemList = node("SaveSlots/Slots")
	var saved := -1
	for row in range(slots.item_count):
		if slots.get_item_text(row) == FORMATION_SLOT:
			saved = row
			break
	require(saved >= 0, "The formation save is listed")
	slots.select(saved)
	slots.item_selected.emit(saved)
	await press("SaveSlots/Action")
	await press("SaveSlots/Action")
	require_order(roster_names(), chosen, "The party screen lists the saved order")
	var dragged: Variant = pick_up(node("PartyPanel/Roster").card_at(2))
	require(dragged is Dictionary and dragged.get("opengold_party_place") == 2, "The party screen's roster lets a hireling be dragged: " + str(dragged))
	root.gui_cancel_drag()
	mouse_button(Vector2.ZERO, false)
	require(await press("PartyPanel/ActionRow2/Explore"), "The saved party explores")
	await settle(8)
	require_order(members(), chosen, "Both hirelings stand in their chosen places after the load")


func run() -> void:
	require(not fixture.is_empty(), "--hall-fixture required")
	root.gui_embed_subwindows = true
	TranslationServer.set_locale("en")
	var path := slot_path(SLOT)
	DirAccess.make_dir_recursive_absolute(path.get_base_dir())
	var hired_two := false
	for attempt in range(ATTEMPTS):
		var save := FileAccess.open(path, FileAccess.WRITE)
		save.store_buffer(FileAccess.get_file_as_bytes(fixture))
		save.close()
		require(await load_slot(SLOT), "The hall's save loads")
		require(members().size() == 6 and place() == [Vector2i(8, 1), "North"],
			"Six fighters stand in the hall: " + str(members()) + " at " + str(place()))
		await leave_and_return(["Left"])
		if await check_hiring():
			hired_two = true
			break
	require(hired_two, "Some visit to the hall hires two candidates")
	await check_full_party()
	await check_formation()
	print("Hiring hall checks passed")
	quit(0)
