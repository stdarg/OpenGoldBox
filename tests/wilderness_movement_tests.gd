extends SceneTree

# Matrix Cubed's landed party from the installed wilderness script. Walk away
# from the port and back using a numpad key and the exploration pad.

func _initialize() -> void:
    call_deferred("run_checks")

func town() -> Control:
    return current_scene.get_node_or_null("CampaignTown") if current_scene else null

func fail(message: String) -> void:
    push_error(message)
    quit(1)

func active() -> bool:
    return town() != null and town().visible

func settle() -> bool:
    # A minute of the script's clock, a sixtieth of a second each frame.
    var give_up := Engine.get_process_frames() + 60 * 60
    while Engine.get_process_frames() < give_up:
        await process_frame
        if not active(): continue
        var direction: Button = town().get_node("%PadNorth")
        if direction.is_visible_in_tree() and not direction.disabled:
            return true
        var go: Button = town().get_node("%Continue")
        if go.is_visible_in_tree() and not go.disabled:
            go.pressed.emit()
    return false

func position() -> Vector2i:
    var coordinates: Label = town().get_node("%Coordinates")
    var found := RegEx.create_from_string("(\\d+), (\\d+)").search(coordinates.text)
    return Vector2i(int(found.get_string(1)), int(found.get_string(2))) if found else Vector2i(-1, -1)

func tap(key: Key) -> void:
    var event := InputEventKey.new()
    event.pressed = true
    event.keycode = key
    root.push_input(event, true)

func click(direction: String) -> void:
    var button: Button = town().get_node("%Pad" + direction)
    for pressed in [true, false]:
        var event := InputEventMouseButton.new()
        event.button_index = MOUSE_BUTTON_LEFT
        event.pressed = pressed
        event.position = button.get_global_rect().get_center()
        root.push_input(event, true)

func run_checks() -> void:
    if StartupView.game_folder("buck-rogers-matrix-cubed").is_empty():
        print("Skipped: Matrix Cubed's files are not here.")
        quit(0)
        return
    root.size = Vector2i(1120, 800)
    change_scene_to_file("res://scenes/startup.tscn")
    if not await settle():
        fail("The saved wilderness exposes enabled movement")
        return
    var start := position()
    if start.x < 0 or town().get_node("%Forward").is_visible_in_tree():
        fail("The wilderness uses the pad and publishes its square")
        return
    for frame in range(4): await process_frame
    for entry in [["North", 8], ["Northeast", 9], ["East", 6], ["Southeast", 3],
            ["South", 2], ["Southwest", 1], ["West", 4], ["Northwest", 7]]:
        var button: Button = town().get_node("%Pad" + entry[0])
        var hint := button.tooltip_text.get_slice("\n", 0)
        if not button.is_visible_in_tree() or button.disabled or button.text.contains("Num") or \
                not hint.begins_with("Key: ") or not hint.ends_with("Numpad %d" % entry[1]):
            fail("The %s pad shows its numpad key on hover: label %s, hint %s" % [entry[0], button.text, hint])
            return

    tap(KEY_KP_8)
    if not await settle() or position() != start + Vector2i(0, -1):
        fail("Numpad 8 moves north one square")
        return
    tap(KEY_KP_9)
    if not await settle() or position() != start + Vector2i(1, -2):
        fail("Numpad 9 moves northeast one square")
        return
    tap(KEY_KP_1)
    if not await settle() or position() != start + Vector2i(0, -1):
        fail("Numpad 1 moves southwest one square")
        return
    click("East")
    if not await settle() or position() != start + Vector2i(1, -1):
        fail("Clicking East moves east one square")
        return
    click("Southwest")
    if not await settle() or not town().get_node("%SolarFuel").is_visible_in_tree():
        fail("Clicking Southwest takes the diagonal back into the spaceport")
        return
    print("Wilderness movement passed: numpad and pointer movement with a diagonal departure.")
    quit(0)
