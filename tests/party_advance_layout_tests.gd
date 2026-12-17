extends SceneTree

func _initialize() -> void:
    call_deferred("run_checks")


func run_checks() -> void:
    var list := ItemList.new()
    list.set_script(load("res://scenes/party_roster.gd"))
    list.size = Vector2(500, 120)
    list.add_item("Ari")
    root.add_child(list)
    var roster_arrow: Button = load("res://scenes/control_templates/party_advance.tscn").instantiate()
    list.add_child(roster_arrow)
    await process_frame
    if not roster_arrow.call("place_in_roster", 0, "Ari") or not list.get_rect().encloses(roster_arrow.get_rect()):
        push_error("Roster advance arrow must be visible inside its list")
        quit(1)
        return
    var short_x := roster_arrow.position.x
    roster_arrow.call("place_in_roster", 0, "Aribeth Longname")
    if roster_arrow.position.x <= short_x or not list.get_rect().encloses(roster_arrow.get_rect()):
        push_error("Roster advance arrow must follow the rendered name without leaving the list")
        quit(1)
        return
    # The town's row, with its portrait: the name starts past it.
    var row := Button.new()
    row.set_script(load("res://scenes/party_member_row.gd"))
    row.size = Vector2(400, 112)
    root.add_child(row)
    var town_arrow: Button = load("res://scenes/control_templates/party_advance.tscn").instantiate()
    row.add_child(town_arrow)
    await process_frame
    var lines := PackedStringArray(["Ari", "Fighter"])
    row.call("show_member", null, lines, PackedStringArray(), &"", PackedStringArray(), true)
    short_x = town_arrow.position.x
    lines[0] = "Aribeth Longname"
    row.call("show_member", null, lines, PackedStringArray(), &"", PackedStringArray(), true)
    var title := row.get_node("Name") as Label
    if town_arrow.position.x <= short_x or not row.get_rect().encloses(town_arrow.get_rect()) or \
            title.get_rect().intersects(town_arrow.get_rect()):
        push_error("Town advance arrow must follow the rendered name inside its row")
        quit(1)
        return
    # A member who will fight for the monsters is named in the original's
    # yellow, over the leader's gold.
    var gold: Color = row.get_theme_color("gold", "OpenGoldPalette")
    if title.get_theme_color("font_color") != gold:
        push_error("The leader is named in gold")
        quit(1)
        return
    row.call("show_member", null, lines, PackedStringArray(), &"", PackedStringArray(), true, true)
    var hostile: Color = row.get_theme_color("hostile", "OpenGoldPalette")
    if title.get_theme_color("font_color") != hostile or hostile == gold:
        push_error("A member who will turn on the party is named in yellow")
        quit(1)
        return
    print("Party advance layout passed")
    quit(0)
