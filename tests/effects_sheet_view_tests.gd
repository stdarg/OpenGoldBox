extends "save_fixture.gd"

# The effects at work on a member (#1258), on the exploration screen as a
# player sees them: opengold_character_sheet_tests writes a party of four, one
# under six effects, one downed and blinded, one dead and one with nothing.
# The last has a level to gain, which a badge on its portraits says; so does
# the dead one, who cannot.
const SLOT := "Effects fixture"
const MIRA := ["Bless", "Protection from Evil", "Resist Fire", "Invisible", "Mirror Image", "Blinded"]
var fixture := ""
var capture := ""


func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--sheet-fixture="):
            fixture = arg.trim_prefix("--sheet-fixture=").get_base_dir().path_join("effects.ogs")
        # --capture=<folder> saves the pictures a reviewer compares.
        if arg.begins_with("--capture="):
            capture = arg.trim_prefix("--capture=")
    call_deferred("run_checks")


func settle(frames := 8) -> void:
    for frame in range(frames):
        await process_frame


func press(path: String) -> void:
    var button: Button = current_scene.get_node(path)
    require(not button.disabled, "Disabled control: " + path)
    button.pressed.emit()
    await settle()


func member(slot: int) -> Button:
    return current_scene.get_node("CampaignTown/%PartyList/Rows/Member" + str(slot))


func status(slot: int) -> String:
    return (member(slot).get_node("Status") as Label).text


func resize(width: int, height: int, percent := 100) -> void:
    root.size = Vector2i(width, height)
    require(root.get_node("DisplayLayout").set_text_size(percent), "Set the text size")
    await settle()


func shoot(picture: String) -> void:
    if capture.is_empty():
        return
    await RenderingServer.frame_post_draw
    root.get_texture().get_image().save_png(capture.path_join(picture + ".png"))


func load_party() -> void:
    var path := ProjectSettings.globalize_path("user://saves/" + SLOT.to_utf8_buffer().hex_encode() + ".ogs")
    DirAccess.make_dir_recursive_absolute(path.get_base_dir())
    var file := FileAccess.open(path, FileAccess.WRITE)
    file.store_buffer(FileAccess.get_file_as_bytes(fixture))
    file.close()
    root.gui_embed_subwindows = true
    TranslationServer.set_locale("en")
    change_scene_to_file("res://scenes/character_creation.tscn")
    await settle()
    await press("Party")
    await press("PartyPanel/Load")
    await open_slot(SLOT)
    await press("PartyPanel/ActionRow2/Explore")
    await settle(20)


func check_cards(context: String) -> void:
    require(status(1) == "Downed, Blinded" or status(1) == "Downed, …",
        context + ": downed comes first: " + status(1))
    require(status(2) == "Dead", context + ": the dead member: " + status(2))
    require(status(3).is_empty(), context + ": nothing at work leaves the line blank: " + status(3))
    var line: Label = member(0).get_node("Status")
    var width := line.get_theme_font("font").get_string_size(line.text, HORIZONTAL_ALIGNMENT_LEFT, -1,
        line.get_theme_font_size("font_size")).x
    var told := line.text.trim_suffix(", …").split(", ")
    require(line.text.ends_with(", …") and told == PackedStringArray(MIRA).slice(0, told.size()),
        "%s: whole names, then an ellipsis: %s" % [context, line.text])
    require(width <= line.size.x and Rect2(Vector2.ZERO, member(0).size).encloses(line.get_rect()),
        "%s: the line stays in the card: %s in %s" % [context, line.get_rect(), member(0).size])
    var hover: String = member(0).get_tooltip(line.get_rect().get_center())
    require(hover.begins_with("HP "), context + ": the tooltip supplies exact HP")
    require(hover.contains("Bless") and hover.contains("6 minutes left"),
        context + ": the tooltip keeps the remaining time for a visible effect")
    require(not told.has("Blinded") and hover.split("\n").has("Blinded"),
        context + ": the tooltip names the effect beyond the card's ellipsis")
    for name in told:
        require(not hover.split("\n").has(name), context + ": the tooltip omits the bare visible status " + name)
    var dead_hover: String = member(2).get_tooltip(Vector2.ONE)
    require(dead_hover.begins_with("HP ") and not dead_hover.to_lower().split("\n").has("dead")
        and not dead_hover.to_lower().split("\n").has("dead."),
        context + ": the tooltip omits Dead when the card already shows it: " + dead_hover)
    var panel: PanelContainer = member(0)._make_custom_tooltip(hover)
    require(panel.get_child(0).text == hover, context + ": the visible tooltip uses the filtered text")
    panel.free()


func sheet() -> Control:
    return current_scene.get_node("TownSheet/Sheet")


func effects_section() -> Control:
    return sheet().get_node("%Body").get_node_or_null("StatusEffects")


# The texts of the section's lines, one an effect.
func told_effects() -> PackedStringArray:
    var lines: PackedStringArray = []
    sheet()._collect(effects_section(), lines)
    return lines.slice(1)


func open_sheet(slot: int) -> void:
    member(slot).emit_signal("opened")
    await settle()
    require(sheet().is_visible_in_tree(), "The member's record opens")


func close_sheet() -> void:
    await press("TownSheet/Close")


func cell(words: String) -> Label:
    for label: Label in effects_section().find_children("*", "Label", true, false):
        if label.text == words:
            return label
    require(false, "The section shows " + words)
    return null


# Mira's six effects under the summary, in groups that fit the page, three at
# most (#1259).
func check_effects(context: String) -> void:
    await open_sheet(0)
    require(told_effects() == PackedStringArray(["Bless 6 minutes left", "Invisible", "Protection from Evil 30 minutes left",
            "Mirror Image 1 round left", "Resist Fire 2 hours left", "Blinded"]),
        "%s: the effects and their time left: %s" % [context, told_effects()])
    require(told_effects().size() == MIRA.size(), context + ": every effect shows once")
    var section := effects_section()
    var tables := section.find_children("*", "GridContainer", true, false)
    require(tables.size() >= 1 and tables.size() <= 3, "%s: groups side by side: %d" % [context, tables.size()])
    require(section.get_global_rect().position.y >= sheet().find_child("Identity", true, false).get_global_rect().end.y,
        context + ": the effects are under the summary")
    for label: Label in section.find_children("*", "Label", true, false):
        require(section.get_global_rect().encloses(label.get_global_rect()), "%s: %s stays in its section" % [context, label.text])
        require(label.get_visible_line_count() >= label.get_line_count(), "%s: %s is whole" % [context, label.text])
    require(cell("Bless").get_theme_color("font_color") != cell("Blinded").get_theme_color("font_color"),
        context + ": a help and a harm differ in color")
    await shoot("sheet_" + context)
    await close_sheet()


func check_readiness() -> void:
    await open_sheet(1)
    require(told_effects() == PackedStringArray(["UNCONSCIOUS", "Blinded"]), "The downed member: %s" % [told_effects()])
    require(cell("UNCONSCIOUS").theme_type_variation == &"AttributeColumn"
        and cell("UNCONSCIOUS").get_theme_font_size("font_size") == cell("Blinded").get_theme_font_size("font_size"),
        "Unconscious is bold, in the effects' own size")
    await shoot("sheet_unconscious")
    await close_sheet()
    await open_sheet(2)
    require(told_effects() == PackedStringArray(["DEAD"]), "The dead member: %s" % [told_effects()])
    await close_sheet()
    await open_sheet(3)
    require(effects_section() == null, "A member with nothing at work on it has no section")
    await close_sheet()


func record_portrait() -> Control:
    return sheet().find_child("Portrait", true, false)


# The badge is drawn on the portrait and is no control of its own: a click on
# its corner, and Enter on the portrait, open the portraits as before.
func check_level_up_badge() -> void:
    for slot in range(4):
        require(member(slot).get("_card")["level_up_badge"] == (slot == 3), "Only the living member with the experience has the badge: %d" % slot)
        await open_sheet(slot)
        require(record_portrait().level_up_badge == (slot == 3), "The record agrees with the card: %d" % slot)
        await close_sheet()
    await open_sheet(3)
    var picker: Control = current_scene.get_node("PortraitPreview")
    var corner := record_portrait().get_global_rect().position + Vector2(sheet().get_window().position) + Vector2(18, 18)
    for pressed in [true, false]:
        var click := InputEventMouseButton.new()
        click.button_index = MOUSE_BUTTON_LEFT
        click.position = corner
        click.pressed = pressed
        root.push_input(click, true)
    await settle()
    require(picker.visible, "A click on the badge opens the portraits")
    await press("Back")
    record_portrait().grab_focus()
    for pressed in [true, false]:
        var enter := InputEventKey.new()
        enter.keycode = KEY_ENTER
        enter.physical_keycode = KEY_ENTER
        enter.pressed = pressed
        root.push_input(enter, true)
    await settle()
    require(picker.visible, "Enter on the portrait with the badge opens the portraits")
    await press("Back")
    await close_sheet()


func roster() -> ItemList:
    return current_scene.get_node("PartyPanel/Roster")


# Each screen loads its own copy of a portrait.
func picture(card: Button) -> PackedByteArray:
    return card.get("_card")["portrait"].get_image().get_data()


# The party screen shows the exploration screen's own cards (#1260), each
# whole and in its row, and its rows still select a member and open its record.
func check_roster(context: String) -> void:
    for slot in range(4):
        var card: Button = roster().call("card_at", slot)
        require(card.get_script() == member(slot).get_script(), context + ": one card on both screens")
        for fact in ["name", "identity", "armor_class", "weapon", "armor", "hp", "maximum", "status", "vitals", "leader", "level_up_badge"]:
            require(card.get("_card")[fact] == member(slot).get("_card")[fact], "%s: member %d has the same %s" % [context, slot, fact])
        require(picture(card) == picture(member(slot)), "%s: member %d has the same portrait" % [context, slot])
        var row := roster().get_item_rect(slot)
        row.position.y -= roster().get_v_scroll_bar().value
        require(row.encloses(card.get_rect()), "%s: card %d is in its row: %s in %s" % [context, slot, card.get_rect(), row])
        var bottom: float = card.get_node("Status").get_rect().end.y
        require(bottom <= card.size.y, "%s: card %d is whole: %s of %s" % [context, slot, bottom, card.size.y])
    await shoot("roster_" + context)


func check_party_screen() -> void:
    await press("Party")
    require(roster().is_visible_in_tree(), "The party screen opens")
    await resize(1920, 1080)
    await check_roster("100")
    await resize(1920, 1080, 200)
    await check_roster("200")
    await resize(1920, 1080)
    var at := roster().get_item_rect(2).get_center()
    for pressed in [true, false]:
        var click := InputEventMouseButton.new()
        click.button_index = MOUSE_BUTTON_LEFT
        click.position = roster().get_global_transform() * at
        click.pressed = pressed
        root.push_input(click, true)
    await settle()
    require(roster().is_selected(2) and current_scene.get_node("PartyPanel/CharacterSheet").sheet_text().contains("DEAD"),
        "A click on a card opens that member's record")
    var card: Button = roster().call("card_at", 2)
    var hover := roster()._get_tooltip(card.get_rect().get_center())
    require(hover == card.get_tooltip(Vector2.ZERO) and hover.contains("Dead")
        and hover.contains(record_hint(card)),
        "The roster hover includes the selected member's state and record shortcut: " + hover)


func run_checks() -> void:
    await load_party()
    await resize(1920, 1080)
    check_cards("100")
    await shoot("cards_100")
    await check_effects("100")
    await check_readiness()
    await check_level_up_badge()
    await resize(1920, 1080, 200)
    check_cards("200")
    await shoot("cards_200")
    await check_effects("200")
    await resize(1920, 1080)
    await check_party_screen()
    restore_files()
    print("Sheet view passed: effects")
    quit(0)
