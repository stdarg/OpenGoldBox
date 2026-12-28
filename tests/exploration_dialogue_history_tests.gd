extends "save_fixture.gd"

const SAVED := "Dialogue history fixture"
const LEGACY := "Dialogue legacy fixture"
const DIARY := "CampaignTown/%Dialogue"
const OPTION := "GameMenu/Options/Interface/Page/Choices/DialogueHistorySize"
const INITIAL := "Read a proclamation.\nMet Éloïse."
var fixture := ""


func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--dialogue-fixture="):
            fixture = arg.trim_prefix("--dialogue-fixture=")
    call_deferred("run_checks")


func press(path: String) -> void:
    var button: Button = current_scene.get_node(path)
    require(not button.disabled, "Enabled control: " + path)
    button.pressed.emit()
    await process_frame


func begin_view(slot: String) -> void:
    require(change_scene_to_file("res://scenes/character_creation.tscn") == OK,
        "Open a fresh campaign view")
    await scene_changed
    await press("Party")
    await load_fixture_slot(slot)
    await press("PartyPanel/ActionRow2/Explore")


func write_fixture(label: String) -> String:
    var path := ProjectSettings.globalize_path("user://saves/" + label.to_utf8_buffer().hex_encode() + ".ogs")
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    originals[path] = FileAccess.get_file_as_bytes(path) if FileAccess.file_exists(path) else null
    var output := FileAccess.open(path, FileAccess.WRITE)
    require(output != null and output.store_buffer(FileAccess.get_file_as_bytes(fixture)),
        "Install exploration fixture " + label)
    output.close()
    return path


func run_checks() -> void:
    root.gui_embed_subwindows = true
    TranslationServer.set_locale("en")
    require(FileAccess.file_exists(fixture), "The Original Rules exploration fixture is required")
    var save := write_fixture(SAVED)
    var diary_path := save + ".dialogue.txt"
    var legacy := write_fixture(LEGACY) + ".dialogue.txt"
    for file in [diary_path, legacy, diary_path + ".bak", legacy + ".bak"]:
        originals[file] = FileAccess.get_file_as_bytes(file) if FileAccess.file_exists(file) else null
    var text_file := FileAccess.open(diary_path, FileAccess.WRITE)
    require(text_file != null, "The history file is writable")
    text_file.store_string(INITIAL)
    text_file.close()
    require(GameLifecycle.dialogue_history_limit_bytes() == 512 * 1024, "Default is 512 KiB")
    await begin_view(SAVED)
    var log_box: RichTextLabel = current_scene.get_node(DIARY)
    require(log_box.get_parsed_text() == INITIAL, "A new exploration view restores the plain text")

    log_box.call("set_history_limit", 11)
    log_box.call("show_passage", "Found a door.")
    log_box.call("show_passage", "Éloïse.")
    require(log_box.get_parsed_text() == "Éloïse.", "The oldest lines roll off but the newest survives")
    log_box.call("show_passage", "ééééééé")
    require(log_box.get_parsed_text() == "ééééé", "Oversized lines retain a valid UTF-8 suffix")

    await press("CampaignTown/%Menu")
    await press("GameMenu/Menu/Options")
    await press("GameMenu/Options/InterfaceTab")
    var option: OptionButton = current_scene.get_node(OPTION)
    require(option.item_count == 5 and option.selected == 0, "The five doubling sizes start at 512 KiB")
    option.select(2)
    option.item_selected.emit(2)
    require(GameLifecycle.dialogue_history_limit_bytes() == 2 * 1024 * 1024 and
        log_box.get("_limit") == 2 * 1024 * 1024, "The chosen size is saved and applies immediately")
    await press("GameMenu/Options/Close")
    await press("GameMenu/Menu/Resume")

    log_box.call("restore_history", INITIAL)
    log_box.call("show_passage", "Found the City Hall.")
    var expected := INITIAL + "\nFound the City Hall."
    await begin_view(LEGACY)
    require(FileAccess.get_file_as_string(diary_path) == expected,
        "Leaving the previous game flushes its latest bounded text")
    log_box = current_scene.get_node(DIARY)
    require(not log_box.get_parsed_text().contains("Éloïse."), "A legacy slot opens with its own history")
    await begin_view(SAVED)
    require(current_scene.get_node(DIARY).get_parsed_text() == expected,
        "Returning to the original save restores its new history without duplication")
    require(change_scene_to_file("res://scenes/character_creation.tscn") == OK, "Close the test campaign")
    await scene_changed
    restore_files()
    print("Exploration dialogue history passed")
    quit(0)
