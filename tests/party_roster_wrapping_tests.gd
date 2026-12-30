extends SceneTree

const ROSTER_SCRIPT := preload("res://scenes/party_roster.gd")
const PARTY_PANEL := preload("res://scenes/party_panel.tscn")
const CARD := preload("res://scenes/party_member_row.gd")


func _initialize() -> void:
    call_deferred("run_checks")


func settle() -> void:
    for frame in range(4):
        await process_frame


# The cards' facts, as presentation::party_card gives them.
func facts(name: String, identity: String, portrait: Texture2D) -> Dictionary:
    return {"id": name.hash(), "name": name, "identity": identity, "portrait": portrait, "armor_class": "AC 4",
        "hp": 7, "maximum": 8, "weapon": "Long Sword", "armor": "Studded Leather, Shield",
        "status": PackedStringArray(["Bless"]), "vitals": "HP 7 / 8\nBless"}


func add_members(list: ItemList, people: Array) -> void:
    list.clear()
    for member: Dictionary in people:
        list.add_item(member["name"])
    list.call("show_members", people)


# Every card is the shared one, whole, and lies in its own row.
func complete_rows_fit(list: ItemList, people: Array) -> bool:
    for index in people.size():
        var card: Button = list.call("card_at", index)
        var title: Label = card.get_node("Name")
        var detail: Label = card.get_node("Detail")
        var weapon: Label = card.get_node("Weapon")
        var armor: Label = card.get_node("Armor")
        var status: Label = card.get_node("Status")
        var row := list.get_item_rect(index)
        row.position.x = list.size.x - row.end.x
        row.position.y -= list.get_v_scroll_bar().value
        if card.get_script() != CARD or not row.encloses(card.get_rect()) or status.text != "Bless" \
                or card.portrait_rect().size != Vector2(120, 120) \
                or title.get_visible_line_count() != 1 \
                or detail.get_visible_line_count() != 1 or detail.text != people[index]["identity"] \
                or weapon.get_visible_line_count() != 1 or not weapon.text.ends_with(people[index]["weapon"]) \
                or armor.get_visible_line_count() != 1 or not armor.text.ends_with(people[index]["armor"]) \
                or armor.position.y < weapon.get_rect().end.y - 0.5 or weapon.position.y < detail.get_rect().end.y - 0.5 \
                or status.position.y < armor.get_rect().end.y - 0.5 \
                or not Rect2(Vector2.ZERO, card.size).encloses(detail.get_rect()) \
                or not Rect2(Vector2.ZERO, card.size).encloses(status.get_rect()) \
                or title.text != people[index]["name"]:
            push_error("Row %d %s, card %s, text %s of %d lines, status %s '%s'" % [index, row, card.get_rect(),
                detail.get_rect(), detail.get_line_count(), status.get_rect(), status.text])
            return false
    return true


func run_checks() -> void:
    root.size = Vector2i(1920, 1080)
    await settle()

    # Use the actual Party Roster layout at the desktop size with fixture data.
    var panel: Control = PARTY_PANEL.instantiate()
    root.add_child(panel)
    var list: ItemList = panel.get_node("Roster")
    list.call("set_advancement", true)
    if list.get_script() != ROSTER_SCRIPT:
        push_error("The party scene must use the checked roster implementation")
        quit(1)
        return

    var image := Image.create_empty(90, 150, false, Image.FORMAT_RGBA8)
    image.fill(Color.WHITE)
    var portrait := ImageTexture.create_from_image(image)
    var people := [
        facts("Aelar", "Half-Elf   Cleric/Fighter/Magic-User", portrait),
        facts("Mira", "Elf   Fighter", portrait),
        facts("Bryn", "Halfling   Thief", portrait),
        facts("Cora", "Human   Cleric", portrait),
        facts("Darin", "Dwarf   Fighter", portrait),
        facts("Fenn", "Human   Magic-User", portrait),
    ]
    add_members(list, people)
    await settle()
    if not complete_rows_fit(list, people):
        push_error("All six entries keep full cards at 1920 × 1080")
        quit(1)
        return
    list.select(2)
    await settle()
    for index in people.size():
        if (list.call("card_at", index).theme_type_variation == &"SelectedMemberRow") != (index == 2):
            push_error("The selected row's card, and no other, stands out")
            quit(1)
            return

    # Exercise the shared list's compact behavior and two extra hireling rows
    # inside its own viewport, independent of the form's outer scrollbar.
    list.reparent(root)
    panel.free()
    list.set_anchors_and_offsets_preset(Control.PRESET_TOP_LEFT)
    list.size = Vector2(340, 752)
    root.size = Vector2i(1600, 1000)
    await settle()
    people[0] = facts("Aelar", "Semielfo   Clérigo/Guerrero/Mago", portrait)
    add_members(list, people)
    await settle()
    if not complete_rows_fit(list, people):
        push_error("The Spanish class list must fit at the middle window size")
        quit(1)
        return

    root.size = Vector2i(1120, 800)
    var display := root.get_node("DisplayLayout")
    if not display.set_text_size(200):
        push_error("The test could not enable large text")
        quit(1)
        return
    people[0] = facts("Aelar", "Demi-elfe   Clerc/Guerrier/Magicien", portrait)
    people.append(facts("Hireling 1", "Human   Fighter", portrait))
    people.append(facts("Hireling 2", "Human   Fighter", portrait))
    add_members(list, people)
    list.select(0)
    list.grab_focus()
    await settle()
    if not complete_rows_fit(list, people) or not list.get_v_scroll_bar().visible:
        push_error("Large text must keep the five card lines and scroll through every member")
        quit(1)
        return
    for _index in range(7):
        for pressed in [true, false]:
            var event := InputEventKey.new()
            event.keycode = KEY_DOWN
            event.pressed = pressed
            root.push_input(event, true)
    await settle()
    var last_row := list.get_item_rect(7)
    var scroll := list.get_v_scroll_bar().value
    if not list.is_selected(7) or scroll <= 0 or last_row.end.y - scroll > list.size.y + 1:
        push_error("Down must select and reveal the final hireling")
        quit(1)
        return

    # Scroll back to a previous row, then select it with a mouse click.
    var previous := list.get_item_rect(6)
    var bar := list.get_v_scroll_bar()
    bar.value = previous.get_center().y - list.size.y / 2
    previous.position.y -= bar.value
    var clickable := previous.intersection(Rect2(Vector2.ZERO, list.size))
    if not clickable.has_area():
        push_error("Manual scrolling must reveal the preceding member")
        quit(1)
        return
    for pressed in [true, false]:
        var event := InputEventMouseButton.new()
        event.button_index = MOUSE_BUTTON_LEFT
        event.position = list.get_global_transform() * clickable.get_center()
        event.pressed = pressed
        root.push_input(event, true)
    await settle()
    if not list.is_selected(6):
        push_error("Clicking a scrolled row must select that member")
        quit(1)
        return
    print("Party roster wrapping passed")
    quit(0)
