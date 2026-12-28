extends SceneTree

const EXPLORATION_INPUT = preload("exploration_test_input.gd")

# Audits the game's screens for broken layout (tests/ui_audit_checks.gd) at
# three window sizes in English, Spanish and French, plus Spanish at 200% text in
# the smallest window (and the Slums town, story and fight in French there).
# It fails on any finding. Screens covered include the startup screen and the
# combat screen in the play-test fights; with the original files
# (OPENGOLD_GAME_DIR), character creation and the party; with
# Slums saves (--slums-fixtures or OPENGOLD_SLUMS_FIXTURES, written by
# opengold_expedition_tests), the town, a story choice and a campaign fight.
# --part=es audits one part alone, as each of the suite's checks does: a
# locale at the three sizes ("en", "es", "fr") or "large-text", the 200% pass.
# --audit-out=DIR also writes each screen's control tree as JSON there;
# --capture=DIR, run in a window (not --headless), saves a screenshot of each
# screen for tools/ui_snapshots.py to compare.
#   godot --headless --path src/OpenGoldBox/godot --script $PWD/tests/ui_audit.gd -- \
#       --playtest-fixtures=build/playtest-fixtures [--slums-fixtures=DIR] [--part=es] [--audit-out=DIR]
const SIZES := [Vector2i(1120, 800), Vector2i(1600, 1000), Vector2i(1920, 1080)]
const LOCALES := ["en", "es", "fr"]
const LARGE_TEXT := "large-text"

var checks: GDScript
var locale := "en"
var part := ""
var fixtures := ""
var slums := ""
var out := ""
var capture := ""
var findings := PackedStringArray()
var audited := []
var save_path := ""
# The game's own clock, which its scripts and fights run on. The checks run
# under --fixed-fps, but tools/ui_snapshots.py runs in a window without it, where
# a count of frames is no measure of the game's time.
var game_seconds := 0.0
var original: Variant = null

func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--playtest-fixtures="): fixtures = arg.trim_prefix("--playtest-fixtures=")
        if arg.begins_with("--audit-out="): out = arg.trim_prefix("--audit-out=")
        if arg.begins_with("--capture="): capture = arg.trim_prefix("--capture=")
        if arg.begins_with("--slums-fixtures="): slums = arg.trim_prefix("--slums-fixtures=")
        if arg.begins_with("--part="): part = arg.trim_prefix("--part=")
    if slums.is_empty(): slums = OS.get_environment("OPENGOLD_SLUMS_FIXTURES")
    checks = load(get_script().resource_path.get_base_dir().path_join("ui_audit_checks.gd"))
    call_deferred("run")

func _process(delta: float) -> bool:
    game_seconds += delta
    return false

func settle(frames := 8) -> void:
    for frame in range(frames): await process_frame

# Audits what is on screen now under `label`, at the current size and locale.
# A screen opened over another (the party, the town, a campaign fight) is
# audited alone: the one beneath stays in the tree but out of sight.
func audit(label: String, screen: Node = null) -> void:
    await settle()
    if screen == null: screen = current_scene
    if not audited.has(label): audited.append(label)
    var name := "%s@%dx%d/%s" % [label, root.size.x, root.size.y, TranslationServer.get_locale()]
    if root.get_node("DisplayLayout").percent != 100:
        name += "-%dpct" % root.get_node("DisplayLayout").percent
    for finding in checks.audit(screen, root.get_visible_rect().size):
        findings.append(name + ": " + finding)
    var file_name := name.replace("/", "-").replace("@", "-")
    if not out.is_empty():
        var file := FileAccess.open(out.path_join(file_name + ".json"), FileAccess.WRITE)
        file.store_string(JSON.stringify(checks.dump(screen), "  ")); file.close()
    if not capture.is_empty():
        RenderingServer.force_draw()
        var image := root.get_texture().get_image()
        if image == null:
            findings.append("--capture needs a window, not --headless"); return
        image.save_png(capture.path_join(file_name + ".png"))

# The game sets its language from the settings as a scene loads; the audit's
# language is set after.
func open(scene: String) -> void:
    change_scene_to_file(scene)
    await settle(12)
    TranslationServer.set_locale(locale)
    await settle()

func load_fixture(name: String) -> bool:
    var bytes := FileAccess.get_file_as_bytes(fixtures.path_join(name + ".save"))
    if bytes.is_empty():
        findings.append("missing play-test fixture " + name); return false
    var file := FileAccess.open(save_path, FileAccess.WRITE); file.store_buffer(bytes); file.close()
    current_scene.get_node("Load").pressed.emit()
    await settle()
    return true

func press(path: String) -> void:
    var button: Button = current_scene.get_node(path)
    if button.disabled:
        findings.append("cannot press " + path); return
    if button.is_visible_in_tree():
        button.pressed.emit()
    elif not EXPLORATION_INPUT.move(root, button.name):
        return
    await settle()

func town() -> Control:
    return current_scene.get_node("CampaignTown")

func in_combat() -> bool:
    return current_scene.has_node("CampaignCombat") and current_scene.get_node("CampaignCombat").is_visible_in_tree()

# Loads a Slums save through Load game, as a player would.
func load_slums(name: String) -> bool:
    var slot := "UI audit " + name
    var path := ProjectSettings.globalize_path("user://saves/" + slot.to_utf8_buffer().hex_encode() + ".ogs")
    var bytes := FileAccess.get_file_as_bytes(slums.path_join(name + ".ogs"))
    if bytes.is_empty():
        findings.append("missing Slums fixture " + name); return false
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    var file := FileAccess.open(path, FileAccess.WRITE); file.store_buffer(bytes); file.close()
    await press("PartyPanel/Load")
    var list: ItemList = current_scene.get_node("SaveSlots/Slots")
    for i in range(list.item_count):
        if list.get_item_text(i) == slot:
            list.select(i); list.item_selected.emit(i)
    await press("SaveSlots/Action"); await press("SaveSlots/Action")
    if not town().visible: await press("PartyPanel/ActionRow2/Explore")
    return town().visible

# Keeps the party's Initiative and waits for a turn the player controls, which
# End shows, for up to five minutes of the fight's clock.
func reach_party_turn(combat: Control) -> bool:
    var initiative: Window = combat.get_node("InitiativeChoice")
    var end: Button = combat.get_node("%End")
    var decline: Button = combat.get_node("%Decline")
    var give_up := game_seconds + 300
    while game_seconds < give_up:
        if initiative.visible:
            (initiative.get_node("Keep") as Button).pressed.emit(); await settle()
        elif end.is_visible_in_tree():
            return true
        elif decline.is_visible_in_tree():
            decline.pressed.emit(); await settle()
        else:
            await process_frame
    findings.append("the hobgoblins' fight never reached a party turn: " + combat.get_node("StatusStack/Turn").text)
    return false

# The town, then the hobgoblins' story with its choices, then their fight.
func campaign(conditions := false) -> void:
    await open("res://scenes/character_creation.tscn")
    await press("Party")
    if not await load_slums("hobgoblins-conditions" if conditions else "hobgoblins"): return
    if not conditions:
        await audit("town", town())
    for step in range(3):
        await press("CampaignTown/%Forward")
        if not (town().get_node("%Continue") as Button).disabled or in_combat(): break
    if not conditions:
        await audit("story", town())
    if root.get_node("DisplayLayout").percent == 200:
        var passage: RichTextLabel = town().get_node("%Dialogue")
        var proceed: Button = town().get_node("%Continue")
        if str(passage.call("current_passage")).is_empty() or not passage.scroll_active:
            findings.append("The hobgoblin passage is missing at 200% in " + locale)
        var modal: Window = town().get_node("%ChoiceModal")
        var inside := Rect2(Vector2.ZERO, Vector2(modal.size)) if modal.visible else root.get_visible_rect()
        if proceed.disabled or not inside.grow(1).encloses(proceed.get_global_rect()):
            findings.append("The hobgoblin passage needs its response button at 200% in " + locale)
    var fight_choices := ["FIGHT", "BASH", str(TranslationServer.translate("Fight")).to_upper(), str(TranslationServer.translate("Bash")).to_upper()]
    var give_up := game_seconds + 90
    while game_seconds < give_up:
        if in_combat(): break
        var choices: ItemList = town().get_node("%Choices")
        for i in range(choices.item_count):
            if choices.get_item_text(i).to_upper() in fight_choices:
                choices.select(i)
        var continue_button: Button = town().get_node("%Continue")
        if continue_button.disabled:
            await process_frame
        else:
            continue_button.pressed.emit(); await settle(20)
    if not in_combat():
        findings.append("the hobgoblins' fight did not start"); return
    var combat := current_scene.get_node("CampaignCombat")
    if not conditions and (combat.get_node("InitiativeChoice") as Window).visible:
        await audit("campaign-initiative", combat)
    if not await reach_party_turn(combat): return
    if conditions:
        await combat_conditions(combat)
        return
    await audit("campaign-combat", combat)
    if root.get_node("DisplayLayout").percent == 200:
        var rows: ScrollContainer = combat.get_node("PartyRowsBounds")
        var slot: int = rows.get("_acting_slot")
        var hp := rows.get_node_or_null("Cards/Member%d/PartyHP%d" % [slot, slot]) as RichTextLabel
        if hp == null or not rows.get_global_rect().encloses(hp.get_global_rect()):
            findings.append("The acting character's HP and AC must be in view at 200% in " + locale)
    (combat.get_node("%Quick") as Button).pressed.emit()
    await audit("campaign-combat-quick", combat)

func combat_conditions(combat: Control) -> void:
    var rows: ScrollContainer = combat.get_node("PartyRowsBounds")
    await audit("combat-conditions", combat)
    var entries: Array = rows.get("_rows")
    var healthy_hp := {}
    var affected: Array[int] = []
    for slot in entries.size():
        if entries[slot].is_empty():
            continue
        var stats := rows.get_node("Cards/Member%d/PartyHP%d" % [slot, slot]) as RichTextLabel
        var text := stats.get_parsed_text()
        var vitals := Vector2i(entries[slot]["hp"], entries[slot]["maximum"])
        if text.contains("Â·"):
            findings.append("The status separator must render as a middle dot")
        if text.contains("Poisoned"):
            if slot != rows.get("_acting_slot"):
                affected.append(slot)
        elif slot not in [2, 3]:
            healthy_hp[vitals] = true
    var off_turn := -1
    for slot in affected:
        var vitals := Vector2i(entries[slot]["hp"], entries[slot]["maximum"])
        if healthy_hp.has(vitals):
            off_turn = slot
            break
    if off_turn < 0 or off_turn not in [2, 3]:
        findings.append("An off-turn Poisoned member needs a healthy counterpart with matching current and maximum HP")
        return
    var poisoned := rows.get_node("Cards/Member%d/PartyHP%d" % [off_turn, off_turn]) as RichTextLabel
    var card := poisoned.get_parent() as Button
    var visible_cards := rows.get_node("Cards").get_children().filter(
        func(node: Node) -> bool: return node is Button and node.visible)
    visible_cards.sort_custom(func(a: Button, b: Button) -> bool: return a.position.y < b.position.y)
    var previous := visible_cards.find(card) - 1
    if previous >= 0:
        visible_cards[previous].grab_focus()
        await send_key(root, KEY_TAB)
    else:
        card.grab_focus()
        await settle()
    if not card.has_focus() or not rows.get_global_rect().encloses(poisoned.get_global_rect()):
        findings.append("The off-turn condition must be visible on its focusable card")
    var give_up := game_seconds + 300
    var end: Button = combat.get_node("%End")
    while game_seconds < give_up and poisoned.get_parsed_text().contains("Poisoned"):
        var decline: Button = combat.get_node("%Decline")
        if decline.is_visible_in_tree() and not decline.disabled:
            decline.pressed.emit()
        elif end.is_visible_in_tree() and not end.disabled:
            end.pressed.emit()
        await create_timer(0.05).timeout
    # The card's tooltip is rebuilt when the combat view next draws.
    await process_frame
    if poisoned.get_parsed_text().contains("Poisoned") or card.tooltip_text.contains("Poisoned"):
        findings.append("The party card must clear Poisoned when its duration ends")

func drag(from: Vector2, to: Vector2) -> void:
    var down := InputEventMouseButton.new()
    down.button_index = MOUSE_BUTTON_LEFT; down.pressed = true
    down.position = from; down.global_position = from
    root.push_input(down, true); await settle(3)
    var motion := InputEventMouseMotion.new()
    motion.button_mask = MOUSE_BUTTON_MASK_LEFT
    motion.position = to; motion.global_position = to; motion.relative = to - from
    root.push_input(motion, true); await settle(3)
    var up := InputEventMouseButton.new()
    up.button_index = MOUSE_BUTTON_LEFT
    up.position = to; up.global_position = to
    root.push_input(up, true); await settle(3)

# Each page of character creation, taking the first choice where one is needed.
func creation_pages() -> void:
    var seen := {}
    for step in range(16):
        var page: String = (current_scene.get_node("PageTitle") as Label).text
        if not seen.has(page):
            seen[page] = true
            await audit("creation-%d" % seen.size())
        if current_scene.get_node("Attributes").visible:
            await audit("creation-points")
            await preload("creation_points.gd").finish(self)
            await settle()
            continue
        # The first page needs a name before Next.
        var name_edit: LineEdit = current_scene.get_node("Name")
        if name_edit.is_visible_in_tree() and name_edit.text.is_empty():
            name_edit.text = "Audit"; name_edit.text_changed.emit(name_edit.text); await settle()
        # The ability page: roll, then drag each die onto its ability. In a
        # narrow window or at large text the page is a column that scrolls,
        # so each row is brought into view first, as a player scrolls to it.
        var roll: Button = current_scene.get_node("Roll")
        if roll.is_visible_in_tree() and current_scene.get_node("Next").disabled:
            roll.pressed.emit(); await settle()
            for i in range(6):
                var die: Control = current_scene.get_node("Dice%d" % i)
                current_scene.get_node("LargeTextForm").reveal(die); await settle(2)
                await drag(die.get_global_rect().get_center(),
                    current_scene.get_node("Score%d" % i).get_global_rect().get_center())
        var choices: ItemList = current_scene.get_node("Choices")
        if choices.is_visible_in_tree() and choices.item_count and not choices.is_anything_selected():
            choices.select(0); choices.item_selected.emit(0); await settle()
        var next: Button = current_scene.get_node("Next")
        if next.disabled or not next.is_visible_in_tree(): return
        next.pressed.emit(); await settle()

func level_up_lab() -> void:
    await open("res://scenes/level_up_lab.tscn")
    await audit("level-up-lab")
    var klass: OptionButton = current_scene.get_node("%Class")
    var wizard := -1
    for i in range(klass.item_count):
        if str(klass.get_item_metadata(i)) == "wizard": wizard = i
    if wizard < 0:
        findings.append("level-up lab has no Wizard choice"); return
    klass.select(wizard)
    (current_scene.get_node("%CurrentLevel") as OptionButton).select(2)
    await press("%CreateCharacter")
    await press("%ViewCharacter")
    await audit("level-up-character-sheet", current_scene.get_node("CharacterSheet"))
    await press("CharacterSheet/Close")
    await press("%SaveCharacter")
    await audit("level-up-save-character", current_scene.get_node("SaveSlots"))
    await press("SaveSlots/Cancel")
    await press("%LoadCharacter")
    await audit("level-up-load-character", current_scene.get_node("SaveSlots"))
    await press("SaveSlots/Cancel")
    await press("%OpenLevelUp")
    await audit("level-up-dialog", current_scene.get_node("LevelUp"))
    await press("LevelUp/Confirm")
    if current_scene.get_node("LevelUp/SpellChoicesPage").visible:
        await audit("level-up-spell-page", current_scene.get_node("LevelUp"))
    else:
        findings.append("Wizard level-up did not open its spell-choice page")

func screens() -> void:
    await open("res://scenes/startup.tscn"); await audit("startup")
    await level_up_lab()
    if not OS.get_environment("OPENGOLD_GAME_DIR").is_empty():
        await open("res://scenes/character_creation.tscn")
        await creation_pages()
        await open("res://scenes/character_creation.tscn")
        current_scene.get_node("Party").pressed.emit()
        await audit("party", current_scene.get_node("PartyPanel"))
    if not slums.is_empty(): await campaign()
    await open("res://scenes/combat_demo.tscn")
    current_scene.set_process(false)
    await audit("combat")
    if fixtures.is_empty(): return
    for fixture in ["gear-torch", "gear-ally", "bandage", "morale-panic", "flee"]:
        if await load_fixture(fixture): await audit("combat-" + fixture)
    # A member's turn played by the computer (Quick): Take control and Quick magic.
    if await load_fixture("gear-ally"):
        current_scene.get_node("%Quick").pressed.emit()
        await audit("combat-quick")

func send_key(window: Window, code: Key) -> void:
    for down in [true, false]:
        var event := InputEventKey.new()
        event.keycode = code
        event.pressed = down
        window.push_input(event, true)
        await settle(2)


func keyboard_game_picker() -> void:
    await open("res://scenes/startup.tscn")
    await send_key(root, KEY_SPACE)
    await press("MainMenu/Buttons/PickGame")
    var picker: Window = current_scene.get_node("GamePicker")
    var back: Button = picker.get_node("Buttons/Back")
    var bar: VScrollBar = picker.get_node("LargeTextForm/FormScrollBar")
    var visible_area := Rect2(Vector2.ZERO, Vector2(picker.size))
    if root.size != Vector2i(1120, 800) or root.get_node("DisplayLayout").percent != 200 or TranslationServer.get_locale() != "es":
        findings.append("Game picker did not retain the Spanish 1120x800 200% configuration"); return
    if not picker.visible or not bar.visible or visible_area.encloses(back.get_global_rect()):
        findings.append("Large-text game picker must open with Back below the visible page"); return
    var games: Control = picker.get_node("Buttons/Games")
    if back.position.y - games.get_rect().end.y < 24 or back.theme_type_variation != &"PickerBack":
        findings.append("Game picker Back needs its own spacing and style"); return
    var buttons: Array[Node] = picker.get_node("Buttons/Games").find_children("*", "Button", false, false)
    var game_face := (buttons.front() as Button).get_theme_stylebox("normal") as StyleBoxFlat
    var back_face := back.get_theme_stylebox("normal") as StyleBoxFlat
    if game_face == null or back_face == null or game_face.bg_color == back_face.bg_color:
        findings.append("Game picker Back needs a distinct button color"); return
    buttons.append(back)
    for button in buttons:
        if picker.gui_get_focus_owner() != button or not visible_area.encloses(button.get_global_rect()):
            findings.append("Tab did not show and focus game picker button " + str(button.name)); return
        if button != back: await send_key(picker, KEY_TAB)
    if bar.value <= 0:
        findings.append("Tab did not scroll to Back"); return
    await audit("keyboard-game-picker", picker)
    await send_key(picker, KEY_ENTER)
    if picker.visible or not current_scene.get_node("MainMenu").visible:
        findings.append("Enter on Back did not return to the main menu")


func large_spanish_text() -> void:
    # Give this pass its own settings even when someone runs the audit by hand.
    var temp := DirAccess.create_temp("opengold-ui-audit")
    if not temp:
        findings.append("Could not create temporary settings for the large-text audit"); return
    var settings := temp.get_current_dir().path_join("settings.cfg")
    var previous_path := OS.get_environment("OPENGOLD_SETTINGS_FILE")
    var had_path := OS.has_environment("OPENGOLD_SETTINGS_FILE")
    OS.set_environment("OPENGOLD_SETTINGS_FILE", settings)
    var config := ConfigFile.new()
    config.set_value("interface", "language", "es")
    var display := root.get_node("DisplayLayout")
    var previous_percent: int = display.percent
    locale = "es"
    root.size = Vector2i(1120, 800)
    if config.save(settings) != OK or not display.set_text_size(200):
        findings.append("Could not configure Spanish at 200% text")
    else:
        await screens()
        await keyboard_game_picker()
        # French runs longest on the town's commands and footer.
        if not slums.is_empty():
            locale = "fr"
            await campaign()
        display.set_text_size(previous_percent)
        if not slums.is_empty():
            config.set_value("interface", "language", "en")
            config.set_value("step_time", "POOLRAD", 6)
            # A load rolls new dice except on Easy, and the hobgoblins could then
            # wound the healthy members the check compares with.
            config.set_value("game", "difficulty", "easy")
            if config.save(settings) == OK:
                locale = "en"
                root.size = Vector2i(1920, 1080)
                await campaign(true)
            else:
                findings.append("Could not configure the six-second approach to the condition check")
    if had_path: OS.set_environment("OPENGOLD_SETTINGS_FILE", previous_path)
    else: OS.unset_environment("OPENGOLD_SETTINGS_FILE")


func run() -> void:
    root.gui_embed_subwindows = true
    save_path = ProjectSettings.globalize_path("user://checks/combat.save")
    original = FileAccess.get_file_as_bytes(save_path) if FileAccess.file_exists(save_path) else null
    DirAccess.make_dir_recursive_absolute(save_path.get_base_dir())
    if not out.is_empty(): DirAccess.make_dir_recursive_absolute(out)
    if not capture.is_empty(): DirAccess.make_dir_recursive_absolute(capture)
    if not part.is_empty() and part != LARGE_TEXT and not LOCALES.has(part):
        findings.append("--part names no part of the audit: " + part)
    for language in LOCALES:
        if not part.is_empty() and part != language: continue
        locale = language
        for size in SIZES:
            root.size = size
            await screens()
    if part.is_empty() or part == LARGE_TEXT: await large_spanish_text()
    if original == null:
        if FileAccess.file_exists(save_path): DirAccess.remove_absolute(save_path)
    else:
        var restore := FileAccess.open(save_path, FileAccess.WRITE); restore.store_buffer(original); restore.close()
    for finding in findings: print("UI: " + finding)
    if findings.is_empty():
        # The screens covered, so a run that skipped some cannot pass unseen.
        print("UI audit passed: " + ", ".join(audited))
        quit(0)
    else:
        print("UI audit found %d problems" % findings.size())
        quit(1)
