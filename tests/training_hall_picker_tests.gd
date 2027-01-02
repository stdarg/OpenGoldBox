extends "training_hall_view_tests.gd"

# Original-data integration (#1462): the original rules' halls of New Phlan
# list only the members they train now. The saves are written by
# opengold_expedition_tests (OPENGOLD_HALL_PICKER_FIXTURES): its mixed party
# (hall_trainees) at the Clerics', Magic-Users' and Thieves' doors, and six
# fighters with the experience at the Fighters'. Mira the magic-user, Tanis the
# fighter/magic-user, Arden the fighter, Mara the cleric and Rowan the Paladin
# have the experience for a level; Novice the magic-user has none.
# Run with --hall-fixtures=<folder>; --paladins-off says the settings file
# turned Pool of Radiance's Enable Paladins off. --shots=DIR saves screenshots.
var fixtures := ""
var paladins := true

func rows() -> Array:
    return range(choices().item_count).map(func(i): return choices().get_item_text(i))

func gold() -> int:
    var amount := RegEx.create_from_string(r"([0-9][0-9,.]*)")
    return int(amount.search(town().get_node("%MapGold").text).get_string(1).replace(",", "").replace(".", ""))

# Loads the hall's save, steps through its door and answers its question.
func enter(save: String, classes: String) -> void:
    var f := FileAccess.open(slot_path(SLOT), FileAccess.WRITE)
    f.store_buffer(FileAccess.get_file_as_bytes(fixtures.path_join(save))); f.close()
    change_scene_to_file("res://scenes/character_creation.tscn"); await settle()
    await press("Party")
    await press("PartyPanel/Load"); await open_slot(SLOT)
    await press("PartyPanel/ActionRow2/Explore")
    await ask_to_train("YES")
    require(dialogue().contains("'WE TRAIN ONLY %s HERE. DO YOU WANT TO TRAIN?'" % classes),
        "The hall's greeting names %s: %s" % [classes, dialogue()])
    await choose("YES")

# The list and its message stay inside the window at this text size.
func require_fits(percent: int, what: String) -> void:
    var view := root.get_visible_rect().grow(1)
    var passage: Control = town().get_node("%ChoicePassage")
    var shown: Control = passage if passage.is_visible_in_tree() else town().get_node("%Dialogue")
    require(view.encloses(shown.get_global_rect()) and
        (not choices().is_visible_in_tree() or view.encloses(choices().get_global_rect())),
        "%s fits the window at %d%% text (%s, list %s in %s)" %
            [what, percent, shown.get_global_rect(), choices().get_global_rect(), view])

func check_magic_users(percent: int) -> void:
    await enter("magic-users.ogs", "MAGIC USERS")
    require(rows() == ["Mira", "Tanis", "Leave"] and dialogue().contains("Who will train?"),
        "The Magic-Users' Hall lists the two members it can train: %s / %s" % [rows(), dialogue()])
    require_fits(percent, "The Magic-Users' list")
    await capture("picker-%d-1-magic-users" % percent)
    var before := gold()
    await choose("Tanis")
    require(dialogue().contains("a level 2 Magic-User") and not dialogue().contains("Fighter"),
        "The fighter/magic-user will rise as a magic-user alone: " + dialogue())
    await choose("Train")
    require(dialogue().contains("Choose a spell"), "The new magic-user level learns a spell: " + dialogue())
    choices().select(0)
    await press("CampaignTown/%Continue")
    for frame in range(20): await process_frame
    require(dialogue().contains("Tanis has trained") and gold() == before - 1000 and
        rows() == ["Mira", "Leave"],
        "Tanis trains for 1000 gp and leaves the list: %s / %s / %d" % [dialogue(), rows(), gold()])
    await choose("Leave")

func check_clerics(percent: int) -> void:
    await enter("clerics.ogs", "CLERICS AND PALADINS" if paladins else "CLERICS")
    require(rows() == (["Mara", "Rowan", "Leave"] if paladins else ["Mara", "Leave"]),
        "The Clerics' Hall lists clerics%s: %s" % [" and Paladins" if paladins else " alone", rows()])
    require_fits(percent, "The Clerics' list")
    await capture("picker-%d-2-clerics-%s" % [percent, "paladins" if paladins else "alone"])
    if paladins:
        await choose("Rowan")
        require(dialogue().contains("a level 2 Paladin"), "The Paladin will rise as a Paladin: " + dialogue())
        await choose("Train")
        require(dialogue().contains("Rowan has trained") and rows() == ["Mara", "Leave"],
            "The Clerics' Hall trains the Paladin: %s / %s" % [dialogue(), rows()])
    await choose("Leave")

func check_fighters(percent: int) -> void:
    await enter("fighters.ogs", "FIGHTERS AND PALADINS" if paladins else "FIGHTERS")
    require(rows() == ["Arden", "Bryn", "Cora", "Darin", "Elin", "Fenn", "Leave"],
        "The Fighters' Hall lists its six fighters with the experience: " + str(rows()))
    require_fits(percent, "The Fighters' list")
    await capture("picker-%d-3-fighters" % percent)
    await choose("Leave")

func check_thieves(percent: int) -> void:
    await enter("thieves.ogs", "THIEVES")
    var nobody := "No one in the party can train here now." if TranslationServer.get_locale() == "en" \
        else "Nadie del grupo puede entrenar aquí ahora."
    var leave := "Leave" if TranslationServer.get_locale() == "en" else "Salir"
    require(rows() == [leave] and dialogue().contains(nobody),
        "The Thieves' Hall says it can train no one here: %s / %s" % [rows(), dialogue()])
    require_fits(percent, "The empty hall's message")
    await capture("picker-%d-4-thieves-%s" % [percent, TranslationServer.get_locale()])
    await choose(leave)
    for frame in range(60): await process_frame
    require(not choices().visible or choice_index(leave) < 0, "The party dismisses the empty list")

func run_checks() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--hall-fixtures="): fixtures = arg.trim_prefix("--hall-fixtures=")
        if arg == "--paladins-off": paladins = false
    require(not fixtures.is_empty(), "--hall-fixtures required")
    var path := slot_path(SLOT)
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    for suffix in ["", ".bak"]:
        originals[path + suffix] = FileAccess.get_file_as_bytes(path + suffix) if FileAccess.file_exists(path + suffix) else null
    root.gui_embed_subwindows = true
    root.size = Vector2i(1920, 1080)
    TranslationServer.set_locale("en")
    var display := root.get_node("DisplayLayout")
    var text_size: int = display.percent
    for percent in [100, 200]:
        require(display.set_text_size(percent), "Set the text size for the hall lists")
        await settle()
        await check_clerics(percent)
        if paladins:
            await check_magic_users(percent)
            await check_fighters(percent)
            for locale in ["en", "es"]:
                TranslationServer.set_locale(locale)
                await check_thieves(percent)
            TranslationServer.set_locale("en")
    display.set_text_size(text_size)
    restore_files()
    print("Training hall picker checks passed: Paladins " + ("on" if paladins else "off"))
    quit(0)
