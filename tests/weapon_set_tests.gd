extends "save_fixture.gd"

# Original-data integration: OPENGOLD_GAME_DIR must point at the installed game the
# fixture was written for. The fixture is the party east of the Slums' four
# orcs (orcs.ogs from OPENGOLD_SLUMS_FIXTURES in opengold_expedition_tests). An
# orc carries a sword and shield and a bow, each with its own new art (#274): it
# stands in its staged set and holds the set it attacks with, its bow to shoot.
const EXPLORATION_INPUT = preload("exploration_test_input.gd")
const BATTLEFIELD_SCROLL = preload("battlefield_scroll.gd")
const SLOT = "Weapon set fixture"
# In the order the Options screen lists them.
const DIFFICULTIES := ["easy", "normal", "hard"]
var fixture := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--slums-fixture="): fixture = arg.trim_prefix("--slums-fixture=")
    call_deferred("run_checks")

func slot_path(slot: String) -> String:
    return ProjectSettings.globalize_path("user://saves/" + slot.to_utf8_buffer().hex_encode() + ".ogs")

func settle(frames := 5) -> void:
    for frame in range(frames): await process_frame

func press(path: String) -> void:
    var b: Button = current_scene.get_node(path)
    require(not b.disabled, "Disabled control: " + path)
    b.pressed.emit(); await settle()

func town() -> Control:
    return current_scene.get_node("CampaignTown")

func in_combat() -> bool:
    return current_scene.has_node("CampaignCombat") and current_scene.get_node("CampaignCombat").is_visible_in_tree()

# Steps into the orcs and fights them.
func start_the_fight() -> void:
    for step in range(3):
        if town().get_node("%Forward").disabled: break
        await press("CampaignTown/%Forward")
        if not (town().get_node("%Continue") as Button).disabled or in_combat(): break
    # The town's script runs on the game's clock, which --fixed-fps moves on a
    # sixtieth of a second each frame: thirty seconds of it, on any machine.
    var give_up := Engine.get_process_frames() + 30 * 60
    while Engine.get_process_frames() < give_up:
        if in_combat():
            # An orc that goes first acts as time passes: hold the fight until
            # check_weapon_sets has seen the starting sets.
            current_scene.get_node("CampaignCombat").set_process(false)
            return
        var choices: ItemList = town().get_node("%Choices")
        for i in range(choices.item_count):
            if choices.get_item_text(i).to_upper() in ["FIGHT", "BASH"]: choices.select(i)
        var continue_button: Button = town().get_node("%Continue")
        if EXPLORATION_INPUT.end_close_up(root, town()): await process_frame
        elif continue_button.disabled: await process_frame
        else:
            continue_button.pressed.emit()
            for frame in range(20):
                if in_combat(): break
                await process_frame
    require(in_combat(), "The orcs' fight starts")

# A shot flies from the shooter: to its target on a hit, past it on a miss.
var hit_seen := false
var miss_seen := false
var missile_drawn := false

# True when a missile's art is on the rendered screen where it should be.
func shown_on_screen(combat: Control, missile: Dictionary, screen: Image) -> bool:
    var visuals: Dictionary = combat.battlefield_visuals()
    var size: float = combat.get_node("CombatLayout").base_tile * visuals["zoom"]
    # The window's stretch takes the canvas to the screen's pixels: a window
    # smaller than 1920 x 1080, as on a narrower screen, draws the canvas scaled.
    # The final transform also steps over the bars that a window of another
    # shape draws around the canvas, and the rendered image has none.
    var stretch: Transform2D = root.get_stretch_transform()
    var to_screen: Transform2D = stretch * combat.get_node("BattlefieldScroll/Canvas").get_global_transform_with_canvas()
    var visible_area: Rect2 = stretch * combat.get_node("BattlefieldScroll").get_global_rect()
    var art: Image = missile["texture"].get_image()
    var opaque := 0
    var matching := 0
    for y in range(art.get_height()):
        for x in range(art.get_width()):
            var texel := art.get_pixel(x, y)
            if texel.a < 1.0: continue
            var within := Vector2(x + 0.5, y + 0.5) / Vector2(art.get_size())
            var at: Vector2 = to_screen * ((missile["center"] - Vector2.ONE * 0.5 + within) * size)
            if not visible_area.has_point(at): return false
            opaque += 1
            var drawn := screen.get_pixelv(Vector2i(at))
            if absf(drawn.r - texel.r) + absf(drawn.g - texel.g) + absf(drawn.b - texel.b) < 0.1: matching += 1
    return opaque > 0 and matching >= opaque * 0.8

func check_missiles(combat: Control) -> void:
    if not missile_drawn and not combat.missiles_in_flight().is_empty():
        var middle: Vector2 = combat.battlefield_visuals()["missiles"][0]["center"] - Vector2.ONE * 0.5
        BATTLEFIELD_SCROLL.show_cell(combat, middle)
        await process_frame
        if combat.missiles_in_flight().is_empty(): return
        RenderingServer.force_draw(false)
        var screen := root.get_texture().get_image()
        for missile in combat.battlefield_visuals()["missiles"]:
            missile_drawn = missile_drawn or shown_on_screen(combat, missile, screen)
    for flight in combat.missiles_in_flight():
        require(combat.weapon_sets_shown().get(flight["actor"]) == "ranged", "The shooter shows its bow at every shot: " + str(flight))
        require(flight["missile"] == "arrow", "An orc shoots an arrow from its bow: " + str(flight))
        require(flight["texture"] is Texture2D, "The arrow has its art")
        var to_target: Vector2 = flight["target"] - flight["from"]
        var flown: Vector2 = flight["to"] - flight["from"]
        if flight["to"] == flight["target"]: hit_seen = true
        else:
            miss_seen = true
            require(flown.length() > to_target.length() and flown.normalized().dot(to_target.normalized()) > 0.999, "A miss sails on past its target: " + str(flight))

func enemy_sets(combat: Control) -> Dictionary:
    var sets := {}
    var shown: Dictionary = combat.weapon_sets_shown()
    for id in shown:
        if id >= 1000: sets[id] = shown[id]
    return sets

# Ends the party's turns until an orc has shot, checking the set each
# enemy shows along the way, and has both hit and missed with its arrows. False
# when the party falls first or the fight runs too long, never past run_give_up.
func check_weapon_sets(run_give_up: int) -> bool:
    var combat: Control = current_scene.get_node("CampaignCombat")
    var sets := enemy_sets(combat)
    require(not sets.is_empty() and sets.values().all(func(s): return s == "staged"), "Every orc stands in its staged set before it attacks: " + str(sets))
    combat.set_process(true)
    # Ninety seconds of the game's clock, as in the wait for the fight.
    var give_up := mini(Engine.get_process_frames() + 90 * 60, run_give_up)
    while Engine.get_process_frames() < give_up:
        await settle(2)
        sets = enemy_sets(combat)
        await check_missiles(combat)
        if sets.values().has("ranged") and hit_seen and miss_seen and missile_drawn: return true
        if combat.get_node("StatusStack/Turn").text.contains(tr("Party incapacitated / defeat")): return false
        for name in ["%Decline", "%End"]:
            var b: Button = combat.get_node(name)
            if b.is_visible_in_tree() and not b.disabled:
                b.pressed.emit(); break
    print("The fight ran too long: ", sets)
    return false

# Sets the difficulty the next load plays at, in the check's own settings.cfg.
func set_difficulty(settings_path: String, difficulty: String) -> void:
    var settings := ConfigFile.new()
    if FileAccess.file_exists(settings_path):
        require(settings.load(settings_path) == OK, "Cannot read the settings")
    settings.set_value("game", "difficulty", difficulty)
    require(settings.save(settings_path) == OK, "Cannot set the difficulty")

# The Options screen shows the difficulty the game itself read.
func require_difficulty(difficulty: String) -> void:
    await press("CampaignTown/%Menu")
    await press("GameMenu/Menu/Options")
    var choice: OptionButton = current_scene.get_node("GameMenu/Options/Gameplay/Scroll/Page/Choices/Difficulty")
    require(choice.selected == DIFFICULTIES.find(difficulty), "The game plays on %s: %s" % [difficulty, choice.text])
    await press("GameMenu/Options/Close")
    await press("GameMenu/Menu/Resume")

func run_checks() -> void:
    require(not fixture.is_empty(), "--slums-fixture required")
    # Above Easy a load rolls new dice unless this keeps the saved ones, and
    # then a fight's luck could down the party before an orc had hit and missed.
    require(OS.get_cmdline_user_args().has("--fixed-seed"), "--fixed-seed required")
    var path := slot_path(SLOT)
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    for suffix in ["", ".bak"]:
        originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
    var f := FileAccess.open(path, FileAccess.WRITE); f.store_buffer(FileAccess.get_file_as_bytes(fixture)); f.close()
    root.gui_embed_subwindows = true
    TranslationServer.set_locale("en")
    # Drawing a frame takes far longer than playing it, and only the look for
    # the arrow needs one, which it draws itself (check_missiles).
    RenderingServer.render_loop_enabled = false
    var settings_path := OS.get_environment("OPENGOLD_SETTINGS_FILE")
    require(not settings_path.is_empty(), "OPENGOLD_SETTINGS_FILE required")
    originals[settings_path] = FileAccess.get_file_as_bytes(settings_path) if FileAccess.file_exists(settings_path) else null
    # All the fights together get 150 seconds of the game's clock, so a failure
    # is reported before TEST_TIMEOUT.
    var run_give_up := Engine.get_process_frames() + 150 * 60
    for difficulty in DIFFICULTIES:
        set_difficulty(settings_path, difficulty)
        hit_seen = false
        miss_seen = false
        missile_drawn = false
        change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
        await press("Party")
        await press("PartyPanel/Load"); await open_slot(SLOT)
        if not town().visible: await press("PartyPanel/ActionRow2/Explore")
        await require_difficulty(difficulty)
        await start_the_fight()
        require(await check_weapon_sets(run_give_up), "An orc holds its bow, hits and misses, and its arrow reaches the screen, on %s: hit %s, missed %s, drawn %s" % [difficulty, hit_seen, miss_seen, missile_drawn])
    RenderingServer.render_loop_enabled = true
    restore_files()
    print("Weapon set checks passed")
    quit(0)
