extends "save_fixture.gd"

# Original-data integration: OPENGOLD_GAME_DIR must point at the installed game the
# fixture was written for. The fixture is a created party of Fighters at the
# Fighters' training hall door, (8,1) of the training area (OPENGOLD_HALL_FIXTURE
# from opengold_expedition_tests). Answering YES lists the hall's services in
# the dialogue, as the temple does; a refused session changes nothing, a session
# and a lesson are bought, then Cancel asks the question again and the party
# leaves. --shots=DIR also saves screenshots of each step.
const SLOT = "Training hall fixture"
var fixture := ""
var shots := ""
var recruit_fixtures := ""
const RECRUIT_PROFILE := preload("asset_pack_test_support.gd")
const RECRUIT_SAVE := preload("save_completion.gd")

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--hall-fixture="): fixture = arg.trim_prefix("--hall-fixture=")
        if arg.begins_with("--recruit-fixtures="): recruit_fixtures = arg.trim_prefix("--recruit-fixtures=")
        if arg.begins_with("--shots="): shots = arg.trim_prefix("--shots=")
    call_deferred("run_checks")

func slot_path(slot: String) -> String:
    return ProjectSettings.globalize_path("user://saves/" + slot.to_utf8_buffer().hex_encode() + ".ogs")

func settle() -> void:
    for frame in range(5): await process_frame

func capture(name: String) -> void:
    if shots.is_empty(): return
    # Only the town is drawn: the creation screen behind it stays visible
    # under this script, which the game's own window never shows.
    var hidden := []
    for child in current_scene.get_children():
        if child is CanvasItem and child.name != "CampaignTown" and child.visible:
            child.visible = false; hidden.append(child)
    for frame in range(30): await process_frame
    RenderingServer.force_draw()
    root.get_texture().get_image().save_png(shots.path_join(name + ".png"))
    for child in hidden: child.visible = true

func press(path: String) -> void:
    var b: Button = current_scene.get_node(path)
    require(not b.disabled, "Disabled control: " + path)
    b.pressed.emit(); await settle()

func town() -> Control:
    return current_scene.get_node("CampaignTown")

func dialogue() -> String:
    return str(town().get_node("%Dialogue").call("current_passage"))

# Whether the exploration card of the member called `name` has the level-up badge.
func has_badge(name: String) -> bool:
    for child: Node in town().get_node("%PartyList/Rows").get_children():
        if child is Button and child.visible and child.get("_card")["name"] == name:
            return child.get("_card")["level_up_badge"]
    require(false, "The party list shows " + name)
    return false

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
    for frame in range(20):
        await process_frame

# The button below the hall's list that cancels it or goes back to it.
func exit_button() -> Button:
    return town().get_node("%LeaveTemple")

# Cancels the hall's list, which asks the hall's question again.
func cancel(label: String) -> void:
    require(exit_button().is_visible_in_tree() and exit_button().text == label and choice_index(label) < 0,
        "%s stands below the list, not in it: %s" % [label, exit_button().text])
    await press("CampaignTown/%LeaveTemple")
    require(choice_index("YES") == 0 and choice_index("NO") == 1 and not exit_button().is_visible_in_tree(),
        label + " returns to the hall's question: " + dialogue())

# Step through the door and wait for the hall's YES/NO question.
func ask_to_train(yes: String) -> void:
    await press("CampaignTown/%Forward")
    for prompt in range(40):
        if choice_index(yes) >= 0: return
        if town().get_node("%Continue").disabled:
            for frame in range(10): await process_frame
            continue
        await press("CampaignTown/%Continue")
    require(false, "The hall asks whether to train: at " + town().get_node("%Coordinates").text + " / " + dialogue())

func run_checks() -> void:
    require(not fixture.is_empty(), "--hall-fixture required")
    var path := slot_path(SLOT)
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    for suffix in ["", ".bak"]:
        originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
    root.gui_embed_subwindows = true
    root.size = Vector2i(1920, 1080)
    for locale in ["en", "es"]:
        var f := FileAccess.open(path, FileAccess.WRITE); f.store_buffer(FileAccess.get_file_as_bytes(fixture)); f.close()
        TranslationServer.set_locale(locale)
        var en: bool = locale == "en"
        change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
        await press("Party")
        await press("PartyPanel/Load"); await open_slot(SLOT)
        await press("PartyPanel/ActionRow2/Explore")
        await ask_to_train("YES")
        await capture("hall-%s-1-question" % locale)
        await choose("YES")
        var session := "Arden: session of experience, 150 XP (1,000 gp)" if en else "Arden: sesión de experiencia, 150 PX (1.000 po)"
        require(choice_index(session) >= 0, "Arden's session is offered")
        var bryn := "Bryn: session of experience (advance a level first)" if en else "Bryn: sesión de experiencia (primero sube de nivel)"
        require(choice_index(bryn) >= 0, "Bryn must advance first")
        require(choice_index("Cora: session of experience (bought at this level)" if en else "Cora: sesión de experiencia (ya comprada en este nivel)") >= 0,
                "Cora bought this level's session")
        require(dialogue().contains("Fighters' hall" if en else "escuela de guerreros"), "The hall introduces itself")
        await capture("hall-%s-2-services" % locale)
        await choose(bryn)
        require(dialogue().contains("advance from the party roster first" if en else "primero sube de nivel desde la lista del grupo"),
                "Choosing Bryn's session explains the refusal")
        require(choice_index(session) >= 0, "The refusal changes nothing: Arden's session is still offered")
        require(has_badge("Bryn") and not has_badge("Arden"), "Before the session only Bryn has a level to gain")
        await choose(session)
        require(dialogue().contains("Arden gains 150 experience." if en else "Arden gana 150 de experiencia."), "The session is bought")
        require(choice_index("Arden: session of experience (advance a level first)" if en else "Arden: sesión de experiencia (primero sube de nivel)") >= 0,
                "Arden's session now requires advancement")
        require(has_badge("Arden"), "The experience puts the badge on Arden's portrait")
        await capture("hall-%s-3-session-bought" % locale)
        await choose("Darin: skill lesson" if en else "Darin: lección de habilidad")
        require(choice_index("Stealth (250 gp)" if en else "Sigilo (250 po)") >= 0, "A Ranger's Stealth is taught here")
        var back := "Back" if en else "Atrás"
        require(exit_button().is_visible_in_tree() and exit_button().text == back and choice_index(back) < 0,
            "Back stands below the lessons: " + exit_button().text)
        await capture("hall-%s-4-lessons" % locale)
        await choose("Stealth (250 gp)" if en else "Sigilo (250 po)")
        require(dialogue().contains("Darin learns Stealth." if en else "Darin aprende Sigilo."), "The lesson is learned")
        await capture("hall-%s-5-lesson-learned" % locale)
        await cancel("Cancel" if en else "Cancelar")
        await choose("NO")
        for frame in range(60): await process_frame
        require(not choices().is_visible_in_tree(), "The party leaves the hall")
        await capture("hall-%s-6-left" % locale)
    await check_recruit_portraits()
    restore_files()
    print("Training hall view checks passed")
    quit(0)


# These checks enter the arena and accept the actual hiring offer with keyboard input,
# inspect the roster and record, and save through the game's normal shortcut.
func recruit_key(key: Key, viewport: Viewport = null) -> void:
    if viewport == null:
        viewport = root
    for pressed in [true, false]:
        var event := InputEventKey.new()
        event.keycode = key
        event.physical_keycode = key
        event.pressed = pressed
        viewport.push_input(event, true)
    await settle()


func recruit_press(path: String) -> void:
    var button: Button = current_scene.get_node(path)
    require(button.is_visible_in_tree() and not button.disabled, "Reachable recruit control: " + path)
    button.grab_focus()
    await recruit_key(KEY_ENTER, button.get_viewport())


func recruit_pack(matching: bool) -> String:
    var folder := OS.get_environment("OPENGOLD_SETTINGS_FILE").get_base_dir().path_join(
        "recruit-matches" if matching else "recruit-mismatch")
    var art := folder.path_join("portraits")
    require(DirAccess.make_dir_recursive_absolute(art) == OK, "Create recruit portrait pack")
    var index := {}
    var entries := []
    if matching:
        for race in ["Dragonborn", "Dwarf", "Elf", "Gnome", "Goliath", "Halfling", "Human", "Orc", "Tiefling"]:
            entries.append([race, "Male", "Cleric"])
        entries.append(["Human", "Male", "Fighter"])
        entries.append(["Human", "Female", "Wizard"])
        entries.append(["Human", "Male", "Rogue"])
    else:
        entries.append(["Human", "Male", "Fighter"])
    for entry in entries:
        for variant in range(3 if matching else 1):
            var filename: String = ("%s-%s-%s-%s%d.png" % [entry[0], entry[1], entry[2], "" if matching else "other", variant]).to_lower()
            var picture := Image.create_empty(64, 64, false, Image.FORMAT_RGB8)
            picture.fill([Color.DARK_CYAN, Color.DARK_GOLDENROD, Color.DARK_SLATE_BLUE][variant])
            require(picture.save_png(art.path_join(filename)) == OK, "Write recruit portrait")
            index[filename] = {"Race": entry[0], "Gender": entry[1], "Class": entry[2]}
    var manifest := {"format": "opengold-asset-pack-v1", "name": "Recruit test portraits",
        "id": folder.get_file(), "games": ["POOLRAD"]}
    require(FileAccess.open(folder.path_join("asset-pack.json"), FileAccess.WRITE)
        .store_string(JSON.stringify(manifest)), "Write recruit pack manifest")
    require(FileAccess.open(art.path_join("portraits.json"), FileAccess.WRITE)
        .store_string(JSON.stringify(index)), "Write recruit portrait index")
    return folder


func load_recruit(slot: String, source := "") -> void:
    var path := slot_path(slot)
    if not source.is_empty():
        for suffix in ["", ".bak"]:
            if not originals.has(path + suffix):
                originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
        require(FileAccess.open(path, FileAccess.WRITE).store_buffer(FileAccess.get_file_as_bytes(source)),
            "Copy arena-door fixture")
    change_scene_to_file("res://scenes/character_creation.tscn")
    await settle()
    await recruit_press("Party")
    await recruit_press("PartyPanel/Load")
    await open_slot(slot)
    await recruit_press("PartyPanel/ActionRow2/Explore")
    await settle()


func recruit_card(name: String) -> Button:
    for slot in range(8):
        var card: Button = town().get_node("%PartyList/Rows/Member" + str(slot))
        if card.visible and card.get("_card").get("name", "") == name:
            return card
    require(false, "The accepted recruit appears in the roster: " + name)
    return null


func accept_recruit(title: String) -> void:
    await recruit_key(KEY_UP)
    var accepted := false
    var heard := ""
    for step in range(180):
        var next: Button = town().get_node("%Continue")
        var passage := dialogue()
        if not heard.ends_with(passage + "\n"):
            heard += passage + "\n"
        if not next.is_visible_in_tree() or next.disabled:
            if accepted:
                break
            await settle()
            continue
        if choices().visible and choices().item_count > 0:
            var answer := "NO"
            var said := dialogue()
            if said.contains("SEEK A PARTNER"):
                answer = "YES"
            elif said.contains("IS THIS ACCEPTABLE"):
                if not accepted and said.contains("FINE " + title + " WHO"):
                    answer = "YES"
                    accepted = true
            elif said.contains("CONSIDER SOMEONE ELSE") and not accepted:
                answer = "YES"
            choices().select(maxi(0, choice_index(answer)))
        await recruit_press("CampaignTown/%Continue")
    require(accepted, "The real hall offered and recruited " + title + ": " + heard + " / " + town().get_node("%Coordinates").text)
    require(not town().get_node("%Continue").is_visible_in_tree() or town().get_node("%Continue").disabled,
        "The hiring conversation finishes")


func inspect_recruit(name: String, expected: String, gender: String) -> void:
    var card := recruit_card(name)
    var portrait: Texture2D = card.get("_card")["portrait"]
    require(portrait.resource_name == expected, "The roster shows the matching recruit portrait: " + name)
    for pressed in [true, false]:
        var event := InputEventMouseButton.new()
        event.button_index = MOUSE_BUTTON_LEFT
        event.pressed = pressed
        event.position = card.get_global_rect().get_center()
        event.global_position = event.position
        root.push_input(event, true)
    await settle()
    var record: Window = current_scene.get_node("TownSheet")
    require(record.visible, "Clicking the recruit opens the Character Record")
    var shown: Texture2D
    var text := ""
    if record.get_node("Sheet").visible:
        var page := record.get_node("Sheet")
        shown = page.find_child("Identity", true, false).find_child("Portrait", true, false).texture_normal
        text = page.sheet_text()
    else:
        var sections: Array = record.get_node("Text").get("portrait_sections")
        shown = sections[0]
        text = str(sections[1]) + str(sections[2])
    require(shown.resource_name == expected and text.contains(gender),
        "The Character Record uses the same saved portrait and recorded gender")
    await recruit_press("TownSheet/Close")


func check_recruit_portraits() -> void:
    require(not recruit_fixtures.is_empty(), "--recruit-fixtures required")
    TranslationServer.set_locale("en")
    # Easy keeps the fixture's dice; other difficulties deliberately reseed on load.
    var preferences := ConfigFile.new()
    var settings_path := OS.get_environment("OPENGOLD_SETTINGS_FILE")
    if FileAccess.file_exists(settings_path):
        require(preferences.load(settings_path) == OK, "Read isolated recruit preferences")
    preferences.set_value("game", "difficulty", "easy")
    require(preferences.save(settings_path) == OK, "Preserve the fixture's hiring offers")
    OS.set_environment("OPENGOLD_NEW_ART_DIR", "")
    var matching := recruit_pack(true)
    var mismatch := recruit_pack(false)
    require(RECRUIT_PROFILE.set_enabled(matching, true), "Enable matching recruit portraits")
    for entry in [["ACOLYTE", "Acolyte", "Male", "Cleric"], ["WARRIOR", "Warrior", "Male", "Fighter"],
            ["THEURGIST", "Theurgist", "Female", "Wizard"], ["ROBBER", "Robber", "Male", "Rogue"]]:
        await load_recruit("Recruit " + entry[0], recruit_fixtures.path_join(entry[0] + ".ogs"))
        await accept_recruit(entry[0])
        var identity: String = recruit_card(entry[1]).get("_card")["identity"]
        var race := identity.split("   ")[0]
        if entry[0] != "ACOLYTE":
            require(race == "Human", "The recruit retains the predefined race")
        var prefix: String = ("%s-%s-%s-" % [race, entry[2], entry[3]]).to_lower()
        var expected: String = recruit_card(entry[1]).get("_card")["portrait"].resource_name
        require(expected in [prefix + "0.png", prefix + "1.png", prefix + "2.png"],
            "The chosen portrait matches the resulting race, recorded gender and class: " + identity + " / " + expected + " / " + prefix)
        await inspect_recruit(entry[1], expected, entry[2])
        var quick := slot_path("Quick save")
        for suffix in ["", ".bak"]:
            if not originals.has(quick + suffix):
                originals[quick + suffix] = FileAccess.get_file_as_bytes(quick + suffix) if FileAccess.file_exists(quick + suffix) else null
        var previous := FileAccess.get_file_as_bytes(quick) if FileAccess.file_exists(quick) else PackedByteArray()
        await recruit_key(KEY_F5)
        require(await RECRUIT_SAVE.wait_for_write(self, quick, previous), "Save the recruited character")
        await load_recruit("Quick save")
        await inspect_recruit(entry[1], expected, entry[2])
        if entry[0] == "WARRIOR":
            require(RECRUIT_PROFILE.set_enabled(matching, false) and RECRUIT_PROFILE.set_enabled(mismatch, true),
                "A different matching portrait is available in another pack")
            current_scene.asset_pack_enabled("POOLRAD")
            await settle()
            await inspect_recruit("Warrior", "choose-portrait", "Male")
            require(RECRUIT_PROFILE.set_enabled(mismatch, false) and RECRUIT_PROFILE.set_enabled(matching, true),
                "Restore the saved portrait's pack")
            current_scene.asset_pack_enabled("POOLRAD")
            await settle()
            await inspect_recruit("Warrior", expected, "Male")
    require(RECRUIT_PROFILE.set_enabled(matching, false) and RECRUIT_PROFILE.set_enabled(mismatch, true),
        "Enable a pack with no exact recruit match")
    await load_recruit("Unmatched recruit", recruit_fixtures.path_join("THEURGIST.ogs"))
    await accept_recruit("THEURGIST")
    await inspect_recruit("Theurgist", "choose-portrait", "Female")
    require(RECRUIT_PROFILE.set_enabled(mismatch, false), "Disable recruit packs")
    await load_recruit("Unpacked recruit", recruit_fixtures.path_join("WARRIOR.ogs"))
    await accept_recruit("WARRIOR")
    var original: String = recruit_card("Warrior").get("_card")["portrait"].resource_name
    require(original.begins_with("original-head-"), "With no pack the recruit uses original portrait fallback")
    await inspect_recruit("Warrior", original, "Male")
