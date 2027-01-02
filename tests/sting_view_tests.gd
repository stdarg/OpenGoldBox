extends "save_fixture.gd"

# Pool of Radiance's STING commands in the game (docs/EASTER_EGGS.md): the
# check runs once launched with --sting and once without, and the screens
# must read the launch alone. With it, J at a training hall's menu answers
# "I Understand, master..." and trains a member who has neither the gold nor
# the experience, and Alt+X on a member's turn wins the fight. Without it,
# both keys do nothing. The hall is reached by loading a save (the original
# rules' new fighters at the Fighters' hall door, OPENGOLD_ORIGINAL_HALL_FIXTURE
# from opengold_expedition_tests); the fight is an original-rules fight saved
# on a member's turn (move.save from opengold_original_combat_tests).
# Run with --hall-fixture=<original-hall.ogs> --combat-fixture=<move.save>.
const SLOT = "STING hall fixture"
var hall_fixture := ""
var combat_fixture := ""
var sting := false

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--hall-fixture="): hall_fixture = arg.trim_prefix("--hall-fixture=")
        if arg.begins_with("--combat-fixture="): combat_fixture = arg.trim_prefix("--combat-fixture=")
        if arg == "--sting": sting = true
    call_deferred("run_checks")

func settle(frames := 5) -> void:
    for frame in range(frames): await process_frame

func press_key(keycode: Key, alt := false) -> void:
    var focus := root.gui_get_focus_owner()
    if focus: focus.release_focus()
    for down in [true, false]:
        var key := InputEventKey.new()
        key.keycode = keycode
        key.alt_pressed = alt
        key.pressed = down
        root.push_input(key)
    await settle(20)

func press(path: String) -> void:
    var b: Button = current_scene.get_node(path)
    require(not b.disabled, "Disabled control: " + path)
    b.pressed.emit(); await settle()

func town() -> Control:
    return current_scene.get_node("CampaignTown")

func dialogue() -> String:
    return str(town().get_node("%Dialogue").call("current_passage"))

func choices() -> ItemList:
    return town().get_node("%Choices")

func choice_index(text: String) -> int:
    for i in range(choices().item_count):
        if choices().get_item_text(i) == text: return i
    return -1

func choose(text: String) -> void:
    var index := choice_index(text)
    require(index >= 0, "Choice listed: " + text + " in " + str(range(choices().item_count).map(func(i): return choices().get_item_text(i))))
    choices().select(index)
    await press("CampaignTown/%Continue")
    await settle(20)

# Step through the door and answer the hall's YES: it lists no one yet.
func enter_hall() -> void:
    await press("CampaignTown/%Forward")
    for prompt in range(40):
        if choice_index("YES") >= 0: break
        if town().get_node("%Continue").disabled:
            await settle(10)
            continue
        await press("CampaignTown/%Continue")
    await choose("YES")
    require(choice_index("Arden") < 0 and dialogue().contains("No one in the party can train here now."),
        "The hall lists no fighter without the gold and the experience: " + dialogue())

func check_hall() -> void:
    var path := ProjectSettings.globalize_path("user://saves/" + SLOT.to_utf8_buffer().hex_encode() + ".ogs")
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    for suffix in ["", ".bak"]:
        originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
    var f := FileAccess.open(path, FileAccess.WRITE)
    f.store_buffer(FileAccess.get_file_as_bytes(hall_fixture)); f.close()
    change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
    await press("Party")
    await load_fixture_slot(SLOT)
    await press("PartyPanel/ActionRow2/Explore")
    await enter_hall()
    await press_key(KEY_J)
    require(dialogue().contains("I Understand, master...") == sting,
            "J at the hall answers only under --sting: " + dialogue())
    require((choice_index("Arden") >= 0) == sting,
            "The hall lists a new fighter only under --sting: " + dialogue())
    if sting:
        await choose("Arden")
        require(dialogue().contains("a level 2 Fighter"),
            "Under --sting the hall trains a new fighter: " + dialogue())
        await choose("Train")
        require(dialogue().contains("has trained"), "Under --sting the fighter trains: " + dialogue())
    await press("CampaignTown/%LeaveTemple")
    await choose("NO")

func check_combat() -> void:
    change_scene_to_file("res://scenes/combat_demo.tscn"); await settle()
    var combat := current_scene
    combat.set_process(false)
    require(combat.load_original_check(combat_fixture, 0), "The member's turn loads")
    await settle()
    require(not combat.enemy_cells().is_empty(), "Enemies stand before Alt+X")
    await press_key(KEY_X, true)
    var log_text: String = combat.get_node("%Log").get_parsed_text()
    require(log_text.contains("The Gods intervene!") == sting,
            "Alt+X says the Gods intervene only under --sting")
    require(combat.enemy_cells().is_empty() == sting, "Alt+X kills the enemies only under --sting")

func run_checks() -> void:
    require(not hall_fixture.is_empty() and not combat_fixture.is_empty(),
            "--hall-fixture and --combat-fixture required")
    root.gui_embed_subwindows = true
    TranslationServer.set_locale("en")
    await check_hall()
    await check_combat()
    restore_files()
    print("STING checks passed: " + ("on" if sting else "off"))
    quit(0)
