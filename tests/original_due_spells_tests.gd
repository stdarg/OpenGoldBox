extends SceneTree
# Pool of Radiance delayed spells on the combat screen: others act while
# they are casting, then the target is chosen and the spell resolves.
# The fights are original_combat_tests's.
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
    var effects := {"Fireball": "fire damage", "Cure Light Wounds": "heals", "Sleep": "sleep",
        "Magic Missile": "damage", "Bless": "attack rolls", "Curse": "attack rolls",
        "Stinking Cloud": "cloud"}
    for index in range(choices.item_count):
        var name := choices.get_item_text(index)
        if name in effects:
            var hover := choices.get_item_tooltip(index).to_lower()
            require(hover != name.to_lower() and hover.contains(effects[name]),
                "The Cast row for %s describes its own effect: %s" % [name, hover])
    for index in range(choices.item_count):
        if choices.get_item_text(index) == spell:
            choices.select(index)
            choices.item_activated.emit(index)
            await settle()
            return
    require(false, spell + " is in the Cast dialog")

func cast_option(label: String) -> void:
    current_scene.get_node("%Cast").pressed.emit()
    var choices: ItemList = current_scene.get_node("CombatChoices").get_node("%Choices")
    for index in range(choices.item_count):
        if choices.get_item_text(index) == label:
            choices.select(index)
            choices.item_activated.emit(index)
            await settle()
            return
    require(false, label + " is offered at spell completion")

func load_turn(fixture: String, caster: String, ask_to_continue := false) -> void:
    require(current_scene.load_original_check(fixtures.path_join(fixture), 0, ask_to_continue), "Load " + fixture)
    current_scene.get_node("AttackAudio").stop()
    await settle()
    require(heading().contains(caster + " turn") and ordinary_turn(), caster + " has a turn: " + heading())

func begin(caster: String, spell: String) -> void:
    await choose_spell(spell)
    require(log_text().contains("%s begins casting %s." % [caster, spell]) and
        not log_text().contains("%s casts" % caster),
        "Choosing %s starts the delayed spell without requesting a target: %s\n%s" % [spell, heading(), log_text()])

func wait_for_state(caster: String, reached: Callable, description: String) -> int:
    var others := 0
    for frame in range(1800):
        for spell in current_scene.spell_effects_in_play():
            if spell not in seen: seen.append(spell)
        if reached.call(): return others
        if ordinary_turn():
            require(not heading().contains(caster + " turn"), caster + " gets no second turn: " + heading())
            others += 1
            current_scene.get_node("AttackAudio").stream = null
            current_scene.get_node("%End").pressed.emit()
        await process_frame
    require(false, "Never reached %s\n%s\n%s" % [description, heading(), log_text()])
    return others

func wait_for_target(caster: String, spell: String) -> int:
    var prompt := "Finish casting " + spell
    var others := await wait_for_state(caster, func(): return heading().contains(prompt), prompt)
    require(not ordinary_turn(), "Only spell completion is offered at the casting initiative")
    return others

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

func visible_health(visuals: Dictionary) -> Dictionary:
    var result := {}
    for actor: Dictionary in visuals["actors"]:
        result[actor.cell] = [actor.hit_points, actor.conscious]
    return result


func wait_for_fireball_impact(before: Dictionary) -> Dictionary:
    var travelled := false
    for frame in range(90):
        var visuals: Dictionary = current_scene.battlefield_visuals()
        for effect: Dictionary in visuals["spell_effects"]:
            if effect.time < effect.travel_seconds:
                travelled = true
                require(visible_health(visuals) == before and not heading().contains("Victory"),
                    "Fireball targets retain their HP and condition as the projectile travels")
            else:
                require(travelled and visible_health(visuals) != before,
                    "The explosion publishes the damage at impact")
                return visuals
        await process_frame
    require(false, "The Fireball projectile reaches the explosion")
    return {}


func check_goes_off(fixture: String, caster: String, spell: String, target: Vector2i, look: String, result: String) -> void:
    seen.clear()
    heard = false
    await load_turn(fixture, caster)
    var round_begun := round_shown()
    await begin(caster, spell)
    var others := await wait_for_target(caster, spell)
    require(others > 0 and round_shown() == round_begun,
        "Another character acts before the target is requested in the same round: " + heading())
    require(current_scene.battlefield_visuals()["overlays"].has({"cell": target, "kind": "target"}),
        "The due spell highlights its target")
    var before := visible_health(current_scene.battlefield_visuals())
    await click_square(target)
    if spell == "Fireball":
        await wait_for_fireball_impact(before)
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
    var round_begun := round_shown()
    await begin("Mage", "Fireball")
    await wait_for_state("Mage", func(): return (log_text().contains("Mage loses a spell.") and
        heading().contains("Mage turn") and ordinary_turn()), "the interrupted Mage's turn")
    require(round_shown() == round_begun and not heading().contains("Finish casting"),
        "The surviving caster returns to ordinary actions only after the interruption")
    current_scene.get_node("%Cast").pressed.emit()
    var dialog: Window = current_scene.get_node("CombatChoices")
    var choices: ItemList = dialog.get_node("%Choices")
    require(choices.item_count == 1 and choices.get_item_text(0) == "Magic Missile (unavailable)" and
        choices.is_item_disabled(0), "The blow spends Fireball and prevents casting the other spell this round")
    dialog.hide()
    await watch_the_spell()
    require(not log_text().contains("Mage casts Fireball.") and seen.is_empty(),
        "A spell lost to a blow never goes off nor shows: %s %s" % [seen, log_text()])

func check_abort_at_completion() -> void:
    await load_turn("planned_cure.save", "Cleric")
    var round_begun := round_shown()
    await begin("Cleric", "Cure Light Wounds")
    await wait_for_target("Cleric", "Cure Light Wounds")
    await cast_option("Abort the spell")
    require(log_text().contains("Cleric aborts the spell.") and not log_text().contains("Friend is healed.") and
        heading().contains("Rear Guard turn") and round_shown() == round_begun,
        "Aborting the due spell consumes the cleric's action and advances initiative")

func check_instant_spell() -> void:
    await load_turn("enemy_sleep.save", "Mage")
    await choose_spell("Magic Missile")
    var target := Vector2i(4, 3)
    require(not ordinary_turn() and not log_text().contains("begins casting") and
        current_scene.battlefield_visuals()["overlays"].has({"cell": target, "kind": "target"}),
        "An immediate spell offers targets as soon as it is selected")
    await click_square(target)
    require(log_text().contains("Mage casts Magic Missile."), "The immediate spell resolves on targeting")

func check_lightning_bolt(rebounds: bool) -> void:
    await load_turn("lightning_wall.save" if rebounds else "lightning_open.save", "Mage")
    await begin("Mage", "Lightning Bolt")
    await wait_for_target("Mage", "Lightning Bolt")
    if rebounds:
        require(not current_scene.battlefield_visuals()["overlays"].has({"cell": Vector2i(6, 2), "kind": "target"}),
            "Lightning's wall is a collision surface, with the square in front available as an aim")
    require(current_scene.get_node("AttackAudio").stream == null or
        not current_scene.get_node("AttackAudio").playing, "The pending spell is silent before targeting")
    await click_square(Vector2i(5, 2))
    var effects: Array = current_scene.battlefield_visuals()["spell_effects"]
    var legs := effects.filter(func(leg: Dictionary): return leg.travel == "zigzag")
    require(legs.size() >= 2 and legs[0].from == Vector2(1.5, 2.5),
        "Lightning visibly travels from the Mage before continuing: " + str(effects))
    if rebounds:
        require(legs.size() >= 3 and legs[1].from == legs[0].to and legs[1].to == Vector2(6, 2.5) and
            legs[2].from == legs[1].to and legs[2].to == legs[0].to and
            legs.all(func(leg: Dictionary): return leg.to.x <= 6.0),
            "Lightning turns at the near face of the wall and retraces the line")
    else:
        require(legs.size() == 3 and legs[0].to == Vector2(3.5, 2.5) and
            not legs[0].arrivals.is_empty() and legs[1].to == Vector2(5.5, 2.5) and
            legs[2].from == legs[1].to and legs[2].to == Vector2(13.5, 2.5),
            "The bolt cues the creature before the aim and reaches eight squares beyond the aim")
    for leg_index in range(1, legs.size()):
        require(legs[leg_index].time < legs[leg_index - 1].time,
            "The bolt reaches each leg in travel order")
    await watch_the_spell()
    var actors: Array = current_scene.battlefield_visuals()["actors"]
    for actor: Dictionary in actors:
        var cell: Vector2i = actor.cell
        if cell == Vector2i(8, 5):
            require(actor.hit_points == 100, "Creatures off the visible line are safe")
        elif cell in [Vector2i(3, 2), Vector2i(5, 2), Vector2i(13, 2)]:
            require(actor.hit_points < 100, "The resolved bolt damages creatures along its line")
    if rebounds:
        require(log_text().count("Orc takes") == 2 and log_text().count("Mage takes") == 1,
            "The Orc is struck twice and the Mage is struck only on the return: " + log_text())

func check_lightning_through_trolls(short_return: bool) -> void:
    await load_turn("lightning_trolls_short_return.save" if short_return else "lightning_trolls.save", "Mage")
    await begin("Mage", "Lightning Bolt")
    await wait_for_target("Mage", "Lightning Bolt")
    var before: Array = current_scene.battlefield_visuals()["actors"]
    await click_square(Vector2i(5, 2))
    var visuals: Dictionary = current_scene.battlefield_visuals()
    var hits: Array[Vector2i] = effect_recipients(visuals)
    var approach: Array = visuals["spell_effects"].slice(0, 3)
    require(approach.map(func(leg): return leg["to"]) ==
        [Vector2(2.5, 2.5), Vector2(4.5, 2.5), Vector2(5.5, 2.5)] and
        hits.has(Vector2i(2, 2)) and hits.has(Vector2i(4, 2)) and hits.has(Vector2i(5, 2)),
        "Aiming at the far troll strikes and cues the two trolls in front of it")
    await watch_the_spell()
    var log := log_text()
    var expected_hits := 1 if short_return else 2
    require(hits.size() == 3 * expected_hits, "The rendered path cues each strike exactly once")
    for name in ["Near Troll", "Middle Troll", "Far Troll"]:
        require(log.count(name + " takes") == expected_hits,
            "Each troll takes one strike per pass the bolt reaches it, including the wide troll: " + log)
    var after: Array = visuals["actors"]
    for id in [1, 3]:
        var previous := before.find_custom(func(actor): return actor["id"] == id)
        var current := after.find_custom(func(actor): return actor["id"] == id)
        require(previous >= 0 and current >= 0 and before[previous].hit_points == after[current].hit_points,
            "The Mage and the creature off the line stay unharmed")
    require(log.find("Near Troll takes") < log.find("Far Troll takes"), "The approach hits in travel order")

func check_lethal_fireball() -> void:
    await load_turn("lethal_fireball.save", "Mage", true)
    await begin("Mage", "Fireball")
    await wait_for_target("Mage", "Fireball")
    var before := visible_health(current_scene.battlefield_visuals())
    var target := Vector2i(6, 2)
    require(before[target][0] == 1, "The final enemy starts alive")
    await click_square(target)
    var impact := await wait_for_fireball_impact(before)
    require(not visible_health(impact).get(target, [0, false])[1],
        "The last enemy dies at the explosion")
    for frame in range(600):
        if heading().contains("Victory"):
            return
        require(not ordinary_turn(), "No combatant takes another turn after the fatal blast: " + heading() + "\n" + log_text())
        await process_frame
    require(false, "Combat reaches Victory after the lethal Fireball: " + heading() + "\n" + log_text())


func check_blocked_quick_uses_magic(enabled: bool, already_blessed: bool, debuff := false) -> void:
    var fixture := "quick_spell_already_active.save" if already_blessed else (
        "quick_spell_debuff.save" if debuff else "quick_spell_blocked.save")
    var spell := "Curse" if debuff else "Bless"
    var effect := "Orc is affected by Curse." if debuff else "Friend is affected by Bless."
    await load_turn(fixture, "Cleric")
    current_scene.set_process(false)
    current_scene.get_node("%TakeControl").pressed.emit()
    current_scene.get_node("%Quick").pressed.emit()
    var magic: Button = current_scene.get_node("%QuickMagic")
    require(magic.is_visible_in_tree(), "Quick exposes its magic toggle")
    if magic.text.ends_with("On") != enabled:
        magic.pressed.emit()
    require(magic.text.ends_with("On") == enabled, "The requested Quick magic setting is active")
    current_scene.set_process(true)
    var can_help := enabled and not already_blessed
    for frame in range(420):
        var log := log_text()
        if log.contains(effect):
            break
        if ordinary_turn():
            if heading().contains("Friend turn") and not log.contains("Cleric begins casting " + spell + "."):
                break
            current_scene.get_node("%End").pressed.emit()
        await process_frame
    if can_help:
        require(log_text().contains("Cleric begins casting " + spell + ".") and
            log_text().contains("Cleric casts " + spell + ".") and log_text().contains(effect),
            "Blocked Quick cleric casts a useful spell on its intended side: " + log_text())
    else:
        require(heading().contains("Friend turn") and not log_text().contains("Cleric begins casting " + spell + ".") and
            not log_text().contains("Cleric casts " + spell + "."),
            "Quick hands off the turn without spending a disabled or redundant buff: " + log_text())
    current_scene.get_node("%TakeControl").pressed.emit()
    current_scene.set_process(true)


func check_visible_saving_throws() -> void:
    await load_turn("fireball_saving_throws.save", "Mage")
    await begin("Mage", "Fireball")
    await wait_for_target("Mage", "Fireball")
    var before := visible_health(current_scene.battlefield_visuals())
    await click_square(Vector2i(6, 2))
    await wait_for_fireball_impact(before)
    var log := log_text()
    var damage := RegEx.create_from_string(r"Mage rolls for Fireball \(5d6: [1-6]( \+ [1-6]){4} = [0-9]+\)\.")
    require(damage.search_all(log).size() == 1, "Fireball shows its one shared damage roll: " + log)
    for name in ["Resistant Ally", "Vulnerable Ally", "Resistant Goblin", "Vulnerable Goblin"]:
        var roll := RegEx.create_from_string(name +
            r" rolls ([0-9]+) on d20 for Spell \(modifier (-?[0-9]+), total (-?[0-9]+)" +
            (r", needs ([0-9]+)" if name.ends_with("Ally") else "") + r"\) and (succeeds|fails)\.")
        var shown := roll.search_all(log)
        require(shown.size() == 1, "Show exactly one saving throw for " + name + ": " + log)
        if shown.is_empty():
            return
        var entry := shown[0]
        require(int(entry.get_string(1)) + int(entry.get_string(2)) == int(entry.get_string(3)) and
            (entry.get_string(entry.get_group_count()) == "succeeds") == name.begins_with("Resistant"),
            "The saving throw publishes its correct modifier, total, and outcome")
        require(entry.get_start() < log.find(name + " takes"),
            "The save is visible before the resulting damage for " + name)


func check_wall_impact() -> void:
    await load_turn("fireball_wall.save", "Mage")
    await begin("Mage", "Fireball")
    await wait_for_target("Mage", "Fireball")
    var before := visible_health(current_scene.battlefield_visuals())
    await click_square(Vector2i(6, 2))
    var visuals: Dictionary = current_scene.battlefield_visuals()
    var effects: Array = visuals["spell_effects"]
    require(effects.size() == 1 and effects[0]["to"] == Vector2(4, 2.5),
            "Fireball stops exactly at the first wall: " + str(effects))
    var burst: Vector3 = effects[0]["arrivals"][0]
    require(burst == Vector3(4, 2.5, 0), "The first explosion appears where the projectile hit")
    for arrival: Vector3 in effects[0]["arrivals"]:
        require(arrival.x <= 4.0, "No blast appears behind the wall")
    visuals = await wait_for_fireball_impact(before)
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
    await wait_for_target("Caster", spell)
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
            var cloud := cloud_squares(combat)
            require(cloud.size() == affected.size() and wall not in cloud,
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
    if persistent:
        await check_cloud_lifetime(combat, affected)


func cloud_squares(combat: Node) -> Array:
    return combat.battlefield_visuals()["overlays"].filter(
        func(entry: Dictionary) -> bool: return entry.kind == "stinking_cloud"
    ).map(func(entry: Dictionary) -> Vector2i: return entry.cell)


func check_cloud_lifetime(combat: Node, footprint: Array) -> void:
    await watch_the_spell()
    var expected := footprint.map(func(entry: Dictionary) -> Vector2i: return entry.cell)
    require(combat.spell_effects_in_play().is_empty(), "The cloud's opening animation has finished")
    var capture_path := OS.get_environment("OPENGOLD_CLOUD_CHECK_IMAGE")
    if listens and not capture_path.is_empty():
        for step in range(3):
            combat.get_node("%ZoomOut100").pressed.emit()
        combat.get_node("%ZoomIn10").pressed.emit()
        combat.get_node("CombatLayout").center_on(Vector2i(4, 3), combat.battlefield_visuals()["zoom"])
        await settle()
        RenderingServer.force_draw(false)
        require(root.get_texture().get_image().save_png(capture_path) == OK,
            "Capture the battlefield after the cloud's opening animation")
    var lasted_into_later_round := false
    var initial_round := round_shown()
    for frame in range(2000):
        var squares := cloud_squares(combat)
        if log_text().contains("The air clears a little."):
            require(lasted_into_later_round and squares.is_empty(),
                "The cloud persists through later rounds and disappears as it expires")
            var roster: RichTextLabel = combat.get_node("StatusStack/Roster")
            require(roster.get_parsed_text().contains("Helpless"),
                "The Orc remains helpless from nausea after the battlefield cloud clears")
            return
        require(squares.size() == expected.size() and expected.all(func(cell): return cell in squares),
            "After the animation, Stinking Cloud stays visible on its entire open footprint")
        lasted_into_later_round = lasted_into_later_round or (round_shown() != initial_round)
        if ordinary_turn():
            combat.get_node("%End").pressed.emit()
        await process_frame
    require(false, "Stinking Cloud expires during combat: " + log_text())


func check_sleep_recipients(susceptible: bool) -> void:
    await load_turn("sleep_recipient.save" if susceptible else "sleep_resisted.save", "Mage")
    await choose_spell("Sleep")
    await wait_for_target("Mage", "Sleep")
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
    current_scene.get_node("%Cast").pressed.emit()
    var dialog: Window = current_scene.get_node("CombatChoices")
    var choices: ItemList = dialog.get_node("%Choices")
    await settle()
    for row in range(2):
        require(choices.get_item_at_position(choices.get_item_rect(row).get_center()) == row,
            "The pointer identifies the proper adjacent spell row")
    require(choices.get_item_text(0) == "Magic Missile" and choices.get_item_text(1) == "Sleep" and
        choices.get_item_tooltip(0).contains("damage") and
        "sleep" in choices.get_item_tooltip(1).to_lower() and
        choices.get_item_tooltip(0) != choices.get_item_tooltip(1),
        "Adjacent Magic Missile and Sleep rows show distinct spell effects")
    dialog.hide()
    await choose_spell("Sleep")
    await wait_for_target("Mage", "Sleep")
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

func quick_key(code: Key) -> void:
    for down in [true, false]:
        var event := InputEventKey.new()
        event.keycode = code
        event.pressed = down
        root.push_input(event)
    await settle(2)

func press_quick_button(button: Button) -> void:
    require(button.is_visible_in_tree() and not button.disabled,
        "The turn-ending control is available")
    for down in [true, false]:
        var event := InputEventMouseButton.new()
        event.button_index = MOUSE_BUTTON_LEFT
        event.position = button.get_global_rect().get_center()
        event.pressed = down
        root.push_input(event)
    await settle(2)

func check_quick_cure(enabled: bool) -> void:
    await load_turn("quick_cure.save", "Cleric")
    current_scene.set_process(false)
    await quick_key(KEY_SPACE)
    await click_square(Vector2i(1, 2))
    await quick_key(KEY_Q)
    var magic: Button = current_scene.get_node("%QuickMagic")
    require(magic.is_visible_in_tree(), "Q hands the cleric to Quick: " + heading())
    if magic.text.ends_with("On") != enabled:
        await quick_key(KEY_M)
    require(magic.text.ends_with("On") == enabled, "M selects the requested Quick Magic setting")
    var before := visible_health(current_scene.battlefield_visuals())
    require(before[Vector2i(1, 3)][0] == 30 and before[Vector2i(2, 2)][0] == 95,
        "The cure fixture has a badly wounded and a scratched ally")
    current_scene.set_process(true)
    for frame in range(600):
        var health := visible_health(current_scene.battlefield_visuals())
        if health[Vector2i(1, 3)][0] > 30:
            break
        var end_turn: Button = current_scene.get_node("%End")
        if end_turn.is_visible_in_tree() and not end_turn.disabled:
            if not enabled:
                break
            await press_quick_button(end_turn)
        await process_frame
    current_scene.set_process(false)
    var after := visible_health(current_scene.battlefield_visuals())
    if enabled:
        require(log_text().contains("Cleric begins casting Cure Light Wounds.") and
            log_text().contains("Cleric casts Cure Light Wounds.") and
            log_text().contains("Wounded is healed.") and after[Vector2i(1, 3)][0] > 30,
            "Quick completes its delayed cure on the badly wounded ally: " + log_text())
    else:
        require(not log_text().contains("Cleric begins casting") and
            after[Vector2i(1, 3)][0] == 30,
            "With Quick Magic off the cleric keeps the cure: " + log_text())
    require(after[Vector2i(2, 2)][0] == 95, "Quick leaves the scratched ally's HP unchanged")
    # Cleanup may run during the cure animation, when combat input is suppressed.
    current_scene.get_node("%TakeControl").pressed.emit()
    current_scene.set_process(true)
    await settle()


func run_checks() -> void:
    require(not fixtures.is_empty(), "--original-fixtures required")
    root.size = Vector2i(1920, 1080)
    change_scene_to_file("res://scenes/combat_demo.tscn")
    await settle()
    await check_goes_off("planned_fireball.save", "Mage", "Fireball", Vector2i(6, 2), "fireball", "Orc")
    await check_goes_off("planned_cure.save", "Cleric", "Cure Light Wounds", Vector2i(2, 2), "cure_wounds", "Friend is healed.")
    await check_lost_to_a_blow()
    await check_abort_at_completion()
    await check_instant_spell()
    await check_lightning_through_trolls(false)
    await check_lightning_through_trolls(true)
    await check_lightning_bolt(false)
    await check_lightning_bolt(true)
    await check_lethal_fireball()
    await check_visible_saving_throws()
    await check_blocked_quick_uses_magic(true, false)
    await check_blocked_quick_uses_magic(false, false)
    await check_blocked_quick_uses_magic(true, true)
    await check_blocked_quick_uses_magic(true, false, true)
    await check_quick_cure(true)
    await check_quick_cure(false)
    await check_wall_impact()
    await check_wall_aim("wall_bless.save", "Bless", [Vector2i(1, 2), Vector2i(2, 2)])
    await check_wall_aim("wall_bless_clear.save", "Bless", [Vector2i(1, 2), Vector2i(2, 2), Vector2i(3, 3)])
    await check_wall_aim("wall_curse.save", "Curse", [Vector2i(4, 3)])
    await check_wall_aim("wall_cloud.save", "Stinking Cloud")
    await check_sleep_recipients(true)
    await check_sleep_recipients(false)
    await check_enemy_sleep()
    print("Due spells passed: aiming waits until casting completes, with one result, animation and sound.")
    quit(0)
