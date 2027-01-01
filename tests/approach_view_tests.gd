extends "save_fixture.gd"

# Original-data integration: OPENGOLD_GAME_DIR must point at the installed game
# the fixture was written for. The fixture (goblins.ogs from
# OPENGOLD_SLUMS_FIXTURES in opengold_expedition_tests) is the party on a Slums
# street, one step from angry goblins two squares away. They walk up through
# all three distance frames while the menu waits, and its choices still act on
# the distance the rules keep.
const EXPLORATION_INPUT = preload("exploration_test_input.gd")
const SLOT := "Approach fixture"
const SCRIPTED_ORCS := "Orcs in the locked room"
const TROLLS := "Trolls with one square ahead"
const CHOICES := ["Fight", "Wait", "Flee", "Advance"]
var fixture := ""


func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--slums-fixture="):
            fixture = arg.trim_prefix("--slums-fixture=")
    # The checks read the view's state, never the screen, and drawing every
    # frame took most of their time where the display is drawn in software.
    RenderingServer.render_loop_enabled = false
    call_deferred("run_checks")


func settle(frames := 5) -> void:
    for frame in range(frames):
        await process_frame


func press(path: String) -> void:
    var button: Button = current_scene.get_node(path)
    require(not button.disabled, "Disabled control: " + path)
    button.pressed.emit()
    await settle()


func town() -> Control:
    return current_scene.get_node("CampaignTown")


func choices() -> Array:
    var list: ItemList = town().get_node("%Choices")
    return range(list.item_count).map(func(row: int) -> String: return list.get_item_text(row))


# Loads the save and steps forward to the goblins. On Easy a load keeps the
# save's dice, so every run meets the same ones.
func load_encounter_slot(slot: String) -> void:
    change_scene_to_file("res://scenes/character_creation.tscn")
    await settle(12)
    await press("Party")
    await press("PartyPanel/Load")
    await open_slot(slot)
    if not town().visible:
        await press("PartyPanel/ActionRow2/Explore")

func step_into_encounter(slot: String) -> void:
    await load_encounter_slot(slot)
    EXPLORATION_INPUT.tap(root, KEY_UP)


func meet_goblins() -> void:
    await step_into_encounter(SLOT)
    var give_up := Engine.get_process_frames() + 1200
    while choices() != CHOICES and Engine.get_process_frames() < give_up:
        await process_frame
    require(choices() == CHOICES, "The goblins' meeting offers its choices: %s" % [choices()])


# Each stage's distance frame and its place in the 88-pixel view, in order.
func watch_approach() -> Array:
    var stages := []
    var give_up := Engine.get_process_frames() + 360
    while Engine.get_process_frames() < give_up:
        var visuals: Dictionary = town().tour_visuals()
        require(visuals.has("sprite") and not visuals.has("picture"), "The goblins stand in the 3D view")
        if stages.is_empty() or stages[-1]["frame"] != visuals["sprite_frame"]:
            stages.append({"frame": visuals["sprite_frame"], "place": visuals["sprite_rect"],
                "at": Engine.get_process_frames()})
        await process_frame
    return stages


func check_approach() -> void:
    var stages := await watch_approach()
    require(stages.map(func(stage: Dictionary) -> int: return stage["frame"]) == [2, 1, 0],
        "The goblins come through every distance and stop before the party: %s" % [stages])
    for near in [1, 2]:
        var before: Rect2 = stages[near - 1]["place"]
        var after: Rect2 = stages[near]["place"]
        require(after.size.y > before.size.y and after.end.y > before.end.y,
            "Each stage is larger and stands lower: %s after %s" % [after, before])
        var frames: int = stages[near]["at"] - stages[near - 1]["at"]
        require(frames >= 28 and frames <= 32, "Far and middle each hold for 500 ms: %d frames" % frames)
    require((stages[2]["place"] as Rect2).end.y == 88, "The nearest stands at the view's foot")
    require((stages[0]["place"] as Rect2).end.y < 66, "The farthest stands up toward the vanishing point")
    require(choices() == CHOICES, "The choices stay as they were: %s" % [choices()])

func enter_key(pressed: bool, echo := false) -> void:
    var event := InputEventKey.new()
    event.keycode = KEY_ENTER
    event.physical_keycode = KEY_ENTER
    event.pressed = pressed
    event.echo = echo
    root.push_input(event, true)

func click_close_up(pressed: bool) -> void:
    var event := InputEventMouseButton.new()
    event.button_index = MOUSE_BUTTON_LEFT
    event.pressed = pressed
    event.position = town().get_node("TourVisuals").get_global_rect().get_center()
    root.push_input(event, true)


func check_fight_close_up() -> void:
    town().get_node("%Choices").select(CHOICES.find("Fight"))
    enter_key(true)
    await settle()
    var prompt: Control = town().get_node("TourVisuals/FightPrompt")
    require(prompt.is_visible_in_tree() and prompt.get_node("Text").text == "Click or press any key to continue",
        "Return at the near sprite opens the separate close-up and shows the key prompt")
    var pictures := {}
    for frame in range(240):
        enter_key(true, true)
        await process_frame
        require(EXPLORATION_INPUT.close_up_waits(town()) and not current_scene.has_node("CampaignCombat"),
            "Holding the first key and waiting past the former timeout keeps the close-up open")
        var picture: Texture2D = town().tour_visuals().get("picture")
        require(picture != null, "The close-up still draws the goblin")
        if picture: pictures[picture.get_instance_id()] = true
    require(pictures.size() == 2, "The original goblin close-up alternates its two frames")
    enter_key(false)
    EXPLORATION_INPUT.tap(root, KEY_ESCAPE)
    await settle()
    require(current_scene.has_node("CampaignCombat") and not current_scene.get_node("GameMenu").visible,
        "A fresh key opens combat without becoming a combat command")


func choose(label: String) -> void:
    town().get_node("%Choices").select(CHOICES.find(label))
    await press("CampaignTown/%Continue")


# Advance still takes one step of the two the rules keep; a second brings the
# goblins face to face, where Parley replaces it. They do not walk up again.
func check_advance() -> void:
    await choose("Advance")
    require(choices() == CHOICES and town().tour_visuals()["sprite_frame"] == 0,
        "One step on, the goblins still stand before the party: %s" % [choices()])
    await choose("Advance")
    require(choices().back() == "Parley", "Two steps on, the party may parley: %s" % [choices()])


func write_slot(slot: String, source: String) -> void:
    require(FileAccess.file_exists(source), "Missing encounter fixture: " + source)
    var path := ProjectSettings.globalize_path("user://saves/" + slot.to_utf8_buffer().hex_encode() + ".ogs")
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    originals[path] = FileAccess.get_file_as_bytes(path) if FileAccess.file_exists(path) else null
    var file := FileAccess.open(path, FileAccess.WRITE)
    file.store_buffer(FileAccess.get_file_as_bytes(source))
    file.close()


func check_surprise() -> void:
    await step_into_encounter("Surprised by orcs")
    var stages := []
    var surprise_readable := false
    var held_during_approach := false
    var until := Engine.get_process_frames() + 220
    while not EXPLORATION_INPUT.close_up_waits(town()) and Engine.get_process_frames() < until:
        var visuals: Dictionary = town().tour_visuals()
        if visuals.has("sprite") and (stages.is_empty() or stages[-1].frame != visuals.sprite_frame):
            stages.append({"frame": visuals.sprite_frame, "bounds": visuals.sprite_rect,
                "art": visuals.sprite.get_instance_id(), "at": Engine.get_process_frames()})
        if stages.size() > 1 and not held_during_approach:
            enter_key(true)
            held_during_approach = true
        var dialogue: RichTextLabel = town().get_node("%Dialogue")
        if "SURPRISED BY" in dialogue.get_parsed_text().to_upper() and "ORC" in dialogue.get_parsed_text().to_upper():
            surprise_readable = true
            require(not town().get_node("%Continue").is_visible_in_tree(), "Surprise has no Continue gate")
        require(not current_scene.has_node("CampaignCombat"), "Combat waits for the close-up key")
        await process_frame
    require(surprise_readable and EXPLORATION_INPUT.close_up_waits(town()),
        "The orc surprise text is visible during the approach and the close-up opens automatically")
    require(stages.map(func(stage: Dictionary) -> int: return stage.frame) == [2, 1, 0],
        "A surprise shows the real far, middle, and near orc art: %s" % [stages])
    for stage in range(3):
        var elapsed: int = (stages[stage + 1].at if stage < 2 else Engine.get_process_frames()) - stages[stage].at
        var expected := 30 if stage < 2 else 60
        require(absi(elapsed - expected) <= 2, "Orc stage %d holds for %d frames (got %d)" % [stage, expected, elapsed])
        if stage:
            require(stages[stage].art != stages[stage - 1].art and
                stages[stage].bounds.size.y > stages[stage - 1].bounds.size.y,
                "Each successive orc is distinct and larger")
    var pictures := {}
    for frame in range(180):
        enter_key(true, true)
        await process_frame
        require(EXPLORATION_INPUT.close_up_waits(town()) and not current_scene.has_node("CampaignCombat"),
            "The close-up stays open until a fresh key")
        var picture: Texture2D = town().tour_visuals().get("picture")
        require(picture != null, "The surprised orc has a close-up frame")
        pictures[picture.get_instance_id()] = true
    require(pictures.size() == 2, "The orc close-up cycles through both frames")
    enter_key(false)
    EXPLORATION_INPUT.tap(root, KEY_ENTER)
    await settle()
    require(current_scene.has_node("CampaignCombat"), "One fresh key starts the surprised orc battle")

func check_scripted_orcs() -> void:
    await load_encounter_slot(SCRIPTED_ORCS)
    require(town().tour_visuals().get("pose") == Vector2i(3, 4) and
        town().tour_visuals().get("facing") == 0, "Start outside the locked Slums room, facing north")
    await press("CampaignTown/%Forward")
    var rows: ItemList = town().get_node("%Choices")
    var bash := choices().find("Bash")
    require(bash >= 0, "The locked door to Slums (3, 3) offers Bash")
    rows.select(bash)
    rows.item_selected.emit(bash)
    var advance: Button = town().get_node("%Continue")
    advance.pressed.emit()
    var intro_deadline := Engine.get_process_frames() + 60
    while choices() != ["PRESS <RETURN> OR BUTTON TO CONTINUE"] and Engine.get_process_frames() < intro_deadline:
        await process_frame
    require("HOW DARE YOU BREAK INTO OUR HOME" in town().get_node("%Dialogue").get_parsed_text() and
        advance.is_visible_in_tree() and not advance.disabled, "The scripted orc greets the party in the room")
    advance.pressed.emit()
    var frames: Array[int] = []
    var first_frame := -1
    var deadline := Engine.get_process_frames() + 220
    while not EXPLORATION_INPUT.close_up_waits(town()) and Engine.get_process_frames() < deadline:
        var view: Dictionary = town().tour_visuals()
        if view.has("sprite"):
            require(view.get("pose") == Vector2i(3, 3) and view.get("facing") == 0,
                "The scripted orcs are inside Slums (3, 3), with the party facing the wall")
            if first_frame < 0:
                first_frame = Engine.get_process_frames()
                click_close_up(true)
            if frames.is_empty() or frames.back() != view.sprite_frame:
                frames.append(view.sprite_frame)
        require(not current_scene.has_node("CampaignCombat"), "Combat waits for the scripted orc close-up")
        await process_frame
    require(frames == [0], "The wall immediately ahead allows only the near orc sprite: %s" % [frames])
    var elapsed := Engine.get_process_frames() - first_frame
    require(absi(elapsed - 120) <= 2 and EXPLORATION_INPUT.close_up_waits(town()),
        "The near orc holds for two seconds and the close-up starts automatically: %d frames" % elapsed)
    var pictures := {}
    for frame in range(120):
        await process_frame
        var view: Dictionary = town().tour_visuals()
        require(view.get("fight_waits") and view.has("picture") and not current_scene.has_node("CampaignCombat"),
            "The held input leaves the scripted orc close-up open")
        pictures[view.picture.get_instance_id()] = true
    require(pictures.size() == 2, "The scripted orc close-up still uses both frames")
    click_close_up(false)
    require(EXPLORATION_INPUT.close_up_waits(town()), "Releasing the approach click keeps the close-up open")
    click_close_up(true)
    click_close_up(false)
    await settle()
    require(current_scene.has_node("CampaignCombat"), "One fresh click starts the scripted orc battle")

func check_one_square_ahead() -> void:
    await step_into_encounter(TROLLS)
    var stages := []
    var advance: Button = town().get_node("%Continue")
    var deadline := Engine.get_process_frames() + 240
    while not EXPLORATION_INPUT.close_up_waits(town()) and Engine.get_process_frames() < deadline:
        if advance.is_visible_in_tree() and not advance.disabled:
            advance.pressed.emit()
        var view: Dictionary = town().tour_visuals()
        if view.has("sprite") and advance.disabled:
            require(view.get("pose") == Vector2i(0, 14) and view.get("facing") == 0,
                "The party faces north into the two-square-deep trolls' room")
            if stages.is_empty() or stages.back().frame != view.sprite_frame:
                stages.append({"frame": view.sprite_frame, "at": Engine.get_process_frames()})
        await process_frame
    require(stages.map(func(stage: Dictionary) -> int: return stage.frame) == [1, 0],
        "One clear square gives the trolls a middle and near approach: %s" % [stages])
    require(EXPLORATION_INPUT.close_up_waits(town()) and absi(stages[1].at - stages[0].at - 60) <= 2
        and absi(Engine.get_process_frames() - stages[1].at - 60) <= 2,
        "The middle and near stages hold for one second each before the close-up")


func run_checks() -> void:
    require(not fixture.is_empty(), "--slums-fixture required")
    var settings := ConfigFile.new()
    settings.set_value("game", "difficulty", "easy")
    settings.set_value("art", "walls", "original")
    require(settings.save(OS.get_environment("OPENGOLD_SETTINGS_FILE")) == OK, "The check has its own settings")
    write_slot(SLOT, fixture)
    write_slot("Surprised by orcs", fixture.get_base_dir().path_join("orc-surprise.ogs"))
    write_slot(SCRIPTED_ORCS, fixture.get_base_dir().get_base_dir().path_join("slums-take-all.ogs"))
    write_slot(TROLLS, fixture.get_base_dir().path_join("trolls.ogs"))
    root.gui_embed_subwindows = true
    await check_scripted_orcs()
    await check_one_square_ahead()
    await meet_goblins()
    EXPLORATION_INPUT.tap(root, KEY_ENTER)
    require(choices() == CHOICES and not EXPLORATION_INPUT.close_up_waits(town()),
        "Return cannot skip the distant approach frames")
    await check_approach()
    await check_fight_close_up()
    await meet_goblins()
    var frames := 0
    while town().get_node("%Continue").disabled and frames < 180:
        frames += 1
        await process_frame
    await check_advance()
    await check_surprise()
    restore_files()
    print("Approach checks passed")
    quit(0)
