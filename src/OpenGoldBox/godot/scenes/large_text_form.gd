extends Control

# These screens' native controllers address their fields directly, including
# the controls used as drop targets. Keep those actual fields in their scene
# and lay visible rows out in reading order when the text needs more room.
@export var always_reflow := false
@export var reflow_when_visible: Control
@export var fit_dialog := false
var _dialog_min := Vector2i.ZERO
@export var left_inset := 0.0
@export var rows: PackedStringArray
var _fields: Dictionary = {}
var _positions: Dictionary = {}
var _scroll: VScrollBar
var _queued := false
var _placing := false
var _active := false


func row_configuration_error() -> String:
    var host := get_parent()
    var scene := host
    while scene.get_parent() and scene.scene_file_path.is_empty():
        scene = scene.get_parent()
    var context := "%s (%s)" % [scene.scene_file_path, scene.get_path_to(self)]
    if rows.is_empty():
        return "%s: no form rows configured" % context
    var seen := {}
    for i in rows.size():
        var names := rows[i].split(" ", false)
        if names.is_empty():
            return "%s: row %d is empty" % [context, i + 1]
        if i == 0 and fit_dialog and names.size() != 1:
            return "%s: the first row of a fitted dialog must contain one control" % context
        for field in names:
            var control := host.get_node_or_null(NodePath(field))
            if control == null:
                return "%s: row %d is missing '%s'" % [context, i + 1, field]
            if not control is Control:
                return "%s: row %d field '%s' is not a Control" % [context, i + 1, field]
            if seen.has(control):
                return "%s: row %d repeats '%s' from row %d" % [context, i + 1, field, seen[control]]
            seen[control] = i + 1
    return ""


func _ready() -> void:
    var error := row_configuration_error()
    if not error.is_empty():
        push_error(error)
        return
    mouse_filter = Control.MOUSE_FILTER_IGNORE
    set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
    var host := get_parent()
    _scroll = VScrollBar.new()
    _scroll.name = "FormScrollBar"
    _scroll.hide()
    _scroll.focus_mode = Control.FOCUS_ALL
    add_child(_scroll)
    _scroll.value_changed.connect(_show_page)
    if host is Window:
        _dialog_min = host.min_size
        host.size_changed.connect(_queue)
    else:
        host.resized.connect(_queue)
    host.visibility_changed.connect(_queue)
    for row in rows:
        for field in row.split(" ", false):
            var control := host.get_node(field) as Control
            _fields[field] = {
                "control": control,
                "anchors": [control.anchor_left, control.anchor_top, control.anchor_right, control.anchor_bottom],
                "offsets": [control.offset_left, control.offset_top, control.offset_right, control.offset_bottom],
                "longest": control.fit_to_longest_item if control is OptionButton else false,
                "clip": control.clip_text if control is Button else false,
                "wrap": control.autowrap_mode if control is Label else 0,
                "align": control.horizontal_alignment if control is Label else 0,
                "reference": control.get_meta("layout_reference", control.get_rect()).size,
            }
            control.visibility_changed.connect(_queue)
            control.minimum_size_changed.connect(_queue)
    if reflow_when_visible and not reflow_when_visible.visibility_changed.is_connected(_queue):
        reflow_when_visible.visibility_changed.connect(_queue)
    get_viewport().gui_focus_changed.connect(_follow_focus)
    var display := get_node("/root/DisplayLayout")
    display.text_size_changed.connect(func(_value: int) -> void: _queue())
    get_tree().root.size_changed.connect(_queue)
    _queue()


func handles_layout() -> bool:
    return _scroll != null and (always_reflow or (reflow_when_visible and reflow_when_visible.visible)
        or get_node("/root/DisplayLayout").percent > 100 or get_tree().root.size.x <= 1600)


# Scrolls the stacked page back to its first row.
func show_top() -> void:
    if _scroll != null:
        _scroll.value = 0


func reveal(field: Control) -> void:
    if handles_layout():
        _layout()
        _follow_focus(field)


func request_layout() -> void:
    _queue()


func _queue() -> void:
    # A layout can change a wrapped control's minimum size. Apply the next
    # reflow on a new frame after the containers have settled.
    if is_inside_tree() and _scroll and not _queued and not _placing:
        _queued = true
        get_tree().process_frame.connect(_layout, CONNECT_ONE_SHOT)


func _layout() -> void:
    _queued = false
    if not is_inside_tree() or not _scroll.is_inside_tree():
        return
    var host := get_parent()
    if (host is Control and not host.is_visible_in_tree()) or (host is Window and not host.visible):
        return
    var needed := handles_layout()
    if not needed and not _active:
        return
    _placing = true
    if not needed:
        for field in _fields.values():
            var control: Control = field.control
            for side in 4:
                control.set_anchor(side, field.anchors[side])
                control.set_offset(side, field.offsets[side])
            if control is Label:
                control.autowrap_mode = field.wrap
                control.horizontal_alignment = field.align
            if control is OptionButton:
                control.fit_to_longest_item = field.longest
                control.clip_text = field.clip
            control.remove_meta("scrollable_form_field")
        _scroll.hide()
        _positions.clear()
        _active = false
        _placing = false
        if host is Control:
            host.notification(Control.NOTIFICATION_RESIZED)
        return
    _active = true
    if fit_dialog and host is Window:
        var page: Control = _fields[rows[0].strip_edges()].control
        var available: Vector2i = Vector2i(host.get_parent().get_viewport_rect().size) - Vector2i(32, 80)
        var desired := Vector2i(page.get_combined_minimum_size().ceil()) + Vector2i(64, 56)
        var fitted := desired.max(_dialog_min).min(available)
        if host.size != fitted:
            host.size = fitted
            host.move_to_center()
    var extent := Vector2(host.size)
    var margin := 20.0
    var gap := 12.0
    var width := maxf(1, extent.x - left_inset - margin * 2 - _scroll.get_combined_minimum_size().x - gap)
    var y := margin
    _positions.clear()
    for row in rows:
        var line_height := 0.0
        var x := 0.0
        var names := row.split(" ", false)
        for field in names:
            var item: Dictionary = _fields[field]
            var control: Control = item.control
            if not control.visible:
                continue
            control.set_meta("scrollable_form_field", true)
            control.set_anchors_and_offsets_preset(Control.PRESET_TOP_LEFT)
            if control is Label:
                control.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
                # Rows read from the left edge here, so a label set against a
                # control at the right edge, as a status sits by Next, starts
                # at the left instead.
                if item.align == HORIZONTAL_ALIGNMENT_RIGHT:
                    control.horizontal_alignment = HORIZONTAL_ALIGNMENT_LEFT
            if control is OptionButton:
                control.fit_to_longest_item = false
                control.clip_text = true
            var least := control.get_combined_minimum_size()
            var preferred := float(item.reference.x)
            if control is Label:
                var font: Font = control.get_theme_font("font")
                var label_width := font.get_multiline_string_size(control.text, HORIZONTAL_ALIGNMENT_LEFT,
                    -1, control.get_theme_font_size("font_size")).x + 4
                preferred = maxf(preferred, label_width)
                if control.has_meta("form_fits_text"):
                    preferred = label_width
            var one_line := _one_line(control)
            preferred = maxf(preferred, one_line.x)
            var field_width := width if names.size() == 1 else minf(width, maxf(least.x, preferred))
            if x > 0 and x + field_width > width:
                y += line_height + gap
                x = 0
                line_height = 0
            # A control with a leading gutter can extend into the margin
            # while its content follows the same alignment as the other rows.
            var outset := float(control.get_meta("form_left_outset", 0.0))
            control.size.x = field_width + outset
            if control.has_meta("form_list_width"):
                (control.get_meta("form_list_width") as Callable).call()
            var height := control.get_combined_minimum_size().y
            if control is RichTextLabel and control.get_meta("form_full_height", false):
                # The page scrolls, so this text shows every line.
                height = maxf(height, control.get_content_height() + 8)
            elif one_line != Vector2.ZERO:
                height = maxf(height, one_line.y)
            elif control is RichTextLabel:
                height = maxf(height, minf(extent.y * 0.55,
                    maxf(control.get_content_height() + 8, control.get_theme_font("normal_font").get_height(
                        control.get_theme_font_size("normal_font_size")) * 2)))
            elif control is ItemList and control.auto_height:
                # As tall as its rows: the page scrolls, not the list.
                control.force_update_list_size()
                height = maxf(height, control.get_minimum_size().y)
            elif control.has_meta("form_height"):
                # The control fits its own height to the width it is given.
                height = maxf(height, (control.get_meta("form_height") as Callable).call(field_width))
            elif control is ScrollContainer or control is ItemList:
                height = maxf(height, minf(extent.y * 0.55, maxf(item.reference.y, 180)))
            elif control is TextureRect or control.get_class() == "Control":
                height = maxf(height, minf(extent.y * 0.4, item.reference.y))
            control.size = Vector2(field_width + outset, maxf(height, 32))
            _positions[control] = Vector2(left_inset + margin + x - outset, y)
            line_height = maxf(line_height, control.size.y)
            x += control.size.x - outset + gap
        if line_height > 0:
            y += line_height + gap
    _scroll.position = Vector2(extent.x - margin - _scroll.get_combined_minimum_size().x, margin)
    _scroll.size.y = maxf(1, extent.y - 2 * margin)
    _scroll.max_value = y + margin
    _scroll.page = extent.y
    _scroll.visible = y + margin > extent.y
    _show_page(_scroll.value)
    _placing = false


# The room for one line of the widest text a box will hold (its
# form_widest_text), so an empty box is as large as a full one; zero for a
# field without it.
func _one_line(control: Control) -> Vector2:
    var widest: String = control.get_meta("form_widest_text", "")
    if widest.is_empty():
        return Vector2.ZERO
    var rich := control is RichTextLabel
    var font := control.get_theme_font("normal_font" if rich else "font")
    var font_size := control.get_theme_font_size("normal_font_size" if rich else "font_size")
    const PADDING := Vector2(16, 0)
    return (font.get_string_size(widest, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size)
        + control.get_theme_stylebox("normal").get_minimum_size() + PADDING).ceil()


func _show_page(offset: float) -> void:
    for control: Control in _positions:
        control.position = _positions[control] - Vector2(0, offset)


func _follow_focus(focused: Control) -> void:
    if not _active or not _scroll.visible:
        return
    var field := focused
    while field and not _positions.has(field):
        field = field.get_parent_control()
    if not field:
        return
    var rect := focused.get_global_rect()
    var top: float = rect.position.y - field.global_position.y + _positions[field].y
    if top < _scroll.value:
        _scroll.value = top - 8
    elif top + rect.size.y > _scroll.value + _scroll.page:
        _scroll.value = top + rect.size.y - _scroll.page + 8


func _unhandled_input(event: InputEvent) -> void:
    if not _active or not _scroll.is_visible_in_tree() or not event is InputEventMouseButton:
        return
    var mouse := event as InputEventMouseButton
    if mouse.pressed and mouse.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN]:
        var hovered := get_viewport().gui_get_hovered_control()
        if hovered and mouse.position.x >= left_inset and get_parent().is_ancestor_of(hovered):
            _scroll.value += (1 if mouse.button_index == MOUSE_BUTTON_WHEEL_DOWN else -1) * 68 * mouse.factor
            get_viewport().set_input_as_handled()
