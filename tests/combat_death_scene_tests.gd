extends SceneTree

const BATTLEFIELD_SCROLL = preload("battlefield_scroll.gd")

func _initialize() -> void:
    call_deferred("check")

# The demo's Criminal heroes hold Alert, so each may swap Initiative before the
# first turn; keeping it lets Dorian Nightwind act first, as this check expects.
func keep_initiative(combat: Node) -> void:
    var dialog: Window = combat.get_node("InitiativeChoice")
    while dialog.visible:
        dialog.get_node("Keep").pressed.emit()
        for frame in range(4):
            await process_frame

func check() -> void:
    root.size = Vector2i(1920, 1080)
    # This window takes the keyboard focus when it opens, so keys and clicks meant
    # for another app would reach it. Only the check's own pushed input drives it.
    DisplayServer.window_set_input_event_callback(func(_event: InputEvent) -> void: pass)
    # A fresh checkout has no build/checks folder for the screenshots yet.
    var checks := ProjectSettings.globalize_path("res://../../../build/checks")
    DirAccess.make_dir_recursive_absolute(checks)
    change_scene_to_file("res://scenes/combat_demo.tscn")
    for frame in range(8):
        await process_frame
    var combat := current_scene
    await keep_initiative(combat)
    var battlefield: ScrollContainer = combat.get_node("BattlefieldScroll")
    var canvas: Control = battlefield.get_node("Canvas")
    var tile: float = combat.cell_pixels()
    var kobold_cell := Vector2i(7, 4)
    var kobold_center := (Vector2(kobold_cell) + Vector2(0.5, 0.5)) * tile
    var click := InputEventMouseButton.new()
    click.button_index = MOUSE_BUTTON_LEFT
    click.pressed = true
    # Dorian Nightwind and Merric Mistvale, both beside Kobold 3, attack it on
    # each of their turns until a blow fells it; the others end their turns.
    # The demo's fight has a fixed seed, so the same blow does it every time,
    # but a change to the rules or the demo's party can make it another.
    var felled := false
    # Only the two captures need a picture, and drawing every frame of the fight
    # took most of the check's time.
    RenderingServer.render_loop_enabled = false
    # The creatures' pauses and shots run on the game's clock, which --fixed-fps
    # moves on a sixtieth of a second each frame: 200 seconds of it, on any machine.
    var give_up_at := Engine.get_process_frames() + 200 * 60
    while Engine.get_process_frames() < give_up_at:
        var turn: String = combat.get_node("StatusStack/Turn").text
        # A Goliath's Reaction boon asks when a Kobold hits it; it is declined.
        var decline: Button = combat.get_node("%Decline")
        if decline.visible and not decline.disabled:
            decline.pressed.emit()
            await process_frame
            continue
        if turn.contains("Dorian Nightwind turn") or turn.contains("Merric Mistvale turn"):
            combat.get_node("Melee").emit_signal("pressed")
            BATTLEFIELD_SCROLL.show_cell(combat, kobold_cell)
            click.position = canvas.get_global_transform_with_canvas() * kobold_center
            root.push_input(click)
            if combat.get_node("%Log").text.contains("Kobold 3 is defeated."):
                felled = true
                break
        if turn.contains(" turn") and not turn.contains("Enemy"):
            var end_key := InputEventKey.new()
            end_key.keycode = KEY_ENTER
            end_key.pressed = true
            root.push_input(end_key)
        await process_frame
    if not felled:
        push_error("Dorian and Merric did not fell Kobold 3")
        quit(1)
        return
    if not combat.get_node("%Log").text.contains("Kobold 3 is defeated."):
        push_error("Expected a lethal attack in the shared combat scene")
        quit(1)
        return
    if not combat.get_node("DeathAudio").playing:
        push_error("Lethal attack did not play the original death sound")
        quit(1)
        return
    # Hold the death animation while the log and battlefield finish resizing.
    combat.set_process(false)
    await process_frame
    BATTLEFIELD_SCROLL.show_cell(combat, kobold_cell)
    await process_frame
    RenderingServer.render_loop_enabled = true
    RenderingServer.force_draw(false)
    var first := root.get_texture().get_image()
    var sample_in_canvas := Vector2(kobold_cell) * tile + Vector2(12, 12)
    var sample := canvas.get_global_transform_with_canvas() * sample_in_canvas
    if first.get_pixelv(Vector2i(sample)).r < 0.6:
        push_error("Death skull was not visible in the defeated Kobold's square")
        quit(1)
        return
    var first_path := ProjectSettings.globalize_path("res://../../../build/checks/combat-death-skull.png")
    first.save_png(first_path)
    RenderingServer.render_loop_enabled = false
    combat.set_process(true)
    # The skull lasts one second of the game's time: sixty frames.
    var expires_at := Engine.get_process_frames() + 5 * 60
    while combat.battlefield_visuals()["actors"].any(func(actor):
        return actor["cell"] == kobold_cell and actor.has("skull")):
        if Engine.get_process_frames() > expires_at:
            push_error("The defeated Kobold's skull did not expire")
            quit(1)
            return
        await process_frame
    combat.set_process(false)
    await process_frame
    RenderingServer.render_loop_enabled = true
    RenderingServer.force_draw(false)
    var after := root.get_texture().get_image()
    sample = canvas.get_global_transform_with_canvas() * sample_in_canvas
    # Merric can still move into the emptied square, so it is lit grey (red about 0.31)
    # rather than dark; only a red-dominant pixel is the skull.
    var cleared := after.get_pixelv(Vector2i(sample))
    if cleared.r > 0.3 and cleared.r > cleared.g:
        push_error("The defeated Kobold's square did not clear after one second")
        quit(1)
        return
    var after_path := ProjectSettings.globalize_path("res://../../../build/checks/combat-death-cleared.png")
    after.save_png(after_path)
    print("Combat death presentation checks passed: ", first_path, " -> ", after_path)
    quit(0)
