extends Panel

# The tabs and footer share space with both scrolling pages. Their translated
# labels determine how much height remains for the selected page.
const MARGIN := 20.0
const GAP := 12.0


func _ready() -> void:
    resized.connect(_layout)
    visibility_changed.connect(_layout)
    theme_changed.connect(_layout, CONNECT_DEFERRED)
    for control in [$Header, $GameplayTab, $InterfaceTab, $Close, $Gameplay/Defaults, $Gameplay/Note]:
        control.minimum_size_changed.connect(_layout, CONNECT_DEFERRED)
    $Gameplay/Defaults.visibility_changed.connect(_layout)
    _layout()


func _layout() -> void:
    if not is_inside_tree() or not is_visible_in_tree():
        return
    var x := MARGIN
    var top_height := 0.0
    for control: Control in [$Header, $GameplayTab, $InterfaceTab]:
        control.size = control.get_combined_minimum_size().max(Vector2(180, 44))
        control.position = Vector2(x, MARGIN)
        x += control.size.x + GAP
        top_height = maxf(top_height, control.size.y)
    var body_top := MARGIN + top_height + GAP
    $Interface.offset_top = body_top
    $Gameplay/Scroll.offset_top = body_top

    var close_button: Button = $Close
    close_button.size = close_button.get_combined_minimum_size().max(Vector2(180, 44))
    close_button.position = size - Vector2(MARGIN, MARGIN) - close_button.size
    $Interface.offset_bottom = close_button.position.y - size.y - GAP

    var defaults: Button = $Gameplay/Defaults
    defaults.size = defaults.get_combined_minimum_size().max(Vector2(200, 44))
    defaults.position = Vector2(close_button.position.x - GAP - defaults.size.x, size.y - MARGIN - defaults.size.y)
    var note: Label = $Gameplay/Note
    var left_button := defaults.position if defaults.visible else close_button.position
    note.size.x = maxf(1, left_button.x - GAP - MARGIN)
    note.size.y = note.get_combined_minimum_size().y
    note.position = Vector2(MARGIN, size.y - MARGIN - note.size.y)
    $Gameplay/Scroll.offset_bottom = minf(note.position.y, minf(left_button.y, close_button.position.y)) - size.y - GAP
