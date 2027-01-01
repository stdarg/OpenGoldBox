extends "save_fixture.gd"
# The Slums' two Goblin Leaders with original combat art and no asset pack
# (#1255): the one with a long bow stands with an arrow nocked, looses it with
# the arrow gone from the bow, and has the original's sword and shield again
# once it draws its sword; the one with a sword never shows a bow. Run by
# tests/goblin_bow.cmake, whose writer names the two parties' saves.
const EXPLORATION_INPUT = preload("exploration_test_input.gd")
const BATTLEFIELD_SCROLL = preload("battlefield_scroll.gd")
const RENDER_ONCE = preload("render_once.gd")
# Pixels of the 24 x 24 icons: the raised sword, the nocked arrow, and the bow
# with nothing beside it, which no other icon of the two rooms has.
const SWORD := Vector2i(3, 5)
const ARROW := Vector2i(15, 11)
const BOW := [Vector2i(20, 7), Vector2i(20, 8), Vector2i(20, 9), Vector2i(20, 13), Vector2i(20, 14), Vector2i(20, 15)]
const STEEL := Color8(85, 255, 255)
const WOOD := Color8(170, 85, 0)
# A hover that said nothing is asked again after this many frames of the fight,
# half a second of it.
const HOVER_RETRY := 30

var fixtures := ""
var capture := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--goblin-fixtures="): fixtures = arg.trim_prefix("--goblin-fixtures=")
        if arg.begins_with("--capture="): capture = arg.trim_prefix("--capture=")
    # The checks read the game's state, never the screen, and drawing each of
    # the thousands of frames of a fight took most of their time.
    RenderingServer.render_loop_enabled = false
    call_deferred("run_checks")

func settle(frames := 5) -> void:
    for frame in range(frames): await process_frame

func press(path: String) -> void:
    var button: Button = current_scene.get_node(path)
    require(not button.disabled, "Disabled control: " + path)
    button.pressed.emit()
    await settle()

func fighting() -> bool:
    return current_scene.has_node("CampaignCombat") and current_scene.get_node("CampaignCombat").is_visible_in_tree()

# Loads the save and steps into the monsters' room.
func enter_room(save: String) -> Control:
    var saves := ProjectSettings.globalize_path("user://saves")
    DirAccess.make_dir_recursive_absolute(saves)
    require(DirAccess.copy_absolute(fixtures.path_join(save + ".ogs"),
        saves.path_join(save.to_utf8_buffer().hex_encode() + ".ogs")) == OK, "Place the save " + save)
    change_scene_to_file("res://scenes/character_creation.tscn")
    await settle(12)
    await press("Party")
    await press("PartyPanel/Load")
    await open_slot(save)
    var town: Control = current_scene.get_node("CampaignTown")
    if not town.visible: await press("PartyPanel/ActionRow2/Explore")
    EXPLORATION_INPUT.tap(root, KEY_UP)
    for wait in range(240):
        if fighting(): return current_scene.get_node("CampaignCombat")
        await settle()
        var go_on: Button = town.get_node("%Continue")
        if go_on.is_visible_in_tree() and not go_on.disabled:
            go_on.pressed.emit()
        elif town.get_node("TourVisuals/FightPrompt").is_visible_in_tree():
            EXPLORATION_INPUT.tap(root, KEY_ENTER)
    require(false, "The monsters of %s fight: %s" % [save, town.get_node("%Dialogue").call("current_passage")])
    return null

func is_bow(point: Vector2i, image: Image) -> bool:
    return image.get_pixelv(point) == WOOD and image.get_pixelv(point + Vector2i.LEFT).a == 0 and \
        image.get_pixelv(point + Vector2i.RIGHT).a == 0

# What a leader's icon, 24 pixels square, shows in its hands.
func pose_of(texture: Texture2D) -> String:
    var image := texture.get_image()
    if image.get_size() != Vector2i(24, 24): return "other"
    for mirrored in [false, true]:
        if mirrored: image.flip_x()
        if BOW.all(is_bow.bind(image)):
            return "bow ready" if image.get_pixelv(ARROW) == STEEL else "bow shot"
        if image.get_pixelv(SWORD) == STEEL: return "sword"
    return "other"

func save_picture(name: String) -> void:
    if capture.is_empty() or FileAccess.file_exists(capture.path_join(name + ".png")): return
    RENDER_ONCE.picture(root).save_png(capture.path_join(name + ".png"))

func leader_name_at(combat: Control, cell: Vector2i, weapon: String) -> String:
    BATTLEFIELD_SCROLL.show_cell(combat, cell)
    await settle(3)
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    var motion := InputEventMouseMotion.new()
    motion.position = canvas.get_global_transform_with_canvas() * (
        (Vector2(cell) + Vector2(0.5, 0.5)) * combat.cell_pixels())
    root.push_input(motion, true)
    var hover: PanelContainer = combat.get_node("HoverInfo")
    var details: String = hover.get_node("Details").text
    if not hover.visible:
        return ""
    var name := details.get_slice("\n", 0)
    var numbered := name.to_lower().trim_prefix("goblin leader ")
    if numbered == name.to_lower():
        return name
    require(numbered.is_valid_int(),
        "The tooltip keeps the number that identifies this leader: " + name)
    var readout := details.to_lower()
    if not readout.contains("\nweapon: ") and weapon == "short sword":
        # An archer's staged art already shows its sword before it readies a weapon.
        return ""
    require(readout.split("\n").has("weapon: " + weapon),
        "The hover for %s shows %s: %s" % [name, weapon, details])
    return name

# Fights on by the computer. Gives every pose the enemies showed, and checks
# each arrow's archer against its pose.
func watch_fight(combat: Control, wanted: Array) -> Dictionary:
    combat.get_node("%QuickAll").pressed.emit()
    var seen := {}
    var bows := {}
    var checked_cells := {}
    var leader_weapons := {}
    var ask_again_at := {}
    for frame in range(6000):
        await process_frame
        if not fighting(): break
        var archers := {}
        for flight in combat.missiles_in_flight(): archers[Vector2i(flight.from)] = true
        for actor in combat.battlefield_visuals()["actors"]:
            if actor.party or not actor.conscious or not actor.has("texture"): continue
            var pose := pose_of(actor.texture)
            seen[pose] = true
            if archers.has(actor.cell) and actor.acting:
                require(pose == "bow shot", "An archer whose arrow flies has loosed it: " + pose)
            var weapon := "long bow" if pose.begins_with("bow") else "short sword" if pose == "sword" else ""
            var check_switch := wanted.has("changed weapon hover") and not seen.has("changed weapon hover")
            var needs_hover := not seen.has(weapon + " hover") or check_switch
            var asked_lately: bool = frame < ask_again_at.get([actor.cell, weapon], 0)
            if not weapon.is_empty() and needs_hover and checked_cells.get(actor.cell) != weapon and not asked_lately:
                # Keep the sampled actor position stable while the camera settles.
                combat.set_process(false)
                var leader := await leader_name_at(combat, actor.cell, weapon)
                combat.set_process(true)
                if leader.is_empty():
                    # An archer's hover names no weapon until it readies one, well into
                    # the fight. Asking in every frame, three frames each time, took
                    # most of the check's time.
                    ask_again_at[[actor.cell, weapon]] = frame + HOVER_RETRY
                else:
                    checked_cells[actor.cell] = weapon
                if leader.to_lower().begins_with("goblin leader "):
                    seen[weapon + " hover"] = true
                    if leader_weapons.get(leader) == "long bow" and weapon == "short sword":
                        seen["changed weapon hover"] = true
                    leader_weapons[leader] = weapon
            if pose.begins_with("bow"):
                bows[actor.cell] = true
                if not capture.is_empty():
                    combat.get_node("CombatLayout").call("center_on", actor.cell, 1.0)
                    await process_frame
                    save_picture(pose.replace(" ", "_"))
            elif pose == "sword" and bows.has(actor.cell):
                seen["sword after bow"] = true
        if wanted.all(func(pose): return seen.has(pose)): break
    return seen

func run_checks() -> void:
    root.size = Vector2i(1600, 1000)
    # Inspect the renderer's textures directly. Screenshots request a draw.
    RenderingServer.render_loop_enabled = false
    var guards := await enter_room("sword_leader")
    var sword_seen := await watch_fight(guards, ["sword", "short sword hover"])
    require(sword_seen.has("sword") and not sword_seen.has("bow ready") and not sword_seen.has("bow shot"),
        "The leader with a sword only ever shows it: " + str(sword_seen.keys()))
    require(sword_seen.has("short sword hover"), "The sword-only leader's hover names its short sword")
    var archers := await enter_room("bow_leaders")
    var wanted := ["sword", "bow ready", "bow shot", "sword after bow", "long bow hover", "changed weapon hover"]
    var bow_seen := await watch_fight(archers, wanted)
    require(bow_seen.has_all(wanted),
        "The leaders with bows ready them, shoot and draw their swords: " + str(bow_seen.keys()))
    print("Goblin bow view passed: each leader shows the weapon it holds.")
    quit(0)
