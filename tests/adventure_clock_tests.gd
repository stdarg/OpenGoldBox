extends "save_fixture.gd"

const SLOT := "Adventure clock fixture"
const CLOCK_OPTION := "GameMenu/Options/Interface/Page/Choices/AdventureClock"
var fixture := ""

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--clock-fixture="):
            fixture = arg.trim_prefix("--clock-fixture=")
    call_deferred("run_checks")

func press(path: String) -> void:
    var button: Button = current_scene.get_node(path)
    require(not button.disabled, "Enabled control: " + path)
    button.pressed.emit()
    await process_frame

func load_exploration() -> void:
    require(change_scene_to_file("res://scenes/character_creation.tscn") == OK,
            "The character creation scene can be opened")
    await scene_changed
    await press("Party")
    await load_fixture_slot(SLOT)
    await press("PartyPanel/ActionRow2/Explore")

func clock() -> String:
    return current_scene.get_node("CampaignTown/%Coordinates").text

func select_format(index: int, expected: String) -> void:
    await press("CampaignTown/%Menu")
    await press("GameMenu/Menu/Options")
    await press("GameMenu/Options/InterfaceTab")
    var format: OptionButton = current_scene.get_node(CLOCK_OPTION)
    require(format.get_item_count() == 3, "Interface offers all three clock formats")
    format.select(index)
    format.item_selected.emit(index)
    require(clock().ends_with(expected), "The exploration clock updates immediately to " + expected)
    await press("GameMenu/Options/Close")
    await press("GameMenu/Menu/Resume")

func press_key(keycode: Key, viewport: Viewport) -> void:
    var key := InputEventKey.new()
    key.keycode = keycode
    key.pressed = true
    viewport.push_input(key)
    await process_frame
    key.pressed = false
    viewport.push_input(key)

func check_wait(hour: int, minute: String) -> void:
    const WAIT := "CampaignTown/WaitDialog"
    var start := clock()
    var position_and_facing := start.substr(0, start.length() - 5)
    var dialog: Window = current_scene.get_node(WAIT)
    await press("CampaignTown/%Wait")
    require(dialog.visible and dialog.exclusive, "The toolbar opens a modal wait dialog")
    var current: Label = dialog.get_node("Content/Current")
    var projected: Label = dialog.get_node("Content/Projected")
    require(current.text.ends_with("%02d:%s" % [hour, minute]), "Wait shows the current game time")
    var hours: SpinBox = dialog.get_node("Content/Duration/Hours")
    hours.value = 25
    require(projected.text.ends_with("tomorrow") or projected.text.ends_with("in 2 days"),
            "Waiting more than a day previews the day rollover: " + projected.text)
    await press(WAIT + "/Content/Actions/Cancel")
    require(not dialog.visible and clock() == start, "Cancel preserves the clock, position and facing")
    await press_key(KEY_T, root)
    require(dialog.visible and hours.value == 1, "Plain T opens the same dialog with a fresh duration")
    await press_key(KEY_ESCAPE, root)
    require(not dialog.visible and clock() == start, "Escape cancels Wait")
    await press_key(KEY_T, root)
    hours.value = 24 - hour
    await process_frame
    require(projected.text.contains("00:" + minute) and projected.text.ends_with("tomorrow"),
            "The preview shows midnight of the next day: " + projected.text)
    await press(WAIT + "/Content/Actions/Confirm")
    require(not dialog.visible and clock() == position_and_facing + "00:" + minute,
            "Confirm advances to midnight and keeps position and facing: " + clock())
    await press_key(KEY_T, root)
    hours.value = 7
    await process_frame
    require(projected.text.contains("07:" + minute) and projected.text.ends_with("today"),
            "Same-day preview shows the selected time")
    await press(WAIT + "/Content/Actions/Confirm")
    require(clock() == position_and_facing + "07:" + minute, "Confirm also works within the same day")
    await press("CampaignTown/%Menu")
    await press_key(KEY_T, root)
    require(not dialog.visible, "T does not open Wait over the game menu")
    await press("GameMenu/Menu/Resume")

func run_checks() -> void:
    require(FileAccess.file_exists(fixture), "The Original Rules exploration fixture is required")
    root.gui_embed_subwindows = true
    TranslationServer.set_locale("en")
    var path := ProjectSettings.globalize_path("user://saves/" + SLOT.to_utf8_buffer().hex_encode() + ".ogs")
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    originals[path] = FileAccess.get_file_as_bytes(path) if FileAccess.file_exists(path) else null
    var output := FileAccess.open(path, FileAccess.WRITE)
    output.store_buffer(FileAccess.get_file_as_bytes(fixture))
    output.close()

    await load_exploration()
    var time_pattern := RegEx.create_from_string(" ([0-2][0-9]):([0-5][0-9])$")
    var initial := time_pattern.search(clock())
    require(initial != null, "The original Pool of Radiance clock uses 24-hour time: " + clock())
    var hour := int(initial.get_string(1))
    var military := "%02d:%s" % [hour, initial.get_string(2)]
    var meridiem := "AM" if hour < 12 else "PM"
    var standard := "%d:%s %s" % [12 if hour % 12 == 0 else hour % 12, initial.get_string(2), meridiem]
    await select_format(1, standard)
    var preferences := ConfigFile.new()
    require(preferences.load(OS.get_environment("OPENGOLD_SETTINGS_FILE")) == OK and
            preferences.get_value("interface", "adventure_clock_format", "") == "12-hour",
            "The chosen format is saved as an interface preference")
    await load_exploration()
    require(clock().ends_with(standard), "A fresh exploration view uses the saved format")
    await select_format(2, military)
    await select_format(0, military)
    await check_wait(hour, initial.get_string(2))
    restore_files()
    print("Adventure clock checks passed")
    quit(0)
