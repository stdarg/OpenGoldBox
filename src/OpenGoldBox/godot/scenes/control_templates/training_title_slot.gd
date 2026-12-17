extends Control

# A group's title spans the whole group, over its choices and what they give,
# so a long title neither widens the choices' column nor wraps inside it. The
# slot holds the first column's place in the grid and is as tall as the
# wrapped title.
var _least_height := 0.0

@onready var _title: Label = $Title


func _ready() -> void:
    _least_height = custom_minimum_size.y
    get_parent().resized.connect(_fit)
    _title.minimum_size_changed.connect(_fit)
    _fit()


# Sizes change only when they differ, since each change asks for another fit.
func _fit() -> void:
    var width: float = get_parent().size.x
    if _title.size.x != width:
        _title.size.x = width
    var height := _title.get_minimum_size().y
    var slot_height := maxf(_least_height, height)
    var place := Rect2(0, slot_height - height, width, height)
    if Rect2(_title.position, _title.size) != place:
        _title.position = place.position
        _title.size = place.size
    if custom_minimum_size.y != slot_height:
        custom_minimum_size.y = slot_height
