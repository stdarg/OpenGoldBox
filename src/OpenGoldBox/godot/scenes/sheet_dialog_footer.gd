extends Node

# The frame of the member's character sheet under the original rules
# (character_sheet.tscn, issue 862), which fills the view: the sheet's panels
# on the page's background inside the margins of the issue's mock-ups, and
# Close alone under it at the right, in line with the panels' right edge.
# Every length is in pixels on screen, as the mock-ups give them, so it is
# the same in each window; Close grows with the player's text size. The
# SRD's and Buck Rogers's text sheets keep the places the scene gives the
# controls.
const TOP := 22.0
# The room at each side: SIDE_NARROW up to a window NARROW wide, growing to
# SIDE_WIDE at WIDE; a wider window centres a page PAGE_WIDTH wide.
const NARROW := 1120.0
const WIDE := 1600.0
const SIDE_NARROW := 22.0
const SIDE_WIDE := 36.0
const PAGE_WIDTH := 1796.0
# The page ends this much nearer the window's right edge than its left: the
# scroll bar stands in the difference.
const BAR_INSET := 4.0
# Close ends this far inside the page's right edge, by the panels' edge.
const CLOSE_INSET := 22.0
# Above Close, between the line that ends the sheet and Close, and under it.
const CLOSE_GAP := 14.0
# Close at 100% text and what each further 100% adds.
const CLOSE_SIZE := Vector2(136, 48)
const CLOSE_GROWTH := Vector2(132, 40)
const CONTROLS := ["Sheet", "Close"]

var _authored := {}
var _active := false
var _queued := false


func _ready() -> void:
    var window := get_parent() as Window
    for control_name in CONTROLS:
        var control: Control = window.get_node(control_name)
        _authored[control_name] = [control.offset_left, control.offset_top, control.offset_right,
            control.offset_bottom]
    window.size_changed.connect(_queue)
    get_node("/root/DisplayLayout").text_size_changed.connect(func(_percent): _queue())
    get_tree().root.size_changed.connect(_queue, CONNECT_DEFERRED)


# Called when a sheet is shown: `active` for the character sheet.
func arrange(active: bool) -> void:
    _active = active
    var window := get_parent() as Window
    if not active:
        for control_name in _authored:
            var control: Control = window.get_node(control_name)
            var offsets: Array = _authored[control_name]
            control.offset_left = offsets[0]
            control.offset_top = offsets[1]
            control.offset_right = offsets[2]
            control.offset_bottom = offsets[3]
        return
    var percent: float = get_node("/root/DisplayLayout").percent / 100.0
    # A pixel on screen in the window's units: the canvas is drawn smaller in
    # a window under the reference size, where text keeps its size on screen;
    # in a larger one the page grows with the canvas.
    var unit := maxf(1.0, 1.0 / get_tree().root.get_final_transform().get_scale().x)
    var width := window.size.x / unit
    var side := clampf(remap(width, NARROW, WIDE, SIDE_NARROW, SIDE_WIDE), SIDE_NARROW, SIDE_WIDE)
    var page := minf(width - 2 * side + BAR_INSET, PAGE_WIDTH)
    var left := (width - page + BAR_INSET) / 2
    var right := left + page
    var sheet: Control = window.get_node("Sheet")
    var close: Button = window.get_node("Close")
    var close_size := (CLOSE_SIZE + CLOSE_GROWTH * (percent - 1.0)) * unit
    close_size = close_size.max(close.get_combined_minimum_size())
    var bottom := window.size.y - CLOSE_GAP * unit
    close.position = Vector2((right - CLOSE_INSET) * unit - close_size.x, bottom - close_size.y)
    close.size = close_size
    sheet.position = Vector2(left * unit, TOP * unit)
    sheet.size = Vector2(page * unit, close.position.y - CLOSE_GAP * unit - TOP * unit)


func _queue() -> void:
    if _active and not _queued:
        _queued = true
        _arrange_again.call_deferred()


func _arrange_again() -> void:
    _queued = false
    arrange(_active)
