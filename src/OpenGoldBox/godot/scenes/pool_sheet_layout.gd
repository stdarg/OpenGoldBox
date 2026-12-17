extends Node

# The character pool around the original rules' character sheet
# (character_sheet.tscn, issue 862): the title, then the list of characters
# with both combat poses beside the sheet, then the status and the actions,
# each with the room its text needs at the player's text size. Where the
# window is too narrow for the list beside the sheet, the list goes above it
# with the poses at its right, so the chosen row and the actions stay in
# view while the sheet scrolls. The SRD's and Buck Rogers's text sheets keep
# the places the scene gives the controls.
const MARGIN := 20.0
const TOP := 16.0
const BOTTOM := 22.0
const GAP := 10.0
# The list's width beside the sheet, in body-text sizes.
const LIST_EMS := 14.5
# The sheet goes under the list when it would be narrower than this.
const LEAST_SHEET_EMS := 36.0
const STACKED_LIST_ROWS := 3.5
const CONTROLS := ["Title", "List", "Ready", "Action", "Sheet", "Status", "Add", "Close"]

var _authored := {}
var _active := false
var _queued := false


func _ready() -> void:
    var window := get_parent() as Window
    for control_name in CONTROLS:
        var control: Control = window.get_node(control_name)
        _authored[control_name] = [control.anchor_left, control.anchor_top, control.anchor_right,
            control.anchor_bottom, control.offset_left, control.offset_top, control.offset_right,
            control.offset_bottom]
    window.size_changed.connect(_queue)
    get_node("/root/DisplayLayout").text_size_changed.connect(func(_percent): _queue())
    get_tree().root.size_changed.connect(_queue, CONNECT_DEFERRED)


# Called when a character is shown: `active` for the character sheet.
func arrange(active: bool) -> void:
    var window := get_parent() as Window
    if not active:
        if _active:
            _restore(window)
        _active = false
        return
    _active = true
    var width := float(window.size.x)
    var title: Label = window.get_node("Title")
    title.autowrap_mode = TextServer.AUTOWRAP_WORD
    _put(title, Rect2(MARGIN, TOP, width - 2 * MARGIN, _text_height(title, width - 2 * MARGIN)))
    var top := title.position.y + title.size.y + GAP
    var bottom := _place_footer(window) - GAP
    var font_size := window.get_theme_default_font_size()
    var list: ItemList = window.get_node("List")
    var list_width := LIST_EMS * font_size
    # The poses keep their size on screen, as the sheet's art does.
    var pose: float = 88.0 * font_size * 100.0 / (18.0 * get_node("/root/DisplayLayout").percent)
    var sheet_left := MARGIN + list_width + 2 * GAP
    var sheet: Control = window.get_node("Sheet")
    if (width - MARGIN - sheet_left) / font_size >= LEAST_SHEET_EMS:
        _put(list, Rect2(MARGIN, top, list_width, bottom - top - pose - GAP))
        _put(window.get_node("Ready"), Rect2(MARGIN, bottom - pose, pose, pose))
        _put(window.get_node("Action"), Rect2(MARGIN + pose + GAP, bottom - pose, pose, pose))
        _put(sheet, Rect2(sheet_left, top, width - MARGIN - sheet_left, bottom - top))
    else:
        var line := list.get_theme_font("font").get_height(list.get_theme_font_size("font_size")) \
            + list.get_theme_constant("v_separation")
        var height := maxf(pose, STACKED_LIST_ROWS * line)
        var poses_left: float = width - MARGIN - 2 * pose - GAP
        _put(list, Rect2(MARGIN, top, poses_left - GAP - MARGIN, height))
        _put(window.get_node("Ready"), Rect2(poses_left, top, pose, pose))
        _put(window.get_node("Action"), Rect2(poses_left + pose + GAP, top, pose, pose))
        _put(sheet, Rect2(MARGIN, top + height + GAP, width - 2 * MARGIN, bottom - top - height - GAP))
    list.ensure_current_is_visible()


# The actions at the lower right with the status at their left, or above
# them where it would take more than two lines there; returns the footer's top.
func _place_footer(window: Window) -> float:
    var width := float(window.size.x)
    var bottom := float(window.size.y) - BOTTOM
    var x := width - MARGIN
    var height := 0.0
    var buttons: Array[Control] = [window.get_node("Close"), window.get_node("Add")]
    for button in buttons:
        height = maxf(height, _least(button).y)
    for button in buttons:
        var size := Vector2(_least(button).x, height)
        x -= size.x
        _put(button, Rect2(Vector2(x, bottom - height), size))
        x -= GAP
    var status: Label = window.get_node("Status")
    var beside := x - MARGIN
    var line := status.get_theme_font("font").get_height(status.get_theme_font_size("font_size"))
    if beside > 0 and _text_height(status, beside) <= 2.2 * line:
        var row_height := maxf(height, _text_height(status, beside))
        _put(status, Rect2(MARGIN, bottom - row_height, beside, row_height))
        return bottom - row_height
    var status_height := _text_height(status, width - 2 * MARGIN)
    _put(status, Rect2(MARGIN, bottom - height - GAP - status_height, width - 2 * MARGIN, status_height))
    return status.position.y


func _put(control: Control, rect: Rect2) -> void:
    control.set_anchors_preset(Control.PRESET_TOP_LEFT)
    control.position = rect.position
    control.size = rect.size


# A button is never smaller than the scene made it.
func _least(control: Control) -> Vector2:
    var authored: Array = _authored[String(control.name)]
    return control.get_combined_minimum_size().max(
        Vector2(authored[6] - authored[4], authored[7] - authored[5]))


func _text_height(label: Label, width: float) -> float:
    return label.get_theme_font("font").get_multiline_string_size(label.text, HORIZONTAL_ALIGNMENT_LEFT,
        width, label.get_theme_font_size("font_size")).y


func _restore(window: Window) -> void:
    for control_name in _authored:
        var control: Control = window.get_node(control_name)
        var authored: Array = _authored[control_name]
        for side in 4:
            control.set_anchor(side, authored[side], false, false)
        for side in 4:
            control.set_offset(side, authored[4 + side])
    (window.get_node("Title") as Label).autowrap_mode = TextServer.AUTOWRAP_OFF


func _queue() -> void:
    if _active and not _queued:
        _queued = true
        _arrange_again.call_deferred()


func _arrange_again() -> void:
    _queued = false
    arrange(_active)
