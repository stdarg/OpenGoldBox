extends "save_fixture.gd"

const EXPLORATION_INPUT = preload("exploration_test_input.gd")

# Original-data integration: OPENGOLD_GAME_DIR must point at the installed game the
# fixture was written for. The fixture is the campaign saved at New Phlan's west
# gate after the four orcs (OPENGOLD_GATE_FIXTURE from opengold_expedition_tests).
# Through the game's own controls this loads it, walks west into the Slums and
# back, checking the district, square and facing after each crossing, and saves.
# opengold_expedition_tests --verify-gate-crossing checks the written save.
const FIXTURE_SLOT = "Gate crossing fixture"
const CROSSED_SLOT = "Gate crossing returned"
var fixture := ""
var output := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--gate-fixture="): fixture = arg.trim_prefix("--gate-fixture=")
        if arg.begins_with("--gate-output="): output = arg.trim_prefix("--gate-output=")
    call_deferred("run_checks")

func slot_path(slot: String) -> String:
    return ProjectSettings.globalize_path("user://saves/" + slot.to_utf8_buffer().hex_encode() + ".ogs")

func settle() -> void:
    for frame in range(5): await process_frame

func press(path: String) -> void:
    var b: Button = current_scene.get_node(path)
    require(not b.disabled, "Disabled control: " + path)
    if b.is_visible_in_tree():
        b.pressed.emit()
    else:
        require(EXPLORATION_INPUT.move(root, b.name), "Unavailable control: " + path)
    await settle()

func town() -> Control:
    return current_scene.get_node("CampaignTown")

func label(name: String) -> String:
    return town().get_node("%" + name).text

func save_as(slot: String, copy: String) -> void:
    await press("CampaignTown/%Menu"); await press("GameMenu/Menu/Save")
    var saves: Window = current_scene.get_node("SaveSlots")
    require(saves.visible, "Save game opens the save slots")
    saves.get_node("Name").text = slot
    await press("SaveSlots/Action")
    require(not saves.visible, "The campaign is saved: " + slot)
    var bytes := FileAccess.get_file_as_bytes(slot_path(slot))
    require(not bytes.is_empty(), "The save file exists: " + slot)
    var f := FileAccess.open(output.path_join(copy), FileAccess.WRITE); f.store_buffer(bytes); f.close()

func face(direction: String) -> void:
    for turn in range(4):
        if label("Coordinates").ends_with(direction): return
        await press("CampaignTown/%Right")
    require(false, "The party faces " + direction)

# Steps forward and continues through any message the step shows. True once
# the party may move again; false when a wandering fight starts instead. While
# the step's script still runs, Continue and the movement buttons are both
# disabled, so a disabled Continue alone does not mean the messages have ended.
# The script runs on the game's clock, which --fixed-fps moves on a sixtieth of
# a second each frame: a minute of it, on any machine.
func step_forward() -> bool:
    await press("CampaignTown/%Forward")
    var give_up := Engine.get_process_frames() + 60 * 60
    while Engine.get_process_frames() < give_up:
        if in_combat(): return false
        if not town().get_node("%Forward").disabled: return true
        if town().get_node("%Continue").disabled:
            await process_frame
        else:
            await press("CampaignTown/%Continue")
    require(false, "The step's messages end")
    return false

func check_turn_around() -> void:
    var back: Button = town().get_node("%TurnAround")
    require(back.is_visible_in_tree() and not back.disabled, "The town offers Turn Around on screen")
    back.pressed.emit()
    await settle()
    require_at("New Phlan", "0, 4", "West")
    EXPLORATION_INPUT.tap(root, KEY_DOWN)
    await settle()
    require_at("New Phlan", "0, 4", "East")

func in_combat() -> bool:
    return current_scene.has_node("CampaignCombat") and current_scene.get_node("CampaignCombat").is_visible_in_tree()

func explore_fixture() -> void:
    change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
    await press("Party")
    await press("PartyPanel/Load"); await open_slot(FIXTURE_SLOT)
    await press("PartyPanel/ActionRow2/Explore")
    require(town().visible, "Explore shows the saved town")
    require_at("New Phlan", "0, 4", "East")

func require_at(district: String, coordinates: String, direction: String) -> void:
    if town().get_node("%Speaker").is_visible_in_tree():
        require(label("Speaker") != district, "The dialogue does not repeat the current district")
    require(label("Coordinates").begins_with(district + " " + coordinates + " " + direction),
        "The party stands at (" + coordinates + "): " + label("Coordinates"))

func run_checks() -> void:
    require(not fixture.is_empty() and not output.is_empty(), "--gate-fixture and --gate-output required")
    DirAccess.make_dir_recursive_absolute(output)
    for slot in [FIXTURE_SLOT, CROSSED_SLOT]:
        var path := slot_path(slot)
        DirAccess.make_dir_recursive_absolute(path.get_base_dir())
        for suffix in ["", ".bak"]:
            originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
            if FileAccess.file_exists(path + suffix): DirAccess.remove_absolute(path + suffix)
    var f := FileAccess.open(slot_path(FIXTURE_SLOT), FileAccess.WRITE); f.store_buffer(FileAccess.get_file_as_bytes(fixture)); f.close()
    root.gui_embed_subwindows = true
    TranslationServer.set_locale("en")
    # Entering the Slums may meet wandering monsters. That fight is not what
    # this check is about, so it loads the fixture again, with new dice.
    var crossed := false
    for attempt in range(8):
        await explore_fixture()
        if attempt == 0: await check_turn_around()
        await face("West")
        crossed = await step_forward()
        if crossed: break
        print("Wandering monsters met the party in the Slums; loading the fixture again")
    require(crossed, "The party enters the Slums without a wandering fight")
    require_at("Slums", "15, 4", "West")
    require(not town().get_node("%MapTitle").visible, "The Slums map shares the main location heading")

    # No fight can start on the way back, so it needs no second try: a turn runs
    # no script, the Slums' step off the map goes straight to New Phlan's script,
    # and the gate's square there only has the City Watch eye the party.
    await face("East")
    require(await step_forward(), "The party walks back to New Phlan")
    require_at("New Phlan", "0, 4", "East")
    require(not town().get_node("%MapTitle").visible, "The town map shares the main location heading")
    await save_as(CROSSED_SLOT, "crossed.ogs")
    restore_files()
    print("Area crossing route passed")
    quit(0)
