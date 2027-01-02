extends SceneTree

# The party member's card and the combat sidebar that lists it, without game
# files: one card script on both screens, portraits of one size, the red
# health bar, the tooltip, the Armor Class corner, and room for six
# characters and two hirelings.
const CARD := preload("res://scenes/party_member_row.gd")
const MEMBER_TOOLTIP := preload("res://scenes/member_tooltip.gd")
# A buff and an ailment, which all but Durin have.
const EFFECTS := "Poisoned\nBless (3 rounds left)"
const APPROVED_PORTRAIT := Vector2(120, 120)
const WEAPON := "Long Sword"
const ARMOR := "Studded Leather, Shield"
# More than one line of the sidebar holds.
const MANY := ["Bless", "Protection from Evil", "Mirror Image", "Resist Fire", "Invisible", "Blinded", "Slow Poison"]
const PARTY := [
    ["Gimli", "Dwarf   Fighter", 0, 13], ["Robert", "Half-Elf   Cleric/Fighter/Magic-User", 7, 7],
    ["Jane the Bold", "Human   Fighter", -8, 12], ["Cestus", "Elf   Magic-User", 3, 6],
    ["Durin", "Dwarf   Fighter/Thief", 5, 7], ["Father Lane", "Human   Cleric", 7, 7],
    ["Hireling 1", "Half-Elf   Cleric/Fighter/Magic-User", 20, 20], ["Hireling 2", "Human   Fighter", 1, 20]]


func _initialize() -> void:
    call_deferred("run_checks")


func require(ok: bool, message: String) -> bool:
    if not ok:
        push_error(message)
        quit(1)
    return ok


func settle() -> void:
    for frame in range(6):
        await process_frame


func party_rows(count: int, portrait: Texture2D) -> Array:
    var rows := []
    rows.resize(8)
    for slot in 8:
        rows[slot] = {}
        if slot < count:
            var member: Array = PARTY[slot]
            rows[slot] = {"name": member[0], "identity": member[1], "hp": member[2], "maximum": member[3],
                "armor_class": "AC %d" % (slot - 2), "weapon": WEAPON, "armor": ARMOR,
                "vitals": vitals_of(member), "status": status_of(member),
                "portrait": portrait, "rank_order": slot, "level_up_badge": slot == 1}
    return rows


# The fight's own sidebar and zoom buttons, without the fight.
func add_sidebar() -> ScrollContainer:
    var fight: Node = load("res://scenes/combat_demo.tscn").instantiate()
    var screen := Control.new()
    root.add_child(screen)
    screen.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
    for path in ["ZoomButtons", "PartyRowsBounds"]:
        var part := fight.get_node(path)
        for node: Node in [part] + part.find_children("*", "", true, false):
            node.owner = null
        fight.remove_child(part)
        screen.add_child(part)
    fight.free()
    return screen.get_node("PartyRowsBounds")


func shown_cards(sidebar: ScrollContainer) -> Array:
    return sidebar.get_node("Cards").get_children().filter(func(card: Button) -> bool: return card.visible)


func check_one_card() -> bool:
    var town: Control = load("res://scenes/rolf_tour.tscn").instantiate()
    var shared := true
    for slot in 8:
        shared = shared and town.get_node("%PartyList/Rows/Member" + str(slot)).get_script() == CARD
    town.free()
    return require(shared, "Exploration and combat show the same card")


func check_cards(sidebar: ScrollContainer) -> bool:
    var cards := shown_cards(sidebar)
    var first: Button = cards[0]
    var red: Color = first.get_theme_color("combat_hp_fill", "OpenGoldPalette")
    if not require(red.r > 0.7 and red.g < 0.3 and red.b < 0.3, "The health bar is red: " + str(red)):
        return false
    for index in cards.size():
        var card: Button = cards[index]
        var member: Array = PARTY[index]
        var portrait: Rect2 = card.portrait_rect()
        var bar: Rect2 = card.health_rect()
        var fill: Rect2 = card.health_fill_rect()
        var title: Label = card.get_node("Name")
        var armor: Label = card.get_node("ArmorClass")
        var detail: Label = card.get_node("Detail")
        var share := clampf(float(member[2]) / member[3], 0, 1)
        if not require(card.get_script() == CARD, "The sidebar lists the shared card") \
                or not require(portrait == first.portrait_rect() and portrait.size == APPROVED_PORTRAIT,
                    "%s: portraits share one square, whatever the text's height: %s" % [member[0], portrait]) \
                or not require(bar.position.x > portrait.end.x and bar.position.y == portrait.position.y
                    and bar.size.y == portrait.size.y and bar.end.x < title.position.x,
                    "%s: the bar stands between portrait and text: %s" % [member[0], bar]) \
                or not require(absf(fill.size.y - bar.size.y * share) < 0.5 and absf(fill.end.y - bar.end.y) < 0.01,
                    "%s: the bar fills from the bottom by the hit points left: %s in %s" % [member[0], fill, bar]) \
                or not require(armor.text == "AC %d" % (index - 2) and armor.position.y == title.position.y
                    and absf(armor.get_rect().end.x - (card.size.x - 6)) < 1 and not armor.get_rect().intersects(title.get_rect()),
                    "%s: the corner shows the Armor Class: %s" % [member[0], armor.text]) \
                or not check_main_lines(card, member) \
                or not require(Rect2(Vector2.ZERO, card.size).encloses(detail.get_rect())
                    and detail.get_visible_line_count() >= detail.get_line_count(),
                    "%s: the card holds its whole text: %s in %s" % [member[0], detail.get_rect(), card.size]):
            return false
        for spot: Vector2 in [portrait.get_center(), bar.get_center(), title.get_rect().get_center(),
                armor.get_rect().get_center(), detail.position + Vector2(4, 4)]:
            var hover := card.get_tooltip(spot)
            if not require(hover == tooltip_of(vitals_of(member)),
                    "%s: the whole card tells hit points and conditions: %s" % [member[0], hover]):
                return false
        if not check_status(card, member) or not check_tooltip(card, member):
            return false
    return true


func vitals_of(member: Array) -> String:
    return "HP %d / %d\n%s" % [member[2], member[3], EFFECTS] if member[0] != "Durin" else "HP 5 / 7"


func tooltip_of(vitals: String) -> String:
    return vitals + "\nLeft-click to open Character Record\nRight-click to open Inventory"


func check_main_lines(card: Button, member: Array) -> bool:
    var title: Label = card.get_node("Name")
    var detail: Label = card.get_node("Detail")
    var weapon: Label = card.get_node("Weapon")
    var armor: Label = card.get_node("Armor")
    return require(title.text == member[0] and title.get_visible_line_count() == 1
                and detail.text == member[1] and detail.get_visible_line_count() == 1
                and detail.position.y >= title.get_rect().end.y - 0.5
                and weapon.text.ends_with(WEAPON) and weapon.get_visible_line_count() == 1
                and armor.text.ends_with(ARMOR) and armor.get_visible_line_count() == 1
                and weapon.position.y >= detail.get_rect().end.y - 0.5
                and armor.position.y >= weapon.get_rect().end.y - 0.5
                and Rect2(Vector2.ZERO, card.size).encloses(armor.get_rect()),
            "%s: name, race and class, weapon and armor occupy separate lines: %s / %s / %s · %s" %
                [member[0], title.text, detail.text, weapon.text, armor.text])


# Durin has nothing on him, Gimli and Jane are out of the fight, and Cestus
# has more effects than a line holds.
func status_of(member: Array) -> PackedStringArray:
    match member[0]:
        "Durin":
            return []
        "Gimli":
            return ["Downed", "Poisoned", "Bless"]
        "Robert":
            return ["Unconscious"]
        "Jane the Bold":
            return ["Dead"]
        "Cestus":
            return MANY
    return ["Poisoned", "Bless"]


# The status line: one line under the rest, whole names only, and an ellipsis
# in place of those that do not fit.
func check_status(card: Button, member: Array) -> bool:
    var line: Label = card.get_node("Status")
    var armor: Label = card.get_node("Armor")
    var names := status_of(member)
    var width := line.get_theme_font("font").get_string_size(line.text, HORIZONTAL_ALIGNMENT_LEFT, -1,
        line.get_theme_font_size("font_size")).x
    var status_font: Font = line.get_theme_font("font")
    if not require(status_font is FontVariation and status_font.variation_embolden > 0.0
                and line.get_theme_color("font_color") == card.get_theme_color("score_negative", "OpenGoldPalette"),
                "%s: the bottom status line is bold red" % member[0]):
        return false
    if not require(line.get_line_count() == 1 and line.get_visible_line_count() == 1 and width <= line.size.x
                and line.position.y >= armor.get_rect().end.y - 0.5
                and Rect2(Vector2.ZERO, card.size).encloses(line.get_rect()),
            "%s: '%s' is %.1f px at %d, rendered across %d lines in %s of card %s" %
                [member[0], line.text, width, line.get_theme_font_size("font_size"),
                line.get_line_count(), line.get_rect(), card.size]):
        return false
    if names.size() <= 1:
        return require(line.text == ", ".join(names), "%s: the status line: '%s'" % [member[0], line.text])
    if line.text == ", ".join(names):
        return require(names != PackedStringArray(MANY), "Many effects overflow the status line")
    var told := line.text.trim_suffix(", …").split(", ")
    return require(line.text.ends_with(", …") and told.size() < names.size() and told == names.slice(0, told.size()),
        "%s: whole names, then an ellipsis: '%s'" % [member[0], line.text])


# The card's tooltip: its words opaque on a background four fifths opaque.
func check_tooltip(card: Button, member: Array) -> bool:
    var tooltip: PanelContainer = card._make_custom_tooltip(card.get_tooltip(Vector2.ONE))
    root.add_child(tooltip)
    var words: Label = tooltip.get_child(0)
    var background: StyleBoxFlat = tooltip.get_theme_stylebox("panel")
    var ok := require(words.text == tooltip_of(vitals_of(member)), "%s: the tooltip's words: %s" % [member[0], words.text]) \
            and require(is_equal_approx(background.bg_color.a, 0.8), "The background is 80% opaque: " + str(background.bg_color)) \
            and require(words.get_theme_color("font_color").a == 1 and tooltip.modulate.a == 1 and words.modulate.a == 1,
                "The words are opaque")
    tooltip.free()
    return ok


# Hovering the portrait and the text opens the same tooltip, and an open one
# follows the member's effects.
func check_hover(sidebar: ScrollContainer) -> bool:
    var card: Button = shown_cards(sidebar)[1]
    var seen := []
    for spot: Vector2 in [card.portrait_rect().get_center(), card.get_node("Detail").get_rect().get_center()]:
        await point_at(Vector2(2, 2))
        await point_at(card.get_global_transform() * spot)
        var tooltip := await open_tooltip()
        if not require(tooltip != null, "Hovering the card opens its tooltip"):
            return false
        var popup: PopupPanel = tooltip.get_parent()
        if not require(popup.get_theme_stylebox("panel") is StyleBoxEmpty, "Only the tooltip's own background shows"):
            return false
        seen.append([tooltip.get_child(0).text, tooltip.get_theme_stylebox("panel"), tooltip.size])
    if not require(seen[0] == seen[1], "Portrait and text open the same tooltip: %s" % [seen]):
        return false
    var changed := party_rows(8, null)
    changed[1]["vitals"] = "HP 2 / 7"
    sidebar.set_rows(changed)
    await settle()
    var open := await open_tooltip()
    return require(open != null and open.get_child(0).text == tooltip_of("HP 2 / 7"), "An open tooltip follows the member")


func point_at(place: Vector2) -> void:
    var motion := InputEventMouseMotion.new()
    motion.position = place
    motion.global_position = place
    root.push_input(motion, true)
    await settle()


# The tooltip on screen, waiting up to three seconds for it; or null.
func open_tooltip() -> PanelContainer:
    var deadline := Time.get_ticks_msec() + 3000
    while Time.get_ticks_msec() < deadline:
        for panel: Node in root.find_children("*", "PanelContainer", true, false):
            if panel.get_script() == MEMBER_TOOLTIP and panel.is_visible_in_tree():
                return panel
        await process_frame
    return null


func check_input(sidebar: ScrollContainer) -> bool:
    var cards := shown_cards(sidebar)
    var selected := []
    var opened := []
    sidebar.member_selected.connect(func(slot: int) -> void: selected.append(slot))
    sidebar.member_opened.connect(func(slot: int) -> void: opened.append(slot))
    sidebar.select_number(8)
    if not require(selected == [7] and not sidebar.select_number(9), "Number keys count the cards: %s" % [selected]):
        return false
    var inventory := []
    sidebar.member_inventory_requested.connect(func(slot: int) -> void: inventory.append(slot))
    for local: Vector2 in [cards[1].portrait_rect().get_center(), cards[1].get_node("Detail").get_rect().get_center()]:
        for button in [MOUSE_BUTTON_LEFT, MOUSE_BUTTON_RIGHT]:
            for pressed in [true, false]:
                var click := InputEventMouseButton.new()
                click.button_index = button
                click.pressed = pressed
                click.position = cards[1].get_global_transform() * local
                root.push_input(click, true)
    if not require(selected == [7, 1, 1] and opened == [1, 1] and inventory == [1, 1],
            "Portrait and text left-click opens one record, right-click opens one inventory: %s %s %s" %
            [selected, opened, inventory]):
        return false
    cards[2].theme_type_variation = &"SelectedMemberRow"
    cards[2].grab_focus()
    for pressed in [true, false]:
        var enter := InputEventKey.new()
        enter.keycode = KEY_ENTER
        enter.pressed = pressed
        root.push_input(enter)
    return require(selected == [7, 1, 1, 2] and opened == [1, 1], "Enter selects in a fight and opens nothing: %s %s" % [selected, opened])


# Test two adjacent authored sizes at the most demanding display setting.
# This measurement never changes the labels on the cards.
func check_status_size(card: Button) -> bool:
    var status: Label = card.get_node("Status")
    var font := status.get_theme_font("font")
    var actual := status.get_theme_font_size("font_size")
    var larger := 16 * 2
    var fits := func(size: int) -> bool:
        return ["Downed", "Unconscious"].all(func(label: String) -> bool:
            return font.get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1, size).x <= status.size.x)
    return require(actual == 15 * 2 and fits.call(actual) and not fits.call(larger),
        "15 is the largest whole reference size that fits both status labels")

func run_checks() -> void:
    root.size = Vector2i(1920, 1080)
    await settle()
    var image := Image.create_empty(88, 88, false, Image.FORMAT_RGBA8)
    var portrait := ImageTexture.create_from_image(image)
    var sidebar := add_sidebar()
    if not check_one_card():
        return
    # The sidebar may scroll a full party. Its available height does not set
    # the dimensions of the shared card.
    for count: int in [6, 8]:
        sidebar.set_rows(party_rows(count, portrait))
        await settle()
        var cards := shown_cards(sidebar)
        if not require(cards.size() == count, "The sidebar contains all %d members" % count):
            return
        if not require(sidebar.get_node("Cards").get_children().all(func(node: Node) -> bool: return node is Button),
                "The sidebar has no rank headings"):
            return
        if not check_cards(sidebar):
            return
    # A fight's rank order decides the places, and the number keys follow it.
    var turned := party_rows(8, portrait)
    for slot in 8:
        turned[slot]["rank_order"] = 7 - slot
    sidebar.set_rows(turned)
    if not require(shown_cards(sidebar)[0].name == "Member7", "The cards stand in rank order"):
        return
    sidebar.set_rows(party_rows(8, portrait))
    await settle()
    if not await check_hover(sidebar):
        return
    sidebar.set_rows(party_rows(8, portrait))
    await settle()
    if not check_input(sidebar):
        return
    # At large text the same five lines can sit under the fixed portrait.
    # The sidebar still scrolls to the acting member.
    root.size = Vector2i(1920, 1080)
    if not require(root.get_node("DisplayLayout").set_text_size(200), "Double the text size"):
        return
    var acting := party_rows(8, portrait)
    acting[7]["acting"] = true
    acting[4]["acting"] = false
    sidebar.set_rows(acting)
    await settle()
    var large_cards := shown_cards(sidebar)
    for index in large_cards.size():
        var card: Button = large_cards[index]
        var detail: Label = card.get_node("Detail")
        if not require(card.portrait_rect().size == APPROVED_PORTRAIT
                and detail.position.x + detail.size.x <= card.size.x
                and card.size.y >= detail.get_rect().end.y,
                "Large text preserves the portrait and all details: %s in %s" % [detail.get_rect(), card.size]):
            return
        if not check_main_lines(card, PARTY[index]) or not check_status(card, PARTY[index]):
            return
    if not check_status_size(shown_cards(sidebar)[1]):
        return
    var actor: Button = large_cards[7]
    if not require(sidebar.get_global_rect().encloses(actor.get_global_transform() * (actor.health_rect() as Rect2)),
            "The list scrolls to the acting member"):
        return
    print("Party card checks passed")
    quit(0)
