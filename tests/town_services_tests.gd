extends SceneTree

const EXPLORATION_INPUT = preload("exploration_test_input.gd")

# New Phlan's shops, temples and inns through the real town screen. Each save
# in --fixtures (written by opengold_expedition_tests,
# OPENGOLD_TOWN_SERVICE_FIXTURES) is a party one step from a place's door,
# facing it: "<kind>-<x>-<y>[-<party>].ogs". The check loads it from Load
# game, steps in as a player does and uses every service:
# - a shop must list its data/shops record (names and prices) in alphabetical
#   order across its rows, put the party back outside its door facing away on
#   Leave, sell every item at its price to the buyer chosen, and refuse a party
#   that cannot pay;
#   in the first shop, Sell is immediate and undoable; Drop asks first;
# - a temple must list its record's services and prices, offer each to the
#   members it helps and no one else, take the price once paid, and cure;
# - an inn must charge the quoted gold once a night, and its first night must
#   restore the party.
# Exploring and in a shop the party's cards stand two to a row, in four rows
# with room for six characters and two NPCs, each with its name, race and
# class, then Armor Class and hit points; a wounded party's low hit points show
# in yellow (under a fifth) or red (under a tenth). A shop's filter lists its
# armor, weapons, other goods or all of them.
# Prints one "BUG:" line per problem and fails if there is any.
#   godot --headless --path src/OpenGoldBox/godot --script tests/town_services_tests.gd \
#       -- --fixtures=DIR [--only=temple-11-3] [--except=shop,temple] [--trail]
# --only takes the saves whose names begin with it; --except takes all but
# those beginning with one of its names. The suite shares the folder between
# three checks that way: the shops, the temples, and everything else. The
# exploration screen's own checks are made from the folder's first save, and
# a run that takes every shop must have made each check the shops make once.

var fixtures := ""
var only := ""
var except := PackedStringArray()
var show_trail := false
var bugs := {}
var context := ""
var trail := []
var records := []
var location_names := {}
var checked_landmark_reload := false
var hp_pattern := RegEx.new()
var gold_pattern := RegEx.new()
var buyer_pattern := RegEx.new()
# Purchases auto-equip put on (EQUIP-1, on by default): the shop says so.
var auto_equipped := 0
# Sell and Drop (SELL-1) are checked once, in the first shop a rich party buys at.
var sold_and_dropped := false
var place_pattern := RegEx.new()
# Hovering over a weapon tells its roll to hit, and over armor its Armor Class.
var weapon_hovers := 0
var armor_hovers := 0
# Rich parties buy their first item with a double click.
var double_click_buys := 0
var sale_line_pattern := RegEx.new()
# Pool of Radiance's quarrels and arrows (original_item::is_ammunition).
const POOL_AMMUNITION := [28, 73]

func _initialize() -> void:
	hp_pattern.compile("HP (-?\\d+)/(\\d+)")
	gold_pattern.compile("party (\\d+) gp")
	place_pattern.compile("(\\d+, \\d+)\\s+(North|East|South|West)")
	sale_line_pattern.compile(" / sells for (\\d+) gp$")
	buyer_pattern.compile("buying for (.+): party (\\d+) gp, carrying (\\d+)/(\\d+) lb")
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--fixtures="): fixtures = arg.trim_prefix("--fixtures=")
		if arg.begins_with("--only="): only = arg.trim_prefix("--only=")
		if arg.begins_with("--except="): except = arg.trim_prefix("--except=").split(",", false)
		if arg == "--trail": show_trail = true
	call_deferred("run")

func bug(kind: String, detail: String) -> void:
	var key := kind + " | " + detail
	if not bugs.has(key):
		bugs[key] = []
		print("BUG: ", key, " | ", context)
		if show_trail: print("    trail: ", " > ".join(trail.slice(-25)))
	bugs[key].append(context)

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
	var action := path.get_file().trim_prefix("%")
	if button.is_visible_in_tree():
		button.pressed.emit()
	elif not EXPLORATION_INPUT.move(root, button.name):
		return false
	trail.append("[" + action + "]")
	await settle()
	return true

# In a shop or at a treasure pile the news follows the header's divider.
func dialogue() -> String:
	return str(town().get_node("%Dialogue").call("current_passage")).strip_edges().trim_prefix("|").strip_edges()

func choices() -> Array:
	var list: ItemList = town().get_node("%Choices")
	var items := []
	if not list.is_visible_in_tree(): return items
	for i in range(list.item_count): items.append(list.get_item_text(i))
	return items

# The on-screen reading order runs left to right, then down to the next row.
func check_shop_reading_order(context: String) -> void:
	var list: ItemList = town().get_node("%Choices")
	var order := range(list.item_count)
	order.sort_custom(func(a: int, b: int) -> bool:
		var at_a := list.get_item_rect(a).position
		var at_b := list.get_item_rect(b).position
		return at_a.y < at_b.y or (at_a.y == at_b.y and at_a.x < at_b.x))
	for i in range(1, order.size()):
		var before := list.get_item_text(order[i - 1]).get_slice(" / ", 0)
		var after := list.get_item_text(order[i]).get_slice(" / ", 0)
		if before.naturalnocasecmp_to(after) > 0:
			bug("shop stock is out of order across its rows", context + ": '" + before + "' before '" + after + "'")

# Picks the choice that starts with `text` and continues; false if none does.
func choose(text: String) -> bool:
	var list: ItemList = town().get_node("%Choices")
	for i in range(list.item_count):
		if list.get_item_text(i).begins_with(text):
			trail.append(list.get_item_text(i))
			list.select(i)
			list.item_selected.emit(i)
			await press("CampaignTown/%Continue")
			return true
	return false

func exploring() -> bool:
	return not town().get_node("%Forward").disabled

func shopping() -> bool:
	return town().get_node("%LeaveShop").is_visible_in_tree()

func party_gold() -> int:
	var found := gold_pattern.search(town().get_node("%Party").text)
	if found: return int(found.get_string(1))
	found = buyer_pattern.search(town().get_node("%Speaker").text)
	return int(found.get_string(2)) if found else -1

# Each member's name and hit points from the party list.
func member_hp() -> Dictionary:
	var result := {}
	for slot in range(8):
		var row: Button = town().get_node_or_null("%PartyList/Rows/Member" + str(slot))
		if row == null or not row.visible: continue
		var name := row.tooltip_text.split("\n")[0].trim_prefix("★ ").strip_edges()
		var found := hp_pattern.search(row.tooltip_text)
		if found: result[name] = [int(found.get_string(1)), int(found.get_string(2))]
	return result

func slot_path(slot: String) -> String:
	return ProjectSettings.globalize_path("user://saves/" + slot.to_utf8_buffer().hex_encode() + ".ogs")

# Loads a fixture as a player does: Party, Load, its slot, Explore.
# `saved_as` names another slot.
func load_fixture(file: String, saved_as := "") -> bool:
	var slot := file.get_basename() if saved_as.is_empty() else saved_as
	var path := slot_path(slot)
	DirAccess.make_dir_recursive_absolute(path.get_base_dir())
	var bytes := FileAccess.get_file_as_bytes(fixtures.path_join(file))
	var out := FileAccess.open(path, FileAccess.WRITE)
	out.store_buffer(bytes)
	out.close()
	return await load_slot(slot)

# Opens Load game from the town's menu. False where there is no town to load
# from, or where it is in a fight, an event, or a shop.
func open_town_load() -> bool:
	if current_scene == null or town() == null or not town().visible or node("CampaignCombat") != null:
		return false
	if not await press("CampaignTown/%Menu") or not await press("GameMenu/Menu/Load"):
		return false
	return node("SaveSlots").visible

func load_slot(slot: String) -> bool:
	# Building the character screen takes far longer than an event, so the town's
	# own Load is used whenever it can be, and the screen is built when not.
	if not await open_town_load():
		change_scene_to_file("res://scenes/character_creation.tscn")
		await settle(8)
		await press("Party")
		await press("PartyPanel/Load")
	var list: ItemList = node("SaveSlots/Slots")
	for i in range(list.item_count):
		if list.get_item_text(i) == slot:
			list.select(i)
			list.item_selected.emit(i)
	await press("SaveSlots/Action")
	await press("SaveSlots/Action")
	if not await press("PartyPanel/ActionRow2/Explore") or town() == null:
		bug("a save does not load into the town", slot)
		return false
	await settle(8)
	return true

# Steps through the door and answers until `ready` holds, choosing a greeting's
# offer (YES), and the first member when one is asked for.
func enter(ready: Callable) -> bool:
	await press("CampaignTown/%Forward")
	for prompt in range(30):
		if ready.call(): return true
		if exploring():
			return false
		var list := choices()
		if list.has("YES"): await choose("YES")
		elif not list.is_empty(): await choose(list[0])
		elif not await press("CampaignTown/%Continue"): await settle()
	return ready.call()

func record_at(kind: String, x: int, y: int) -> Dictionary:
	for record in records:
		if record["kind"] != kind: continue
		for marker in record["fixed_location"]["markers"]:
			if int(marker[0]) == x and int(marker[1]) == y and record["fixed_location"]["map"] == "New Phlan":
				return record
	return {}

func load_records() -> void:
	var folder := "res://data/shops"
	var manifest: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(folder.path_join("locations.json")))
	for place in manifest["locations"]:
		location_names[place["id"]] = place["name"]
	for file in DirAccess.get_files_at(folder):
		if file.ends_with(".json") and file != "locations.json":
			records.append(JSON.parse_string(FileAccess.get_file_as_string(folder.path_join(file))))

func check_landmark(x: int, y: int, category: int, name: String, owner := "") -> void:
	var view: Dictionary = town().tour_visuals()
	var marks: Dictionary = view.get("landmarks", {})
	var columns: int = view.get("columns", 16)
	var marker: Dictionary = marks.get(y * columns + x, {})
	var frame: Control = town().get_node("%MapBounds")
	var unit := minf(frame.size.x / columns, frame.size.y / int(view.get("rows", 16)))
	var tooltip: String = frame.call("_get_tooltip", (Vector2(x, y) + Vector2.ONE * 0.5) * unit)
	if marker.get("category", -1) != category or tooltip.is_empty() or tooltip != marker.get("tooltip", ""):
		bug("a visited location is missing its minimap category or hover label", str(Vector2i(x, y)) + " " + str(marker))
	if not name.is_empty() and not tooltip.begins_with(name + " ("):
		bug("the minimap hover uses the wrong location name", tooltip)
	if not owner.is_empty() and not tooltip.ends_with("\n" + owner):
		bug("the minimap hover omits the known proprietor", tooltip)
	var legend: Control = town().get_node("%MinimapLegend")
	if not legend.is_visible_in_tree() or legend.get_child_count() != 7:
		bug("the minimap legend does not show its seven categories", str(legend.get_child_count()))

func check_landmark_survives_reload(x: int, y: int, record: Dictionary) -> void:
	const SLOT := "Landmark discovery"
	await press("CampaignTown/%Menu")
	await press("GameMenu/Menu/Save")
	var dialog: Window = node("SaveSlots")
	if not dialog.visible:
		bug("Save is unavailable after discovering a landmark", str(Vector2i(x, y)))
		return
	dialog.get_node("Name").text = SLOT
	await press("SaveSlots/Action")
	if not FileAccess.file_exists(slot_path(SLOT)):
		bug("the landmark save was not written", SLOT)
		return
	if await load_slot(SLOT):
		check_landmark(x, y, 0, location_names[record["id"]], record["shopkeeper"])

# --- Shops ------------------------------------------------------------------

func check_shop_fits_small_window() -> void:
	var previous_size := root.size
	root.size = Vector2i(1120, 800)
	await settle()
	var window := root.get_visible_rect()
	for key in ["MapBounds", "MinimapLegend", "ShopFilter", "Continue", "ServiceLog"]:
		var control: Control = town().get_node("%" + key)
		var bounds := control.get_global_rect()
		if not control.is_visible_in_tree() or not window.encloses(bounds):
			bug("a shop control is clipped in the smallest window", key + " " + str(bounds))
	root.size = previous_size
	await settle()

# Over the portrait, the shop's name and its proprietor; the stock in
# three columns; and each item's hover: its name, a weapon's roll to hit AC 13
# and damage or armor's Armor Class for the buyer, then price and weight.
func check_shop_layout(record: Dictionary, stock: Array) -> void:
	var heading: String = town().get_node("%Title").text
	if not record.is_empty() and heading != location_names[record["id"]] + " (" + record["shopkeeper"] + ")":
		bug("a shop's heading omits its established name or proprietor", "'" + heading + "'")
	var coordinates: String = town().get_node("%Coordinates").text
	if not coordinates.begins_with(heading + " "):
		bug("the minimap readout does not name the shop", "'" + coordinates + "'")
	var list: ItemList = town().get_node("%Choices")
	var log_box: Control = town().get_node("%ServiceLog")
	var log_text: RichTextLabel = town().get_node("%Dialogue")
	if not log_box.is_ancestor_of(log_text) or not log_text.scroll_active \
			or log_box.get_global_rect().position.y < town().get_node("%Continue").get_global_rect().end.y:
		bug("shop dialogue is not in the scrollable pane beneath the controls", str(log_box.get_global_rect()))
	if stock.size() > 15:
		var full_rows := {}
		for i in range(list.item_count):
			var item := list.get_item_rect(i)
			if item.position.y >= 0 and item.end.y <= list.size.y:
				full_rows[item.position.y] = true
		if full_rows.size() != 5:
			bug("a full shop must show five rows instead of seven", str(full_rows.size()))
	if list.max_columns != 3 or (stock.size() > 2 and
			list.get_item_rect(2).position.y != list.get_item_rect(0).position.y):
		bug("a shop does not list its stock in three columns", str(list.max_columns) + " columns")
	for i in range(stock.size()):
		var lines: PackedStringArray = list.get_item_tooltip(i).split("\n")
		if lines.size() < 2 or not stock[i].begins_with(lines[0]) or not lines[-1].ends_with(" lb"):
			bug("a shop item's hover is not its name, then price and weight", stock[i] + ": '" + list.get_item_tooltip(i) + "'")
			continue
		if lines[1].begins_with("To hit AC 13: roll "):
			weapon_hovers += 1
			if not Array(lines.slice(2)).any(func(line: String) -> bool: return line.begins_with("Damage: ")):
				bug("a weapon's hover has no damage", list.get_item_tooltip(i))
		elif lines[1].begins_with("Armor Class: "):
			armor_hovers += 1

# A left double click on the item at `index`, as the mouse does it.
func double_click(index: int) -> void:
	var list: ItemList = town().get_node("%Choices")
	var at := list.get_global_transform_with_canvas() * list.get_item_rect(index).get_center()
	for second in [false, true]:
		for pressed in [true, false]:
			var click := InputEventMouseButton.new()
			click.button_index = MOUSE_BUTTON_LEFT
			click.pressed = pressed
			click.double_click = second and pressed
			click.position = at
			click.global_position = at
			root.push_input(click, true)
			await process_frame
	await settle()

func click_choice(index: int) -> void:
	var list: ItemList = town().get_node("%Choices")
	var at := list.get_global_transform_with_canvas() * list.get_item_rect(index).get_center()
	for pressed in [true, false]:
		var click := InputEventMouseButton.new()
		click.button_index = MOUSE_BUTTON_LEFT
		click.pressed = pressed
		click.position = at
		click.global_position = at
		list.get_viewport().push_input(click, true)
	await settle()

# Where the party stands: "13, 9" and its facing, from the town's
# coordinates line.
func party_place() -> Array:
	var found := place_pattern.search(town().get_node("%Coordinates").text)
	return [found.get_string(1), found.get_string(2)] if found else ["", ""]

const OPPOSITE := {"North": "South", "South": "North", "East": "West", "West": "East"}

var checked_units := false

func check_shop_units() -> void:
	var units: OptionButton = node("GameMenu/Options/Interface/Page/Choices/Units")
	var list: ItemList = town().get_node("%Choices")
	var buyer_label: Label = town().get_node("%Speaker")
	var original := buyer_label.text
	var first := list.get_item_tooltip(0)
	units.select(2)
	units.item_selected.emit(2)
	await settle()
	if not buyer_label.text.ends_with(" kg") or buyer_label.text.contains(" lb"):
		bug("the buyer's carrying limit stays in pounds", buyer_label.text)
	for index in list.item_count:
		var hint := list.get_item_tooltip(index)
		if not hint.ends_with(" kg") or hint.contains(" lb"):
			bug("the item's metric weight is missing", hint)
	units.select(1)
	units.item_selected.emit(1)
	await settle()
	if buyer_label.text != original or list.get_item_tooltip(0) != first:
		bug("switching units changed the shop", buyer_label.text)
	checked_units = true

func check_shop(x: int, y: int, party: String) -> void:
	var door_side := party_place()
	if not await enter(shopping):
		bug("the shop does not open", "(" + str(x) + "," + str(y) + ") dialogue '" + dialogue() + "'")
		return
	await check_party_cards("in a shop")
	var record := record_at("shop", x, y)
	var stock: Array = choices()
	if record.is_empty():
		bug("a shop door has no shop record", "(" + str(x) + "," + str(y) + ") sells the original list of " + str(stock.size()))
	else:
		check_landmark(x, y, 0, location_names[record["id"]], record["shopkeeper"])
		await check_shop_fits_small_window()
		# The fixtures' parties play SRD rules, which have no ammunition: the
		# shop leaves out the arrows and quarrels in the shipped stock records.
		var expected := []
		for offering in record["offerings"]:
			if int(offering["quantity"]) != 0 and not int(offering["item_type"]) in POOL_AMMUNITION:
				expected.append(offering)
		if stock.size() != expected.size():
			bug("the shop lists other stock than its record", record["id"] + ": " + str(stock.size()) + " listed, " + str(expected.size()) + " in the record")
		# The list is the record's stock in alphabetical order.
		var listed := []
		for line in stock:
			listed.append(line.replace(",", "").to_lower())
		for offering in expected:
			var want: String = (offering["name"] + " / " + str(int(offering["price_gp"])) + " gp").to_lower()
			var at := listed.find_custom(func(shown: String) -> bool: return shown.begins_with(want))
			if at < 0:
				bug("a shop item differs from its record", record["id"] + ": no '" + want + "'")
			else:
				listed.remove_at(at)
		check_shop_reading_order(record["id"])
	var gold := party_gold()
	check_shop_colors(stock, gold)
	check_shop_layout(record, stock)
	if not checked_units and not stock.is_empty():
		await check_shop_units()
	await check_filter(stock)
	if party == "poor":
		await buy(0, stock[0], false)
	else:
		for i in range(stock.size()):
			await buy(i, stock[i], true, i == 0)
	print(context, ": ", stock.size(), " items listed, gold ", gold, " -> ", party_gold())
	var tested_sales := party != "poor" and not sold_and_dropped
	if tested_sales:
		sold_and_dropped = true
		await check_sell_and_drop()
	await check_shop_inventory_shortcut()
	if not await press("CampaignTown/%LeaveShop"):
		bug("Leave shop cannot be pressed", "")
	await settle()
	for prompt in range(10):
		if exploring(): break
		if not await press("CampaignTown/%Continue"): await choose("")
	if not exploring():
		bug("leaving the shop does not return to the street", "dialogue '" + dialogue() + "'")
	if not town().get_node("%Coordinates").text.begins_with("New Phlan "):
		bug("the minimap readout does not restore the map name after a shop", town().get_node("%Coordinates").text)
	# Back outside the door the party came in by, facing away from it.
	var outside := party_place()
	if outside[0] != door_side[0] or outside[1] != OPPOSITE.get(door_side[1], ""):
		bug("leaving the shop does not put the party outside its door facing away", str(door_side) + " -> " + str(outside))
	if tested_sales:
		var exit_square := position()
		await press("CampaignTown/%Forward")
		await press("CampaignTown/%TurnAround")
		if position() != exit_square:
			await press("CampaignTown/%Forward")
		await enter(shopping)
		if not shopping():
			await press("CampaignTown/%Look")
		if shopping():
			EXPLORATION_INPUT.tap(root, KEY_I)
			await settle()
			var undo: Button = town().get_node("InventoryPanel/%UndoSale")
			if not undo.is_visible_in_tree() or not undo.disabled:
				bug("a new shop visit kept the previous visit's sale history", undo.tooltip_text)
			await press("CampaignTown/InventoryPanel/%Close")
			await press("CampaignTown/%LeaveShop")
			await leave_place()
		else:
			bug("cannot re-enter the shop to check its sale history", str(party_place()))
	if not checked_landmark_reload and not record.is_empty():
		checked_landmark_reload = true
		await check_landmark_survives_reload(x, y, record)

func check_shop_inventory_shortcut() -> void:
	var previous: String = buyer()[0]
	EXPLORATION_INPUT.tap(root, KEY_TAB)
	await settle()
	var selected: String = buyer()[0]
	if selected.is_empty() or selected == previous:
		bug("Tab did not select a different shopper for the inventory check", selected)
		return
	EXPLORATION_INPUT.tap(root, KEY_I)
	await settle()
	var panel: Control = town().get_node("InventoryPanel")
	if not panel.visible:
		bug("I does not open inventory in a shop", selected)
		return
	if not panel.get_node("%Header").text.begins_with(selected + " / ") or not panel.get_node("%Sell").visible:
		bug("the shortcut did not open the selected character's shop inventory", selected)
	await press("CampaignTown/InventoryPanel/%Close")
	if not shopping() or buyer()[0] != selected:
		bug("closing inventory lost the active shop or selected shopper", selected)

# What the party purse cannot pay for is listed in yellow, unless the chosen
# member cannot use it (dark red). Selection explains the color beside the stock.
func check_shop_colors(stock: Array, gold: int) -> void:
	var list: ItemList = town().get_node("%Choices")
	var yellow := Color(1.0, 0.86, 0.3)
	var dark_red := Color(0.78, 0.22, 0.22)
	var gray := list.get_theme_color("shop_item_no_gain", "OpenGoldPalette")
	var guidance: Label = town().get_node("%ShopItemGuidance")
	var log_before: String = town().get_node("%Dialogue").get_parsed_text()
	for i in range(stock.size()):
		var price := gp(stock[i].split(" / ")[1].trim_suffix(" gp"))
		var color := list.get_item_custom_fg_color(i)
		var shown_yellow := color.is_equal_approx(yellow)
		var shown_red := color.is_equal_approx(dark_red)
		var wrong := not (shown_yellow or shown_red) if price > gold else shown_yellow
		if wrong:
			bug("a shop item's color does not say whether the party can afford it", stock[i] + " at " + str(gold) + " gp shows " + str(color))
		list.select(i)
		list.item_selected.emit(i)
		var expected := "cannot afford this item" if shown_yellow else "cannot use this item" if shown_red \
			else "No Armor Class improvement" if color.is_equal_approx(gray) else "Prices are per listed item or bundle."
		if not guidance.is_visible_in_tree() or not guidance.text.contains(expected):
			bug("the selected stock item has no matching explanation beside the list", guidance.text)
	if town().get_node("%Dialogue").get_parsed_text() != log_before:
		bug("browsing shop items adds guidance to the dialogue log", dialogue())
	if list.item_count:
		list.select(0)
		list.item_selected.emit(0)

# A member's portrait changes from its sheet at any time: another new one
# while the Options screen's Portraits are New, else the original's head and
# body. The party's card shows each change at once.
func check_portrait_change() -> void:
	var creation := town().get_parent()
	var card: Node = town().get_node("%PartyList/Rows/Member0")
	var choice: OptionButton = creation.get_node("GameMenu/Options/Interface/Page/Choices/PortraitArt")
	for mode in ["original", "new"]:
		var original: bool = mode == "original"
		choice.select(1 if original else 0)
		choice.item_selected.emit(1 if original else 0)
		await settle(10)
		var before := portrait_name(card.get("_portrait"))
		if before.begins_with("original-head-") != original:
			bug("a party card does not show the " + mode + " portrait", "'" + before + "'")
		card.emit_signal("opened")
		await settle(10)
		var sheet: Window = creation.get_node("TownSheet")
		sheet.get_node("ChangePortrait").pressed.emit()
		await settle(10)
		var dialog: Window = sheet.get_node("PortraitDialog")
		if not dialog.visible or dialog.get_node("%NewArt").visible == original or \
				dialog.get_node("%Original").visible != original:
			bug("Change portrait does not offer the " + mode + " portrait", "")
		if original:
			dialog.get_node("%Original/HeadNext").pressed.emit()
			dialog.get_node("%Original/BodyNext").pressed.emit()
		else:
			dialog.get_node("%Next").pressed.emit()
		await settle(10)
		var after := portrait_name(dialog.get_node("%Preview").texture)
		var shown := portrait_name(card.get("_portrait"))
		if after == before or shown != after:
			bug("a " + mode + " portrait change does not show on the party card", before + " -> " + after + ", card " + shown)
		dialog.get_node("%Close").pressed.emit()
		sheet.get_node("Close").pressed.emit()
		await settle(10)

# A save of any other version, older or newer, is refused on the Load screen
# with a message naming its version and the one this build reads, in the
# player's language (docs/CAMPAIGN-GUIDE.md).
func check_other_versions_refused(file: String) -> void:
	var text := FileAccess.get_file_as_bytes(fixtures.path_join(file)).get_string_from_utf8()
	var magic := "OPENGOLD-CAMPAIGN "
	var header_end := text.find("\n")
	var version := int(text.substr(magic.length(), header_end - magic.length()))
	for saved in [58, version + 1]:
		for locale in ["en", "es"]:
			var slot := "version-" + str(saved)
			# The checksum covers only what follows the header.
			var out := FileAccess.open(slot_path(slot), FileAccess.WRITE)
			out.store_buffer((magic + str(saved) + text.substr(header_end)).to_utf8_buffer())
			out.close()
			change_scene_to_file("res://scenes/character_creation.tscn")
			await settle(8)
			TranslationServer.set_locale(locale)
			await press("Party")
			await press("PartyPanel/Load")
			var list: ItemList = node("SaveSlots/Slots")
			for i in range(list.item_count):
				if list.get_item_text(i) == slot:
					list.select(i)
					list.item_selected.emit(i)
			await press("SaveSlots/Action")
			await press("SaveSlots/Action")
			var expected := TranslationServer.translate("This save is version {saved}. OpenGoldBox cannot load it. The current save version is {version}.").format({"saved": str(saved), "version": str(version)})
			var shown: String = (node("SaveSlots/Status") as Label).text
			if shown != expected or (locale == "es" and not shown.begins_with("Esta partida")):
				bug("a save of version " + str(saved) + " is not refused naming both versions in " + locale, "'" + shown + "'")
			TranslationServer.set_locale("en")
			DirAccess.remove_absolute(slot_path(slot))

# Without the new art the 3D view shows the original walls; choosing its folder
# on the Options screen while exploring shows the new walls at once, still
# exploring. From here on the choice, not OPENGOLD_NEW_ART_DIR, names the art.
func check_new_art_folder(file: String) -> void:
	var art := OS.get_environment("OPENGOLD_NEW_ART_DIR")
	OS.set_environment("OPENGOLD_NEW_ART_DIR", "")
	if not await load_fixture(file, "new-art-folder"):
		return
	var before := wall_width()
	var escape := InputEventKey.new()
	escape.keycode = KEY_ESCAPE
	escape.pressed = true
	Input.parse_input_event(escape)
	await settle(4)
	var menu: Node = town().get_parent().get_node("GameMenu")
	menu.get_node("Menu/Options").pressed.emit()
	await settle(4)
	var choose: Button = menu.get_node("Options/Interface/Page/Choices/NewArtChoose")
	if choose.disabled:
		bug("the new art folder cannot be chosen while exploring", "")
	var packs := menu.get_node("AssetPacks")
	packs.set("_next_refresh", int(Time.get_unix_time_from_system()) + 86400)
	menu.get_node("Options/InterfaceTab").pressed.emit()
	choose.pressed.emit()
	packs.get_node("%File").dir_selected.emit(art)
	packs.get_node("%Back").pressed.emit()
	await settle(4)
	menu.get_node("Options/Close").pressed.emit()
	menu.get_node("Menu/Resume").pressed.emit()
	await settle(8)
	if not exploring():
		bug("choosing the new art folder leaves the 3D view", "")
	if before != 88 or wall_width() != 352:
		bug("choosing the new art folder does not show the new walls at once", str(before) + " -> " + str(wall_width()) + " pixels wide")

func wall_width() -> int:
	var image: Image = town().tour_visuals().get("wall_image")
	return 0 if image == null else image.get_width()

func portrait_name(texture: Texture2D) -> String:
	return "" if texture == null else texture.resource_name

# At the game's full size the party's cards stand two to a row, with room
# for four rows (six characters and two NPCs) in the list, each drawing three
# lines; their tooltip adds class, race, gender, weapon and armor. The check's
# own smaller window keeps one card a row.
func check_party_cards(where: String) -> void:
	var window_size := root.size
	root.size = Vector2i(1920, 1080)
	await settle()
	var party: ScrollContainer = town().get_node("%PartyList")
	var rows: GridContainer = party.get_node("Rows")
	if rows.columns != 2:
		bug("the party list is not two cards wide " + where, str(rows.columns) + " columns")
	var cards := 0
	for row in rows.get_children():
		if not (row is Button and row.visible): continue
		cards += 1
		var drawn: PackedStringArray = row.get("_identity")
		var lines: PackedStringArray = (row as Button).tooltip_text.split("\n")
		if drawn.size() != 4 or not drawn[1].contains("   ") or drawn[1].contains(" / ") \
				or not drawn[2].begins_with("Weapon: ") or not drawn[3].begins_with("Armor: ") \
				or drawn[2].contains("·") or not (row.get("_condition") as PackedStringArray).is_empty() \
				or lines.size() != 7 or not lines[4].begins_with("AC ") or not lines[4].contains("   HP "):
			bug("a party card " + where + " does not separate race, class, AC, HP, weapon and armor", " | ".join(drawn) + " || " + " | ".join(lines))
		var four_rows: float = (row as Control).size.y * 4 + rows.get_theme_constant("v_separation") * 3
		if four_rows + rows.get_node("FrontRank").size.y > party.size.y + 1 and not party.get_v_scroll_bar().visible:
			bug("the party list " + where + " has no room for two NPCs", str(four_rows) + " needed, " + str(party.size.y) + " tall")
	if cards == 0:
		bug("the party list " + where + " shows no card", "")
	root.size = window_size
	await settle()

# The layout uses slot order even when the ranks are drawn side by side.
func check_roster_drop() -> void:
	var rows := town().get_node("%PartyList/Rows")
	var members: Array[Button] = []
	for slot in range(8):
		var card: Button = rows.get_node("Member%d" % slot)
		if card.visible:
			members.append(card)
	var rear := ceili(members.size() / 2.0)
	if rear >= members.size():
		bug("the fixture has no rear rank to reorder", str(members.size()))
		return
	var moved := members[0].accessibility_name.trim_prefix("★ ")
	var previous := members.map(func(card: Button) -> String: return card.accessibility_name)
	var data := {"exploration_member_slot": 0}
	if not members[rear]._can_drop_data(Vector2.ZERO, data):
		bug("the rear rank does not accept a party member", moved)
		return
	members[rear]._drop_data(Vector2.ZERO, data)
	await settle()
	if members[rear].accessibility_name.trim_prefix("★ ") != moved:
		bug("dropping into the rear rank does not move the member",
			"%s → %s (slots %s → %s)" % [moved, members[rear].accessibility_name,
				members[0].get("_party_slot"), members[rear].get("_party_slot")])
	members[0]._drop_data(Vector2.ZERO, {"exploration_member_slot": rear})
	await settle()
	if members.map(func(card: Button) -> String: return card.accessibility_name) != previous:
		bug("the second drop does not return the party to its original order", moved)

# Each filter lists only its kind: armor and shields tell an Armor Class on
# hover, weapons a roll to hit, other goods neither; All lists the whole stock.
func check_filter(stock: Array) -> void:
	var filter: OptionButton = town().get_node("%ShopFilter")
	if not filter.is_visible_in_tree() or filter.get_item_text(filter.selected) != "All":
		bug("a shop's filter is missing or not on All", str(filter.is_visible_in_tree()))
		return
	var list: ItemList = town().get_node("%Choices")
	for index in range(6):
		if filter.get_item_text(index) != ["All Armor", "All Weapons", "Other", "All", "Usable Armor", "Usable Weapons"][index]:
			bug("a shop's filter name differs", filter.get_item_text(index))
	var usable := [[], []]
	var listed := 0
	for kind in [0, 1, 2]:
		filter.select(kind)
		filter.item_selected.emit(kind)
		await settle()
		check_shop_reading_order(filter.get_item_text(kind))
		listed += list.item_count
		for i in range(list.item_count):
			if kind < 2 and not list.get_item_custom_fg_color(i).is_equal_approx(Color(0.78, 0.22, 0.22)):
				usable[kind].append(list.get_item_text(i))
			var hover := list.get_item_tooltip(i)
			var armor := hover.contains("\nArmor Class: ")
			var weapon := hover.contains("\nTo hit AC ")
			if [armor, weapon, not armor and not weapon][kind] == false:
				bug("a shop's filter lists another kind", filter.get_item_text(kind) + ": " + list.get_item_text(i))
	for kind in [0, 1]:
		filter.select(kind + 4)
		filter.item_selected.emit(kind + 4)
		await settle()
		check_shop_reading_order(filter.get_item_text(kind + 4))
		var expected: Array = usable[kind].duplicate()
		expected.sort()
		var actual := choices()
		actual.sort()
		if actual != expected:
			bug("a usable filter differs from the buyer's legal gear", str(actual) + " instead of " + str(expected))
	filter.select(3)
	filter.item_selected.emit(3)
	await settle()
	if listed != stock.size() or choices() != stock:
		bug("a shop's filters do not share out its stock", str(listed) + " of " + str(stock.size()))

# Each card colors its current hit points by how low they are.
func check_hit_point_colors() -> void:
	for slot in range(8):
		var row: Button = town().get_node_or_null("%PartyList/Rows/Member" + str(slot))
		if row == null or not row.visible: continue
		var found := hp_pattern.search(row.tooltip_text)
		var current := int(found.get_string(1))
		var maximum := int(found.get_string(2))
		var expected := &"score_negative" if current <= 0 or current * 5 <= maximum else (&"score_positive" if current < maximum else &"hp_full")
		if row.get("_health_color") != expected:
			bug("a card colors its hit points wrongly", str(current) + "/" + str(maximum) + " shows '" + str(row.get("_health_color")) + "'")

func buyer() -> Array:
	var found := buyer_pattern.search(town().get_node("%Speaker").text)
	return [found.get_string(1), int(found.get_string(2)), int(found.get_string(3))] if found else ["", -1, -1]

# Buys the item at `index` for a member who can carry it, trying the next
# member while the shop says it is too heavy, or with `affordable` false
# checks the purchase is refused with nothing spent.
func buy(index: int, shown: String, affordable: bool, by_double_click := false) -> void:
	var price := gp(shown.split(" / ")[1].trim_suffix(" gp")) if shown.contains(" / ") else -1
	var before := buyer()
	trail.append("buy " + shown)
	for slot in range(9):
		var list: ItemList = town().get_node("%Choices")
		before = buyer()
		if by_double_click and slot == 0:
			trail.append("double click")
			list.select(list.item_count - 1)
			await double_click(index)
			if list.get_selected_items() != PackedInt32Array([index]):
				bug("a double click does not select only the item it buys", str(list.get_selected_items()))
			if buyer()[1] != before[1]:
				double_click_buys += 1
		else:
			list.select(index)
			list.item_selected.emit(index)
			await press("CampaignTown/%Continue")
		if not dialogue().contains("Too heavy to carry"): break
		if slot == 8:
			bug("no member can carry an item", shown)
			return
		await press("CampaignTown/%PartyList/Rows/Member" + str(slot))
	var after := buyer()
	if not affordable:
		if after[1] != before[1] or after[2] != before[2]:
			bug("a party that cannot pay still buys", shown)
		return
	if after[1] != before[1] - price:
		bug("an item costs other than its price", shown + ": gold " + str(before[1]) + " -> " + str(after[1]))
	if after[0] != before[0] or after[2] < before[2] or not dialogue().begins_with("Bought"):
		bug("a bought item does not reach the buyer", shown + ": " + str(before) + " -> " + str(after) + " '" + dialogue() + "'")
	if dialogue().contains(" equips "):
		auto_equipped += 1

func inventory_count() -> int:
	return (town().get_node("InventoryPanel/%Items") as ItemList).item_count

func inventory_status() -> String:
	return town().get_node("InventoryPanel/%Status").text

func check_party_summary(count: int) -> void:
	var lines := (town().get_node("%Party") as Label).text.split("\n")
	var owner := str(buyer()[0])
	var items := "%d item" % count if count == 1 else "%d items" % count
	if lines.size() != 2 or not lines[0].begins_with(owner + " / HP ") \
			or not lines[0].ends_with(" / " + items) or lines[1] != "party %d gp" % buyer()[1]:
		bug("the party summary does not identify the item's owner and the party's gold", str(lines))


# Sell immediately applies the price displayed in the inventory. Undo returns
# the last item to its seller and takes back precisely those coins.
func check_sell_and_drop() -> void:
	for row in town().get_node("%PartyList/Rows").get_children():
		if row.visible and row.theme_type_variation == &"SelectedMemberRow":
			row.emit_signal("inventory_requested")
			break
	await settle()
	if not town().get_node("InventoryPanel").visible:
		bug("the inventory does not open in a shop", "")
		return
	var items: ItemList = town().get_node("InventoryPanel/%Items")
	var count := inventory_count()
	if count < 2:
		bug("the buyer has too few items to sell and drop", str(count))
		await press("CampaignTown/InventoryPanel/%Close")
		return
	check_party_summary(count)
	# In a shop, each visual row has a separate price and equipment status.
	var columns: Array = items.get("_rows")
	var colors: PackedColorArray = items.get("_item_colors")
	var unusable := items.get_theme_color("shop_item_unusable", "OpenGoldPalette")
	var no_gain := items.get_theme_color("shop_item_no_gain", "OpenGoldPalette")
	if colors.size() != count or Array(colors).any(func(color: Color) -> bool:
			return color.a > 0.0 and not (color.is_equal_approx(unusable) or color.is_equal_approx(no_gain))):
		bug("shop inventory does not use the stock usability and armor colors", str(colors))
	for index in range(count):
		var price := sale_line_pattern.search(items.get_item_text(index))
		var row: PackedStringArray = columns[index]
		if not price or row.size() != 3 or row[0].contains("sells for") \
				or row[1] != price.get_string(1) + " gp" or row[2] not in ["Equipped", "Not equipped"]:
			bug("an inventory row in a shop lacks distinct price and status columns", str(row))
	var gold := party_gold()
	var seller: String = buyer()[0]
	var undo: Button = town().get_node("InventoryPanel/%UndoSale")
	if not undo.visible or not undo.disabled:
		bug("Undo Last Sale must be disabled until a sale succeeds", undo.tooltip_text)
	for entry in [["Close", "Esc"], ["Equip", "E"], ["Unequip", "U"], ["Identify", "I"],
			["Sell", "S"], ["UndoSale", "Z"], ["Drop", "D"], ["Halve", "H"], ["Join", "J"], ["Trade", "T"]]:
		var key_button: Button = town().get_node("InventoryPanel/%" + entry[0])
		if not key_button.text.ends_with("[" + entry[1] + "]"):
			bug("the inventory button does not show its keyboard shortcut", key_button.text)
	EXPLORATION_INPUT.tap(root, KEY_Z)
	await settle()
	if inventory_count() != count or party_gold() != gold:
		bug("the undo shortcut fired while Undo Last Sale was disabled", inventory_status())
	var prices: Array[int] = []
	var names: Array[String] = []
	for index in range(2):
		var shown := sale_line_pattern.search(items.get_item_text(0))
		var price := int(shown.get_string(1)) if shown else 0
		var item: PackedStringArray = items.get("_rows")[0]
		names.append(item[0])
		prices.append(price)
		var before := party_gold()
		items.select(0)
		items.item_selected.emit(0)
		if index == 0:
			await press("CampaignTown/InventoryPanel/%Sell")
		else:
			EXPLORATION_INPUT.tap(root, KEY_S)
			var echo := InputEventKey.new()
			echo.keycode = KEY_S
			echo.pressed = true
			echo.echo = true
			root.push_input(echo)
			await settle()
		if inventory_count() != count - index - 1 or party_gold() != before + price:
			bug("one click on Sell does not apply the listed price", inventory_status())
		if undo.disabled or not undo.tooltip_text.contains(item[0]) \
				or not undo.tooltip_text.contains(seller) or not undo.tooltip_text.contains("%d gp" % price):
			bug("the undo tooltip does not describe the last sale", undo.tooltip_text)
	await press("CampaignTown/InventoryPanel/%Close")
	EXPLORATION_INPUT.tap(root, KEY_I)
	await settle()
	for index in [1, 0]:
		if not undo.tooltip_text.contains(names[index]):
			bug("sales are not offered for undo in reverse order", undo.tooltip_text)
		var before := party_gold()
		EXPLORATION_INPUT.tap(root, KEY_Z)
		await settle()
		var restored: bool = items.get("_rows").any(func(row: PackedStringArray) -> bool: return row[0] == names[index])
		if inventory_count() != count - index or party_gold() != before - prices[index] or not restored:
			bug("Undo Last Sale did not restore the stack or repay the exact sale price", inventory_status())
	if not undo.disabled or party_gold() != gold:
		bug("undoing both sales does not restore the purse and clear the available history", undo.tooltip_text)
	EXPLORATION_INPUT.tap(root, KEY_D)
	await settle()
	if inventory_count() != count or not inventory_status().contains("gone for good"):
		bug("Drop does not warn first", "'" + inventory_status() + "'")
	await press("CampaignTown/InventoryPanel/%Drop")
	if inventory_count() != count - 1 or party_gold() != gold or not inventory_status().contains(" drops "):
		bug("Drop does not drop the item", str(count) + " -> " + str(inventory_count()) + " items, gold " + str(gold) + " -> " + str(party_gold()) + " '" + inventory_status() + "'")
	await press("CampaignTown/InventoryPanel/%Sell")
	if undo.disabled:
		bug("a new sale does not re-enable Undo Last Sale", inventory_status())
	await press("CampaignTown/InventoryPanel/%Close")
	check_party_summary(count - 2)

# --- Temples ----------------------------------------------------------------

# Who each fixture party's members need, by service: the order of
# write_town_service_fixtures's patients (Arden, Bryn, Cora, Darin, Elin, Fenn).
const NEEDS := {
	"sick": {"Cure Light Wounds": ["Arden"], "Cure Serious Wounds": ["Arden"],
		"Cure Critical Wounds": ["Arden"], "Cure Blindness": ["Bryn"], "Neutralize Poison": ["Cora"],
		"Cure Disease": ["Darin"], "Remove Curse": ["Elin"], "Stone to Flesh": ["Fenn"],
		"Raise Dead": [], "Resurrection": []},
	"dead": {"Cure Light Wounds": ["Darin"], "Cure Serious Wounds": ["Darin"],
		"Cure Critical Wounds": ["Darin"], "Cure Blindness": [], "Neutralize Poison": [],
		"Cure Disease": [], "Remove Curse": [], "Stone to Flesh": [],
		"Raise Dead": ["Arden", "Bryn (beyond Raise Dead)", "Cora (beyond Raise Dead)"],
		"Resurrection": ["Bryn", "Cora"]},
}

func in_heal_list() -> bool:
	return choices().has("Leave") and choices().any(func(c): return c.contains(" gp)"))

func check_temple(x: int, y: int, party: String) -> void:
	var door_side := party_place()
	await press("CampaignTown/%TurnAround")
	var outward: Image = town().tour_visuals().get("wall_image")
	if outward == null:
		bug("the temple doorstep has no 3D view before entry", str(door_side))
		return
	var outward_pixels := outward.get_data()
	await press("CampaignTown/%TurnAround")
	if not await enter(in_heal_list):
		bug("the temple's Heal list does not open", "(" + str(x) + "," + str(y) + ") dialogue '" + dialogue() + "'")
		return
	if not town().tour_visuals().has("picture"):
		bug("the temple does not show its priest during services", str(party_place()))
	var record := record_at("temple", x, y)
	var listed: Array = choices().filter(func(c): return c != "Leave")
	var expected := []
	if record.is_empty():
		bug("a temple door has no temple record", "(" + str(x) + "," + str(y) + ")")
	else:
		check_landmark(x, y, 1, location_names[record["id"]])
		for offering in record["offerings"]:
			if offering["offered"]: expected.append(offering["name"] + " (" + str(int(offering["price_gp"])) + " gp)")
		var plain: Array = listed.map(func(c): return c.replace(",", ""))
		if plain != expected:
			bug("the temple lists other services than its record", record["id"] + ": " + str(listed) + " for " + str(expected))
	if party == "poor":
		await choose("Cure Light Wounds (")
		var before := party_gold()
		await choose("Arden")
		if not dialogue().contains("cannot pay") or party_gold() != before:
			bug("a temple serves a party that cannot pay", "'" + dialogue() + "' gold " + str(before) + " -> " + str(party_gold()))
		await choose("Back")
	else:
		# A party paying in platinum has the sick party's patients.
		for service in listed:
			await use_service(service, party if NEEDS.has(party) else "sick")
	await choose("Leave")
	for prompt in range(10):
		if exploring(): break
		if not await press("CampaignTown/%Continue"): await choose("")
	if not exploring():
		bug("leaving the temple does not return to the street", "dialogue '" + dialogue() + "'")
		return
	var outside := party_place()
	if outside[0] != door_side[0] or outside[1] != OPPOSITE.get(door_side[1], ""):
		bug("leaving the temple does not put the party outside its door facing away", str(door_side) + " -> " + str(outside))
	var view: Dictionary = town().tour_visuals()
	var walls: Image = view.get("wall_image")
	if view.has("picture") or walls == null or walls.get_data() != outward_pixels:
		bug("leaving the temple does not restore the outward 3D view", str(outside))
	await press("CampaignTown/%TurnAround")
	if not await enter(func() -> bool: return choices().has("YES") and choices().has("NO")):
		bug("the temple does not offer healing on entry", dialogue())
		return
	await choose("NO")
	await leave_place()
	check_outward_exit("declining temple services", door_side)

func gp(text: String) -> int:
	return int(text.replace(",", "").replace(".", ""))

# The member list of `service`; empty, with the Heal list back, when no one
# needs it.
func members_for(service: String) -> Array:
	await choose(service)
	if dialogue().begins_with("No one in the party needs"): return []
	return choices().filter(func(c): return c != "Back")

func use_service(service: String, party: String) -> void:
	var name := service.left(service.rfind(" ("))
	var price := gp(service.substr(service.rfind("(") + 1).trim_suffix(" gp)"))
	var needs: Array = NEEDS[party].get(name, [])
	var wounds := name.begins_with("Cure ") and name.ends_with("Wounds")
	var offered := await members_for(service)
	var sorted_offer := offered.duplicate()
	sorted_offer.sort()
	var sorted_needs := needs.duplicate()
	sorted_needs.sort()
	# A Cure stops being needed once an earlier one made the member whole.
	if sorted_offer != sorted_needs and not (wounds and offered.is_empty()):
		bug("a temple offers a service to the wrong members", name + ": " + str(offered) + " for " + str(needs))
	if not offered.is_empty(): await choose("Back")
	for member in offered:
		if not in_heal_list():
			bug("the temple does not return to its services", name + ": '" + dialogue() + "'")
			return
		await choose(service)
		if member.ends_with("(beyond Raise Dead)"):
			await choose(member)
			if not dialogue().contains("Raise Dead cannot bring back"):
				bug("a member beyond Raise Dead is not told why", member + ": '" + dialogue() + "'")
			await choose("Back")
			continue
		var who: String = member
		var hp_before: Array = member_hp().get(who, [0, 0])
		var gold_before := party_gold()
		await choose(who)
		var asked := dialogue()
		if gp(asked.substr(asked.rfind("for ") + 4).trim_suffix(" gp.")) != price:
			bug("the temple asks another price than it lists", name + " on " + who + ": '" + asked + "'")
		# Back first: nothing is spent.
		await choose("Back")
		if party_gold() != gold_before:
			bug("going back from a temple's price spends gold", name)
		await choose(who)
		await choose("Pay")
		if not dialogue().begins_with("The clerics cast"):
			bug("paying the temple does not cast", name + " on " + who + ": '" + dialogue() + "'")
		if party_gold() != gold_before - price:
			bug("the temple takes other than its price", name + ": " + str(gold_before) + " -> " + str(party_gold()))
		var hp_after: Array = member_hp().get(who, [0, 0])
		if wounds and hp_after[0] <= hp_before[0]:
			bug("a Cure heals nothing", name + " on " + who + ": " + str(hp_before) + " -> " + str(hp_after))
		if name == "Raise Dead" and hp_after[0] != 1:
			bug("Raise Dead does not return the member with 1 Hit Point", who + ": " + str(hp_after))
		if name == "Resurrection" and hp_after[0] != hp_after[1]:
			bug("Resurrection does not return the member with all its Hit Points", who + ": " + str(hp_after))
		# The member no longer needs it (a Cure may leave wounds to heal).
		var still := await members_for(service)
		if still.has(who) and not wounds:
			bug("a member still needs a service just paid for", name + " on " + who)
		if not still.is_empty(): await choose("Back")

# --- Inns -------------------------------------------------------------------

func asks_to_stay() -> bool:
	return choices().has("YES") and choices().has("NO") and dialogue().contains("10 gp")

func inn_dialog() -> Window:
	return town().get_node("InnRestDialog")

func check_inn_controls() -> void:
	var window := inn_dialog()
	if not window.visible or not window.exclusive or town().get_node("RestDialog").visible:
		bug("lodging does not open its own modal rest dialog", dialogue())
		return
	# The only choices the inn presents apply to the party as a whole.
	for control in ["Members", "Cast", "Use"]:
		if window.find_child(control, true, false):
			bug("lodging exposes per-character camp controls", control)
	var mode: OptionButton = window.get_node("Content/Mode")
	if mode.selected != 1 or mode.get_item_text(1) != "Rest until fully healed" or window.get_node("Content/Duration").visible:
		bug("the inn does not default to full healing", str(mode.selected))
	var spells: CheckBox = window.get_node("Content/Heal")
	if not spells.button_pressed:
		bug("the inn does not enable healing spells by default", "")
	var wake: CheckBox = window.get_node("Content/WakeTime/Wake")
	var hours: OptionButton = window.get_node("Content/WakeTime/Hour")
	var minutes: SpinBox = window.get_node("Content/WakeTime/Minute")
	if not wake.button_pressed or hours.disabled or hours.get_selected_id() != 8 or minutes.value != 0.0 or not window.get_node("Content/Opening").text.contains("no shop schedule"):
		bug("the inn does not enable the labeled New Phlan wake time", window.get_node("Content/Opening").text)
	hours.select(3)
	hours.item_selected.emit(3)
	await settle()
	var preview: String = window.get_node("Content/Projected").text
	if hours.disabled or not preview.contains("03:00"):
		bug("the wake preview ignores the player override", preview)
	wake.button_pressed = false
	spells.button_pressed = false
	mode.select(0)
	mode.item_selected.emit(0)
	await settle()
	if not hours.disabled or not window.get_node("Content/Duration").visible:
		bug("the inn cannot switch to timed rest without a wake time", dialogue())

func check_inn(x: int, y: int, party: String) -> void:
	place = Vector2i(x, y)
	var door_side := party_place()
	var gold := party_gold()
	if not await enter_inn():
		bug("the inn does not quote its price", "(" + str(x) + "," + str(y) + ") dialogue '" + dialogue() + "'")
		return
	check_landmark(x, y, 3, "")
	# A party with 9 gp keeps its purse and receives no rest.
	if party == "poor":
		var wounded := member_hp()
		await choose("YES")
		await answer_until_street()
		if not seen_text.contains("The party needs 10 gp to stay here.") or party_gold() != gold or member_hp() != wounded:
			bug("the inn serves a party that cannot pay", "gold " + str(gold) + " -> " + str(party_gold()) + " '" + seen_text.strip_edges() + "'")
		return
	await choose("NO")
	await leave_place()
	check_outward_exit("declining an inn stay", door_side)
	if party_gold() != gold:
		bug("declining the inn costs gold", str(gold) + " -> " + str(party_gold()))
	await press("CampaignTown/%TurnAround")
	if not await enter_inn():
		bug("the inn cannot be entered again after declining", "at " + town().get_node("%Coordinates").text + " '" + dialogue() + "'")
		return
	await choose("YES")
	await check_inn_controls()
	await press("CampaignTown/InnRestDialog/Content/Actions/Confirm")
	await answer_until_street()
	check_outward_exit("finishing an inn rest", door_side)
	if not seen_text.contains("The party is fully healed."):
		bug("the inn loses the healing result at checkout", seen_text)
	# Both of these west-facing doors open from a clear eastbound route.
	if Vector2i(x, y) in [Vector2i(2, 14), Vector2i(6, 12)]:
		var outside := position()
		await press("CampaignTown/%Forward")
		if position() != outside + Vector2i.RIGHT:
			bug("the first forward step after an inn rest does not walk away", str(position()))
		else:
			await press("CampaignTown/%TurnAround")
			await press("CampaignTown/%Forward")
			await press("CampaignTown/%TurnAround")
	await press("CampaignTown/%TurnAround")
	var rested := member_hp()
	for name in rested:
		if rested[name][0] != rested[name][1]:
			bug("a night at the inn does not restore a member", name + ": " + str(rested[name]))
	if party_gold() != gold - 10:
		bug("the inn charges a different amount than the quoted 10 gp", str(gold) + " -> " + str(party_gold()))
	# A second night within a day: paid for, with no Long Rest.
	var paid := party_gold()
	if not await enter_inn():
		bug("the inn cannot be entered again after a night", "at " + town().get_node("%Coordinates").text + " '" + dialogue() + "'")
		return
	await choose("YES")
	await check_inn_controls()
	await press("CampaignTown/InnRestDialog/Content/Actions/Confirm")
	await answer_until_street()
	check_outward_exit("finishing a second inn rest", door_side)
	if party_gold() != paid - 10:
		bug("a second night at the inn charges more or less than 10 gp", str(paid) + " -> " + str(party_gold()))
	if not seen_text.contains("no one can benefit from another Long Rest"):
		bug("a second night does not say it gives no Long Rest", "'" + dialogue() + "'")
	await press("CampaignTown/%TurnAround")
	if party == "wounded" and await enter_inn():
		await choose("YES")
		var hp_before_cancel := member_hp()
		var location_before_cancel: String = town().get_node("%Coordinates").text
		await press("CampaignTown/InnRestDialog/Content/Actions/Cancel")
		if inn_dialog().visible or member_hp() != hp_before_cancel or town().get_node("%Coordinates").text != location_before_cancel:
			bug("canceling the inn dialog changes the party or clock", dialogue())
	print(context, ": gold ", gold, " -> ", paid, " -> ", party_gold(), ", rested ", rested)

var place := Vector2i()

func position() -> Vector2i:
	var found := RegEx.create_from_string("(\\d+), (\\d+)").search(town().get_node("%Coordinates").text)
	return Vector2i(int(found.get_string(1)), int(found.get_string(2))) if found else Vector2i(-1, -1)

# Through the door; already inside after a night, out into the street and
# back, as the innkeeper speaks only to those who come in.
func enter_inn() -> bool:
	if position() == place:
		for turn in ["Right", "Right", "Forward", "Right", "Right"]:
			await press("CampaignTown/%" + turn)
	return await enter(asks_to_stay)

# Acknowledges rest notices until the street.
var seen_text := ""

func answer_until_street() -> void:
	seen_text = ""
	for prompt in range(40):
		seen_text += dialogue() + "\n"
		if dialogue().to_upper().contains("WHO WILL PAY") or choices().any(func(choice): return member_hp().has(choice)):
			bug("the inn asks for a payer after the party accepted the charge", dialogue())
		if exploring(): return
		var rest_cancel: Button = town().get_node_or_null("RestTraining/Cancel")
		if rest_cancel and rest_cancel.is_visible_in_tree():
			await press("CampaignTown/RestTraining/Cancel")
			continue
		var list := choices()
		if not list.is_empty(): await choose(list[0])
		elif not await press("CampaignTown/%Continue"): await settle()
	bug("the inn does not return to the street", "dialogue '" + dialogue() + "'")

func check_outward_exit(action: String, entrance: Array) -> void:
	var exit := party_place()
	if not exploring() or exit[0] != entrance[0] or exit[1] != OPPOSITE.get(entrance[1], ""):
		bug(action + " does not return to the doorway facing out", str(entrance) + " -> " + str(exit))

func leave_place() -> void:
	for prompt in range(10):
		if exploring(): return
		if not await press("CampaignTown/%Continue"): await settle()

# --- After a fight with the city watch ----------------------------------------

# A party that attacked the city watch is refused all service, as the
# original's places tell it, and spends nothing.
func check_refusal() -> void:
	var gold := party_gold()
	var hp := member_hp()
	await press("CampaignTown/%Forward")
	var served := false
	seen_text = ""
	for prompt in range(30):
		seen_text += dialogue() + "\n"
		if shopping() or in_heal_list() or asks_to_stay():
			served = true
			break
		if exploring(): break
		var list := choices()
		if list.has("YES"): await choose("YES")
		elif not list.is_empty(): await choose(list[0])
		elif not await press("CampaignTown/%Continue"): await settle()
	# Tempus's priests fight such a party instead.
	var tempus := context.begins_with("temple-0-12") or context.begins_with("temple-2-12")
	var attacked := seen_text.contains("YOU ATTACKED THE CITY WATCH, YOU WON'T BEAT US SO EASILY!")
	if seen_text.contains("not supported yet"):
		bug("a refusal or punishment is not supported", "'" + seen_text.strip_edges().replace("\n", " / ") + "'")
	if served or not (seen_text.contains("WE REFUSE YOU ALL SERVICE") or (tempus and attacked)):
		bug("a place serves a party that attacked the city watch", "'" + seen_text.strip_edges().replace("\n", " / ") + "'")
	if not attacked and (party_gold() != gold or member_hp() != hp):
		bug("a refused party loses gold or hit points", str(gold) + " -> " + str(party_gold()))

# A party that stays when the city watch rousts it from its camp in the
# street fights the watch on the combat screen.
func check_watch() -> void:
	await press("CampaignTown/%Camp")
	if not await press("CampaignTown/RestDialog/Start"):
		bug("the camp cannot start", "")
		return
	seen_text = ""
	for prompt in range(40):
		seen_text += dialogue() + "\n"
		if node("CampaignCombat") != null and node("CampaignCombat").is_visible_in_tree(): break
		if exploring(): break
		var list := choices()
		if list.has("STAY"):
			var modal: Window = town().get_node("%ChoiceModal")
			if not modal.visible or town().get_node("%Choices").get_window() != modal:
				bug("the City Watch decision does not open in the dialogue modal", "")
			await click_choice(list.find("STAY"))
			if is_instance_valid(modal) and modal.visible:
				bug("the City Watch choice leaves the dialogue modal open", "")
		elif not list.is_empty(): await choose(list[0])
		elif not await press("CampaignTown/%Continue"): await settle()
	if node("CampaignCombat") == null or not node("CampaignCombat").is_visible_in_tree():
		bug("staying when the city watch comes starts no fight", "'" + seen_text.strip_edges().replace("\n", " / ") + "'")

	else:
		var roster: ScrollContainer = node("CampaignCombat/PartyRowsBounds")
		var front: Label = roster.get("_front_rank")
		var rear: Label = roster.get("_rear_rank")
		var cards := roster.get_node("Cards").get_children().filter(func(row: Node) -> bool:
			return row is Button and row.visible)
		var split := ceili(cards.size() / 2.0)
		if cards.size() < 2 or not front.visible or not rear.visible \
				or cards[split - 1].get_rect().end.y > rear.position.y \
				or rear.get_rect().end.y > cards[split].position.y:
			bug("combat ranks do not follow the shared party order", str(cards.size()))
		var has_empty_gear := cards.any(func(card: Button) -> bool:
			var equipment: String = card.get_node("Detail").text
			return equipment.contains("Weapon: No weapon") and equipment.contains("Armor: No armor"))
		if not has_empty_gear:
			bug("unarmed and unarmored members lack empty equipment labels in combat", str(cards.size()))
		for card: Button in cards:
			if card.get_script() != null:
				bug("an active combat card offers reordering", str(card.name))

# --- The plan -----------------------------------------------------------------

func check_proclamation_notice(commission: String) -> void:
	await EXPLORATION_INPUT.tap(root, KEY_UP)
	await settle()
	var expected := "PROCLAMATIONS LXIV, LXXVIII, CIX, AND LIX." if commission == "0" else "PROCLAMATION CI"
	if position() != Vector2i(3, 4) or not dialogue().to_upper().contains(expected):
		bug("the proclamation did not appear in the exploration dialogue pane",
			str(position()) + " dialogue '" + dialogue() + "'")
	if not exploring() or town().get_node("%Continue").is_visible_in_tree():
		bug("the proclamation pauses exploration for Continue", dialogue())
	var old_place := party_place()
	await EXPLORATION_INPUT.tap(root, KEY_RIGHT)
	await settle()
	if party_place() == old_place:
		bug("the party cannot turn after the proclamation", str(old_place))

# Whether this run takes a save, or the city watch's fight ("watch").
func takes(name: String) -> bool:
	if only != "" and not name.begins_with(only): return false
	for prefix in except:
		if name.begins_with(prefix): return false
	return true

func run() -> void:
	root.gui_embed_subwindows = true
	load_records()
	var files := Array(DirAccess.get_files_at(fixtures)).filter(func(f): return f.ends_with(".ogs"))
	files.sort()
	var places := 0
	for file in files:
		if not takes(file): continue
		var parts: PackedStringArray = file.get_basename().split("-")
		var kind := parts[0]
		var x := int(parts[1])
		var y := int(parts[2])
		var party := parts[3] if parts.size() > 3 else ""
		context = file.get_basename()
		trail = []
		if not await load_fixture(file): continue
		places += 1
		if kind == "notice":
			await check_proclamation_notice(party)
			continue
		check_hit_point_colors()
		if file == files[0]:
			if current_scene.get_node("ReturnParty").is_visible_in_tree():
				bug("Return to Party is still visible during exploration", "")
			if town().get_node("%Party").is_visible_in_tree():
				bug("the selected-character summary is still visible in exploration", "")
			var forward: Button = town().get_node("%Forward")
			if not forward.is_visible_in_tree() or forward.disabled:
				bug("the exploration movement controls are unavailable", str(forward.get_global_rect()))
			await check_party_cards("while exploring")
			await check_roster_drop()
			await check_portrait_change()
			await check_other_versions_refused(file)
			await check_new_art_folder(file)
			if not await load_fixture(file): continue
		if party == "outlaw":
			await check_refusal()
			continue
		if kind == "shop": await check_shop(x, y, party)
		elif kind == "temple": await check_temple(x, y, party)
		elif kind == "inn": await check_inn(x, y, party)
	if takes("watch"):
		context = "watch"
		trail = []
		if await load_fixture("shop-15-8.ogs"):
			places += 1
			await check_watch()
	var shops := files.filter(func(f): return f.begins_with("shop-"))
	var every_shop: bool = not shops.is_empty() and shops.all(takes)
	if every_shop and not sold_and_dropped:
		bug("Sell and Drop were never checked", "")
	if every_shop and not checked_units:
		bug("no shop checked the units setting", "")
	if every_shop and auto_equipped == 0:
		bug("auto-equip never put on a bought weapon, armor or shield", "")
	if every_shop and (weapon_hovers == 0 or armor_hovers == 0):
		bug("no shop's hover told a weapon's roll to hit or armor's Armor Class", str(weapon_hovers) + " weapons, " + str(armor_hovers) + " armor")
	if every_shop and double_click_buys == 0:
		bug("a double click never bought an item", "")
	print("Checked ", places, " places; ", bugs.size(), " distinct problems; ", auto_equipped, " purchases auto-equipped")
	for key in bugs:
		print("  ", bugs[key].size(), "x ", key, "\n      e.g. ", bugs[key][0])
	if bugs.is_empty() and places > 0:
		print("Town services passed: ", places, " shops, temples and inns")
	quit(0 if bugs.is_empty() and places > 0 else 1)
