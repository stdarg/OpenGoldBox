extends MarginContainer

# The exploration screen's layout. Its containers place every control; this
# script grows the dialogue box in a shop or at a treasure pile, for the list
# of goods, and lays out the party's cards, the same everywhere: two to a row
# when the list is wide enough, in four rows sized to fit the list's height,
# room for six characters and two NPCs.

# The member card the party's list keeps in view: the selected member's.
var _shown_card: Control
var _reading := false
var _show_flight_keys := false


func _ready() -> void:
    var party: Control = get_node("%PartyList")
    party.resized.connect(fit_party_columns)
    get_node("%Coordinates").minimum_size_changed.connect(fit_party_columns, CONNECT_DEFERRED)
    theme_changed.connect(fit_party_columns, CONNECT_DEFERRED)
    party.resized.connect(_scroll_to_shown_card)
    var tools: ScrollContainer = get_node("%ToolsScroll")
    tools.get_node("Commands").minimum_size_changed.connect(_fit_controls, CONNECT_DEFERRED)
    tools.resized.connect(_fit_controls, CONNECT_DEFERRED)
    theme_changed.connect(_fit_controls, CONNECT_DEFERRED)
    _fit_controls.call_deferred()
    var actions: HFlowContainer = get_node("%ExplorationActions")
    actions.resized.connect(_fit_action_buttons, CONNECT_DEFERRED)
    actions.get_parent().get_parent().resized.connect(_fit_action_buttons, CONNECT_DEFERRED)
    theme_changed.connect(_fit_action_buttons, CONNECT_DEFERRED)
    _fit_action_buttons.call_deferred()
    get_node("%Turns").resized.connect(_fit_navigation_buttons, CONNECT_DEFERRED)
    theme_changed.connect(_fit_navigation_buttons, CONNECT_DEFERRED)
    _fit_navigation_buttons.call_deferred()
    var dialogue: Control = get_node("%DialogueBounds")
    dialogue.get_parent().resized.connect(_fit_upper_area, CONNECT_DEFERRED)
    dialogue.minimum_size_changed.connect(_fit_upper_area, CONNECT_DEFERRED)
    get_viewport().size_changed.connect(_fit_upper_area, CONNECT_DEFERRED)
    _fit_upper_area.call_deferred()


func _fit_action_buttons() -> void:
    var actions: HFlowContainer = get_node("%ExplorationActions")
    var width := 0.0
    for button: Button in actions.get_children():
        var font := button.get_theme_font("font")
        var label_width := font.get_string_size(button.tr(button.text), HORIZONTAL_ALIGNMENT_LEFT,
            -1, button.get_theme_font_size("font_size")).x
        width = maxf(width, label_width + button.get_theme_stylebox("normal").get_minimum_size().x)
    width = ceilf(width)
    var column := actions.get_parent() as Container
    var body := column.get_parent() as Container
    # Keep two actions per line when text is enlarged. The 3D view fits inside
    # the adjusted column using its original aspect ratio.
    if body.size.x > 0:
        var available := body.size.x - body.get_theme_constant("separation")
        var two_buttons := width * 2 + actions.get_theme_constant("h_separation")
        var share := clampf(100.0 * two_buttons / maxf(1, available), 34.0, 42.0)
        if not is_equal_approx(share, float(column.get_meta("share"))):
            column.set_meta("share", share)
            body.queue_sort()
    var height := 36.0
    for button: Button in actions.get_children():
        var font := button.get_theme_font("font")
        var padding := button.get_theme_stylebox("normal").get_minimum_size()
        var label_height := font.get_height(button.get_theme_font_size("font_size"))
        height = maxf(height, ceilf(label_height + padding.y))
    for button: Button in actions.get_children():
        button.custom_minimum_size = Vector2(width, height)


func set_overland_navigation(overland: bool) -> void:
    var down: Button = get_node("%TurnAround")
    var label := tr("↓ Move south") if overland else tr("↓ Turn around")
    if down.text != label:
        down.text = label
        down.tooltip_text = tr("Move south with Down or numpad 2.") if overland \
            else tr("Turn around with Down or numpad 2.")
        _fit_navigation_buttons.call_deferred()


func _fit_navigation_buttons() -> void:
    var turns: GridContainer = get_node("%Turns")
    for control in turns.get_children():
        var key := control as Button
        if not key or key.size.x <= 0:
            continue
        var font := key.get_theme_font("font")
        var padding := key.get_theme_stylebox("normal").get_minimum_size()
        var width := maxf(1.0, key.size.x - padding.x)
        var label_size := font.get_multiline_string_size(key.tr(key.text), HORIZONTAL_ALIGNMENT_CENTER,
            width, key.get_theme_font_size("font_size"),
            TextServer.BREAK_MANDATORY | TextServer.BREAK_WORD_BOUND | TextServer.BREAK_ADAPTIVE)
        key.custom_minimum_size.y = maxf(40.0, ceilf(label_size.y + padding.y))


func _fit_upper_area() -> void:
    if not is_inside_tree():
        return
    var dialogue: Control = get_node("%DialogueBounds")
    var upper: Control = get_node("%Top")
    var column: VBoxContainer = dialogue.get_parent()
    # Use the visible height even if the column's current minimum has pushed
    # it off-screen. Otherwise an enlarged passage cannot reclaim its space.
    var bottom := get_viewport_rect().end.y - get_theme_constant("margin_bottom")
    var column_height := minf(column.size.y, bottom - column.get_global_rect().position.y)
    var upper_limit := column_height * 0.57
    var log_box: Control = get_node("%ServiceLog")
    if log_box.visible:
        column_height = bottom - column.get_global_rect().position.y
        upper_limit = column_height * 0.57
        column_height -= log_box.get_combined_minimum_size().y + $Page.get_theme_constant("separation")
    var dialogue_minimum := dialogue.get_combined_minimum_size().y
    var available := column_height - dialogue_minimum
    var count := 0
    for child: Control in column.get_children():
        if child.visible:
            count += 1
            if child != dialogue and child != upper:
                available -= child.get_combined_minimum_size().y
    available -= maxi(0, count - 1) * column.get_theme_constant("separation")
    if _reading:
        # The minimap key can raise the upper panel's intrinsic minimum
        # when text is enlarged. Reserve that height before fitting a passage.
        dialogue.limit_reading_height(floorf(available + dialogue_minimum - upper.get_minimum_size().y))
        available += dialogue_minimum - dialogue.get_combined_minimum_size().y
    upper.custom_minimum_size.y = floorf(maxf(0, minf(available, upper_limit)))


func _fit_controls() -> void:
    var display := get_node_or_null("/root/DisplayLayout") if is_inside_tree() else null
    if not display:
        return
    var tools: ScrollContainer = get_node("%ToolsScroll")
    var commands: GridContainer = tools.get_node("Commands")
    var compact: bool = display.percent > 125
    if compact:
        commands.columns = 2
    else:
        var command_width := 1.0
        for control in commands.get_children():
            var button := control as Button
            if button and button.visible:
                var font := button.get_theme_font("font")
                var width := font.get_string_size(button.text, HORIZONTAL_ALIGNMENT_LEFT,
                    -1, button.get_theme_font_size("font_size")).x
                command_width = maxf(command_width, width + button.get_theme_stylebox("normal").get_minimum_size().x)
        var gap := commands.get_theme_constant("h_separation")
        var available := tools.size.x - tools.get_v_scroll_bar().get_combined_minimum_size().x
        if available > 0:
            commands.columns = clampi(int((available + gap) / (command_width + gap)), 1, 3)
    # Wrapped controls fit in two rows at large text sizes, with room for
    # an extra row when the player can use Inventory or Quest Items here.
    var limit := get_viewport_rect().size.y * 0.30
    var wanted := commands.get_combined_minimum_size().y
    tools.custom_minimum_size.y = minf(limit, wanted) if compact else wanted
    (get_node("%Footer") as Label).visible = _show_flight_keys and not (_reading or compact)


func set_interrupted(reading: bool, flying: bool) -> void:
    _reading = reading
    _show_flight_keys = flying
    $Page/Header.visible = flying
    $Page/HeaderRule.visible = flying
    _fit_controls()


func apply_layout(shopping: bool) -> void:
    get_node("%DialogueBounds").call("fit_shop", shopping)
    fit_party_columns()


# Scrolls the party's list to a member's card, and back to it whenever the
# list is resized. It waits a frame each time: the containers place the cards
# at the end of the frame the list changed in.
func show_party_member(card: Control) -> void:
    _shown_card = card
    _scroll_to_shown_card()


func _scroll_to_shown_card() -> void:
    await get_tree().process_frame
    if is_instance_valid(_shown_card) and _shown_card.visible:
        var party := get_node("%PartyList") as ScrollContainer
        if _shown_card.size.y > party.size.y:
            party.scroll_vertical = int(_shown_card.position.y)
        else:
            party.ensure_control_visible(_shown_card)


# The first half of the party starts in front. Show the ranks down the
# columns, or stack the same two groups when the roster is narrow.
const CARD_HEIGHT := 128.0


func fit_party_columns() -> void:
    var party: ScrollContainer = get_node("%PartyList")
    var rows: GridContainer = party.get_node("Rows")
    var front: Label = rows.get_node("FrontRank")
    var rear: Label = rows.get_node("RearRank")
    var members: Array[Button] = []
    var width := 0.0
    for slot in 8:
        var card: Button = rows.get_node("Member%d" % slot)
        if card.visible:
            members.append(card)
            width = maxf(width, card.compact_width())
    var front_count := ceili(members.size() / 2.0)
    front.visible = front_count > 0
    rear.visible = members.size() > front_count
    var two_columns := width * 2 + rows.get_theme_constant("h_separation")
    var available := party.size.x - party.get_v_scroll_bar().get_combined_minimum_size().x
    var baseline := get_theme_constant("tour_party_two_column_width", "OpenGoldMetrics")
    rows.columns = 2 if rear.visible and available >= maxf(two_columns, baseline) else 1
    var shown: Array[Control] = [front]
    if rows.columns == 2:
        shown.append(rear)
        for index in front_count:
            shown.append(members[index])
            if index + front_count < members.size():
                shown.append(members[index + front_count])
    else:
        for index in members.size():
            if index == front_count:
                shown.append(rear)
            shown.append(members[index])
    for index in shown.size():
        if shown[index].get_index() != index:
            rows.move_child(shown[index], index)
    var coordinates: Label = get_node("%Coordinates")
    front.custom_minimum_size.y = coordinates.get_minimum_size().y
    var ranks_height := front.get_combined_minimum_size().y
    if rear.visible:
        var rear_height := rear.get_combined_minimum_size().y
        ranks_height = maxf(ranks_height, rear_height) if rows.columns == 2 else ranks_height + rear_height
    # The dialogue is below the same eight-slot roster with or without hirelings.
    var row_count := 4 if rows.columns == 2 else 8
    var gap := rows.get_theme_constant("v_separation")
    var fitted := floorf((party.size.y - ranks_height - gap * row_count) / maxi(1, row_count))
    for index in members.size():
        var card := members[index]
        card.set_shortcut_number(index + 1)
        card.set_preferred_height(clampf(fitted, 0.0, CARD_HEIGHT))
        card.focus_previous = card.get_path_to(members[index - 1]) if index > 0 else NodePath()
        card.focus_next = card.get_path_to(members[index + 1]) if index + 1 < members.size() else NodePath()
