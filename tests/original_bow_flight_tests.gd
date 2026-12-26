extends SceneTree

const TARGET := Vector2(6.5, 2.5)
var fixtures := ""


func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--original-fixtures="):
            fixtures = arg.trim_prefix("--original-fixtures=")
    call_deferred("check_flight")


func require(ok: bool, message: String) -> void:
    if not ok:
        push_error(message)
        quit(1)
        assert(ok, message)


func settle(frames: int) -> void:
    for frame in range(frames):
        await process_frame


func capture() -> Image:
    RenderingServer.force_draw(false)
    return root.get_texture().get_image()


func check_flight() -> void:
    root.size = Vector2i(1920, 1080)
    var preferences := ConfigFile.new()
    var path := OS.get_environment("OPENGOLD_SETTINGS_FILE")
    preferences.load(path)
    preferences.set_value("combat", "combat_zoom", 100)
    require(preferences.save(path) == OK, "Set a stable zoom for the arrow capture")
    DisplayServer.window_set_input_event_callback(func(_event: InputEvent) -> void: pass)
    change_scene_to_file("res://scenes/combat_demo.tscn")
    await settle(8)
    var combat := current_scene
    require(combat.load_original_check(fixtures.path_join("bow_shot.save"), 0), "Load the short bow fixture")
    combat.set_process(false)
    await settle(4)
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    combat.get_node("CombatLayout").call("center_on", Vector2i(TARGET), 1.0)
    await settle(4)
    var tile: float = combat.cell_pixels()
    combat.get_node("Ranged").pressed.emit()
    for pressed in [true, false]:
        var mouse := InputEventMouseButton.new()
        mouse.button_index = MOUSE_BUTTON_LEFT
        mouse.position = canvas.get_global_transform_with_canvas() * (TARGET * tile)
        mouse.pressed = pressed
        root.push_input(mouse, true)
    await settle(4)
    var flights: Array = combat.missiles_in_flight()
    require(flights.size() == 1 and flights[0]["missile"] == "arrow",
        "Shooting a short bow without ammunition launches an arrow: %s\n%s" % [flights,
            combat.get_node("%Log").get_parsed_text()])
    var before := capture()

    combat.set_process(true)
    await settle(12)
    combat.set_process(false)
    var drawn: Array = combat.battlefield_visuals()["missiles"]
    require(drawn.size() == 1, "The arrow is still in flight halfway to the target")
    var center: Vector2 = drawn[0]["center"]
    require(center.x > 3.5 and center.x < TARGET.x - 0.5, "The arrow is between the two sprites")
    var transform := root.get_final_transform() * canvas.get_global_transform_with_canvas()
    var rect := Rect2i(Rect2(transform * ((center - Vector2.ONE * 0.4) * tile),
        transform.basis_xform(Vector2.ONE * tile * 0.8)))
    var after := capture()
    require(Rect2i(Vector2i.ZERO, before.get_size()).encloses(rect), "The capture contains the arrow")
    var changed := false
    for y in range(rect.position.y, rect.end.y):
        for x in range(rect.position.x, rect.end.x):
            if before.get_pixel(x, y) != after.get_pixel(x, y):
                changed = true
    require(changed, "The arrow changes rendered pixels between the shooter and target")
    print("Original bow flight passed")
    quit(0)
