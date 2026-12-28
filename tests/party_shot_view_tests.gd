extends SceneTree

# A party member drawn with its sword draws its carried bow to shoot: the sprite
# changes with the shot, and its action pose plays. Uses the demo's real campaign.
func _initialize() -> void:
    call_deferred("check")

func require(ok: bool, message: String) -> void:
    if not ok:
        push_error(message); quit(1); assert(ok, message)

func settle(frames := 6) -> void:
    for frame in range(frames): await process_frame

func open_gear(combat: Node) -> Window:
    combat.get_node("%Inventory").pressed.emit()
    return combat.get_node("CombatGear")

func shoot_row(gear: Window) -> TreeItem:
    var tree: Tree = gear.get_node("%Items")
    for row in tree.get_root().get_children():
        var data: Dictionary = row.get_metadata(1)
        if data.uses.any(func(action): return action.label == "Shoot"):
            return row
    return null

func check() -> void:
    root.size = Vector2i(1920, 1080)
    TranslationServer.set_locale("en")
    change_scene_to_file("res://scenes/combat_demo.tscn"); await settle(10)
    var combat := current_scene
    var dialog: Window = combat.get_node("InitiativeChoice")
    while dialog.visible:
        dialog.get_node("Keep").pressed.emit(); await settle(4)
    combat.set_process(true)
    for step in range(600):
        await process_frame
        if combat.get_node("%End").visible and not combat.get_node("%End").disabled:
            break
    var gear := open_gear(combat)
    await settle()
    var row := shoot_row(gear)
    require(row != null, "The Rogue can shoot its carried bow")
    combat.set_process(false)
    var id: int = -1
    var shown: Dictionary = combat.weapon_sets_shown()
    for key in shown:
        if key < 1000: id = key
    require(id >= 0 and not shown[id].is_empty() and not shown[id].contains("bow") and shown[id] != "staged", "It stands with its melee weapon: " + str(shown))
    var enemy := Vector2i(-1, -1)
    for actor in combat.battlefield_visuals()["actors"]:
        if not actor.get("party", false): enemy = actor["cell"]
    gear.call("select_inventory_id", row.get_metadata(0))
    gear.get_node("%Use").pressed.emit()
    await settle()
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    var point: Vector2 = canvas.get_global_transform_with_canvas() * ((Vector2(enemy) + Vector2(0.5, 0.5)) * combat.cell_pixels())
    var log: RichTextLabel = combat.get_node("%Log")
    var previous_log := log.get_parsed_text()
    for down in [true, false]:
        var event := InputEventMouseButton.new(); event.button_index = MOUSE_BUTTON_LEFT
        event.position = point; event.pressed = down; root.push_input(event, true)
    await settle()
    var flights: Array = combat.missiles_in_flight()
    require(not flights.is_empty() and flights[0]["actor"] == id, "The shot flies from the Rogue: " + str(flights))
    require(combat.weapon_sets_shown()[id].contains("bow"), "The Rogue shows its bow: " + str(combat.weapon_sets_shown()))
    require(log.get_parsed_text() == previous_log,
        "The SRD log withholds the shot result while the arrow is still at the shooter")
    combat.set_process(true)
    for frame in 90:
        if log.get_parsed_text() != previous_log:
            break
        await process_frame
    require(log.get_parsed_text() != previous_log, "The SRD result appears at arrival")
    print("Party shot checks passed")
    quit()
