extends MarginContainer

# A character's sheet under the original rules (issue 862): identity and the
# numbers at a glance with advancement, the effects at work on the character,
# if any, the ability scores with saving
# throws, combat over the full width, the inventory, then thief skills with
# spells. While the sections pair up, the inventory is a strip pinned under
# the scrolling sheet, with a scroll of its own; stacked, it follows combat.
# A party member's items are rows to click, which ask the host to ready or
# put away (item_activated); its portrait asks for another (portrait_activated)
# and the Inventory heading offers its auto-equip strategy (strategy_chosen)
# where the host offers that. The
# native view builds every label and value (character_sheet_data.cpp); this
# lays them out for the width and text size it has: sections side by side
# while a pair fits, stacked otherwise, and each table in the widest form
# that fits, so nothing scrolls sideways and no text shrinks. The host keeps
# its own actions outside this scene.
const MemberPortrait := preload("res://scenes/member_portrait.gd")
const NAME := "LabelGoldText27"
const TITLE := "LabelGoldText19"
const HEADER := "AttributeColumn"
const BODY := "LabelText18"
const MUTED := "LabelMuted"
const GLANCE := "LabelText24"
const LEFT := HORIZONTAL_ALIGNMENT_LEFT
const CENTER := HORIZONTAL_ALIGNMENT_CENTER
const RIGHT := HORIZONTAL_ALIGNMENT_RIGHT
# A table column takes its widest cell's width, or shares the room left over.
const FIT := 0
const GROW := 1
# Sections pair up while the sheet is at least this many body-text sizes wide.
const TWO_COLUMN_EMS := 76.0
const NO_VALUE := "—"
const NO_BREAK := "\u00A0"
# The sections end this far from the sheet's right edge, as in the issue's
# mock-ups: the scroll bar stands in it, clear of the sections.
const BAR_ROOM := 24.0
# The pinned inventory shows this many items before it scrolls: one more
# than the four it showed with its hint on a line of its own (issue 884).
const STRIP_ROWS := 5

# A party member's item was clicked: the host readies it or puts it away,
# then shows the sheet again with refresh().
signal item_activated(item: int)
# The portrait was clicked, where the host offers another (data.portrait_action).
signal portrait_activated
signal combat_icon_edit_requested
# Another auto-equip strategy was chosen, by its index in
# data.inventory.auto_equip.choices, where the host offers them.
signal strategy_chosen(index: int)

# Set by a host whose page already scrolls: the sheet then takes its whole
# height and leaves the scrolling to the page.
var host_scrolls := false: set = set_host_scrolls
# Set by a host that is a page with controls of its own, whose buttons keep
# the arrow keys: Tab then reaches the sheet's scroll area, and the keys
# scroll the sheet while it has the keyboard.
@export var keys_need_focus := false
@export var show_inventory := true
# The Party Roster already shows the selected member's name, race and gender.
@export var show_roster_identity := true

var _data := {}
var _action_pose := false
# Spacing is measured in logical pixels on the reference canvas.
var _unit := 1.0
var _font_size := 18
var _available := 0.0
var _queued := false
var _built_for := Vector3.ZERO
var _reading_before_text_resize := {}


func _ready() -> void:
    resized.connect(_queue_rebuild)
    var display := get_node("/root/DisplayLayout")
    display.text_size_changing.connect(_remember_reading_position)
    display.text_size_changed.connect(func(_percent): _queue_rebuild())
    %Scroll.get_v_scroll_bar().visibility_changed.connect(_reserve_bar)
    %Strip.draw.connect(func(): %Strip.draw_rect(Rect2(Vector2.ZERO, %Strip.size), _palette("panel")))
    _reserve_bar()
    _take_focus()


func set_host_scrolls(value: bool) -> void:
    host_scrolls = value
    if not is_node_ready():
        return
    %Scroll.vertical_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED if value \
        else ScrollContainer.SCROLL_MODE_AUTO
    _reserve_bar()
    _take_focus()
    _queue_rebuild()


# A sheet that scrolls itself on a host's page can be reached with Tab.
func _take_focus() -> void:
    var focusable := keys_need_focus and not host_scrolls
    %Scroll.focus_mode = FOCUS_ALL if focusable else FOCUS_NONE
    %Scroll.draw_focus_border = focusable


# The sheet keeps the scroll bar's room whether or not the bar shows, so the
# bar's coming and going never changes the layout.
func _reserve_bar() -> void:
    var bar: VScrollBar = %Scroll.get_v_scroll_bar()
    var room := 0.0 if host_scrolls else _bar_room() - (bar.get_combined_minimum_size().x if bar.visible else 0.0)
    %Page.add_theme_constant_override("margin_right", int(room))
    # The pinned inventory ends where the sections do.
    %StripFrame.add_theme_constant_override("margin_right", int(_bar_room()))


func _bar_room() -> float:
    return 0.0 if host_scrolls else maxf(_px(BAR_ROOM), %Scroll.get_v_scroll_bar().get_combined_minimum_size().x)


func present(data: Dictionary) -> void:
    _action_pose = false
    _data = data
    _built_for = Vector3.ZERO
    _rebuild()
    %StripScroll.scroll_vertical = 0
    if not host_scrolls:
        %Scroll.scroll_vertical = 0


# The same character after a change to it, such as an item readied: the
# sheet shows the new numbers and stays where it was, the keyboard on the
# same item.
func refresh(data: Dictionary) -> void:
    var places := [%Scroll.scroll_vertical, %StripScroll.scroll_vertical]
    _data = data
    _built_for = Vector3.ZERO
    _rebuild()
    await get_tree().process_frame
    %Scroll.scroll_vertical = places[0]
    %StripScroll.scroll_vertical = places[1]


func _queue_rebuild() -> void:
    if _queued or _data.is_empty() or not is_inside_tree():
        return
    _queued = true
    _rebuild_in_place.call_deferred()


func _remember_reading_position() -> void:
    if is_visible_in_tree() and not host_scrolls:
        _reading_before_text_resize = _reading_position()


func _reading_position() -> Dictionary:
    var reading := _section_in_view()
    if not reading.is_empty():
        var bar: VScrollBar = %Scroll.get_v_scroll_bar()
        reading.at_bottom = bar.visible and bar.value >= bar.max_value - bar.page - 1
    return reading


# A new width or text size lays the sheet out again and keeps the section
# the player was reading in view.
func _rebuild_in_place() -> void:
    _queued = false
    var remembered := _reading_before_text_resize
    _reading_before_text_resize = {}
    if not is_visible_in_tree():
        return
    var layout := Vector3(size.x, get_theme_font_size("font_size", BODY), 1.0 if host_scrolls else 0.0)
    if layout == _built_for:
        return
    var reading := remembered if not remembered.is_empty() else _reading_position()
    _rebuild()
    if reading.is_empty() or host_scrolls:
        return
    await get_tree().process_frame
    if reading.at_bottom:
        var bar: VScrollBar = %Scroll.get_v_scroll_bar()
        %Scroll.scroll_vertical = ceili(bar.max_value - bar.page)
        return
    # A section is in a pair's row while the sheet is wide and on its own
    # when stacked.
    var section: Control = null
    for section_name in [reading.name, reading.name.trim_suffix("Row"), reading.name + "Row"]:
        if section == null:
            section = %Body.get_node_or_null(NodePath(section_name))
    if section:
        %Scroll.scroll_vertical = int(section.position.y + reading.part * section.size.y)


# The section at the top of the view and how far into it the view starts.
func _section_in_view() -> Dictionary:
    var top: float = %Scroll.scroll_vertical
    for section: Control in %Body.get_children():
        if section.position.y + section.size.y > top:
            return {"name": String(section.name),
                "part": clampf((top - section.position.y) / maxf(section.size.y, 1.0), 0.0, 1.0)}
    return {}


func _rebuild() -> void:
    if _data.is_empty():
        _clear()
        return
    _font_size = get_theme_font_size("font_size", BODY)
    _unit = _font_size * 100.0 / (18.0 * get_node("/root/DisplayLayout").percent)
    # A window with no size yet (a headless run has none at all) still gets
    # its sheet, stacked, so sheet_text() never depends on the layout.
    _available = size.x - _bar_room() if size.x > 0 else 0.0
    _built_for = Vector3(size.x, _font_size, 1.0 if host_scrolls else 0.0)
    %Body.add_theme_constant_override("separation", _px(16))
    %Layout.add_theme_constant_override("separation", _px(16))
    add_theme_constant_override("margin_bottom", 0 if host_scrolls else _px(12))
    queue_redraw()
    _reserve_bar()
    var focused: Variant = _focused_part()
    var wide := _available / _font_size >= TWO_COLUMN_EMS
    _build(wide)
    if wide and not _fits():
        _build(false)
    _focus_part(focused)


# The part of the sheet that has the keyboard: an item's id, the name of the
# portrait or the auto-equip strategy, or null. A rebuild makes every control
# again, so it gives the keyboard back.
func _focused_part() -> Variant:
    var focused := get_viewport().gui_get_focus_owner() if is_inside_tree() else null
    if focused == null or not is_ancestor_of(focused):
        return null
    if focused.has_meta("item"):
        return focused.get_meta("item")
    return String(focused.name) if focused.name in ["Portrait", "AutoEquip"] else null


# It waits for the new controls to be placed: a scroll area brings the
# control with the keyboard into view, and must know where it is.
func _focus_part(part: Variant) -> void:
    if part == null:
        return
    await get_tree().process_frame
    var control: Control = find_child(part, true, false) if part is String else item_row(part)
    if control != null and control.focus_mode != FOCUS_NONE:
        control.grab_focus()


# The control a party member's item is readied with; null for an item the
# sheet only lists.
func item_row(item: int) -> BaseButton:
    for row in item_rows():
        if row.get_meta("item") == item:
            return row
    return null


func item_rows() -> Array:
    var holder: Control = %StripItems if %StripFrame.visible else %Body
    return holder.find_children("*", "BaseButton", true, false).filter(
        func(row): return row.has_meta("item"))


# Whether the inventory is the strip pinned under the sheet.
func inventory_pinned() -> bool:
    return %StripFrame.visible


# A line parts the sheet from the host's actions under it.
func _draw() -> void:
    if not host_scrolls and not _data.is_empty():
        var thickness := maxi(1, _px(1))
        draw_rect(Rect2(0, size.y - thickness, size.x - _bar_room(), thickness), _palette("line"))


func _clear() -> void:
    for holder in [%Body, %StripHead, %StripItems]:
        for child in holder.get_children():
            holder.remove_child(child)
            child.free()
    %StripFrame.visible = false


func _build(wide: bool) -> void:
    _clear()
    _identity(wide)
    _status_effects()
    var abilities := _section("Abilities", wide)
    var saves := _section("SavingThrows", wide, _row_of(abilities))
    _saving_throws(saves)
    _abilities(abilities)
    _combat()
    if _has_inventory():
        # Pinned while the sections pair up, unless the host's page scrolls
        # the whole sheet.
        if wide and not host_scrolls:
            _inventory_strip()
        else:
            var inventory := _section("Inventory")
            _inventory(inventory, inventory)
    # The sections after combat, in pairs while the sheet is wide; one left
    # over takes the whole width. Each pair's fixed table is filled first,
    # so the thief skills, which adapt, are measured against the room that
    # is really left.
    var groups := []
    if not _data.thief_skills.lines.is_empty():
        groups.append([_thief_skills, true])
    for list in _data.spells:
        groups.append([_spell_list.bind(list), false])
    if not _data.campaign.is_empty():
        groups.append([_campaign, false])
    var panels := []
    var row: Control = null
    for at in groups.size():
        var first := at % 2 == 0
        var lone := first and at == groups.size() - 1
        var panel := _section("Group%d" % at, wide and not lone, null if first else row)
        row = _row_of(panel)
        panels.append(panel)
    for adaptive in [false, true]:
        for at in groups.size():
            if groups[at][1] == adaptive:
                groups[at][0].call(panels[at])


func _px(reference: float) -> int:
    return roundi(reference * _unit)


# Whether the sections, and the inventory pinned under them, fit the width.
func _fits() -> bool:
    var widest: float = %Body.get_combined_minimum_size().x
    if %StripFrame.visible:
        widest = maxf(widest, %Strip.get_combined_minimum_size().x)
    return widest <= _available + 0.5


func _palette(key: String) -> Color:
    return get_theme_color(key, "OpenGoldPalette")


# Builds the first form that fits the sheet's width; the last is the
# narrowest and is kept whether or not it fits.
func _first_fitting(forms: Array[Callable]) -> void:
    for at in forms.size():
        var built: Control = forms[at].call()
        if at == forms.size() - 1 or _fits():
            return
        built.get_parent().remove_child(built)
        built.free()


func _label(value: String, style := BODY, align := LEFT) -> Label:
    var label := Label.new()
    label.auto_translate_mode = AUTO_TRANSLATE_MODE_DISABLED
    label.text = value
    label.theme_type_variation = style
    label.horizontal_alignment = align
    label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
    label.mouse_filter = MOUSE_FILTER_IGNORE
    return label


func _add(parent: Control, child: Control) -> Control:
    parent.add_child(child)
    return child


# A label whose words wrap in the room it is given, for a name or a note.
# It breaks between words only, so a number, a sign or dice stay whole.
func _wrapping(label: Label, least_ems := 8.0) -> Label:
    label.autowrap_mode = TextServer.AUTOWRAP_WORD
    label.size_flags_horizontal = SIZE_EXPAND_FILL
    label.custom_minimum_size.x = least_ems * _font_size
    return label


# A label that may break between its words where its column is narrow, as a
# long translated heading or name must at large text. It is never narrower
# than its longest word, so no word, number or sign splits.
func _breaking(label: Label) -> Label:
    var font := get_theme_font("font", label.theme_type_variation)
    var font_size := get_theme_font_size("font_size", label.theme_type_variation)
    var widest := 0.0
    for word in label.text.split(" ", false):
        widest = maxf(widest, font.get_string_size(word, LEFT, -1, font_size).x)
    label.autowrap_mode = TextServer.AUTOWRAP_WORD
    label.custom_minimum_size.x = ceilf(widest) + 1.0
    return label


# A value is coloured by whether it helps (benefit > 0) or hurts the
# character and keeps its sign, so colour is never the only cue; a zero or a
# plain fact stays plain (UI style guide, 6.2).
func _tint(label: Label, benefit: int) -> Label:
    if benefit != 0:
        _colour(label, "score_positive" if benefit > 0 else "score_negative")
    return label


func _colour(label: Label, palette_key: String) -> Label:
    label.add_theme_color_override("font_color", _palette(palette_key))
    return label


func _box(vertical: bool, gap: float) -> BoxContainer:
    var box := BoxContainer.new()
    box.vertical = vertical
    box.add_theme_constant_override("separation", _px(gap))
    return box


func _flow(gap: float) -> HFlowContainer:
    var flow := HFlowContainer.new()
    flow.add_theme_constant_override("h_separation", _px(gap))
    flow.add_theme_constant_override("v_separation", _px(4))
    return flow


func _spacer() -> Control:
    var spacer := Control.new()
    spacer.size_flags_horizontal = SIZE_EXPAND_FILL
    spacer.mouse_filter = MOUSE_FILTER_IGNORE
    return spacer


# A separator in the theme's line colour, across or, in a row, down.
func _rule(down := false) -> ColorRect:
    var rule := ColorRect.new()
    rule.color = _palette("line")
    rule.mouse_filter = MOUSE_FILTER_IGNORE
    var thickness := maxi(1, _px(1))
    rule.custom_minimum_size = Vector2(thickness, 0) if down else Vector2(0, thickness)
    return rule


# A section's panel in the theme's panel colour; returns the column its
# content goes in. Paired, it shares a row with the section before it.
func _section(section_name: String, paired := false, row: Control = null) -> BoxContainer:
    var panel := MarginContainer.new()
    panel.name = section_name
    panel.size_flags_horizontal = SIZE_EXPAND_FILL
    for side in ["left", "right"]:
        panel.add_theme_constant_override("margin_" + side, _px(26))
    for side in ["top", "bottom"]:
        panel.add_theme_constant_override("margin_" + side, _px(18))
    panel.draw.connect(func(): panel.draw_rect(Rect2(Vector2.ZERO, panel.size), _palette("panel")))
    if paired and row == null:
        row = _box(false, 16)
        row.name = section_name + "Row"
        %Body.add_child(row)
    (row if paired else %Body).add_child(panel)
    var content := _box(true, 8)
    if paired:
        content.set_meta("row", row)
    panel.add_child(content)
    return content


# The row a paired section shares, or null for a section on its own.
func _row_of(content: Control) -> Control:
    return content.get_meta("row") if content.has_meta("row") else null


# A section's title in gold, with a muted note at its right or, where both
# do not fit on a line, under it.
func _heading(parent: Control, title: String, note := "", note_style := MUTED) -> void:
    if note.is_empty():
        _say(_add(parent, _label(title, TITLE)), title)
        return
    var beside := func():
        var line := _add(parent, _box(false, 16))
        line.add_child(_label(title, TITLE))
        line.add_child(_spacer())
        line.add_child(_label(note, note_style))
        _say(line, title + "\n" + note)
        return line
    var under := func():
        var lines := _add(parent, _box(true, 2))
        lines.add_child(_label(title, TITLE))
        lines.add_child(_wrapping(_label(note, note_style), 4.0))
        _say(lines, title + "\n" + note)
        return lines
    _first_fitting([beside, under])


# A table: rows of cells in columns that line up. Each column is FIT or GROW.
func _table(parent: Control, kinds: Array, gap := 24.0) -> BoxContainer:
    var table := _box(true, 0)
    table.size_flags_vertical = SIZE_EXPAND_FILL
    table.set_meta("kinds", kinds)
    table.set_meta("gap", _px(gap))
    parent.add_child(table)
    return table


func _row(table: BoxContainer, cells: Array, said := "", padding := 10.0) -> HBoxContainer:
    var row := HBoxContainer.new()
    row.add_theme_constant_override("separation", table.get_meta("gap"))
    row.size_flags_vertical = SIZE_EXPAND_FILL
    row.custom_minimum_size.y = get_theme_default_font().get_height(_font_size) + _px(padding)
    row.set_meta("table_row", true)
    for cell: Control in cells:
        row.add_child(cell)
    if not said.is_empty():
        _say(row, said)
    table.add_child(row)
    return row


func _header_row(table: BoxContainer, titles: Array, aligns: Array, narrow := false) -> void:
    var cells := []
    for at in titles.size():
        var title := _label(titles[at], HEADER, aligns[at])
        if narrow:
            _breaking(title).vertical_alignment = VERTICAL_ALIGNMENT_BOTTOM
        cells.append(title)
    _row(table, cells, "", 6.0).size_flags_vertical = SIZE_FILL
    table.add_child(_rule())


# Gives every column its width: the widest of its cells.
func _align_columns(table: BoxContainer) -> void:
    var kinds: Array = table.get_meta("kinds")
    var widths := []
    widths.resize(kinds.size())
    widths.fill(0.0)
    var rows := table.get_children().filter(func(row): return row.has_meta("table_row"))
    var names_at: int = table.get_meta("names_at", -1)
    for row in rows:
        for at in row.get_child_count():
            widths[at] = maxf(widths[at], row.get_child(at).get_combined_minimum_size().x)
    for row in rows:
        for at in row.get_child_count():
            var cell: Control = row.get_child(at)
            cell.custom_minimum_size.x = widths[at]
            if kinds[at] == GROW:
                cell.size_flags_horizontal = SIZE_EXPAND_FILL
            # A narrow table's names take most of the room to spare.
            if at == names_at:
                cell.size_flags_stretch_ratio = 4.0


# A table as it is while it fits, and otherwise narrow: its headings and its
# rows' names break between words. `build` takes whether it is narrow first.
func _fitted_table(build: Callable) -> void:
    _first_fitting([func(): return build.call(false), func(): return build.call(true)])


# A row's name, which may break in a narrow table.
func _name_cell(value: String, narrow: bool, style := BODY) -> Label:
    var cell := _label(value, style)
    return _breaking(cell) if narrow else cell


func _empty() -> Control:
    var cell := Control.new()
    cell.mouse_filter = MOUSE_FILTER_IGNORE
    return cell


# What a control shows, for sheet_text().
func _say(control: Control, shown: String) -> Control:
    control.set_meta("sheet_text", shown)
    return control


func _joined(parts: Array) -> String:
    return " ".join(parts.filter(func(part): return not str(part).is_empty()))


# --- Identity, the numbers at a glance and advancement ---------------------

func _identity(wide: bool) -> void:
    var content := _section("Identity")
    var top := _add(content, _box(false, 24))
    var block := _add(top, _box(true, 6))
    block.size_flags_horizontal = SIZE_EXPAND_FILL
    if wide:
        block.size_flags_stretch_ratio = 1.1
        top.add_child(_rule(true))
        var advancement := _add(top, _box(true, 6))
        advancement.size_flags_horizontal = SIZE_EXPAND_FILL
        _advancement(advancement)
    _art(top)
    _names(block)
    if wide:
        block.add_child(_rule())
        _first_fitting([_glance_fields.bind(block, 48), _glance_fields.bind(block, 28),
            _glance_pairs.bind(block, 3), _glance_pairs.bind(block, 2),
            _glance_pairs.bind(block, 1, true)])
        return
    # Narrow, the numbers sit beside the art while they fit there, and
    # under the name and art, across the panel, when they do not.
    var beside_art := func():
        var beside := _add(block, _box(true, 6))
        beside.add_child(_rule())
        _glance_fields(beside, 48)
        return beside
    var under_art := func(columns: int, wraps: bool):
        var under := _add(content, _box(true, 6))
        under.add_child(_rule())
        _glance_pairs(under, columns, wraps)
        return under
    _first_fitting([beside_art, under_art.bind(3, false), under_art.bind(2, false),
        under_art.bind(1, true)])
    content.add_child(_rule())
    _advancement(content)


func _names(block: Control) -> void:
    var identity: Array = _data.identity
    if show_roster_identity:
        _say(_add(block, _wrapping(_label(_data.name, NAME), 6.0)), _data.name)
    else:
        # character_sheet_model's identity starts with race and gender.
        identity = identity.slice(2)
    var line := _add(block, _flow(10)) as HFlowContainer
    _say(line, " · ".join(identity))
    for at in identity.size():
        if at > 0:
            var dot := _label("·")
            dot.set_meta("dot", true)
            line.add_child(dot)
        line.add_child(_label(identity[at]))
    line.sort_children.connect(_hide_stray_dots.bind(line))


# --- Status effects --------------------------------------------------------

# The colors of a line's name, by its tone (character_sheet_data.cpp).
const TONES := {"helps": "effect_helps", "harms": "effect_harms",
    "unconscious": "status_unconscious", "dead": "status_dead"}
# Between an effect's name, its source and the time left.
const EFFECT_GAP := 15.0


# The effects at work on the character, up to three groups side by side, each
# a table of name, source and time left. A character with none has no section.
func _status_effects() -> void:
    var lines: Array = _data.status
    if lines.is_empty():
        return
    var content := _section("StatusEffects")
    _heading(content, tr("Status effects"))
    content.add_child(_rule())
    var forms: Array[Callable] = []
    for groups in range(mini(3, lines.size()), 0, -1):
        forms.append(_effect_groups.bind(content, groups, false))
    forms.append(_effect_groups.bind(content, 1, true))
    _first_fitting(forms)


# The lines go across the groups, then down, as they are read.
func _effect_groups(parent: Control, groups: int, wraps: bool) -> Control:
    var row := _add(parent, _box(false, EFFECT_GAP))
    for group in groups:
        if group > 0:
            row.add_child(_rule(true))
        var lines: Array = range(group, _data.status.size(), groups).map(
            func(at: int) -> Dictionary: return _data.status[at])
        var parts := ["name", "source", "time"].filter(func(part: String) -> bool:
            return lines.any(func(line: Dictionary) -> bool: return not line[part].is_empty()))
        var table := GridContainer.new()
        table.columns = parts.size()
        table.size_flags_horizontal = SIZE_EXPAND_FILL
        table.add_theme_constant_override("h_separation", _px(EFFECT_GAP))
        table.add_theme_constant_override("v_separation", _px(10))
        for line: Dictionary in lines:
            for part: String in parts:
                table.add_child(_effect_cell(line, part, wraps))
        row.add_child(table)
    return row


func _effect_cell(line: Dictionary, part: String, wraps: bool) -> Label:
    var stands_out: bool = part == "name" and line.tone in ["unconscious", "dead"]
    var cell := _label(line[part], HEADER if stands_out else BODY)
    if part == "name":
        _say(cell, _joined([line.name, line.source, line.time]))
        if TONES.has(line.tone):
            _colour(cell, TONES[line.tone])
    return _breaking(cell) if wraps else cell


# A dot separates two facts on one line; it does not end or start a line.
func _hide_stray_dots(line: HFlowContainer) -> void:
    for at in line.get_child_count():
        var dot: Control = line.get_child(at)
        if not dot.has_meta("dot"):
            continue
        var before: Control = line.get_child(at - 1)
        var after: Control = line.get_child(at + 1)
        var between := is_equal_approx(before.position.y, dot.position.y) \
            and is_equal_approx(after.position.y, dot.position.y)
        dot.modulate.a = 1.0 if between else 0.0


# The portrait at the upper right with the combat icon at its left, each
# whole and in proportion; a character without art keeps its text.
func _art(top: Control) -> void:
    var side := minf(196.0 * _unit, _available * 0.15)
    for entry in [["CombatIcon", _combat_pose_texture(), 0.52], ["Portrait", _data.portrait, 1.0]]:
        if entry[1] == null:
            continue
        var portrait: bool = entry[0] == "Portrait"
        var action: String = _data.get("portrait_action" if portrait else "combat_icon_action", "")
        var activate: Callable = portrait_activated.emit if portrait else _toggle_combat_pose
        var art: Control = _art_button(entry[1], action, activate) if not action.is_empty() else _picture(entry[1])
        art.name = entry[0]
        if portrait and _data.has("vitals"):
            art.set_script(MemberPortrait)
            art.vitals = _data.vitals
            art.portrait_hint = _data.get("portrait_hint", "")
            art.level_up_badge = _data.get("level_up_badge", false)
            art.mouse_filter = MOUSE_FILTER_PASS if action.is_empty() else MOUSE_FILTER_STOP
        if not portrait and _data.get("combat_icon_editable", false):
            art.gui_input.connect(_combat_icon_input.bind(art))
        art.custom_minimum_size = Vector2(side, side) * entry[2]
        art.size_flags_vertical = SIZE_SHRINK_BEGIN if entry[2] == 1.0 else SIZE_SHRINK_CENTER
        var caption: String = _data.get("portrait_caption", "") if portrait else ""
        if caption.is_empty():
            top.add_child(art)
            continue
        var column := VBoxContainer.new()
        top.add_child(column)
        column.add_child(art)
        var prompt := Label.new()
        prompt.name = "PortraitPrompt"
        prompt.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
        prompt.autowrap_mode = TextServer.AUTOWRAP_WORD
        prompt.mouse_filter = Control.MOUSE_FILTER_IGNORE
        prompt.text = caption
        column.add_child(prompt)


func _picture(texture: Texture2D) -> TextureRect:
    var art := TextureRect.new()
    art.texture = texture
    art.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
    art.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
    art.mouse_filter = MOUSE_FILTER_IGNORE
    return art


# A picture that is a command: a click, Enter or Space asks the host for
# `action`, which its tooltip names; the keyboard on it shows as on a button.
func _art_button(texture: Texture2D, action: String, activate: Callable) -> TextureButton:
    var art := TextureButton.new()
    art.texture_normal = texture
    art.ignore_texture_size = true
    art.stretch_mode = TextureButton.STRETCH_KEEP_ASPECT_CENTERED
    art.tooltip_text = action
    art.mouse_default_cursor_shape = CURSOR_POINTING_HAND
    art.focus_mode = FOCUS_ALL
    art.pressed.connect(activate)
    art.draw.connect(func():
        if art.has_focus():
            art.draw_style_box(get_theme_stylebox("focus", "Button"), Rect2(Vector2.ZERO, art.size)))
    art.focus_entered.connect(art.queue_redraw)
    art.focus_exited.connect(art.queue_redraw)
    return art


func _combat_icon_input(event: InputEvent, art: Control) -> void:
    var right_click: bool = event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_RIGHT         and event.pressed
    var keyboard: bool = event is InputEventKey and event.pressed and not event.echo         and event.keycode == KEY_ENTER and event.shift_pressed
    if right_click or keyboard:
        art.accept_event()
        combat_icon_edit_requested.emit()


func _combat_pose_texture() -> Texture2D:
    var action: Texture2D = _data.get("combat_icon_action_frame")
    return action if _action_pose and action else _data.combat_icon


func _toggle_combat_pose() -> void:
    _action_pose = not _action_pose
    var icon := find_child("CombatIcon", true, false) as TextureButton
    icon.texture_normal = _combat_pose_texture()


func _glance() -> Array:
    var hit_points: Dictionary = _data.hit_points
    var entries := [[hit_points.label, hit_points.value, hit_points.color, hit_points.hint]]
    for fact in _data.glance:
        entries.append([fact[0], fact[1], "", ""])
    return entries


# Each number in larger type under its muted label.
func _glance_fields(parent: Control, gap: float) -> Control:
    var fields := _add(parent, _box(false, gap))
    for entry in _glance():
        var field := _add(fields, _box(true, 2))
        field.add_child(_label(entry[0], MUTED))
        var value := _label(entry[1], GLANCE)
        field.add_child(value)
        _finish_glance(field, value, entry)
    return fields


# Each number beside its label, the pairs in columns that line up. In the
# last form a long value, such as a purse of every coin, wraps between its
# words rather than widen the sheet past the window.
func _glance_pairs(parent: Control, columns: int, wraps := false) -> Control:
    var pairs := GridContainer.new()
    pairs.columns = columns
    pairs.add_theme_constant_override("h_separation", _px(32))
    pairs.add_theme_constant_override("v_separation", _px(4))
    parent.add_child(pairs)
    for entry in _glance():
        var pair := _add(pairs, _box(false, 12))
        pair.size_flags_horizontal = SIZE_EXPAND_FILL
        pair.add_child(_label(entry[0], MUTED))
        var value := _label(entry[1], BODY, RIGHT)
        value.size_flags_horizontal = SIZE_EXPAND_FILL
        if wraps:
            # A count stays with what it counts: "3,334 bronze" breaks only
            # after a comma.
            value.text = entry[1].replace(" ", NO_BREAK).replace("," + NO_BREAK, ", ")
            _breaking(value)
        pair.add_child(value)
        _finish_glance(pair, value, entry)
    return pairs


# Hit Points take the colour and the explanation the party's lists give them.
func _finish_glance(group: Control, value: Label, entry: Array) -> void:
    _say(group, entry[0] + " " + entry[1])
    if not entry[2].is_empty():
        _colour(value, entry[2])
    if not entry[3].is_empty():
        group.tooltip_text = entry[3]
        group.mouse_filter = MOUSE_FILTER_STOP


func _advancement(parent: Control) -> void:
    var advancement: Dictionary = _data.advancement
    _heading(parent, advancement.title, advancement.experience, BODY)
    if advancement.has("bonus"):
        var bonus: Array = advancement.bonus
        var line := _add(parent, _box(false, 8))
        line.add_child(_wrapping(_label(bonus[0], MUTED)))
        line.add_child(_tint(_label(bonus[1]), bonus[2]))
        _say(line, _joined([bonus[0], bonus[1]]))
    _fitted_table(_advancement_table.bind(parent))


func _advancement_table(narrow: bool, parent: Control) -> Control:
    var advancement: Dictionary = _data.advancement
    var table := _table(parent, [GROW, GROW, GROW, GROW], 16 if narrow else 32)
    if narrow:
        table.set_meta("names_at", 0)
    table.size_flags_vertical = SIZE_FILL
    _header_row(table, advancement.headers, [LEFT, RIGHT, RIGHT, RIGHT], narrow)
    for line in advancement.lines:
        var needed := _label(line[3], BODY, RIGHT)
        if line[4]:
            _colour(needed, "gold")
        _row(table, [_name_cell(line[0], narrow), _label(line[1], BODY, RIGHT), _label(line[2], BODY, RIGHT), needed],
            _joined([line[0], line[1], line[2], line[3]]), 8.0)
    _align_columns(table)
    return table


# --- Ability scores and saving throws --------------------------------------

# Each ability's adjustments beside it, three, two or one to a line.
func _abilities(content: BoxContainer) -> void:
    _heading(content, _data.abilities.title)
    _first_fitting([_ability_table.bind(content, 3), _ability_table.bind(content, 2),
        _ability_table.bind(content, 1)])


func _ability_table(content: BoxContainer, per_line: int) -> Control:
    var kinds := [FIT, FIT]
    for pair in per_line:
        kinds.append_array([GROW, FIT])
    var table := _table(content, kinds, 32 if per_line > 1 else 24)
    var headers: Array = _data.abilities.headers
    var titles := [_label(headers[0], HEADER), _label(headers[1], HEADER, RIGHT), _label(headers[2], HEADER)]
    for cell in kinds.size() - 3:
        titles.append(_empty())
    _row(table, titles, "", 6.0).size_flags_vertical = SIZE_FILL
    table.add_child(_rule())
    var lines: Array = _data.abilities.lines
    for at in lines.size():
        var ability: Dictionary = lines[at]
        var said := [ability.name, ability.score]
        for effect in ability.effects:
            said.append_array([effect[0], effect[1]])
        var effects: Array = ability.effects
        var count := maxi(1, ceili(float(effects.size()) / per_line))
        for line in count:
            var cells := [_label(ability.name), _label(ability.score, BODY, RIGHT)] if line == 0 \
                else [_empty(), _empty()]
            for pair in per_line:
                var index := line * per_line + pair
                if index < effects.size():
                    var effect := _label(effects[index][0], MUTED)
                    cells.append(_breaking(effect) if per_line == 1 else effect)
                    cells.append(_tint(_label(effects[index][1], BODY, RIGHT), effects[index][2]))
                elif index == 0:
                    # No adjustment applies to this score.
                    cells.append(_label(NO_VALUE, MUTED))
                    cells.append(_empty())
                else:
                    cells.append_array([_empty(), _empty()])
            _row(table, cells, _joined(said) if line == 0 else "", 10.0 if count == 1 else 2.0)
        # Stacked, a line parts each ability from the next.
        if per_line == 1 and at < lines.size() - 1:
            table.add_child(_rule())
    _align_columns(table)
    return table


func _saving_throws(content: BoxContainer) -> void:
    var saves: Dictionary = _data.saving_throws
    _heading(content, saves.title, saves.note)
    _fitted_table(_saving_throw_table.bind(content))


func _saving_throw_table(narrow: bool, content: BoxContainer) -> Control:
    var saves: Dictionary = _data.saving_throws
    var table := _table(content, [GROW, GROW, GROW, GROW], 16 if narrow else 24)
    if narrow:
        table.set_meta("names_at", 0)
    _header_row(table, saves.headers, [LEFT, RIGHT, RIGHT, RIGHT], narrow)
    for line in saves.lines:
        _row(table, [_name_cell(line[0], narrow), _label(line[1], BODY, RIGHT),
            _tint(_label(line[2], BODY, RIGHT), line[4]), _label(line[3], BODY, RIGHT)],
            _joined([line[0], line[1], line[2], line[3]]))
    _align_columns(table)
    return table


# --- Combat: defense, the attack chart and the weapons ----------------------

func _combat() -> void:
    var content := _section("Combat")
    var combat: Dictionary = _data.combat
    # The title, the sum and the shield on one line.
    var one_line := func():
        var line := _add(content, _box(false, 60))
        _say(_add(line, _label(combat.title, TITLE)), combat.title)
        _defense_sum(line, _box(false, 36))
        line.add_child(_spacer())
        _say(_add(line, _label(combat.shield, MUTED)), combat.shield)
        return line
    # The title, then the sum with the shield at its right.
    var sum_line := func():
        var lines := _add(content, _box(true, 8))
        _say(_add(lines, _label(combat.title, TITLE)), combat.title)
        var line := _add(lines, _box(false, 36))
        _defense_sum(line, _box(false, 36))
        line.add_child(_spacer())
        _say(_add(line, _label(combat.shield, MUTED)), combat.shield)
        return lines
    # The shield beside the title, then the sum, its parts wrapping whole.
    var wrapped_sum := func():
        var lines := _add(content, _box(true, 8))
        var line := _add(lines, _box(false, 16))
        _say(_add(line, _label(combat.title, TITLE)), combat.title)
        line.add_child(_spacer())
        _say(_add(line, _label(combat.shield, MUTED)), combat.shield)
        _defense_sum(lines, _flow(36))
        return lines
    _first_fitting([one_line, sum_line, wrapped_sum])
    content.add_child(_rule())
    var thac0_line := func():
        var line := _add(content, _box(false, 48))
        line.add_child(_label(combat.thac0_label, TITLE))
        line.add_child(_label(combat.attack))
        line.add_child(_spacer())
        _terms(line, _box(false, 12))
        _say(line, combat.thac0_label + " " + combat.attack)
        return line
    var thac0_lines := func():
        var lines := _add(content, _box(true, 4))
        var line := _add(lines, _box(false, 16))
        line.add_child(_label(combat.thac0_label, TITLE))
        line.add_child(_spacer())
        line.add_child(_wrapping(_label(combat.attack, BODY, RIGHT), 4.0))
        _say(line, combat.thac0_label + " " + combat.attack)
        _terms(lines, _flow(12))
        return lines
    _first_fitting([thac0_line, thac0_lines])
    var chart: Array = combat.chart
    # Whole, or split where the Armor Class turns negative.
    _first_fitting([_chart.bind(content, [chart]),
        _chart.bind(content, [chart.slice(0, 11), chart.slice(11)])])
    _weapons(content)


# How the Armor Class adds up: each part's name and value, then the result.
func _defense_sum(parent: Control, sum: Control) -> void:
    parent.add_child(sum)
    var combat: Dictionary = _data.combat
    var said := []
    for part in combat.parts:
        var group := _add(sum, _box(false, 14))
        group.add_child(_label(part[0]))
        group.add_child(_tint(_label(part[1]), part[2]))
        said.append_array([part[0], part[1]])
    var result := _add(sum, _box(false, 14))
    result.add_child(_label("="))
    result.add_child(_label(combat.armor_class_label))
    result.add_child(_label(combat.armor_class))
    _say(sum, _joined(said + ["=", combat.armor_class_label, combat.armor_class]))


# How the THAC0 comes about, each term a group that wraps whole.
func _terms(parent: Control, terms: Control) -> void:
    parent.add_child(terms)
    for term in _data.combat.terms:
        terms.add_child(_label(term))
    _say(terms, _joined(_data.combat.terms))


# The lowest roll that hits each Armor Class, Armor Class 0 and its roll in
# gold, in one table or in parts with the row labels repeated.
func _chart(content: BoxContainer, parts: Array) -> Control:
    var charts := _add(content, _box(true, 16))
    var labels: Array = _data.combat.chart_labels
    for part: Array in parts:
        var kinds := [FIT]
        for entry in part:
            kinds.append(GROW)
        var table := _table(charts, kinds, 0)
        table.size_flags_vertical = SIZE_FILL
        for line in 2:
            var cells := [_label(labels[line], HEADER)]
            var said := [labels[line]]
            for entry in part:
                var cell := _label(entry[line], BODY, CENTER)
                cell.custom_minimum_size.x = _text_width(entry[line]) + _px(10)
                if entry[2]:
                    _colour(cell, "gold")
                cells.append(cell)
                said.append(entry[line])
            var row := _row(table, cells, _joined(said), 12.0)
            row.draw.connect(_draw_chart_lines.bind(row))
            row.sort_children.connect(row.queue_redraw)
            if line == 0:
                table.add_child(_rule())
        _align_columns(table)
        # Room between the row labels and the first Armor Class.
        for row in table.get_children():
            if row.has_meta("table_row"):
                row.get_child(0).custom_minimum_size.x += _px(20)
    return charts


func _text_width(value: String) -> float:
    return get_theme_default_font().get_string_size(value, LEFT, -1, _font_size).x


# A line parts each Armor Class from the next.
func _draw_chart_lines(row: HBoxContainer) -> void:
    var thickness := maxi(1, _px(1))
    for at in range(1, row.get_child_count() + 1):
        var x := (row.get_child(at) as Control).position.x if at < row.get_child_count() \
            else row.size.x - thickness
        row.draw_rect(Rect2(x, 0, thickness, row.size.y), _palette("line"))


# The weapon readied and those carried: a table with its headings in full or
# shortened, or, where neither fits, a labelled block for each weapon.
func _weapons(content: BoxContainer) -> void:
    var weapons: Dictionary = _data.weapons
    if weapons.lines.is_empty():
        return
    var spacing := _add(content, _empty())
    spacing.custom_minimum_size.y = _px(6)
    _heading(content, weapons.title, weapons.note)
    _first_fitting([_weapon_table.bind(content, weapons.headers, 48),
        _weapon_table.bind(content, weapons.short_headers, 28),
        _weapon_blocks.bind(content, 3), _weapon_blocks.bind(content, 2),
        _weapon_blocks.bind(content, 1)])


func _status(line: Dictionary, align := LEFT) -> Label:
    return _colour(_label(line.status, BODY, align), "gold") if line.readied \
        else _label(line.status, MUTED, align)


func _weapon_said(line: Dictionary) -> String:
    return _joined([line.name, line.status] + line.values.map(func(value): return value[0]))


func _weapon_table(content: BoxContainer, headers: Array, gap: float) -> Control:
    var weapons: Dictionary = _data.weapons
    var kinds := [GROW, GROW]
    var titles := [weapons.name_header, weapons.status_header]
    var aligns := [LEFT, LEFT]
    for header in headers:
        kinds.append(GROW)
        titles.append(header)
        aligns.append(RIGHT)
    var table := _table(content, kinds, gap)
    _header_row(table, titles, aligns)
    for line in weapons.lines:
        var cells := [_label(line.name), _status(line)]
        for value in line.values:
            cells.append(_tint(_label(value[0], BODY, RIGHT), value[1]))
        _row(table, cells, _weapon_said(line), 8.0)
    _align_columns(table)
    return table


func _weapon_blocks(content: BoxContainer, per_line: int) -> Control:
    var weapons: Dictionary = _data.weapons
    var blocks := _add(content, _box(true, 10))
    for at in weapons.lines.size():
        var line: Dictionary = weapons.lines[at]
        if at > 0:
            blocks.add_child(_rule())
        var block := _add(blocks, _box(true, 4))
        _say(block, _weapon_said(line))
        var named := _add(block, _box(false, 16))
        named.add_child(_wrapping(_label(line.name), 4.0))
        named.add_child(_status(line, RIGHT))
        var values := GridContainer.new()
        values.columns = per_line
        values.add_theme_constant_override("h_separation", _px(24))
        values.add_theme_constant_override("v_separation", _px(4))
        block.add_child(values)
        for index in line.values.size():
            var pair := _box(false, 12)
            pair.size_flags_horizontal = SIZE_EXPAND_FILL
            # The first of a line starts at the left, the last ends at the right.
            var place: int = index % per_line
            if per_line > 1 and place == per_line - 1:
                pair.alignment = BoxContainer.ALIGNMENT_END
            elif place > 0:
                pair.alignment = BoxContainer.ALIGNMENT_CENTER
            values.add_child(pair)
            pair.add_child(_label(weapons.block_labels[index]))
            pair.add_child(_tint(_label(line.values[index][0]), line.values[index][1]))
    return blocks


# --- Inventory -----------------------------------------------------------------

func _has_inventory() -> bool:
    return show_inventory and (_data.inventory.changeable or not _data.inventory.lines.is_empty())


# The inventory pinned under the sheet: its title and hint, then the items
# in a scroll of their own, STRIP_ROWS of them in view.
func _inventory_strip() -> void:
    %StripFrame.visible = true
    for side in ["left", "right"]:
        %Strip.add_theme_constant_override("margin_" + side, _px(26))
    for side in ["top", "bottom"]:
        %Strip.add_theme_constant_override("margin_" + side, _px(18))
    %StripRows.add_theme_constant_override("separation", _px(8))
    %StripHead.add_theme_constant_override("separation", _px(8))
    %StripItems.add_theme_constant_override("separation", _px(4))
    # The items stand clear of their scroll bar.
    %StripPage.add_theme_constant_override("margin_right", _px(8))
    _inventory(%StripHead, %StripItems)
    var gap := _px(4)
    %StripScroll.custom_minimum_size.y = STRIP_ROWS * (_item_height() + gap) - gap


# The heading goes in `head`; the items, one to a row, in `items`.
func _inventory(head: Control, items: Control) -> void:
    var inventory: Dictionary = _data.inventory
    _inventory_heading(head)
    if items == head:
        items = _add(head, _box(true, 4))
    if inventory.lines.is_empty():
        items.add_child(_label(NO_VALUE, MUTED))
    for line in inventory.lines:
        items.add_child(_item(line, inventory.changeable))


# The title, then for a party member how to ready an item, and at the right
# its auto-equip strategy where the host offers it, on one line (issue 884)
# while they fit. Otherwise the hint goes under the title and the strategy;
# then, where those two do not fit either, the strategy under the hint.
func _inventory_heading(head: Control) -> void:
    var inventory: Dictionary = _data.inventory
    var hint: String = inventory.hint if inventory.changeable else ""
    var strategy: Dictionary = inventory.get("auto_equip", {})
    var one_line := func():
        var line := _add(head, _box(false, 24))
        _say(_add(line, _label(inventory.title, TITLE)), inventory.title)
        if not hint.is_empty():
            _say(_add(line, _label(hint, MUTED)), hint)
        line.add_child(_spacer())
        _strategy(line, strategy)
        return line
    var hint_under := func():
        var lines := _add(head, _box(true, 8))
        var line := _add(lines, _box(false, 24))
        _say(_add(line, _label(inventory.title, TITLE)), inventory.title)
        line.add_child(_spacer())
        _strategy(line, strategy)
        _say(_add(lines, _wrapping(_label(hint, MUTED), 4.0)), hint)
        return lines
    var stacked := func():
        var lines := _add(head, _box(true, 8))
        _say(_add(lines, _label(inventory.title, TITLE)), inventory.title)
        _say(_add(lines, _wrapping(_label(hint, MUTED), 4.0)), hint)
        _strategy(lines, strategy)
        return lines
    var forms: Array[Callable] = [one_line]
    if not hint.is_empty():
        if not strategy.is_empty():
            forms.append(hint_under)
        forms.append(stacked)
    _first_fitting(forms)


# The member's auto-equip strategy: its label and a choice of each, the
# member's own chosen.
func _strategy(parent: Control, strategy: Dictionary) -> void:
    if strategy.is_empty():
        return
    var pair := _add(parent, _box(false, 12))
    # Under the hint, it keeps its own width at the left.
    pair.size_flags_horizontal = SIZE_SHRINK_BEGIN
    pair.add_child(_label(strategy.label))
    var choice := OptionButton.new()
    choice.name = "AutoEquip"
    choice.auto_translate_mode = AUTO_TRANSLATE_MODE_DISABLED
    for option in strategy.choices:
        choice.add_item(option)
    choice.select(strategy.selected)
    choice.item_selected.connect(func(index: int):
        # A rebuild, at another width, shows the strategy chosen since.
        strategy.selected = index
        _say(pair, strategy.label + " " + strategy.choices[index])
        strategy_chosen.emit(index))
    pair.add_child(choice)
    _say(pair, strategy.label + " " + strategy.choices[strategy.selected])


# A row's height with a one-line name, as the strip counts its rows.
func _item_height() -> float:
    return get_theme_default_font().get_height(_font_size) + 2 * _px(5)


# An item: its name, why it cannot change when the party refuses, and at the
# right whether it is readied, in the gold the weapons table gives Readied.
# A party member's item is a button over the whole row.
func _item(line: Dictionary, changeable: bool) -> Control:
    var row := MarginContainer.new()
    for side in ["left", "right", "top", "bottom"]:
        row.add_theme_constant_override("margin_" + side, 0)
    _say(row, _joined([line.name, line.status, line.reason, line.get("notice", "")]))
    var refused: bool = not line.reason.is_empty()
    if changeable:
        var button := Button.new()
        button.set_meta("item", line.id)
        button.disabled = refused
        button.tooltip_text = _data.inventory.hint
        # After the press is over: the host's answer makes the rows again.
        button.pressed.connect(func(): item_activated.emit(line.id), CONNECT_DEFERRED)
        row.add_child(button)
    var inside := MarginContainer.new()
    inside.mouse_filter = MOUSE_FILTER_IGNORE
    # The button's own padding, which keeps its size on screen as text does.
    for side in ["left", "right"]:
        inside.add_theme_constant_override("margin_" + side, _px(10) if changeable else 0)
    for side in ["top", "bottom"]:
        inside.add_theme_constant_override("margin_" + side, _px(5))
    row.add_child(inside)
    var lines := _add(inside, _box(true, 2))
    lines.mouse_filter = MOUSE_FILTER_IGNORE
    var named := _add(lines, _box(false, 16))
    named.mouse_filter = MOUSE_FILTER_IGNORE
    var item_name := _wrapping(_label(line.name), 4.0)
    if changeable:
        item_name.add_theme_color_override("font_color",
            get_theme_color("font_disabled_color" if refused else "font_color", "Button"))
    named.add_child(item_name)
    var status := _label(line.status, BODY, RIGHT)
    named.add_child(_colour(status, "gold") if line.readied else status)
    # Why the party refuses the change, or what came of the last one.
    for note in [line.reason, line.get("notice", "")]:
        if not note.is_empty():
            lines.add_child(_wrapping(_label(note, MUTED), 4.0))
    return row


# --- Thief skills, spells and the campaign's details ------------------------

func _thief_skills(content: BoxContainer) -> void:
    var skills: Dictionary = _data.thief_skills
    _heading(content, skills.title)
    var half := ceili(skills.lines.size() / 2.0)
    var two_columns := func():
        var columns := _add(content, _box(false, 28))
        columns.size_flags_vertical = SIZE_EXPAND_FILL
        _skill_table(columns, skills.lines.slice(0, half))
        columns.add_child(_rule(true))
        _skill_table(columns, skills.lines.slice(half))
        return columns
    var one_column := func(narrow: bool): return _skill_table(content, skills.lines, narrow)
    _first_fitting([two_columns, one_column.bind(false), one_column.bind(true)])


func _skill_table(parent: Control, lines: Array, narrow := false) -> Control:
    var table := _table(parent, [GROW, FIT], 24)
    table.size_flags_horizontal = SIZE_EXPAND_FILL
    _header_row(table, _data.thief_skills.headers, [LEFT, RIGHT], narrow)
    for line in lines:
        _row(table, [_name_cell(line[0], narrow), _label(line[1], BODY, RIGHT)], line[0] + " " + line[1])
    _align_columns(table)
    return table


# A casting class's memorized spells by level; a level's name and slots show
# on its first line, and a line parts each level from the next.
func _spell_list(content: BoxContainer, list: Dictionary) -> void:
    _heading(content, list.title)
    _fitted_table(_spell_table.bind(content, list))


func _spell_table(narrow: bool, content: BoxContainer, list: Dictionary) -> Control:
    var table := _table(content, [GROW, GROW, GROW, GROW], 16 if narrow else 32)
    # The levels start under the heading however tall a section beside the
    # list makes its panel: a lone level never floats in the middle.
    table.size_flags_vertical = SIZE_FILL
    if narrow:
        table.set_meta("names_at", 1)
    _header_row(table, list.headers, [LEFT, LEFT, RIGHT, RIGHT], narrow)
    for at in list.levels.size():
        var level: Dictionary = list.levels[at]
        if at > 0:
            table.add_child(_rule())
        for index in level.spells.size():
            var spell: Array = level.spells[index]
            var first: bool = index == 0
            var named := _name_cell(spell[0], narrow, MUTED if spell[2] else BODY)
            _row(table, [_label(level.level if first else ""), named, _label(spell[1], BODY, RIGHT),
                _label(level.slots if first else "", BODY, RIGHT)],
                _joined([level.level if first else "", spell[0], spell[1], level.slots if first else ""]))
    _align_columns(table)
    return table


func _campaign(content: BoxContainer) -> void:
    _heading(content, _data.campaign_title)
    for line in _data.campaign:
        _say(_add(content, _wrapping(_label(line), 4.0)), line)


# --- Scrolling and reading ---------------------------------------------------

# The arrow keys scroll the sheet a line; Page Up, Page Down, Home and End a
# page or to either end. A control that uses these keys itself keeps them.
func _input(event: InputEvent) -> void:
    var key := event as InputEventKey
    if key == null or not key.pressed or host_scrolls or not is_visible_in_tree():
        return
    var focused := get_viewport().gui_get_focus_owner()
    if keys_need_focus and focused != %Scroll:
        return
    if focused != null and focused != %Scroll and not focused is BaseButton:
        return
    # An item or the portrait with the keyboard keeps the arrow keys, which
    # move among the items.
    if focused != null and focused != %Scroll and is_ancestor_of(focused):
        return
    if scroll_by_key(key.keycode):
        get_viewport().set_input_as_handled()


func scroll_by_key(keycode: Key) -> bool:
    var bar: VScrollBar = %Scroll.get_v_scroll_bar()
    var line := get_theme_default_font().get_height(_font_size) + _px(10)
    match keycode:
        KEY_DOWN:
            bar.value += line
        KEY_UP:
            bar.value -= line
        KEY_PAGEDOWN:
            bar.value += bar.page * 0.9
        KEY_PAGEUP:
            bar.value -= bar.page * 0.9
        KEY_HOME:
            bar.value = bar.min_value
        KEY_END:
            bar.value = bar.max_value
        _:
            return false
    return true


# Every fact the sheet shows, one to a line in reading order: for tests and
# checks that read the sheet.
func sheet_text() -> String:
    var lines: PackedStringArray = []
    _collect(%Body, lines)
    if %StripFrame.visible:
        _collect(%Strip, lines)
    return "\n".join(lines)


func _collect(control: Node, lines: PackedStringArray) -> void:
    for child in control.get_children():
        if child is Control and not child.visible:
            continue
        if child.has_meta("sheet_text"):
            lines.append(child.get_meta("sheet_text"))
        _collect(child, lines)
