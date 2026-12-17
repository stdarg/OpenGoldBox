extends OptionButton


func _ready() -> void:
    var display := get_node("/root/DisplayLayout")
    for value in range(100, 201, 25):
        add_item("%d%%" % value, value)
    _sync(display.percent)
    display.text_size_changed.connect(_sync)
    item_selected.connect(_choose)


func _choose(index: int) -> void:
    var display := get_node("/root/DisplayLayout")
    if not display.set_text_size(get_item_id(index)):
        _sync(display.percent)
        push_error("Cannot save text size.")


# Arrow keys adjust the focused setting one step at a time. Enter also opens
# the standard list so players can jump directly to a percentage.
func _gui_input(event: InputEvent) -> void:
    var direction := int(event.is_action_pressed("ui_right")) - int(event.is_action_pressed("ui_left"))
    if direction != 0:
        _choose(clampi(selected + direction, 0, item_count - 1))
        accept_event()


func _sync(percent: int) -> void:
    select(get_item_index(percent))
