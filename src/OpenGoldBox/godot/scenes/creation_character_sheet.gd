extends Control

# The Character sheet step under the original rules: the shared character
# sheet (character_sheet.tscn) in the page's content area. Wide, the sheet
# scrolls in that area. When the page stacks its rows for large text or a
# narrow window the whole page scrolls, so the sheet takes its full height
# there instead of scrolling a second time. The page keeps its frame, title,
# step list, Back and Add to party.
var _area: Control
var _layout: Control


func _ready() -> void:
    var host := get_parent()
    _layout = host.get_node("LargeTextForm")
    _area = host.get_node("SheetArea")
    _area.item_rect_changed.connect(_follow_area)
    $Sheet.minimum_size_changed.connect(_fit_area)
    # The page's form is ready after this step.
    _take_form_keys.call_deferred()


# This step occupies the page's content area wherever the page puts it.
func _follow_area() -> void:
    if not visible:
        return
    position = _area.position
    size = _area.size
    # On the stacked page this step scrolls with the area.
    if _area.has_meta("scrollable_form_field"):
        set_meta("scrollable_form_field", true)
    else:
        remove_meta("scrollable_form_field")
    $Sheet.host_scrolls = _layout.handles_layout()
    _fit_area()


func _fit_area() -> void:
    if not visible:
        return
    var needed: float = $Sheet.get_combined_minimum_size().y if _layout.handles_layout() else 0.0
    if not is_equal_approx(_area.custom_minimum_size.y, needed):
        _area.custom_minimum_size.y = needed


# Stacked, the page's own bar scrolls the sheet; on this step its keys scroll
# it too, rather than moving focus on to Add to party.
func _take_form_keys() -> void:
    var bar: VScrollBar = _layout._scroll
    bar.gui_input.connect(func(event: InputEvent):
        if is_visible_in_tree():
            _scroll_keys(event, bar))


func _scroll_keys(event: InputEvent, bar: ScrollBar) -> void:
    var key := event as InputEventKey
    if key == null or not key.pressed:
        return
    match key.keycode:
        KEY_DOWN:
            bar.value += 40
        KEY_UP:
            bar.value -= 40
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


func present(data: Dictionary) -> void:
    _area.show()
    show()
    _follow_area()
    $Sheet.present(data)
    _fit_area()


func leave() -> void:
    hide()
    _area.hide()
    _area.custom_minimum_size.y = 0


func sheet_text() -> String:
    return $Sheet.sheet_text()
