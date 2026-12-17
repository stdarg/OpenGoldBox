extends ColorRect

# The Character sheet step as a classic character sheet, in the game's own
# panels and type: a header with the name, identity, experience and money;
# the abilities with each one's classic columns; large Armor Class, Hit
# Points and THAC0 boxes over the saving throws; and, under the portrait,
# thief skills, spells a day or SRD skills. The page supplies the frame,
# title, step list, portrait, Back and Add to party, as on the steps beside
# it. The native view builds every label and value (creation_sheet.cpp).
const LEVEL := "LabelText18"
const STRONG := "AttributeColumn"
const NOTE := "LabelMuted"
const NAME := "LabelText24"
const BOX_VALUE := "LabelText28"
const LEFT := HORIZONTAL_ALIGNMENT_LEFT
const CENTER := HORIZONTAL_ALIGNMENT_CENTER
const RIGHT := HORIZONTAL_ALIGNMENT_RIGHT
const HEADER_HEIGHT := 40
const ROW_HEIGHT := 40
const GAP := 24
# Room kept for the scroll bar beside the column under the portrait.
const BAR_ROOM := 20

var _data: Dictionary
var _area: Control
var _layout: Control
var _portrait: Control
var _stacked := false
var _syncing := false


func _label(parent: Control, value: String, style := LEVEL, align := LEFT, wrap := false) -> Label:
    var label := Label.new()
    label.auto_translate_mode = AUTO_TRANSLATE_MODE_DISABLED
    label.text = value
    label.theme_type_variation = style
    label.horizontal_alignment = align
    label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
    if wrap:
        label.size_flags_horizontal = SIZE_EXPAND_FILL
        label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    parent.add_child(label)
    return label


func _palette(key: String) -> Color:
    return get_theme_color(key, "OpenGoldPalette")


# A value is coloured by whether it helps (benefit > 0) or hurts the
# character, and keeps its sign, so colour is never the only cue; a plain
# fact stays plain (UI style guide, 6.2).
func _tint(label: Label, benefit: int) -> void:
    if benefit != 0:
        label.add_theme_color_override("font_color",
            _palette("score_positive" if benefit > 0 else "score_negative"))


func _ready() -> void:
    color = _palette("panel")
    var host := get_parent()
    _layout = host.get_node("LargeTextForm")
    _area = host.get_node("SheetArea")
    _portrait = host.get_node("PortraitPreview")
    _area.item_rect_changed.connect(_follow_area)
    _portrait.item_rect_changed.connect(_queue_reflow)
    %Body.minimum_size_changed.connect(_fit_area)
    resized.connect(_queue_reflow)
    get_node("/root/DisplayLayout").text_size_changed.connect(func(_value): _queue_reflow())
    %Mask.draw.connect(func(): %Mask.draw_rect(Rect2(Vector2.ZERO, %Mask.size), color))
    # The sheet's own scroll bar runs beside the column under the portrait;
    # the scroll container's bar would run behind the portrait.
    var inner: VScrollBar = %Scroll.get_v_scroll_bar()
    inner.changed.connect(_sync_bar)
    inner.value_changed.connect(func(_value): _sync_bar())
    %ScrollBar.value_changed.connect(_scroll_to)
    %ScrollBar.gui_input.connect(_scroll_keys.bind(%ScrollBar))
    # The page's form is ready after this step.
    _take_form_keys.call_deferred()
    %ScrollBar.focus_entered.connect(%ScrollBar.queue_redraw)
    %ScrollBar.focus_exited.connect(%ScrollBar.queue_redraw)
    %ScrollBar.draw.connect(_draw_focus)
    %Combat.resized.connect(_arrange_boxes)


# This step occupies the page's content area wherever the page puts it.
func _follow_area() -> void:
    position = _area.position
    size = _area.size
    # On the stacked large-text page this step scrolls with the area.
    if _area.has_meta("scrollable_form_field"):
        set_meta("scrollable_form_field", true)
    else:
        remove_meta("scrollable_form_field")


# When the page stacks its rows for large text, the whole page scrolls, so the
# area takes the full height of the sheet instead of scrolling a second time.
func _fit_area() -> void:
    if not visible:
        return
    var needed: float = %Body.get_combined_minimum_size().y if _layout.handles_layout() else 0.0
    if not is_equal_approx(_area.custom_minimum_size.y, needed):
        _area.custom_minimum_size.y = needed


func _clear(parent: Control) -> void:
    for child in parent.get_children():
        parent.remove_child(child)
        child.queue_free()


func _panel(parent: Control) -> VBoxContainer:
    var panel := PanelContainer.new()
    panel.theme_type_variation = "CreationChoices"
    parent.add_child(panel)
    var lines := VBoxContainer.new()
    lines.add_theme_constant_override("separation", 0)
    panel.add_child(lines)
    return lines


# A row of a table, with the list's guide line under it, as on the
# Attributes step.
func _strip(parent: Control, height: int) -> MarginContainer:
    var strip := MarginContainer.new()
    strip.mouse_filter = MOUSE_FILTER_IGNORE
    strip.custom_minimum_size.y = height
    for side in ["left", "right"]:
        strip.add_theme_constant_override("margin_" + side, 16)
    strip.draw.connect(_draw_strip.bind(strip))
    parent.add_child(strip)
    return strip


func _draw_strip(strip: Control) -> void:
    if strip.get_index() < strip.get_parent().get_child_count() - 1:
        strip.draw_line(Vector2(0, strip.size.y - 0.5), Vector2(strip.size.x, strip.size.y - 0.5),
            get_theme_color("guide_color", "ItemList"), 1)


# A labelled field: its muted label over its value.
func _field(parent: Control, entry: Array, style := LEVEL) -> VBoxContainer:
    var field := VBoxContainer.new()
    field.add_theme_constant_override("separation", 0)
    parent.add_child(field)
    _label(field, entry[0], NOTE)
    _tint(_label(field, entry[1], style), entry[2])
    _say(field, entry[0] + " " + entry[1])
    return field


func _header() -> void:
    _clear(%Header)
    var identity := VBoxContainer.new()
    identity.size_flags_horizontal = SIZE_EXPAND_FILL
    identity.add_theme_constant_override("separation", 8)
    %Header.add_child(identity)
    _say(_label(identity, _data.name, NAME), _data.name)
    var fields := HFlowContainer.new()
    fields.add_theme_constant_override("h_separation", GAP)
    fields.add_theme_constant_override("v_separation", 8)
    identity.add_child(fields)
    for entry in _data.identity:
        _field(fields, entry)
    for remark in _data.remarks:
        _say(_label(identity, remark, LEVEL, LEFT, true), remark)
    if _data.standing.is_empty():
        return
    var standing := HBoxContainer.new()
    standing.theme_type_variation = "HBoxContainerGap24"
    standing.size_flags_vertical = SIZE_SHRINK_END
    %Header.add_child(standing)
    for entry in _data.standing:
        _field(standing, entry, STRONG).alignment = BoxContainer.ALIGNMENT_END


# One row per ability: its name and score, then its classic columns in
# labelled cells that wrap onto further lines in a narrow column.
func _abilities() -> void:
    _clear(%Left)
    var lines := _panel(%Left)
    _say(_label(_strip(lines, HEADER_HEIGHT), _data.abilities_title, STRONG), _data.abilities_title)
    for ability in _data.abilities:
        var strip := _strip(lines, ROW_HEIGHT)
        strip.add_theme_constant_override("margin_top", 8)
        strip.add_theme_constant_override("margin_bottom", 8)
        var line := HBoxContainer.new()
        line.theme_type_variation = "HBoxContainerGap16"
        strip.add_child(line)
        var score := VBoxContainer.new()
        score.add_theme_constant_override("separation", 0)
        score.set_meta("ability_name", true)
        line.add_child(score)
        _label(score, ability.name, STRONG)
        _tint(_label(score, ability.score, NAME), ability.benefit)
        _say(score, ability.name + " " + ability.score)
        var cells := HFlowContainer.new()
        cells.size_flags_horizontal = SIZE_EXPAND_FILL
        cells.add_theme_constant_override("h_separation", GAP)
        cells.add_theme_constant_override("v_separation", 8)
        line.add_child(cells)
        for column in ability.columns:
            _field(cells, column)
    for note in _data.ability_notes:
        _say(_label(%Left, note, NOTE, LEFT, true), note)


# The large boxes: each value in large type under its name. Hit Points
# take the colour and explanation the party's sheets give them.
func _combat() -> void:
    _clear(%Boxes)
    for entry in _data.combat:
        var panel := PanelContainer.new()
        panel.theme_type_variation = "CreationChoices"
        panel.size_flags_horizontal = SIZE_EXPAND_FILL
        panel.tooltip_text = entry[3]
        _say(panel, entry[0] + " " + entry[1])
        %Boxes.add_child(panel)
        var box := VBoxContainer.new()
        box.add_theme_constant_override("separation", 4)
        panel.add_child(box)
        _label(box, entry[0], STRONG, CENTER)
        var value := _label(box, entry[1], BOX_VALUE, CENTER)
        if not entry[2].is_empty():
            value.add_theme_color_override("font_color", _palette(entry[2]))
    for child in %Combat.get_children():
        if child != %Boxes:
            %Combat.remove_child(child)
            child.queue_free()
    for note in _data.combat_notes:
        _say(_label(%Combat, note, NOTE, LEFT, true), note)


# The boxes form even rows: as many to a row as fit, spread over the fewest
# rows, so four boxes that fit three to a row make two rows of two.
func _arrange_boxes() -> void:
    var count := %Boxes.get_child_count()
    if count == 0:
        return
    var widest := 0.0
    for box: Control in %Boxes.get_children():
        widest = maxf(widest, box.get_combined_minimum_size().x)
    var gap: float = %Boxes.get_theme_constant("h_separation")
    var fit := maxi(1, int((%Combat.size.x + gap) / (widest + gap)))
    var rows := ceili(float(count) / fit)
    var columns := ceili(float(count) / rows)
    if %Boxes.columns != columns:
        %Boxes.columns = columns


# A titled table of labelled values, such as the saving throws; a row with a
# note, such as an SRD skill's training, shows it under the label. In a table
# of prose, such as the features, each value is a paragraph under its label.
func _group(parent: Control, group: Dictionary) -> void:
    var lines := _panel(parent)
    if not group.title.is_empty():
        _say(_label(_strip(lines, HEADER_HEIGHT), group.title, STRONG), group.title)
    for entry in group.rows:
        var strip := _strip(lines, ROW_HEIGHT)
        for side in ["top", "bottom"]:
            strip.add_theme_constant_override("margin_" + side, 4)
        var line := HBoxContainer.new()
        line.theme_type_variation = "HBoxContainerGap16"
        strip.add_child(line)
        var named := VBoxContainer.new()
        named.size_flags_horizontal = SIZE_EXPAND_FILL
        named.alignment = BoxContainer.ALIGNMENT_CENTER
        named.add_theme_constant_override("separation", 0)
        line.add_child(named)
        if entry[0].is_empty():
            _label(named, entry[1], LEVEL, LEFT, true)
        elif group.prose:
            _label(named, entry[0], NOTE, LEFT, true)
            _label(named, entry[1], LEVEL, LEFT, true)
        else:
            _label(named, entry[0], LEVEL, LEFT, true)
            _tint(_label(line, entry[1], LEVEL, RIGHT), entry[2])
        if not entry[3].is_empty():
            _label(named, entry[3], NOTE, LEFT, true)
        var parts := [entry[0], entry[1], entry[3]].filter(func(part): return not part.is_empty())
        _say(line, " ".join(parts))


# The tables of a column, after what the column keeps: the boxes in the
# centre, the room under the portrait at the side.
func _groups(parent: Control, groups: Array, keep: Control) -> void:
    for child in parent.get_children():
        if child != keep:
            parent.remove_child(child)
            child.queue_free()
    for group in groups:
        _group(parent, group)


func _queue_reflow() -> void:
    if visible and is_inside_tree():
        _reflow.call_deferred()


# Wide, the columns sit side by side and the column under the portrait starts
# below it. Stacked for large text or a narrow window, the sheet reads from
# the top: the header, the boxes, the abilities, then the rest; the page
# scrolls as a whole and the portrait follows the sheet.
func _reflow() -> void:
    if not visible or _data.is_empty():
        return
    _stacked = _layout.handles_layout()
    %Body.vertical = _stacked
    %Columns.vertical = _stacked
    var combat_home: Control = %Main if _stacked else %Centre
    if %Combat.get_parent() != combat_home:
        %Combat.reparent(combat_home, false)
    combat_home.move_child(%Combat, 1 if _stacked else 0)
    _size_ability_names()
    var below := 0.0
    if not _stacked:
        var portrait := _portrait.get_global_rect()
        below = maxf(0, portrait.end.y + 16 - global_position.y)
        %Side.custom_minimum_size.x = maxf(0, portrait.size.x - BAR_ROOM)
        %Side.size_flags_horizontal = SIZE_FILL
    else:
        %Side.custom_minimum_size.x = 0
        %Side.size_flags_horizontal = SIZE_EXPAND_FILL
    %BelowPortrait.custom_minimum_size.y = below
    %BelowPortrait.visible = below > 0
    # Wide, the column under the portrait keeps its room even when empty.
    %Side.visible = not _stacked or %Side.get_child_count() > 1
    # Wide, the side column ends where the bar starts, so the bar runs
    # beside it from the portrait's foot to the bottom of the area.
    %Scroll.offset_right = 0 if _stacked else -BAR_ROOM
    %Mask.visible = not _stacked and below > 0
    %Mask.position = Vector2(size.x - _portrait.size.x, 0)
    %Mask.size = Vector2(_portrait.size.x, below)
    %ScrollBar.position = Vector2(size.x - %ScrollBar.get_combined_minimum_size().x, below)
    %ScrollBar.size = Vector2(%ScrollBar.get_combined_minimum_size().x, maxf(1, size.y - below))
    _sync_bar()
    _arrange_boxes()
    _fit_area.call_deferred()


# Ability names line up: each takes the widest name's room.
func _size_ability_names() -> void:
    var widest := 0.0
    var names: Array[Control] = []
    for panel in %Left.get_children():
        for block in panel.find_children("*", "VBoxContainer", true, false):
            if block.has_meta("ability_name"):
                names.append(block)
                block.custom_minimum_size.x = 0
                widest = maxf(widest, block.get_combined_minimum_size().x)
    for block in names:
        block.custom_minimum_size.x = widest


func _sync_bar() -> void:
    var inner: VScrollBar = %Scroll.get_v_scroll_bar()
    _syncing = true
    %ScrollBar.max_value = inner.max_value
    %ScrollBar.page = inner.page
    %ScrollBar.value = inner.value
    _syncing = false
    %ScrollBar.visible = visible and not _stacked and inner.max_value > inner.page + 0.5
    if %ScrollBar.visible:
        %ScrollBar.focus_mode = FOCUS_ALL
    else:
        %ScrollBar.focus_mode = FOCUS_NONE


func _scroll_to(value: float) -> void:
    if not _syncing:
        %Scroll.scroll_vertical = int(value)


# Stacked, the page's own bar scrolls the sheet; on this step its keys
# scroll it too, rather than moving focus on to Add to party.
func _take_form_keys() -> void:
    var bar: VScrollBar = _layout._scroll
    bar.gui_input.connect(func(event: InputEvent):
        if is_visible_in_tree():
            _scroll_keys(event, bar))


# The arrow keys scroll the sheet a row; Page Up, Page Down, Home and End a
# page or to either end. The bar keeps focus: the keys never move it on.
func _scroll_keys(event: InputEvent, bar: ScrollBar) -> void:
    var key := event as InputEventKey
    if key == null or not key.pressed:
        return
    match key.keycode:
        KEY_DOWN:
            bar.value += ROW_HEIGHT
        KEY_UP:
            bar.value -= ROW_HEIGHT
        KEY_PAGEDOWN:
            bar.value += bar.page * 0.9
        KEY_PAGEUP:
            bar.value -= bar.page * 0.9
        KEY_HOME:
            bar.value = bar.min_value
        KEY_END:
            bar.value = bar.max_value
        _:
            return
    accept_event()


# Keyboard focus is a ring around the bar, as on a button.
func _draw_focus() -> void:
    if %ScrollBar.has_focus():
        %ScrollBar.draw_style_box(get_theme_stylebox("focus", "Button"),
            Rect2(Vector2.ZERO, %ScrollBar.size))


# What a control shows, for sheet_text().
func _say(control: Control, shown: String) -> void:
    control.set_meta("sheet_text", shown)


# Every fact the sheet shows, one to a line in reading order: for tests and
# checks that read the sheet.
func sheet_text() -> String:
    var lines: PackedStringArray = []
    _collect(%Body, lines)
    return "\n".join(lines)


func _collect(control: Node, lines: PackedStringArray) -> void:
    for child in control.get_children():
        if child is Control and not child.visible:
            continue
        if child.has_meta("sheet_text"):
            lines.append(child.get_meta("sheet_text"))
        _collect(child, lines)


func present(data: Dictionary) -> void:
    var entering := not visible
    _data = data
    _area.show()
    _follow_area()
    show()
    _header()
    _abilities()
    _combat()
    _groups(%Centre, data.centre + data.details, %Combat)
    _groups(%Side, data.side, %BelowPortrait)
    _reflow()
    if entering:
        %Scroll.scroll_vertical = 0


func leave() -> void:
    hide()
    _area.hide()
    _area.custom_minimum_size.y = 0
    %ScrollBar.hide()
