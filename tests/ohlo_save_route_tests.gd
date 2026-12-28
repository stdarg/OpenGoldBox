extends "save_fixture.gd"

const EXPLORATION_INPUT = preload("exploration_test_input.gd")

# Original-data integration: OPENGOLD_GAME_DIR must point at the installed game the
# fixture was written for. The fixture is the campaign saved at Ohlo's door with
# the potion (OPENGOLD_OHLO_FIXTURE from opengold_expedition_tests). Through the
# game's own controls this loads it, hands in the potion, saves, loads that save,
# revisits Ohlo and saves again. opengold_expedition_tests --verify-hand-in checks
# both written saves.
const FIXTURE_SLOT = "Ohlo route fixture"
const HANDED_IN_SLOT = "Ohlo route handed in"
const REVISITED_SLOT = "Ohlo route revisited"
var fixture := ""
var output := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--ohlo-fixture="): fixture = arg.trim_prefix("--ohlo-fixture=")
        if arg.begins_with("--ohlo-output="): output = arg.trim_prefix("--ohlo-output=")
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

# Saves through the open menu's Save game and copies the file for the native check.
func save_as(slot: String, copy: String) -> void:
    await press("GameMenu/Menu/Save")
    var saves: Window = current_scene.get_node("SaveSlots")
    require(saves.visible, "Save game opens the save slots")
    saves.get_node("Name").text = slot
    await press("SaveSlots/Action")
    require(not saves.visible, "The campaign is saved: " + slot)
    var bytes := FileAccess.get_file_as_bytes(slot_path(slot))
    require(not bytes.is_empty(), "The save file exists: " + slot)
    var f := FileAccess.open(output.path_join(copy), FileAccess.WRITE); f.store_buffer(bytes); f.close()

func explore() -> void:
    await press("PartyPanel/ActionRow2/Explore")
    require(town().visible, "Explore shows the saved district")
    require(label("Coordinates").begins_with("Slums") and label("Speaker") != "Slums",
        "The minimap names the Slums without a second dialogue header: " + label("Coordinates"))
    if label("Coordinates").begins_with("Slums, facing "):
        await show_hidden_position()
    require(label("Coordinates").begins_with("Slums 14, 10 "),
        "The loaded party stands at Ohlo's door: " + label("Coordinates"))

# Ohlo's door is in the old Rope Guild, whose script keeps the party lost
# (ECL2:20 0xad55 sets 49FBh): as in the original only the facing shows and
# the area map is empty, until Options' Always show the position is on.
func show_hidden_position() -> void:
    require(label("Coordinates").begins_with("Slums, facing ") and label("MapTitle").ends_with("No map here"),
        "The Rope Guild hides the party's coordinates and the area map: " + label("Coordinates"))
    await press("CampaignTown/%Menu")
    await press("GameMenu/Menu/Options")
    var always: OptionButton = current_scene.get_node("GameMenu/Options/Gameplay/Scroll/Page/Choices/AlwaysShowPosition")
    always.select(0)
    always.item_selected.emit(0)
    await press("GameMenu/Options/Close")
    await press("GameMenu/Menu/Resume")

func face_west() -> void:
    for turn in range(4):
        if label("Coordinates").ends_with("West"): return
        await press("CampaignTown/%Right")
    require(false, "The party faces west")

# The choice to answer a prompt with: Bash or the wanted one when offered, and
# otherwise a peaceful one, fleeing roaming monsters, as quest_answer and
# peaceful choose in expedition_tests.cpp.
func answer(offered: Array, wanted: String) -> int:
    for choice in ["Bash", wanted]:
        if offered.has(choice): return offered.find(choice)
    if offered.size() == 4 and offered[0] == "Fight": return offered.find("Flee")
    for safe in ["NO", "LEAVE", "RUN", "GO", "NONE", "EXIT"]:
        if offered.has(safe): return offered.find(safe)
    return offered.size() - 1

# Steps west into Ohlo's room, bashing his relocked door, and answers each
# prompt. A failed Bash leaves the party where it stood; the visit ends once the
# party has moved or turned, or roaming monsters have started a fight. Returns
# every choice the game showed.
func visit_ohlo(wanted: String) -> Array:
    await face_west()
    var outside := label("Coordinates")
    var shown := []
    # Scripts run on the game's clock, a sixtieth of a second each frame: a minute.
    var give_up := Engine.get_process_frames() + 60 * 60
    while Engine.get_process_frames() < give_up:
        if not town().visible: return shown
        var continue_button: Button = town().get_node("%Continue")
        if continue_button.disabled:
            # The script is still playing, as when monsters approach.
            if (town().get_node("%Forward") as Button).disabled:
                await process_frame
                continue
            if label("Coordinates") != outside: return shown
            await press("CampaignTown/%Forward")
            continue
        var choices: ItemList = town().get_node("%Choices")
        if (town().get_node("%LeaveShop") as Button).is_visible_in_tree():
            # Ohlo's reward lies in a treasure: the selected member takes all
            # of it, then the party leaves.
            while choices.item_count > 0:
                var before := choices.item_count
                choices.select(0)
                await press("CampaignTown/%Continue")
                if choices.item_count == before: break
            await press("CampaignTown/%LeaveShop")
            if (town().get_node("%LeaveShop") as Button).is_visible_in_tree():
                await press("CampaignTown/%LeaveShop")
            continue
        var offered := []
        for i in range(choices.item_count): offered.append(choices.get_item_text(i))
        shown.append_array(offered)
        if not offered.is_empty(): choices.select(answer(offered, wanted))
        await press("CampaignTown/%Continue")
    require(false, "Ohlo's room event finished")
    return shown

# Loads a slot from the first screen and enters the district.
func load_from_title(slot: String) -> void:
    change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
    await press("Party")
    await press("PartyPanel/Load"); await open_slot(slot)
    await explore()

# Whether the visit ran its course: Ohlo sends the party back outside after the
# wanted choice, and otherwise it stands in his room. A fight or a flight from
# roaming monsters leaves it elsewhere.
func visit_completed(shown: Array, wanted: String) -> bool:
    var place := "Slums 14, 10 " if shown.has(wanted) else "Slums 13, 10 "
    return town().visible and label("Coordinates").begins_with(place)

# Visits Ohlo and saves the result. Each load rolls new dice, and some bring
# roaming monsters to his door: as a player would, load and try again.
func visit_and_save(wanted: String, loaded_slot: String, slot: String, copy: String) -> Array:
    for attempt in range(10):
        var shown := await visit_ohlo(wanted)
        if visit_completed(shown, wanted):
            await press("CampaignTown/%Menu")
            var save: Button = current_scene.get_node("GameMenu/Menu/Save")
            if not save.disabled:
                await save_as(slot, copy)
                return shown
        await load_from_title(loaded_slot)
    require(false, "A visit to Ohlo's room ends without a fight and can be saved")
    return []

func run_checks() -> void:
    require(not fixture.is_empty() and not output.is_empty(), "--ohlo-fixture and --ohlo-output required")
    DirAccess.make_dir_recursive_absolute(output)
    for slot in [FIXTURE_SLOT, HANDED_IN_SLOT, REVISITED_SLOT]:
        var path := slot_path(slot)
        DirAccess.make_dir_recursive_absolute(path.get_base_dir())
        for suffix in ["", ".bak"]:
            originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
            if FileAccess.file_exists(path + suffix): DirAccess.remove_absolute(path + suffix)
    var f := FileAccess.open(slot_path(FIXTURE_SLOT), FileAccess.WRITE); f.store_buffer(FileAccess.get_file_as_bytes(fixture)); f.close()
    root.gui_embed_subwindows = true
    TranslationServer.set_locale("en")
    await load_from_title(FIXTURE_SLOT)

    var shown := await visit_and_save("GIVE", FIXTURE_SLOT, HANDED_IN_SLOT, "handed-in.ogs")
    require(shown.has("GIVE"), "Ohlo asks for the potion")

    await press("CampaignTown/%Menu"); await press("GameMenu/Menu/Load"); await open_slot(HANDED_IN_SLOT)
    await explore()
    shown = await visit_and_save("GIVE", HANDED_IN_SLOT, REVISITED_SLOT, "revisited.ogs")
    require(not shown.has("GIVE"), "After the reload Ohlo does not ask for the potion again")
    restore_files()
    print("Ohlo save route passed")
    quit(0)
