extends SceneTree
# Delayed spells of the original rules on the combat screen (#1251): their
# target is chosen as they begin, others act, and they go off by themselves
# with their result, look and sound. The fights are original_combat_tests's.
# Run with --original-fixtures=<folder of planned_fireball.save>; --sounds
# also listens, where a game's own sounds are found.
const TURN_BUTTONS := ["%Guard", "%Delay", "%End", "%Quick"]

var fixtures := ""
var listens := false
# The spells seen on screen and whether each was heard, in the order they went off.
var seen: PackedStringArray = []
var heard := false

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--original-fixtures="): fixtures = arg.trim_prefix("--original-fixtures=")
        if arg == "--sounds": listens = true
    call_deferred("run_checks")

func require(condition: bool, message: String) -> void:
    if not condition:
        push_error(message)
        quit(1)
        assert(condition, message)

func settle(frames := 4) -> void:
    for frame in range(frames): await process_frame

func log_text() -> String:
    return current_scene.get_node("%Log").get_parsed_text()

func heading() -> String:
    return current_scene.get_node("%LogHeader").text

func round_shown() -> String:
    return heading().get_slice("Round ", 1).get_slice(" /", 0)

func ordinary_turn() -> bool:
    return TURN_BUTTONS.any(func(button): return current_scene.get_node(button).visible)

func click_square(cell: Vector2i, button := MOUSE_BUTTON_LEFT) -> void:
    var combat := current_scene
    combat.get_node("CombatLayout").call("center_on", cell, combat.battlefield_visuals()["zoom"])
    await settle()
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    for down in [true, false]:
        var click := InputEventMouseButton.new()
        click.button_index = button
        click.pressed = down
        click.position = canvas.get_global_transform_with_canvas() * (
            (Vector2(cell) + Vector2(0.5, 0.5)) * combat.cell_pixels())
        root.push_input(click, true)
    await settle()

func choose_spell(spell: String) -> void:
    current_scene.get_node("%Cast").pressed.emit()
    var choices: ItemList = current_scene.get_node("CombatChoices").get_node("%Choices")
    for index in range(choices.item_count):
        if choices.get_item_text(index) == spell:
            choices.select(index)
            choices.item_activated.emit(index)
            await settle()
            return
    require(false, spell + " is in the Cast dialog")

func load_turn(fixture: String, caster: String) -> void:
    require(current_scene.load_original_check(fixtures.path_join(fixture), 0), "Load " + fixture)
    await settle()
    require(heading().contains(caster + " turn") and ordinary_turn(), caster + " has a turn: " + heading())

# Chooses the spell and its target, first showing that it can still be left.
func begin(caster: String, spell: String, target: Vector2i) -> void:
    for cancel in [KEY_ESCAPE, MOUSE_BUTTON_RIGHT]:
        await choose_spell(spell)
        require(heading().contains("Cast %s. Click a highlighted target." % spell) and not ordinary_turn(),
            "The target is asked for first, without the turn's controls: " + heading())
        require(current_scene.battlefield_visuals()["overlays"].has({"cell": target, "kind": "target"}),
            "The target is highlighted")
        if cancel is int and cancel == KEY_ESCAPE:
            for down in [true, false]:
                var key := InputEventKey.new()
                key.keycode = KEY_ESCAPE
                key.pressed = down
                root.push_input(key)
            await settle()
        else:
            await click_square(target, MOUSE_BUTTON_RIGHT)
        require(ordinary_turn() and heading().contains(caster + " turn") and not log_text().contains("begins casting"),
            "Escape and a right-click give the turn back, nothing cast: " + heading())
    await choose_spell(spell)
    await click_square(target)
    require(log_text().contains("%s begins casting %s." % [caster, spell]) and
        not log_text().contains("%s casts" % caster), "One click on the target begins the spell: " + log_text())

# The others act, the party members ending their turns, until the log says so.
func wait_for(ending: String, caster: String) -> void:
    var others := 0
    for frame in range(1800):
        for spell in current_scene.spell_effects_in_play():
            if spell not in seen: seen.append(spell)
        if log_text().contains(ending):
            require(others > 0, "Someone else acts while the spell is being cast")
            return
        require(not heading().contains("Finish casting"), "The target is not asked for again: " + heading())
        if ordinary_turn():
            require(not heading().contains(caster + " turn"), caster + " gets no second turn: " + heading())
            others += 1
            current_scene.get_node("AttackAudio").stream = null
            # The training scene hides End turn; a campaign's fight shows it.
            current_scene.get_node("%End").pressed.emit()
        await process_frame
    require(false, "The log never says: %s\n%s\n%s" % [ending, heading(), log_text()])

func watch_the_spell() -> void:
    var audio: AudioStreamPlayer = current_scene.get_node("AttackAudio")
    for frame in range(180):
        var playing: PackedStringArray = current_scene.spell_effects_in_play()
        if not playing.is_empty():
            require(not ordinary_turn(), "A spell's animation plays before another turn opens: " + heading())
        var effects: Array = current_scene.battlefield_visuals()["spell_effects"]
        if effects.any(func(effect): return effect["time"] >= 0.0):
            for spell in playing:
                if spell not in seen: seen.append(spell)
            heard = heard or audio.playing
        await process_frame

func check_goes_off(fixture: String, caster: String, spell: String, target: Vector2i, look: String, result: String) -> void:
    seen.clear()
    heard = false
    await load_turn(fixture, caster)
    var round_begun := round_shown()
    await begin(caster, spell, target)
    await wait_for("%s casts %s." % [caster, spell], caster)
    require(round_shown() == round_begun, "It goes off in the round it was begun: " + heading())
    await watch_the_spell()
    require(log_text().count("%s casts %s." % [caster, spell]) == 1 and log_text().contains(result),
        "It goes off once, with its result: " + log_text())
    require(seen == PackedStringArray([look]), "Its look is shown: " + str(seen))
    require(heard or not listens, "Its sound is played")
    if spell == "Cure Light Wounds":
        require(heading().contains("Rear Guard turn") and ordinary_turn(),
            "The next character gets their turn when the spell is finished: " + heading())

func check_lost_to_a_blow() -> void:
    seen.clear()
    await load_turn("lost_fireball.save", "Mage")
    await begin("Mage", "Fireball", Vector2i(2, 2))
    await wait_for("Mage loses a spell.", "Mage")
    await watch_the_spell()
    require(not log_text().contains("Mage casts Fireball.") and seen.is_empty(),
        "A spell lost to a blow never goes off nor shows: %s %s" % [seen, log_text()])

func check_wall_impact() -> void:
    await load_turn("fireball_wall.save", "Mage")
    await begin("Mage", "Fireball", Vector2i(6, 2))
    await wait_for("Mage casts Fireball.", "Mage")
    var visuals: Dictionary = current_scene.battlefield_visuals()
    var effects: Array = visuals["spell_effects"]
    require(effects.size() == 1 and effects[0]["to"] == Vector2(4, 2.5),
            "Fireball stops exactly at the first wall: " + str(effects))
    var burst: Vector3 = effects[0]["arrivals"][0]
    require(burst == Vector3(4, 2.5, 0), "The first explosion appears where the projectile hit")
    for arrival: Vector3 in effects[0]["arrivals"]:
        require(arrival.x <= 4.0, "No blast appears behind the wall")
    var allies_hurt := false
    for actor: Dictionary in visuals["actors"]:
        if actor["party"] and actor["hit_points"] < 100:
            allies_hurt = allies_hurt or actor["cell"] == Vector2i(3, 3)
        elif not actor["party"]:
            require(actor["hit_points"] == 100, "The wall shelters the orc from the blast")
    require(allies_hurt, "The blast deals damage to the near side of the wall")

func effect_recipients(visuals: Dictionary) -> Array[Vector2i]:
    var result: Array[Vector2i] = []
    for effect: Dictionary in visuals["spell_effects"]:
        for arrival: Vector3 in effect["arrivals"]:
            result.append(Vector2i(Vector2(arrival.x, arrival.y).floor()))
    result.sort()
    return result


func check_wall_aim(fixture: String, spell: String, expected: Array[Vector2i] = []) -> void:
    var persistent := spell == "Stinking Cloud"
    var wall := Vector2i(3, 2)
    await load_turn(fixture, "Caster")
    await choose_spell(spell)
    var combat := current_scene
    var overlays: Array = combat.battlefield_visuals()["overlays"]
    require(overlays.has({"cell": wall, "kind": "target"}) and
        not overlays.has({"cell": Vector2i(7, 7), "kind": "target"}),
        spell + " offers the in-range wall as an aim and excludes the distant wall")
    combat.get_node("CombatLayout").call("center_on", wall, combat.battlefield_visuals()["zoom"])
    await settle()
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    var motion := InputEventMouseMotion.new()
    motion.position = canvas.get_global_transform_with_canvas() * (
        (Vector2(wall) + Vector2.ONE * 0.5) * combat.cell_pixels())
    root.push_input(motion, true)
    overlays = combat.battlefield_visuals()["overlays"]
    var affected := overlays.filter(func(entry: Dictionary) -> bool: return entry.kind == "area")
    require(overlays.has({"cell": wall, "kind": "area_aim"}) and not affected.is_empty() and
        not affected.has({"cell": wall, "kind": "area"}), "The wall marker is distinct from " + spell + "'s footprint")
    await click_square(wall)
    var resolved := false
    for frame in range(700):
        var visuals: Dictionary = combat.battlefield_visuals()
        if persistent and not visuals["spell_effects"].is_empty():
            var cloud: Array = visuals["overlays"].filter(func(entry: Dictionary) -> bool:
                return entry.kind == "obscured")
            require(cloud.size() == affected.size() and not cloud.has({"cell": wall, "kind": "obscured"}),
                "The persistent cloud occupies the previewed open squares")
            for effect: Dictionary in visuals["spell_effects"]:
                for arrival: Vector3 in effect["arrivals"]:
                    require(Vector2i(Vector2(arrival.x, arrival.y).floor()) != wall,
                        "Cloud animation omits the wall")
            resolved = true
            break
        if not persistent and not visuals["spell_effects"].is_empty():
            var shown := effect_recipients(visuals)
            require(shown == expected, "%s animates only affected characters: %s" % [spell, shown])
            resolved = true
            break
        if ordinary_turn():
            combat.get_node("%End").pressed.emit()
        await process_frame
    require(resolved, spell + " resolves normally after aiming at the wall: " + log_text())


func check_sleep_recipients(susceptible: bool) -> void:
    await load_turn("sleep_recipient.save" if susceptible else "sleep_resisted.save", "Mage")
    await choose_spell("Sleep")
    await click_square(Vector2i(4, 3))
    var combat := current_scene
    var shown := effect_recipients(combat.battlefield_visuals())
    require(log_text().contains("Mage casts Sleep.") and shown ==
        ([Vector2i(4, 3)] if susceptible else []),
        "Sleep animates the sleeping goblin only and has no animation when every target is immune: " + str(shown))


func hover_details(id: int) -> String:
    var combat := current_scene
    var visuals: Dictionary = combat.battlefield_visuals()
    var actors: Array = visuals["actors"]
    var index := actors.find_custom(func(actor: Dictionary) -> bool: return actor["id"] == id)
    require(index >= 0, "The combatant is still on the battlefield")
    var cell: Vector2i = actors[index]["cell"]
    combat.get_node("CombatLayout").call("center_on", cell, visuals["zoom"])
    await settle()
    var canvas: Control = combat.get_node("BattlefieldScroll/Canvas")
    var motion := InputEventMouseMotion.new()
    motion.position = canvas.get_global_transform_with_canvas() * (
        (Vector2(cell) + Vector2(0.5, 0.5)) * combat.cell_pixels())
    root.push_input(motion, true)
    return combat.get_node("HoverInfo/Details").text if combat.get_node("HoverInfo").visible else ""

func check_enemy_sleep() -> void:
    var target := Vector2i(4, 3)
    const GOBLIN_ID := 3
    const LOOKOUT_ID := 4
    await load_turn("enemy_sleep.save", "Mage")
    await choose_spell("Sleep")
    await click_square(target)
    for frame in range(1200):
        if ordinary_turn():
            if log_text().contains("Goblin is affected by Sleep."):
                break
            current_scene.get_node("%End").pressed.emit()
        await process_frame
    require(log_text().contains("Goblin is affected by Sleep."), "Sleep affects the targeted goblin")
    var details := await hover_details(GOBLIN_ID)
    require(details.begins_with("Goblin\nAC ") and details.contains("HP ") and details.contains("Asleep"),
        "The targeted enemy's hover details include Sleep: " + details)
    details = await hover_details(LOOKOUT_ID)
    require(details.begins_with("Lookout\n") and not details.contains("Asleep"),
        "The unaffected lookout has no Sleep line: " + details)
    var end_round := int(round_shown()) + 5
    for frame in range(1800):
        if ordinary_turn():
            if int(round_shown()) >= end_round:
                break
            current_scene.get_node("%End").pressed.emit()
        await process_frame
    require(int(round_shown()) >= end_round, "Combat advances through Sleep's five rounds")
    details = await hover_details(GOBLIN_ID)
    require(details.begins_with("Goblin\n") and not details.contains("Asleep"),
        "The tooltip removes Sleep after the goblin wakes: " + details)

func run_checks() -> void:
    require(not fixtures.is_empty(), "--original-fixtures required")
    root.size = Vector2i(1600, 1000)
    change_scene_to_file("res://scenes/combat_demo.tscn")
    await settle()
    await check_goes_off("planned_fireball.save", "Mage", "Fireball", Vector2i(6, 2), "fireball", "Orc")
    await check_goes_off("planned_cure.save", "Cleric", "Cure Light Wounds", Vector2i(2, 2), "cure_wounds", "Friend is healed.")
    await check_lost_to_a_blow()
    await check_wall_impact()
    await check_wall_aim("wall_bless.save", "Bless", [Vector2i(1, 2), Vector2i(2, 2)])
    await check_wall_aim("wall_bless_clear.save", "Bless", [Vector2i(1, 2), Vector2i(2, 2), Vector2i(3, 3)])
    await check_wall_aim("wall_curse.save", "Curse", [Vector2i(4, 3)])
    await check_wall_aim("wall_cloud.save", "Stinking Cloud")
    await check_sleep_recipients(true)
    await check_sleep_recipients(false)
    await check_enemy_sleep()
    print("Due spells passed: a chosen target waits, the spell goes off once with its look and sound, and a blow still loses it.")
    quit(0)
