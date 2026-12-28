extends SceneTree

var failed := false

# The zoom buttons save the zoom in the game's settings.cfg (the check's own
# when ctest names one, else the project's), so the file is put back as it was
# before this check ends.
var settings_path := OS.get_environment("OPENGOLD_SETTINGS_FILE") if OS.has_environment("OPENGOLD_SETTINGS_FILE") else ProjectSettings.globalize_path("res://settings.cfg")
var kept_settings = null

func keep_settings() -> void:
    if FileAccess.file_exists(settings_path):
        kept_settings = FileAccess.get_file_as_bytes(settings_path)

func finish(code: int) -> void:
    if kept_settings == null:
        if FileAccess.file_exists(settings_path):
            DirAccess.remove_absolute(settings_path)
    else:
        var file := FileAccess.open(settings_path, FileAccess.WRITE)
        file.store_buffer(kept_settings)
        file.close()
    quit(code)

func _initialize() -> void:
    call_deferred("check_demo")

func require(ok: bool, message: String) -> void:
    if not ok:
        push_error(message)
        failed = true

# The demo's Criminal heroes hold Alert, so each may swap Initiative before the
# first turn; keeping it lets Dorian Nightwind act first, as these checks expect.
func keep_initiative(combat: Node) -> void:
    var dialog: Window = combat.get_node("InitiativeChoice")
    while dialog.visible:
        dialog.get_node("Keep").pressed.emit()
        for frame in range(4):
            await process_frame


func check_sprite_geometry(canvas: Control) -> void:
    var image := Image.create(24, 24, false, Image.FORMAT_RGBA8)
    var texture := ImageTexture.create_from_image(image)
    for visible in [Rect2(2, 1, 20, 22), Rect2(1, 3, 22, 19), Rect2(6, 0, 12, 24)]:
        for tile in [2.4, 24.0, 60.0, 72.0, 240.0]:
            var occupied := Rect2(Vector2(4.0, 5.0) * tile, Vector2.ONE * tile)
            var goliath: Rect2 = canvas.call("_sprite_rect", texture, visible, occupied, tile,
                true)
            var rendered := Rect2(goliath.position + visible.position * goliath.size / 24.0,
                visible.size * goliath.size / 24.0)
            require(rendered.size.is_equal_approx(Vector2(tile, 1.25 * tile)),
                "Goliath visible art spans one cell by 1.25 cells")
            require(is_equal_approx(rendered.position.x, occupied.position.x) and
                is_equal_approx(rendered.end.y, occupied.end.y),
                "Goliath visible feet align with the occupied cell")
            var normal: Rect2 = canvas.call("_sprite_rect", texture, visible, occupied, tile,
                false)
            var normal_art := Rect2(normal.position + visible.position * normal.size / 24.0,
                visible.size * normal.size / 24.0)
            require(normal_art.get_center().is_equal_approx(occupied.get_center()),
                "Normal visible art stays centered despite transparent padding")
            require(is_equal_approx(maxf(normal_art.size.x, normal_art.size.y), 0.9 * tile),
                "Normal visible art fills 90 percent of its cell")
    require(canvas.call("_sprite_rect", texture, Rect2(), Rect2(0, 0, 24, 24), 24.0, true) ==
        Rect2(), "Empty visible art does not divide by zero")
    # Tall original art (a troll's 24 by 48) fills the two squares it stands
    # on, one above the other (FOOT-1).
    var tall_texture := ImageTexture.create_from_image(Image.create(24, 48, false,
        Image.FORMAT_RGBA8))
    for tile in [24.0, 72.0]:
        var squares := Rect2(Vector2(4.0, 5.0) * tile, Vector2(1.0, 2.0) * tile)
        var tall: Rect2 = canvas.call("_sprite_rect", tall_texture, Rect2(0, 0, 24, 48), squares,
            tile, false)
        require(tall.get_center().is_equal_approx(squares.get_center()) and
            is_equal_approx(tall.size.y, 0.9 * 2.0 * tile),
            "Tall art fills 90 percent of its two squares, centered on them")
    # New monster art (#274) stands as the Combat Sprite Catalog previews it:
    # 1.45 art squares for a Normal humanoid, centered, feet on the cell's edge.
    var art := ImageTexture.create_from_image(Image.create(128, 128, false, Image.FORMAT_RGBA8))
    for tile in [24.0, 72.0]:
        var occupied := Rect2(Vector2(4.0, 5.0) * tile, Vector2.ONE * tile)
        var planted: Rect2 = canvas.call("_sprite_rect", art, Rect2(0, 0, 128, 128), occupied,
            tile, false, 1.45, 120.0)
        require(is_equal_approx(planted.size.x, 1.45 * tile) and
            is_equal_approx(planted.get_center().x, occupied.get_center().x),
            "New art is drawn at its fixed scale, centered on its cell")
        require(is_equal_approx(planted.position.y + 120.0 * planted.size.y / 128.0, occupied.end.y),
            "New art's feet stand on the cell's bottom edge")
        # A creature filling two squares one above the other stands on the
        # lower one, at the catalog's scale for its footprint.
        var squares := Rect2(Vector2(4.0, 5.0) * tile, Vector2(1.0, 2.0) * tile)
        var troll: Rect2 = canvas.call("_sprite_rect", art, Rect2(0, 0, 128, 128), squares,
            tile, false, 2.0, 120.0)
        require(is_equal_approx(troll.size.x, 2.0 * tile) and
            is_equal_approx(troll.get_center().x, squares.get_center().x) and
            is_equal_approx(troll.position.y + 120.0 * troll.size.y / 128.0, squares.end.y),
            "New art of a tall creature stands on its lower square's bottom edge")

# A point inside a board cell in the viewport, including the current camera pan.
func board_point(combat: Node, cell: Vector2i, fraction: Vector2) -> Vector2:
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    return canvas.get_global_transform_with_canvas() * ((Vector2(cell) + fraction) * combat.cell_pixels())


func board_color(image: Image, combat: Node, cell: Vector2i) -> Color:
    var point := board_point(combat, cell, Vector2(0.5, 0.5))
    return image.get_pixelv(Vector2i(root.get_final_transform() * point))


# Both movement colors have a bright green channel and very little blue.
func has_move_dot(image: Image, combat: Node, cell: Vector2i) -> bool:
    var center := board_color(image, combat, cell)
    return center.g > 0.7 and center.b < 0.35


func shows_moves(image: Image, combat: Node) -> bool:
    return has_move_dot(image, combat, Vector2i(8, 5)) and not has_move_dot(image, combat, Vector2i(9, 5))


# Draws until the screen shows what is expected, or for two seconds of the
# game's time; the caller checks the picture it returns. A new window
# size, layout or camera position can take several frames to reach the screen,
# so a picture taken after a set number of them can come too early.
func drawn_when(shown: Callable) -> Image:
    var image: Image
    for frame in 120:
        await process_frame
        # A hidden or minimized window skips drawing, so frame_post_draw may
        # never come; draw explicitly after each processed frame.
        RenderingServer.force_draw(false)
        image = root.get_texture().get_image()
        if shown.call(image):
            break
    return image


# The viewport center is the pointer location throughout the resize. Derive
# its world position from the actual canvas transform, independently of picking.
func world_at_center(combat: Node) -> Vector2:
    var scroll: ScrollContainer = combat.get_node("BattlefieldScroll")
    var canvas: Control = scroll.get_node("Canvas")
    return (canvas.get_global_transform_with_canvas().affine_inverse() *
        scroll.get_global_rect().get_center()) / combat.cell_pixels()


func check_resize_burst(combat: Node) -> void:
    var scroll: ScrollContainer = combat.get_node("BattlefieldScroll")
    combat.get_node("%ZoomIn100").pressed.emit()
    for frame in 6: await process_frame
    var target := Vector2(5.5, 5.5)
    var pan: Vector2 = target * combat.cell_pixels() - scroll.size * 0.5
    scroll.scroll_horizontal = roundi(pan.x)
    scroll.scroll_vertical = roundi(pan.y)
    for frame in 3: await process_frame
    var before := world_at_center(combat)
    require(before.distance_to(target) < 0.02, "Camera panned to Liora before the resize: " + str(before))
    for size in [Vector2i(1120, 800), Vector2i(1600, 1000), Vector2i(1280, 800)]:
        root.size = size
    for frame in 8: await process_frame
    require(world_at_center(combat).distance_to(before) < 0.02,
        "A burst of resizes preserves the panned world center: %s -> %s" % [before, world_at_center(combat)])
    require(combat.get_node("%ZoomLevel").text == "200%", "Resizing preserves combat magnification")
    require(combat.selected_character_id() != 1, "Liora starts unselected")
    var click := InputEventMouseButton.new()
    click.button_index = MOUSE_BUTTON_LEFT
    click.pressed = true
    click.position = scroll.get_global_rect().get_center()
    root.push_input(click, true)
    require(combat.selected_character_id() == 1 and combat.selected_character_cell() == Vector2i(5, 5),
        "The center click after resizing selects Liora at (5, 5)")


# A condition that ends changes a card's statistics line but not its row; the
# card's tooltip follows the line.
func check_stats_line_follows(combat: Node) -> void:
    var rows: ScrollContainer = combat.get_node("PartyRowsBounds")
    var card := rows.get_node("Cards/Member0") as Button
    var stats := card.get_node("PartyHP0") as RichTextLabel
    var shown := stats.text
    stats.render(shown + "\nPoisoned")
    rows.set_rows(rows.get("_rows"))
    require(card.tooltip_text.contains("Poisoned"), "The card's tooltip shows a new condition: " + card.tooltip_text)
    stats.render(shown)
    rows.set_rows(rows.get("_rows"))
    require(not card.tooltip_text.contains("Poisoned"), "The card's tooltip drops a condition that ends: " + card.tooltip_text)


func check_cleared_sidebar(combat: Node) -> void:
    # The first slot belongs to Liora. A stale hit there would select her.
    var rows: ScrollContainer = combat.get_node("PartyRowsBounds")
    require(combat.selected_character_id() == 3, "Cleric selected before clearing Liora's row")
    require(rows.get("_rows").size() == 8, "Demo supplies eight party slots")
    var old_bottom := rows.offset_bottom
    rows.size.y = 120
    for frame in 6: await process_frame
    rows.scroll_vertical = 16
    await process_frame
    require(rows.scroll_vertical > 0, "Populated sidebar can scroll")
    var first := rows.get_node("Cards/Member0") as Button
    var visible_part := first.get_global_rect().intersection(rows.get_global_rect())
    require(visible_part.has_area(), "The first card intersects the scrolled roster before clearing")
    var old_position := visible_part.get_center()
    rows.set_rows([])
    rows.get_node("Cards").queue_redraw()
    for frame in 3: await process_frame
    RenderingServer.force_draw(false)
    require(not first.is_visible_in_tree() and rows.get_node("Cards").custom_minimum_size.y == 0
        and rows.scroll_vertical == 0 and not rows.get_v_scroll_bar().visible
        and not rows.get_node("Cards/Member0/PartyHP0").is_visible_in_tree(),
        "Cleared sidebar: button visible %s, content height %s, scroll %d, scrollbar visible %s, HP visible %s" % [
            first.is_visible_in_tree(), rows.get_node("Cards").custom_minimum_size.y, rows.scroll_vertical,
            rows.get_v_scroll_bar().visible, rows.get_node("Cards/Member0/PartyHP0").is_visible_in_tree()])
    var click := InputEventMouseButton.new()
    click.button_index = MOUSE_BUTTON_LEFT
    click.pressed = true
    click.position = old_position
    root.push_input(click, true)
    require(combat.selected_character_id() == 3, "Clicking the cleared first row keeps the Cleric selected")
    rows.offset_bottom = old_bottom


func check_demo() -> void:
    keep_settings()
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
    # The demo's fight gets its art the way every fight does, so it shows what players see.
    var enemy_widths: Array = combat.enemy_sprite_widths()
    require(not enemy_widths.is_empty() and enemy_widths.all(func(w): return w == 128),
        "The demo's kobolds stand in their new art: " + str(enemy_widths))
    check_sprite_geometry(combat.get_node("BattlefieldScroll/Canvas"))
    require(not combat.has_node("Title") and not combat.has_node("Subtitle"),
        "Demo uses the header-free campaign combat layout")
    require(combat.get_node("BattlefieldScroll").position.y == 16,
        "Demo battlefield reaches the top of the combat screen")
    var dialogue: ScrollContainer = combat.get_node("LogStack")
    var controls: ScrollContainer = combat.get_node("CommandScroll")
    require(dialogue.size.y >= combat.size.y * 0.21 and
        absf(controls.get_rect().end.y - dialogue.position.y) <= 5.0 and
        dialogue.get_rect().end.y >= combat.size.y * 0.98,
        "The expanded combat dialogue fills the space from the controls to the bottom")
    require(combat.get_node("%ZoomLevel").text == "100%", "Demo shows the combat zoom level")
    for step in [[KEY_EQUAL, false, "110%"], [KEY_EQUAL, true, "210%"],
            [KEY_MINUS, false, "200%"], [KEY_MINUS, true, "100%"]]:
        var event := InputEventKey.new()
        event.keycode = step[0]
        event.shift_pressed = step[1]
        event.pressed = true
        root.push_input(event)
        await process_frame
        require(combat.get_node("%ZoomLevel").text == step[2], "Zoom shortcut reaches " + step[2])
    var party_rows: ScrollContainer = combat.get_node("PartyRowsBounds")
    var first := party_rows.get_node("Cards/Member0") as Button
    require(first.is_visible_in_tree() and first.focus_mode == Control.FOCUS_ALL and not first.disabled,
        "Party rows remain visible and the first row is selectable")
    require(first.get_node("Name").text.contains("Liora Hallowgrove") and
        first.get_node("Portrait").texture != null, "The selectable card shows the name and portrait")
    var cleric := party_rows.get_node("Cards/Member2") as Button
    var gear: String = cleric.get_node("Detail").text
    require(gear.contains("Weapon: Mace") and gear.contains("\nArmor: Leather armor"),
        "The cleric's combat card shows the equipped mace and armor: " + gear)
    var portrait := first.get_node("Portrait") as TextureRect
    var bar := first.get_node("HealthBar") as ColorRect
    require(portrait.stretch_mode == TextureRect.STRETCH_KEEP_ASPECT_CENTERED and
        portrait.size.x >= first.size.x * 0.3,
        "Combat portraits fill their allotted width while keeping the full original image")
    require(absf(first.size.y - bar.get_rect().end.y - 4) < 1 and
        portrait.get_rect().end.x < first.get_node("Name").position.x,
        "The portrait and health bar fill the card height beside its text")
    var members := party_rows.get_node("Cards").get_children().filter(func(row: Node) -> bool:
        return row is Button and row.visible)
    var front: Label = party_rows.get("_front_rank")
    var rear: Label = party_rows.get("_rear_rank")
    require(members.size() > 1 and front.is_visible_in_tree() and rear.is_visible_in_tree(),
        "The combat sidebar shows both occupied ranks")
    var rank_split := ceili(members.size() / 2.0)
    require(members[rank_split - 1].get_rect().end.y <= rear.position.y
        and rear.get_rect().end.y <= members[rank_split].position.y,
        "The rear heading separates the front and rear cards")
    require(not party_rows.get_node("Cards/Member7").is_visible_in_tree(),
        "Unused party slots collapse")
    var english_detail: String = party_rows.get("_rows")[0]["detail"]
    var display := root.get_node("DisplayLayout")
    root.size = Vector2i(1120, 800)
    require(display.set_text_size(200), "Double the combat text size")
    TranslationServer.set_locale("es")
    # A zoom step and back refreshes every text on the screen.
    combat.get_node("%ZoomIn10").pressed.emit()
    combat.get_node("%ZoomOut10").pressed.emit()
    for frame in range(8):
        await process_frame
    var spanish_detail: String = party_rows.get("_rows")[0]["detail"]
    var acting_slot: int = party_rows.get("_acting_slot")
    require(acting_slot >= 0 and party_rows.get("_rows")[acting_slot]["name"] == "Dorian Nightwind",
        "The roster identifies the actor even before selecting his card")
    var acting_hp := party_rows.get_node("Cards/Member%d/PartyHP%d" % [acting_slot, acting_slot]) as RichTextLabel
    require(party_rows.get_global_rect().encloses(acting_hp.get_global_rect()) and
        acting_hp.get_parsed_text().contains("/"), "The actor's full HP and AC are in view at 200%%: %s in %s at scroll %d, %s" % [
            acting_hp.get_global_rect(), party_rows.get_global_rect(), party_rows.scroll_vertical,
            acting_hp.get_parsed_text()])
    var roster_scroll := party_rows.get_v_scroll_bar()
    require(roster_scroll.visible, "The compact combat roster scrolls")
    var right_edge := minf(roster_scroll.get_global_rect().position.x, party_rows.get_global_rect().end.x)
    for member: Button in members:
        var number: Label = member.get_node("Shortcut")
        var text_width := number.get_theme_font("font").get_string_size(number.text,
            HORIZONTAL_ALIGNMENT_LEFT, -1, number.get_theme_font_size("font_size")).x
        require(not number.text.is_empty() and number.size.x >= text_width
            and number.get_global_rect().end.x <= right_edge + 0.5,
            "The combat shortcut stays clear of the scrollbar at 200%%: %s in %s" %
                [number.get_global_rect(), roster_scroll.get_global_rect()])
    # The turn line names everything the active character has left, even in
    # Spanish on the smallest window: a line too wide for it wraps.
    var header: Label = combat.get_node("%LogHeader")
    var font := header.get_theme_font("font")
    var font_size := header.get_theme_font_size("font_size")
    var lines := header.text.split("\n")
    var widest := 0.0
    for line in lines:
        widest = maxf(widest, font.get_string_size(line, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x)
    require(header.get_visible_line_count() >= header.get_line_count()
        and (widest <= header.size.x or header.get_line_count() > lines.size()),
        "The turn line shows whole: " + header.text)
    var log_panel := combat.get_node("LogStack") as ScrollContainer
    var command_panel := combat.get_node("CommandScroll") as ScrollContainer
    require(log_panel.get_global_rect().grow(1).encloses(header.get_global_rect()) and
        combat.get_global_rect().grow(1).encloses(log_panel.get_global_rect()),
        "The initial combat view keeps the full prompt and turn at 200%%: %s in %s" %
        [header.get_global_rect(), log_panel.get_global_rect()])
    var action: Button = combat.get_node("%ActionChoices/ActionSurge")
    if action.is_visible_in_tree():
        require(command_panel.get_global_rect().grow(1).encloses(action.get_global_rect()),
            "The second command row shows the complete Action Surge button")
    var react_button: Button = combat.get_node("%React")
    var decline_button: Button = combat.get_node("%Decline")
    var react_text := react_button.text
    react_button.text = "Ataque de oportunidad"
    react_button.show()
    decline_button.show()
    for frame in range(8):
        await process_frame
    require(command_panel.get_global_rect().grow(1).encloses(react_button.get_global_rect()) and
        command_panel.get_global_rect().grow(1).encloses(decline_button.get_global_rect()) and
        not react_button.get_global_rect().intersects(decline_button.get_global_rect()),
        "The large-text command pane shows both reaction controls")
    react_button.text = react_text
    react_button.hide()
    decline_button.hide()
    root.size = Vector2i(1920, 1080)
    require(display.set_text_size(100), "Restore the default combat text size")
    TranslationServer.set_locale("en")
    combat.get_node("%ZoomIn10").pressed.emit()
    combat.get_node("%ZoomOut10").pressed.emit()
    for frame in range(4):
        await process_frame
    require(spanish_detail != english_detail,
        "A party card names class, race and gender in the player's language: " + spanish_detail)
    require(not combat.has_node("%Footer") and is_equal_approx(log_panel.anchor_bottom, 0.99),
        "Removing the keyboard legend gives its space to the combat dialogue")
    require(not combat.get_node("StatusStack/Roster").visible and not combat.get_node("StatusStack/Turn").visible,
        "The upper-right text window is removed")
    require(combat.get_node("%LogHeader").text.contains("Dorian Nightwind turn"),
        "Turn text moved below the battlefield")
    require(combat.get_node("%Log").text.contains("Combat begins."),
        "Demo uses the campaign encounter log presentation")
    require(combat.get_node("%End").visible and not combat.get_node("%End").disabled,
        "Active party turn has a visible End turn button")
    require(combat.get_node("%End").position.y < combat.get_node("%Log").global_position.y,
        "Turn control sits above the combat log without covering portraits")
    require(not combat.get_node("%React").visible and not combat.get_node("%Decline").visible,
        "Reaction choices stay hidden until a reaction is pending")
    require(combat.get_node("%ZoomLevel").text == "100%", "Showcase uses 100 percent zoom")
    var screenshot := await drawn_when(shows_moves.bind(combat))
    require(shows_moves(screenshot, combat),
        "A movement dot marks the reachable square and leaves the obstacle clear")
    var battlefield: ScrollContainer = combat.get_node("BattlefieldScroll")
    var original_pan := battlefield.scroll_horizontal
    var click := InputEventMouseButton.new()
    click.button_index = MOUSE_BUTTON_LEFT
    click.pressed = true
    party_rows.ensure_control_visible(first)
    await process_frame
    click.position = first.get_global_rect().intersection(party_rows.get_global_rect()).get_center()
    root.push_input(click, true)
    click.pressed = false
    root.push_input(click, true)
    await process_frame
    # Selecting Liora recenters the camera and can leave (8, 5) under
    # the scrollbar. Compare the same visible tile before and after.
    battlefield.scroll_horizontal = original_pan
    var plain_floor := func(image: Image) -> bool:
        return board_color(image, combat, Vector2i(8, 5)).to_html(false) == "555555"
    var other_selected := await drawn_when(plain_floor)
    require(combat.selected_character_id() == 1 and combat.selected_character_cell() == Vector2i(5, 5),
        "Selecting the portrait row selects its party character")
    require(first.theme_type_variation == &"SelectedMemberRow" and first.has_focus(),
        "Selected portrait row is visibly highlighted")
    require(plain_floor.call(other_selected),
        "Off-turn portrait selection restores the plain gray floor")
    require(combat.get_node("%LogHeader").text.contains("It is not Liora Hallowgrove's turn."),
        "Off-turn selection explains why movement is unavailable")
    var off_turn_key := InputEventKey.new()
    off_turn_key.keycode = KEY_RIGHT
    off_turn_key.pressed = true
    root.push_input(off_turn_key)
    require(combat.selected_character_cell() == Vector2i(5, 5),
        "Arrow keys do not bypass the selected character's turn")
    click.position = board_point(combat, Vector2i(7, 5), Vector2(0.5, 0.5))
    click.pressed = true
    root.push_input(click, true)
    screenshot = await drawn_when(shows_moves.bind(combat))
    require(combat.selected_character_id() == 3 and combat.selected_character_cell() == Vector2i(7, 5),
        "Selecting the combat sprite selects the same active party character")
    first.grab_focus()
    var select_key := InputEventKey.new()
    select_key.keycode = KEY_ENTER
    select_key.pressed = true
    root.push_input(select_key)
    select_key.pressed = false
    root.push_input(select_key)
    require(combat.selected_character_id() == 1 and first.has_focus(),
        "Enter on the focused card selects Liora without ending the turn")
    click.position = board_point(combat, Vector2i(7, 5), Vector2(0.5, 0.5))
    root.push_input(click, true)
    require(combat.selected_character_id() == 3, "Clicking the battlefield returns focus to combat")
    require(shows_moves(screenshot, combat),
        "Sprite selection shows the active hero's legal movement squares")
    var blocked_key := InputEventKey.new()
    blocked_key.keycode = KEY_LEFT
    blocked_key.pressed = true
    root.push_input(blocked_key)
    require(combat.get_node("%Log").text.contains("That square is occupied."),
        "Blocked movement explains why the hero cannot enter an ally's square")
    # The footstep is short: on a busy machine it can finish before the move is
    # seen, so it counts as heard once it played or finished.
    var effect_audio: AudioStreamPlayer = combat.get_node("EffectAudio")
    var footstep := [false]
    effect_audio.finished.connect(func(): footstep[0] = true)
    var active_key := InputEventKey.new()
    active_key.keycode = KEY_RIGHT
    active_key.pressed = true
    root.push_input(active_key)
    require(combat.get_node("%LogHeader").text.contains("reaction"),
        "Arrow key starts the selected character's legal move and handles enemy reactions")
    for frame in range(180):
        footstep[0] = footstep[0] or effect_audio.playing
        if combat.selected_character_cell() == Vector2i(8, 5):
            break
        await create_timer(0.02).timeout
    require(combat.selected_character_cell() == Vector2i(8, 5),
        "Arrow key moves the selected character on their turn")
    # The footstep lasts about 40 ms and mixes in real time, so a busy machine
    # can end it before the move is seen; finished is only sent on a later
    # frame, so a few frames are waited for it.
    for frame in range(30):
        if footstep[0] or effect_audio.playing:
            break
        await process_frame
    require(footstep[0] or effect_audio.playing,
        "Moving to a new square plays the original footstep sound")
    require(is_equal_approx(combat.get_node("EffectAudio").volume_linear, 0.125),
        "Movement effects use one-eighth volume")
    require(is_equal_approx(combat.get_node("DeathAudio").volume_linear, 0.125),
        "Death effects use one-eighth volume")
    # Like the footstep, the attack sound is short and can finish before it is
    # checked on a busy machine, so it counts as heard once it played or finished.
    var attack_audio: AudioStreamPlayer = combat.get_node("AttackAudio")
    var attack_sound := [false]
    attack_audio.finished.connect(func(): attack_sound[0] = true)
    root.push_input(active_key)
    require(combat.selected_character_cell() == Vector2i(8, 5),
        "Arrow key attacks the adjacent enemy without moving into its square")
    require(combat.attack_pose_active(3), "Attack starts the hero action pose")
    require(not combat.sprite_facing_left(3), "Hero faces right when attacking the Kobold to the right")
    for frame in range(30):
        if attack_sound[0] or attack_audio.playing:
            break
        await process_frame
    require(attack_sound[0] or attack_audio.playing, "Attack plays the original attack sound")
    require(is_equal_approx(combat.get_node("AttackAudio").volume_linear, 0.125),
        "Attack effects use one-eighth volume")
    require(combat.get_node("%Log").text.contains("Dorian Nightwind -> Kobold"),
        "Arrow key submits a melee attack against the occupied enemy square")
    require(combat.get_node("StatusStack/Turn").text.contains("Dorian Nightwind turn") and not combat.get_node("%End").disabled,
        "Attack preserves the hero's remaining turn and explicit End control")
    await process_frame
    RenderingServer.force_draw(false)
    var attack_screenshot := root.get_texture().get_image()
    require(attack_screenshot.save_png(ProjectSettings.globalize_path("res://../../../build/checks/combat-attack.png")) == OK,
        "Action pose screenshot saves")
    await create_timer(1.1).timeout
    require(not combat.attack_pose_active(3), "Action pose ends after one second")
    # The Kobolds' pauses run on the game's clock, which --fixed-fps moves on a
    # sixtieth of a second each frame: two minutes of it, on any machine.
    var give_up := Engine.get_process_frames() + 120 * 60
    while Engine.get_process_frames() < give_up:
        if combat.get_node("%Log").text.contains("Kobold 7 -> Dorian Nightwind"):
            break
        # Dorian's Stone's Endurance asks when a Kobold hits; it is declined.
        var decline: Button = combat.get_node("%Decline")
        if decline.visible and not decline.disabled:
            decline.pressed.emit()
            await process_frame
            continue
        var end_key := InputEventKey.new()
        end_key.keycode = KEY_ENTER
        end_key.pressed = true
        root.push_input(end_key)
        await process_frame
    require(combat.get_node("%Log").text.contains("Kobold 7 -> Dorian Nightwind"),
        "Kobold on the right attacks the hero to its left")
    require(combat.sprite_facing_left(1007), "Kobold faces left toward its attack target")
    await process_frame
    RenderingServer.force_draw(false)
    require(root.get_texture().get_image().save_png(ProjectSettings.globalize_path("res://../../../build/checks/combat-left-facing.png")) == OK,
        "Left-facing attack screenshot saves")
    var output := ProjectSettings.globalize_path("res://../../../build/checks/combat-demo.png")
    require(screenshot.save_png(output) == OK, "Showcase screenshot saves")
    # Use the normal campaign formation to cross two allies via a free target.
    change_scene_to_file("res://scenes/combat_demo.tscn")
    for frame in range(8):
        await process_frame
    combat = current_scene
    await keep_initiative(combat)
    require(combat.selected_character_id() == 3, "Reset demo begins with the Cleric's normal turn")
    var movement_pattern := RegEx.new()
    movement_pattern.compile("Move ([0-9]+) ft")
    var initial_movement := int(movement_pattern.search(combat.get_node("StatusStack/Turn").text).get_string(1))
    combat.get_node("Disengage").pressed.emit()
    combat.get_node("Move").pressed.emit()
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    var transit_scroll: ScrollContainer = combat.get_node("BattlefieldScroll")
    var destination := Vector2(4.5, 5.5) * (canvas.size.x / 12.0)
    transit_scroll.scroll_horizontal = int(destination.x - transit_scroll.size.x / 2)
    transit_scroll.scroll_vertical = int(destination.y - transit_scroll.size.y / 2)
    for frame in range(4):
        await process_frame
    click.position = canvas.get_global_transform_with_canvas() * destination
    root.push_input(click, true)
    require(combat.selected_character_cell() == Vector2i(4, 5),
        "Clicking a free square moves the active character through two allied spaces")
    require(combat.get_node("StatusStack/Turn").text.contains("Move %d ft" % (initial_movement - 15)) and combat.get_node("StatusStack/Turn").text.contains("Action spent"),
        "Transit costs fifteen feet and preserves the spent Disengage action")
    root.push_input(active_key)
    require(combat.selected_character_cell() == Vector2i(4, 5) and combat.get_node("%Log").text.contains("That square is occupied."),
        "A one-square arrow cannot voluntarily end movement on an ally")
    require(combat.get_node("%End").visible and not combat.get_node("%End").disabled,
        "Allied transit keeps the existing End Turn control available")
    check_stats_line_follows(combat)
    await check_cleared_sidebar(combat)
    await check_resize_burst(combat)
    if failed:
        finish(1)
    else:
        print("Combat demo checks passed: ", output)
        finish(0)
