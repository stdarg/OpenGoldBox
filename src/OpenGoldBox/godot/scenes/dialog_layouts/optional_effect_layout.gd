extends Node

# Lays out the optional effect dialog: the Resolve next row when several
# effects wait, the effect's description, then Skip and Use at the bottom
# right. The rectangles are in pixels at the 1920 x 1080 reference. In a
# smaller window, or at a larger text size, display_layout.gd draws the text
# bigger than that on the canvas, so the dialog grows by the same factor, as
# far as the window allows, and looks as it does at the reference. Text that
# still needs more room pushes the rows below it down.

# The theme's default font size at the reference (display_layout.gd).
const REFERENCE_FONT_SIZE := 18.0
const WIDTH := 640.0
const EDGE := 24.0
const TOP := 18.0
const LABEL_SIZE := Vector2(130, 36)
const CHOICES_LEFT := 164.0
# Least room between Resolve next and its choices.
const LABEL_GAP := 8.0
const ROW_HEIGHT := 40.0
const ROW_GAP := 18.0
const TEXT_GAP := 22.0
const BUTTON_HEIGHT := 40.0
# Left edge and width of each button.
const SKIP := Vector2(284, 150)
const USE := Vector2(446, 170)
const HEIGHT_WITH_CHOICES := 360.0
const HEIGHT_WITHOUT_CHOICES := 300.0
# Room the window keeps free around a dialog, its title bar included
# (large_text_form.gd).
const SCREEN_MARGIN := Vector2(32, 80)

var _choices_shown := false
var _queued := false


func _ready() -> void:
    get_tree().root.size_changed.connect(_queue)
    # The description is set after arrange(), and its new line count can move
    # the buttons.
    _window().get_node("Text").minimum_size_changed.connect(_queue)


# optional_effect_controls.cpp calls this on every refresh.
func arrange(choices_shown: bool) -> void:
    _choices_shown = choices_shown
    _apply()


func _window() -> Window:
    return get_parent() as Window


func _queue() -> void:
    if not _queued:
        _queued = true
        _apply.call_deferred()


func _apply() -> void:
    _queued = false
    var window := _window()
    var reference_height := HEIGHT_WITH_CHOICES if _choices_shown else HEIGHT_WITHOUT_CHOICES
    var scale := window.get_theme_default_font_size() / REFERENCE_FONT_SIZE
    # A dialog not yet in the tree, as in a scene check, has no window to fit.
    if is_inside_tree():
        var room := get_tree().root.get_visible_rect().size - SCREEN_MARGIN
        scale = minf(scale, minf(room.x / WIDTH, room.y / reference_height))
    var text_top := TOP * scale
    if _choices_shown:
        text_top = _place_choices(window, scale) + ROW_GAP * scale
    var buttons_top := (reference_height - EDGE - BUTTON_HEIGHT) * scale
    var text := window.get_node("Text") as Control
    text.position = Vector2(EDGE * scale, text_top)
    text.size = Vector2((WIDTH - 2 * EDGE) * scale, 0)
    text.size.y = maxf(buttons_top - TEXT_GAP * scale - text_top, text.get_combined_minimum_size().y)
    buttons_top = text.get_rect().end.y + TEXT_GAP * scale
    var bottom := maxf(_place_button(window.get_node("Skip"), SKIP, buttons_top, scale),
        _place_button(window.get_node("Use"), USE, buttons_top, scale))
    var fitted := Vector2i(ceili(WIDTH * scale), ceili(bottom + EDGE * scale))
    if window.size != fitted:
        window.min_size = fitted
        window.size = fitted
        if window.visible:
            window.move_to_center()


# Places Resolve next and its choices on one row and returns the row's bottom.
func _place_choices(window: Window, scale: float) -> float:
    var label := window.get_node("ResolveLabel") as Control
    label.position = Vector2(EDGE, TOP) * scale
    label.size = LABEL_SIZE * scale
    var choices := window.get_node("Resolve") as Control
    var left := maxf(CHOICES_LEFT * scale, label.get_rect().end.x + LABEL_GAP * scale)
    choices.position = Vector2(left, TOP * scale)
    choices.size = Vector2((WIDTH - EDGE) * scale - left, ROW_HEIGHT * scale)
    return maxf(label.get_rect().end.y, choices.get_rect().end.y)


# Places a button at its column and returns its bottom.
func _place_button(button: Control, column: Vector2, top: float, scale: float) -> float:
    button.position = Vector2(column.x * scale, top)
    button.size = Vector2(column.y, BUTTON_HEIGHT) * scale
    return button.get_rect().end.y
