extends "save_fixture.gd"

const SAVE_COMPLETION := preload("save_completion.gd")
const PACKS := preload("asset_pack_test_support.gd")

const INPUT = preload("exploration_test_input.gd")
const SAVE_NAME := "Slums treasure"
var fixture := ""
var check_portal_render := false
var check_admin_preview := false
var art_folder := OS.get_environment("OPENGOLD_NEW_ART_DIR")


func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--fixture="):
            fixture = arg.trim_prefix("--fixture=")
        elif arg == "--portal-markers":
            check_portal_render = true
        elif arg == "--secret-door-preview":
            check_admin_preview = true
    call_deferred("run_checks")


func settle(frames := 8) -> void:
    for frame in frames:
        await process_frame


func town() -> Control:
    return current_scene.get_node("CampaignTown")


func passage() -> String:
    return str(town().get_node("%Dialogue").call("current_passage"))


func displayed_gold() -> int:
    var gold := town().get_node_or_null("%MapGold") as Label
    if gold == null or not gold.is_visible_in_tree():
        require(false, "Exploration shows the shared gold balance below the minimap")
        return -1
    return gold.text.trim_prefix("Party gold ").trim_suffix(" gp").to_int()


func click(control: Control, local: Vector2) -> void:
    var at := control.get_global_transform_with_canvas() * local
    var window := control.get_window()
    var embedded := window != root
    if embedded:
        at = root.get_final_transform() * (Vector2(window.position) + at)
    for pressed in [true, false]:
        var event := InputEventMouseButton.new()
        event.position = at
        event.global_position = at
        event.button_index = MOUSE_BUTTON_LEFT
        event.pressed = pressed
        root.push_input(event, not embedded)
    await settle()


func press(path: String) -> void:
    var button: Button = current_scene.get_node(path)
    require(not button.disabled and button.is_visible_in_tree(), "Unavailable button: " + path)
    button.pressed.emit()
    await settle()


func enter_room() -> void:
    INPUT.tap(root, KEY_UP)
    for frame in 180:
        var take: Button = town().get_node("%Continue")
        if take.visible and take.text == "Take":
            return
        var options: ItemList = town().get_node("%Choices")
        if take.is_visible_in_tree() and not take.disabled and options.visible:
            for index in options.item_count:
                if options.get_item_text(index) == "Bash":
                    options.select(index)
                    take.pressed.emit()
                    break
        await process_frame
    require(false, "Stepping into the north-west room opens its treasure: " + passage())


func select_item(grid: Tree, name: String) -> void:
    for row in grid.get_root().get_children():
        for column in range(0, grid.columns, 2):
            if row.get_text(column).to_lower().contains(name):
                var area := grid.get_item_area_rect(row, column + 1)
                require(Rect2(Vector2.ZERO, grid.size).has_point(area.get_center()),
                    "The value is clickable: %s within %s" % [area, grid.size])
                await click(grid, area.get_center())
                require(is_instance_valid(row) and grid.get_selected() == row and grid.get_selected_column() == column,
                    "Clicking the value selects the associated item")
                return
    require(false, "The pile contains " + name)


func count(grid: Tree) -> int:
    return grid.call("item_count")


func check_layout(grid: Tree, take: Button) -> void:
    var description := town().get_node("%LootDescription") as RichTextLabel
    require(description != null and description.is_visible_in_tree()
        and description.text.to_lower().contains("treasure room"),
        "The description from the room is visible above the shared grid")
    require(description.size.y >= description.get_content_height(), "The room description fits: %d px in %s"
        % [description.get_content_height(), description.size])
    require(grid.is_visible_in_tree(), "The cache uses the shared item and value grid")
    var viewport := root.get_visible_rect()
    require(viewport.encloses(take.get_global_rect()), "Take stays in reach")
    require(town().get_node("%TakeAll").is_visible_in_tree(),
        "The cache offers the same Take All control as post-battle Loot")


func check_pairs_fill_width(grid: Tree, pairs: int) -> void:
    require(grid.columns == pairs * 2, "The grid shows %d Item/Value pairs for this pile" % pairs)
    var row := grid.get_root().get_first_child()
    var last := grid.get_item_area_rect(row, grid.columns - 1)
    var edge := grid.size.x - grid.get_theme_stylebox("panel").get_margin(SIDE_RIGHT)
    for child in grid.get_children(true):
        if child is VScrollBar and child.visible:
            edge = child.position.x - grid.get_theme_constant("h_separation")
            break
    require(absf(last.end.x - edge) <= 2.0,
            "The last Value cell reaches the usable right edge (%s): %s in %s" % [edge, last, grid.size])
    if pairs == 2:
        var first_group := grid.get_column_width(0) + grid.get_column_width(1)
        var last_group := grid.get_column_width(2) + grid.get_column_width(3)
        var selection := grid.get_theme_stylebox("selected") as StyleBoxFlat
        var gutter := grid.get_column_width(1) - selection.expand_margin_right
        require(gutter >= 12 and absf(first_group - gutter - last_group) <= 2.0,
                "The two item groups are equal with a visible gutter between them")


func check_layout_after_pickup() -> void:
    var description: RichTextLabel = town().get_node("%LootDescription")
    require(description.is_visible_in_tree() and description.text.to_lower().contains("treasure room"),
        "Pickup feedback leaves the room description readable")


func exploration_rects() -> Dictionary:
    var rects := {}
    for node_name in ["SceneBounds", "MapBounds", "PartyList", "DialogueBounds"]:
        rects[node_name] = town().get_node("%" + node_name).get_global_rect()
    return rects


func require_same_layout(expected: Dictionary) -> void:
    var actual := exploration_rects()
    for node_name in expected:
        require(actual[node_name].is_equal_approx(expected[node_name]),
                "%s keeps its position and size: %s → %s" % [node_name, expected[node_name], actual[node_name]])


func inventory_count(slot: int, name: String, quantity := 0) -> int:
    town().get_node("%PartyList/Rows/Member" + str(slot)).inventory_requested.emit()
    await settle()
    var inventory: Control = town().get_node("InventoryPanel")
    require(inventory.is_visible_in_tree(), "The recipient's inventory opens")
    var matches := 0
    var items: ItemList = inventory.get_node("%Items")
    for index in items.item_count:
        var item: Dictionary = items.get_item_metadata(index)
        if str(item.name).to_lower().contains(name) and (quantity == 0 or item.quantity == quantity):
            matches += 1
    await press("CampaignTown/InventoryPanel/%Close")
    return matches


func open_fixture(file: String, slot: String) -> void:
    var path := ProjectSettings.globalize_path("user://saves/" + slot.to_utf8_buffer().hex_encode() + ".ogs")
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    require(DirAccess.copy_absolute(file, path) == OK, "The Slums fixture exists: " + slot)
    change_scene_to_file("res://scenes/character_creation.tscn")
    await settle()
    await press("Party")
    await load_fixture_slot(slot)
    await press("PartyPanel/ActionRow2/Explore")


func map_edges(cell: Vector2i, direction: int) -> int:
    var view: Dictionary = town().tour_visuals()
    var entry: int = view["cells"][cell.y * view["columns"] + cell.x]
    require(entry >= 0, "The minimap shows the square at " + str(cell))
    return entry & ((1 << (1 + direction)) | (1 << (5 + direction)) |
        (1 << (9 + direction)) | (1 << (13 + direction)))


func check_archway() -> void:
    var folder := fixture.get_base_dir()
    await open_fixture(folder.path_join("slums-archway.ogs"), "Slums archway")
    var view: Dictionary = town().tour_visuals()
    require(view["pose"] == Vector2i(9, 14) and view["facing"] == 0 and view.has("wall_image"),
            "The party faces the reported archway in the first-person view")
    require(map_edges(Vector2i(9, 14), 0) == 1 << 9,
            "The reported archway has its own horizontal portal marker")
    require(map_edges(Vector2i(9, 14), 1) == 0, "An ordinary passage has no marker")
    INPUT.tap(root, KEY_UP)
    await settle(30)
    require(town().tour_visuals()["pose"] == Vector2i(9, 13), "The party can walk through the archway")
    require(map_edges(Vector2i(9, 13), 2) == 1 << 11,
            "Crossing the archway shows the same portal on the opposite edge")

    await open_fixture(folder.path_join("slums-vertical-archway.ogs"), "Slums vertical archway")
    require(map_edges(Vector2i(10, 13), 1) == 1 << 10,
            "The same archway artwork also marks a vertical edge")

    await open_fixture(folder.path_join("slums-real-door.ogs"), "Slums actual door")
    require((map_edges(Vector2i(6, 11), 0) & (1 << 5)) != 0,
            "A physical door still displays its door marker")


# Sample both end marks and the middle of the actual rendered map edge.
func edge_pixels(cell: Vector2i, direction: Vector2, end_fraction := 0.28) -> Array[Color]:
    var map: Control = town().get_node("%MapBounds")
    var view: Dictionary = town().tour_visuals()
    var step := minf(map.size.x / view["columns"], map.size.y / view["rows"])
    var visuals: Control = town().get_node("TourVisuals")
    var inset := visuals.get_theme_constant("tour_map_grid_inset_tenths", "OpenGoldMetrics") / 10.0
    var middle := map.global_position + (Vector2(cell) + Vector2.ONE * 0.5) * step
    middle += direction * (step * 0.5 - inset)
    var along := Vector2(-direction.y, direction.x) * (step - inset * 2.0)
    RenderingServer.force_draw(false)
    var image := root.get_texture().get_image()
    # This image captures the canvas itself, inside the window's letterbox.
    var image_scale := Vector2(image.get_size()) / root.get_visible_rect().size
    var pixels: Array[Color] = []
    for fraction: float in [-end_fraction, 0.0, end_fraction]:
        var at := (middle + along * fraction) * image_scale
        pixels.append(image.get_pixelv(Vector2i(at)))
    return pixels


func matches_marker(pixel: Color, marker: Color) -> bool:
    return maxf(absf(pixel.r - marker.r), maxf(absf(pixel.g - marker.g),
        absf(pixel.b - marker.b))) < 0.025


func check_gate_portals() -> void:
    var folder := fixture.get_base_dir()
    var west := Vector2i(0, 4)
    var east := Vector2i(15, 4)
    for gate in [["slums-east-portal.ogs", east, 1, Vector2.RIGHT, Vector2i(14, 4)],
                 ["west-gate.ogs", west, 3, Vector2.LEFT, Vector2i(1, 4)]]:
        await open_fixture(folder.path_join(gate[0]), str(gate[0]))
        var position: Vector2i = gate[1]
        if town().tour_visuals().get("facing") != gate[2]:
            INPUT.tap(root, KEY_DOWN)
            await settle()
        var view: Dictionary = town().tour_visuals()
        require(view.get("pose") == position and view.get("facing") == gate[2] and view.has("wall_image"),
            "The party faces the reported gateway at %s" % position)
        require(map_edges(position, gate[2]) == 1 << (9 + gate[2]),
            "The gateway at %s is classified as a portal" % position)
        var new_art := (await wall_view(0)).get_data()
        require(new_art != (await wall_view(1)).get_data() and
            map_edges(position, gate[2]) == 1 << (9 + gate[2]),
            "The gateway at %s keeps the portal marker with original wall art" % position)
        INPUT.tap(root, KEY_DOWN)
        await settle()
        INPUT.tap(root, KEY_UP)
        await settle(60)
        require(town().tour_visuals().get("pose") == gate[4], "The party steps away from the gate")
        require(map_edges(position, gate[2]) == 1 << (9 + gate[2]),
            "The gate remains visible and classified when the party turns away from %s" % position)
        var pixels := edge_pixels(position, gate[3])
        var blue := Color("#3d9cff")
        var gold := town().get_theme_color("gold", "OpenGoldPalette")
        require(matches_marker(pixels[0], blue) and matches_marker(pixels[2], blue)
            and not matches_marker(pixels[1], blue) and not matches_marker(pixels[1], gold),
            "Facing away from %s leaves two blue portal marks and a clear center: %s" % [position, pixels])
    await wall_view(0)


func check_kuto_portals() -> void:
    var folder := fixture.get_base_dir()
    for edge in [["kuto-plaza-portal.ogs", Vector2i(1, 5), 1, Vector2i.RIGHT],
            ["kuto-catacomb-portal.ogs", Vector2i(10, 4), 0, Vector2i.UP],
            ["kuto-archway-portal.ogs", Vector2i(0, 12), 2, Vector2i.DOWN]]:
        await open_fixture(folder.path_join(edge[0]), str(edge[0]))
        var position: Vector2i = edge[1]
        var facing: int = edge[2]
        var direction: Vector2i = edge[3]
        var view: Dictionary = town().tour_visuals()
        require(view.get("pose") == position and view.get("facing") == facing,
            "The party faces the reported Kuto's Well passage at %s" % position)
        var opposite := (facing + 2) % 4
        require(map_edges(position, facing) == 1 << (9 + facing)
            and map_edges(position + direction, opposite) == 1 << (9 + opposite),
            "Both faces of the passage at %s have the portal marker" % position)
        INPUT.tap(root, KEY_DOWN)
        await settle()
        var pixels := edge_pixels(position, Vector2(direction))
        var blue := town().get_theme_color("map_portal", "OpenGoldPalette")
        var gold := town().get_theme_color("gold", "OpenGoldPalette")
        require(matches_marker(pixels[0], blue) and matches_marker(pixels[2], blue)
            and not matches_marker(pixels[1], blue) and not matches_marker(pixels[1], gold),
            "The Kuto's Well portal at %s has blue ends and a clear center: %s" % [position, pixels])
    await check_door_beside_kuto_archway()


# The upper level's stone archway south of (0, 12) is open, and the same square
# has a wooden door to its north: the door keeps the door marker, the legend
# names both, and the party still walks through the archway.
func check_door_beside_kuto_archway() -> void:
    var square := Vector2i(0, 12)
    require(town().tour_visuals()["pose"] == square, "The party stands beside the archway")
    require((map_edges(square, 0) & ((1 << 5) | (1 << 9))) == 1 << 5,
        "The wooden door north of the archway keeps its door marker")
    var legend: Control = town().get_node("%MinimapLegend")
    for entry: String in ["Door", "Portal"]:
        require(legend.get_children().any(func(row: Control) -> bool: return row.get_child(1).text == entry),
            "The legend beside the archway has its %s entry" % entry)
    # Facing south again, the party's marker leaves the door's edge clear.
    INPUT.tap(root, KEY_DOWN)
    await settle()
    var door := edge_pixels(square, Vector2.UP)
    require(matches_marker(door[1], town().get_theme_color("gold", "OpenGoldPalette")),
        "The wooden door has a solid gold center: %s" % [door])
    INPUT.tap(root, KEY_UP)
    await settle(60)
    require(town().tour_visuals()["pose"] == square + Vector2i.DOWN,
        "The party walks south through the archway")


func check_kuto_rubble() -> void:
    var position := Vector2i(6, 0)
    var across := Vector2i(7, 0)
    await open_fixture(fixture.get_base_dir().path_join("kuto-rubble.ogs"), "Kuto's Well rubble")
    require(town().tour_visuals()["pose"] == position and town().tour_visuals()["facing"] == 1,
        "The party faces the reported rubble from (6, 0)")
    require(map_edges(position, 1) == ((1 << 2) | (1 << 14))
        and map_edges(across, 3) == ((1 << 4) | (1 << 16)),
        "Both faces of the rubble show its solid marker with no door or portal flag")
    var legend: Control = town().get_node("%MinimapLegend")
    require(legend.get_children().any(func(row: Control) -> bool: return row.get_child(1).text == "Rubble"),
        "The discovered rubble has a matching legend entry in Kuto's Well")
    INPUT.tap(root, KEY_DOWN)
    await settle()
    var red := town().get_theme_color("map_rubble", "OpenGoldPalette")
    var pixels := edge_pixels(across, Vector2.LEFT, 0.16)
    require(pixels.all(func(pixel: Color) -> bool: return matches_marker(pixel, red)),
        "The rubble's reddish marker is continuous: %s" % [pixels])
    INPUT.tap(root, KEY_DOWN)
    await settle()
    INPUT.tap(root, KEY_UP)
    await settle(60)
    require(town().tour_visuals()["pose"] == across, "The party can walk east over the rubble")


func check_portal_colors() -> void:
    var folder := fixture.get_base_dir()
    var display := root.get_node("DisplayLayout")
    var blue := Color("#3d9cff")
    for screen in [[Vector2i(1920, 1080), 100], [Vector2i(1120, 800), 200]]:
        root.size = screen[0]
        require(display.set_text_size(screen[1]), "Set the portal check text size")
        for edge in [
                ["slums-archway.ogs", Vector2i(9, 14), Vector2.UP],
                ["slums-vertical-archway.ogs", Vector2i(10, 13), Vector2.RIGHT]]:
            await open_fixture(folder.path_join(edge[0]), "Portal marker")
            # Step off the marked cell so the party arrow cannot cover the gap.
            INPUT.tap(root, KEY_RIGHT)
            await settle()
            INPUT.tap(root, KEY_UP)
            await settle()
            require(town().tour_visuals()["pose"] == Vector2i(10, 14),
                "The party marker leaves both portal edges visible")
            var gold := town().get_theme_color("gold", "OpenGoldPalette")
            var pixels := edge_pixels(edge[1], edge[2])
            require(matches_marker(pixels[0], blue) and matches_marker(pixels[2], blue)
                and not matches_marker(pixels[1], blue) and not matches_marker(pixels[1], gold),
                "The portal at %s has two blue end marks and a clear center at %s: %s" %
                [edge[1], screen, pixels])
            if edge[2] == Vector2.UP:
                require(map_edges(edge[1], 1) == 0, "The ordinary passage has no wall, door, or portal flags")
                # On a small map a pixel near the corner can belong to the
                # adjacent horizontal marker. Sample within the vertical edge.
                for pixel: Color in edge_pixels(edge[1], Vector2.RIGHT, 0.18):
                    require(not matches_marker(pixel, blue) and not matches_marker(pixel, gold),
                        "The ordinary passage beside the portal has no marker")

        await open_fixture(folder.path_join("slums-real-door.ogs"), "Physical door marker")
        INPUT.tap(root, KEY_DOWN)
        await settle()
        INPUT.tap(root, KEY_UP)
        await settle()
        require(town().tour_visuals()["pose"] == Vector2i(6, 12),
            "The party marker leaves the real door visible")
        var gold := town().get_theme_color("gold", "OpenGoldPalette")
        var door := edge_pixels(Vector2i(6, 11), Vector2.UP)
        require(matches_marker(door[1], gold), "The real door still has a solid gold center: %s" % [door])
        # New Phlan's larger location heading needs a taller viewport at 200%.
        root.size = Vector2i(1600, 1000) if screen[1] == 200 else screen[0]
        await settle()
        await check_gate_portals()


func check_passive_secret_door() -> void:
    var folder := fixture.get_base_dir()
    var outside := Vector2i(1, 0)
    for found in [false, true]:
        var outcome := "finds" if found else "misses"
        await open_fixture(folder.path_join("slums-passive-search-" + outcome + ".ogs"),
            "Slums passive search " + outcome)
        INPUT.tap(root, KEY_UP)
        await settle(20)
        require(town().tour_visuals()["pose"] == outside, "The party walks up to the hidden entrance")
        require(not passage().contains("searches for a secret door"),
                "Passive detection only reports a discovery: " + passage())
        if found:
            require(passage().contains("Arden finds a secret door in the west wall.")
                    and (map_edges(outside, 3) & (1 << 8)) != 0,
                    "The elf is credited for revealing the door: " + passage())
        else:
            require(not passage().contains("secret door") and map_edges(outside, 3) == 1 << 4,
                    "A failed passive check leaves the wall concealed and gives no hint")


func check_issued_saving_throw() -> void:
    await open_fixture(fixture.get_base_dir().path_join("kovel-save-roll.ogs"),
        "Kovel poison save")
    INPUT.tap(root, KEY_UP)
    var log_box: RichTextLabel = town().get_node("%Dialogue")
    var save := RegEx.create_from_string(r"Paralysis, Poison or Death saving throw: d20 (\d+), modifier (-?\d+), total (-?\d+) vs (\d+) — (success|failure)\.")
    for frame in 240:
        if save.search(log_box.get_parsed_text()) != null:
            break
        var next: Button = town().get_node("%Continue")
        if next.is_visible_in_tree() and not next.disabled:
            next.pressed.emit()
        await process_frame
    var matched := save.search(log_box.get_parsed_text())
    require(matched != null and matched.get_string(1).to_int() + matched.get_string(2).to_int() ==
        matched.get_string(3).to_int(), "The real poison trap reports the member's save: " + log_box.get_parsed_text())
    var history: String = log_box.call("history_for_save")
    require(RegEx.create_from_string(r"\x1eOGB:0,\d+,1\tTHE PARTY HEARS THE CRACKING OF GLASS").search(history) != null and
        RegEx.create_from_string(r"\x1eOGB:0,\d+,2\t[^\n]+ saving throw: d20").search(history) != null,
        "The actual script text and saving throw have separate display colors: " + history)


func wall_view(art_style: int) -> Image:
    OS.set_environment("OPENGOLD_NEW_ART_DIR", "")
    require(PACKS.set_enabled(art_folder, art_style == 0), "Change the pack's enabled state")
    current_scene.asset_pack_enabled("POOLRAD")
    await settle()
    return town().tour_visuals()["wall_image"]


func check_door_masonry(hidden: Image, revealed: Image) -> void:
    var scale := roundi(hidden.get_width() / 88.0)
    require(hidden.get_size() == revealed.get_size(), "Discovery keeps the first-person wall dimensions")
    # The foreground wall occupies columns 16–71 in the 88-pixel view.
    # Neither flank contains any part of the doorway.
    for left in [16, 64]:
        var flank := Rect2i(left * scale, 40 * scale, 8 * scale, 8 * scale)
        require(hidden.get_region(flank).get_data() == revealed.get_region(flank).get_data(),
            "The revealed cache door keeps the exterior masonry at column %d" % left)
    var door := Rect2i(39 * scale, 52 * scale, 10 * scale, 12 * scale)
    require(hidden.get_region(door).get_data() != revealed.get_region(door).get_data(),
        "The center of the revealed wall shows the doorway")


func check_kuto_secret_door() -> void:
    var outside := Vector2i(5, 7)
    var inside := Vector2i(5, 8)
    await open_fixture(fixture.get_base_dir().path_join("kuto-secret-door.ogs"), "Kuto's secret door")
    require(town().tour_visuals()["pose"] == outside and town().tour_visuals()["facing"] == 2,
        "The party faces south at (5, 7) in Kuto's Well")
    var hidden := (town().tour_visuals()["wall_image"] as Image).get_data()
    require(map_edges(outside, 2) == 1 << 3 and map_edges(inside, 0) == 1 << 1,
        "Both faces of the undiscovered Kuto's Well door show only a wall")
    INPUT.tap(root, KEY_S)
    await settle()
    require(map_edges(outside, 2) == 1 << 3, "Turning Search on does not reveal the door")
    for attempt in range(24):
        await press("CampaignTown/%Look")
        if passage().contains("YOU FIND A SECRET DOOR"):
            break
        require(map_edges(outside, 2) == 1 << 3, "A failed Search leaves the entrance concealed")
    require((map_edges(outside, 2) & (1 << 7)) != 0 and (map_edges(inside, 0) & (1 << 5)) != 0
        and (town().tour_visuals()["wall_image"] as Image).get_data() != hidden,
        "Discovery reveals the door on both faces and in the first-person view: %s, %s, %s, %s" %
        [map_edges(outside, 2), map_edges(inside, 0),
         (town().tour_visuals()["wall_image"] as Image).get_data() != hidden, passage()])
    INPUT.tap(root, KEY_S)
    await settle()
    require((map_edges(outside, 2) & (1 << 7)) != 0, "Turning Search off preserves the discovery")

    await save_and_reopen("Kuto's secret door discovered")
    require(town().tour_visuals()["pose"] == outside and (map_edges(outside, 2) & (1 << 7)) != 0
        and (town().tour_visuals()["wall_image"] as Image).get_data() != hidden,
        "Kuto's Well preserves the revealed door on reload")


func save_and_reopen(label: String) -> void:
    await press("CampaignTown/%Menu")
    await press("GameMenu/Menu/Save")
    current_scene.get_node("SaveSlots/Name").text = label
    await press("SaveSlots/Action")
    var path := "user://saves/" + label.to_utf8_buffer().hex_encode() + ".ogs"
    require(await SAVE_COMPLETION.wait_for_write(self, path), "The exploration checkpoint is saved")
    change_scene_to_file("res://scenes/character_creation.tscn")
    await settle()
    await press("Party")
    await load_fixture_slot(label)
    await press("PartyPanel/ActionRow2/Explore")


func open_map_admin_panel() -> void:
    for key: Key in [KEY_ASCIITILDE, KEY_3, KEY_X, KEY_Q]:
        INPUT.tap(root, key)
        await settle()


func open_secret_door_checkbox() -> CheckBox:
    await open_map_admin_panel()
    var checkbox := current_scene.get_node_or_null("AdminPanel/Body/Rows/MapTools/Row/ShowAllSecretDoors") as CheckBox
    require(checkbox != null and checkbox.is_visible_in_tree(),
        "The exploration Admin Panel offers Show All Secret Doors")
    return checkbox


func toggle_secret_door_checkbox(checkbox: CheckBox) -> void:
    checkbox.grab_focus()
    INPUT.tap(checkbox.get_viewport(), KEY_SPACE)
    await settle()
    await press("AdminPanel/Body/Rows/Actions/Close")


func check_kuto_map_reveal() -> void:
    var cave := fixture.get_base_dir().path_join("kuto-catacomb-portal.ogs")
    await open_fixture(cave, "Kuto's partially explored catacombs")
    var before: Dictionary = town().tour_visuals()
    var width: int = before["columns"]
    var sealed := [2 * width + 1, 2 * width + 2, 2 * width + 3,
        13 * width + 10, 13 * width + 11]
    for square in sealed:
        require(before["cells"][square] == -1, "The sealed catacomb square starts under fog")

    await open_map_admin_panel()
    var reveal := current_scene.get_node_or_null("AdminPanel/Body/Rows/MapTools/Row/RevealMap") as Button
    require(reveal != null and reveal.is_visible_in_tree() and not reveal.disabled,
        "The exploration Admin Panel offers a Reveal Entire Map button")
    if reveal == null:
        return
    reveal.grab_focus()
    INPUT.tap(reveal.get_viewport(), KEY_SPACE)
    await settle()
    await press("AdminPanel/Body/Rows/Actions/Close")

    var after: Dictionary = town().tour_visuals()
    for square in sealed:
        require(after["cells"][square] > 0 and (after["cells"][square] & 1) == 0,
            "The sealed square %d is visible without recording a visit" % square)
    require(after["cells"][0] == -1, "An empty corner remains black")
    require(after["pose"] == before["pose"] and not after.has("secret_door_preview") and
        map_edges(Vector2i(5, 7), 2) == 1 << 3 and map_edges(Vector2i(5, 8), 0) == 1 << 1,
        "Revealing the area leaves the party in place and the secret door concealed")
    require(map_edges(Vector2i(11, 12), 2) == 1 << 3 and
        map_edges(Vector2i(1, 3), 0) == 1 << 1,
        "Both routes toward the sealed strips are still solid walls")

    await save_and_reopen("Kuto's fully revealed catacombs")
    require(town().tour_visuals()["cells"] == after["cells"],
        "The revealed map survives saving and reloading")
    await open_map_admin_panel()
    var panel: Window = current_scene.get_node("AdminPanel")
    var hide := panel.get_node_or_null("Body/Rows/MapTools/Row/HideMap") as Button
    require(hide != null and hide.is_visible_in_tree() and not hide.disabled,
        "The exploration Admin Panel offers Hide Entire Map")
    if hide == null:
        return
    var close: Button = panel.get_node("Body/Rows/Actions/Close")
    hide.grab_focus()
    INPUT.tap(hide.get_viewport(), KEY_SPACE)
    await settle()
    await click(close, close.size * 0.5)
    require(not panel.visible, "Clicking the lower-right Close button returns to exploration")

    var hidden: Dictionary = town().tour_visuals()
    require(hidden.get("pose") == after["pose"] and hidden.get("facing") == after["facing"] and
        (hidden.get("wall_image") as Image).get_data() == (after["wall_image"] as Image).get_data(),
        "Hiding the map preserves the party position, heading, and first-person view")
    var cells: Array = hidden.get("cells", [])
    require(cells.size() == after["cells"].size() and cells.all(func(cell: int) -> bool: return cell == -1),
        "Hide Entire Map puts every square back under fog, including the current square")
    require(town().get_node("%MinimapLegend").get_child_count() == 0,
        "The minimap legend no longer lists features from the cleared map")
    if DisplayServer.get_name() != "headless":
        var fog := town().get_theme_color("map_black", "OpenGoldPalette")
        var pixels := edge_pixels(Vector2i(1, 2), Vector2.DOWN)
        require(pixels.all(func(pixel: Color) -> bool: return matches_marker(pixel, fog)),
            "A previously revealed corridor renders black after the reset")

    await save_and_reopen("Kuto's catacombs after map reset")
    for square in sealed:
        require(town().tour_visuals()["cells"][square] == -1,
            "Saving and reloading keeps the distant square under fog")

    INPUT.tap(root, KEY_UP)
    await settle(60)
    var walked: Dictionary = town().tour_visuals()
    var next: Vector2i = after["pose"] + Vector2i.UP
    require(walked.get("pose") == next and (walked["cells"][next.y * width + next.x] & 1) == 1
        and walked["cells"][next.y * width + next.x] >= 0,
        "Walking through the portal marks the entered square visited again")
    for square in sealed:
        require(walked["cells"][square] == -1, "Walking keeps the distant catacomb square under fog")

    await open_fixture(cave, "Kuto's catacombs before map reveal")
    require(town().tour_visuals()["cells"] == before["cells"],
        "Loading the earlier save restores its own fog")


func check_kuto_secret_door_preview() -> void:
    var outside := Vector2i(5, 7)
    var inside := Vector2i(5, 8)
    var folder := fixture.get_base_dir()
    await open_fixture(folder.path_join("kuto-catacomb-portal.ogs"), "Kuto's unexplored door")
    var unseen: Dictionary = town().tour_visuals()
    var columns: int = unseen["columns"]
    var outer_index := outside.y * columns + outside.x
    var inner_index := inside.y * columns + inside.x
    require(unseen["cells"][outer_index] == -1 and unseen["cells"][inner_index] == -1,
        "The party has not explored either side of the distant secret door")
    await toggle_secret_door_checkbox(await open_secret_door_checkbox())
    var fog_preview: Dictionary = town().tour_visuals()
    require(fog_preview["cells"] == unseen["cells"]
        and fog_preview["secret_door_preview"][outer_index] == 1 << 7
        and fog_preview["secret_door_preview"][inner_index] == 1 << 5,
        "The two door marks are available without uncovering the unexplored tiles")
    if DisplayServer.get_name() != "headless":
        var gold := town().get_theme_color("gold", "OpenGoldPalette")
        require(matches_marker(edge_pixels(outside, Vector2.DOWN)[1], gold),
            "The gold door mark is drawn even under fog of war")
        await toggle_secret_door_checkbox(await open_secret_door_checkbox())
        require(not matches_marker(edge_pixels(outside, Vector2.DOWN)[1], gold),
            "Disabling preview erases the marker under fog of war")
    await open_fixture(folder.path_join("kuto-secret-door.ogs"), "Kuto's secret door")
    var before: Dictionary = town().tour_visuals()
    var original_passage := passage()
    var checkbox := await open_secret_door_checkbox()
    require(not checkbox.button_pressed, "The admin preview starts unchecked")
    await toggle_secret_door_checkbox(checkbox)
    var preview: Dictionary = town().tour_visuals()
    require(preview.get("secret_door_preview", []).size() == before["cells"].size()
        and preview["secret_door_preview"][outer_index] == 1 << 7
        and preview["secret_door_preview"][inner_index] == 1 << 5,
        "The checkbox previews both faces of the concealed Kuto's Well door")
    require(preview["cells"] == before["cells"] and passage() == original_passage
        and preview["wall_image"].get_data() == before["wall_image"].get_data(),
        "Preview leaves normal map discovery, passage, and first-person art unchanged")
    await save_and_reopen("Kuto's secret door preview only")
    require(not town().tour_visuals().has("secret_door_preview")
        and map_edges(outside, 2) == 1 << 3 and map_edges(inside, 0) == 1 << 1,
        "Saving with the preview on does not discover the door or save the toggle")
    checkbox = await open_secret_door_checkbox()
    require(not checkbox.button_pressed, "Reload opens the Admin Panel with preview off")
    await toggle_secret_door_checkbox(checkbox)
    checkbox = await open_secret_door_checkbox()
    require(checkbox.button_pressed, "The checkbox reflects the active preview when reopened")
    await toggle_secret_door_checkbox(checkbox)
    require(not town().tour_visuals().has("secret_door_preview") and map_edges(outside, 2) == 1 << 3,
        "Turning preview off immediately restores normal concealment")
    await toggle_secret_door_checkbox(await open_secret_door_checkbox())
    INPUT.tap(root, KEY_S)
    await settle()
    for attempt in range(24):
        await press("CampaignTown/%Look")
        if passage().contains("YOU FIND A SECRET DOOR"):
            break
    require((map_edges(outside, 2) & (1 << 7)) != 0 and (map_edges(inside, 0) & (1 << 5)) != 0,
        "Search really discovers both sides of the secret door while preview is on")
    await toggle_secret_door_checkbox(await open_secret_door_checkbox())
    require(not town().tour_visuals().has("secret_door_preview")
        and (map_edges(outside, 2) & (1 << 7)) != 0 and (map_edges(inside, 0) & (1 << 5)) != 0,
        "Turning the preview off keeps the genuine discovery visible")
    await toggle_secret_door_checkbox(await open_secret_door_checkbox())
    await save_and_reopen("Kuto's genuine discovery during preview")
    require(not town().tour_visuals().has("secret_door_preview")
        and (map_edges(outside, 2) & (1 << 7)) != 0 and (map_edges(inside, 0) & (1 << 5)) != 0,
        "A save made during preview retains the real discovery but not the checkbox state")
    await open_map_admin_panel()
    await press("AdminPanel/Body/Rows/MapTools/Row/HideMap")
    await press("AdminPanel/Body/Rows/MapTools/Row/RevealMap")
    await press("AdminPanel/Body/Rows/Actions/Close")
    require(not town().tour_visuals().has("secret_door_preview")
        and (map_edges(outside, 2) & (1 << 7)) != 0 and (map_edges(inside, 0) & (1 << 5)) != 0,
        "Hiding and revealing the map preserves the door the party discovered through Search")


func check_secret_door() -> void:
    var wall_bit := 1 << (1 + 3)
    var door_bit := 1 << (5 + 3)
    var outside := Vector2i(1, 0)
    var hidden_original := await wall_view(1)
    var hidden_view := await wall_view(0)
    require(map_edges(outside, 3) == wall_bit, "The concealed west door shows a wall on the minimap")
    INPUT.tap(root, KEY_UP)
    await settle(20)
    require(town().tour_visuals()["pose"] == outside and not town().get_node("%Choices").visible,
            "A concealed door cannot be entered or selected for bashing")
    await press("CampaignTown/%Look")
    require(map_edges(outside, 3) == wall_bit and not passage().contains("You find a secret door")
        and passage().contains("Arden searches for a secret door")
        and town().tour_visuals()["wall_image"].get_data() == hidden_view.get_data(),
        "The failed search leaves the map and first-person wall unchanged")
    var history: String = town().get_node("%Dialogue").call("history_for_save")
    require(passage().contains("or less — failure.") and
        RegEx.create_from_string("\\x1eOGB:0,[0-9]+,2\\tArden searches for a secret door: d6").search(history) != null,
        "Active Search logs the exact d6, required result and failure as a visible roll")
    await press("CampaignTown/%Look")
    require((map_edges(outside, 3) & door_bit) != 0 and passage().contains("You find a secret door")
        and town().tour_visuals()["wall_image"].get_data() != hidden_view.get_data(),
        "A successful search reveals the door in both views")
    var revealed_view: Image = town().tour_visuals()["wall_image"]
    check_door_masonry(hidden_view, revealed_view)
    check_door_masonry(hidden_original, await wall_view(1))
    var revealed := (await wall_view(0)).get_data()

    const DISCOVERED := "Slums cache discovered"
    await press("CampaignTown/%Menu")
    await press("GameMenu/Menu/Save")
    current_scene.get_node("SaveSlots/Name").text = DISCOVERED
    await press("SaveSlots/Action")
    var path := "user://saves/" + DISCOVERED.to_utf8_buffer().hex_encode() + ".ogs"
    require(await SAVE_COMPLETION.wait_for_write(self, path), "The discovery checkpoint is written")
    change_scene_to_file("res://scenes/character_creation.tscn")
    await settle()
    await press("Party")
    await load_fixture_slot(DISCOVERED)
    await press("PartyPanel/ActionRow2/Explore")
    require(town().tour_visuals()["pose"] == outside and (map_edges(outside, 3) & door_bit) != 0
        and town().tour_visuals()["wall_image"].get_data() == revealed,
        "Reloading preserves the discovered door and its art")


func run_checks() -> void:
    root.gui_embed_subwindows = true
    TranslationServer.set_locale("en")
    if check_portal_render or check_admin_preview:
        # Only edge_pixels reads the screen, and it draws the frame it reads.
        # Drawing every other frame took most of these two checks' time.
        RenderingServer.render_loop_enabled = false
    if check_portal_render:
        await check_kuto_rubble()
        await check_kuto_portals()
        await check_portal_colors()
        print("Slums portal marker colors passed")
        quit(0)
        return
    if check_admin_preview:
        await check_kuto_map_reveal()
        await check_kuto_secret_door_preview()
        print("Admin secret door preview passed")
        quit(0)
        return
    await check_kuto_secret_door()
    await check_issued_saving_throw()
    await open_fixture(fixture, SAVE_NAME)
    await check_secret_door()
    var saved_gold := displayed_gold()
    var display := root.get_node("DisplayLayout")
    var baseline := {}
    for percent in [100, 200]:
        require(display.set_text_size(percent), "Set the exploration text size")
        await settle(12)
        baseline[percent] = exploration_rects()
    await enter_room()
    await settle(12)
    require_same_layout(baseline[200])
    var overlay: Control = town().get_node("%LootOverlay")
    require(overlay.is_visible_in_tree(), "Entering the room opens the Loot overlay")

    var grid: Tree = town().get_node("%LootItems")
    var take: Button = town().get_node("%Continue")
    require(grid.is_visible_in_tree() and not town().get_node("%Choices").is_visible_in_tree(),
        "Exploration treasure uses the same grid as post-combat loot")
    require(count(grid) == 9, "The cache shows a bow, arrows, gold and six unappraised valuables")
    await select_item(grid, "gold pieces")
    require(grid.get_selected().get_text(grid.get_selected_column() + 1).contains("842"),
            "The unclaimed gold entry shows the 842 GP in the room")
    INPUT.tap(root, KEY_3)
    await settle()
    await click(take, take.size / 2)
    require(count(grid) == 8 and passage().contains("The party takes 842")
            and displayed_gold() == saved_gold + 842,
            "Taking the gold with the loaded character selected updates the shared balance")
    INPUT.tap(root, KEY_1)
    await settle()
    for name in ["gem", "gem", "gem", "gem", "jewelry", "jewelry"]:
        await select_item(grid, "unappraised " + name)
        require(grid.get_selected().get_text(grid.get_selected_column() + 1) == "Unappraised",
                "Each valuable shows that its value needs appraisal")
        await click(take, take.size / 2)
    require(count(grid) == 2, "After collecting the wealth, the bow and arrows remain")
    require(take.tooltip_text.contains("Enter"), "Take advertises Enter")
    for percent in [100, 200]:
        require(display.set_text_size(percent), "Set the loot text size")
        await settle(12)
        check_layout(grid, take)
        check_pairs_fill_width(grid, 2)
        require_same_layout(baseline[percent])
    var overlay_rect := overlay.get_global_rect()
    var grid_rect := grid.get_global_rect()
    grid.call("select_row", 0)
    grid.grab_focus()
    var first: int = grid.call("selected_index")
    INPUT.tap(root, KEY_RIGHT)
    await settle()
    require(grid.call("selected_index") != first, "Right selects the next item across the row")
    for attempt in [[KEY_2, "Inventory is full"], [KEY_3, "Too heavy to carry"]]:
        INPUT.tap(root, attempt[0])
        await settle()
        await select_item(grid, "short")
        await click(take, take.size / 2)
        require(count(grid) == 2, "A refused pickup leaves the pile intact")
        require(passage().contains(attempt[1]), "The reason is visible: " + passage())

    INPUT.tap(root, KEY_1)
    await settle()
    await select_item(grid, "short bow +1")
    await click(take, take.size / 2)
    require(count(grid) == 1 and passage().contains("Arden takes"), "Take gives Arden the bow")
    check_pairs_fill_width(grid, 1)
    require(overlay.get_global_rect().is_equal_approx(overlay_rect) and
            grid.get_global_rect().is_equal_approx(grid_rect),
            "Changing from two item pairs to one retains the overlay and list bounds")
    await select_item(grid, "arrow")
    var ammunition := grid.get_selected().get_text(grid.get_selected_column())
    require(ammunition.begins_with("10 ") and ammunition.contains("+1"),
            "The Slums cache offers ten Arrows +1: " + ammunition)
    INPUT.tap(root, KEY_ENTER)
    await settle()
    require(count(grid) == 0 and passage().contains("Arden takes"), "Enter gives Arden the arrows")
    check_layout_after_pickup()
    require(overlay.get_global_rect().is_equal_approx(overlay_rect) and
            grid.get_global_rect().is_equal_approx(grid_rect),
            "The Loot overlay and item list keep their sizes as the pile becomes empty")
    await press("CampaignTown/%LeaveShop")
    require(not overlay.visible and not town().get_node("%Forward").disabled,
            "Leaving dismisses Loot and resumes exploration")
    require_same_layout(baseline[200])
    require(await inventory_count(0, "short bow +1") == 1, "Arden received one identified Short Bow +1")
    require(await inventory_count(0, "unappraised jewelry") == 2
        and await inventory_count(0, "unappraised gem") == 0,
        "Jewelry stays unappraised in the receiving character's inventory")
    require(await inventory_count(0, "arrow") == 1 and await inventory_count(0, "+1", 10) == 1,
            "Arden received one bundle of ten Arrows +1")
    require(await inventory_count(1, "short") == 0 and await inventory_count(2, "short") == 0,
        "The attempts left both refused recipients' packs unchanged")
    await open_fixture(fixture, SAVE_NAME)
    require(displayed_gold() == saved_gold, "Reloading a save restores its gold balance")
    await check_archway()
    await check_passive_secret_door()
    print("Slums treasure checks passed")
    quit(0)
