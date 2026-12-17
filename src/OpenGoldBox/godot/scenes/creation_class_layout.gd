extends Node

# The Class step. Its list is as small as shows, without scrolling, every
# class of the race that has the most classes, and every race uses that size,
# so the page does not move between races. The classes fill as many columns
# as their longest name leaves room for; the explanation of the classes takes
# the rest of the page below the list and scrolls.

const GAP_BELOW_LIST := 16.0

var _authored := {}
var _most_choices := 0
var _labels := PackedStringArray()


func _ready() -> void:
    var list := _list()
    _authored = {"max_columns": list.max_columns, "fixed_column_width": list.fixed_column_width}


func _list() -> ItemList:
    return get_parent().get_node("Choices")


# `most_choices` is how many classes the race with the most may choose from
# and `labels` every class name the list may show.
func show_classes(most_choices: int, labels: PackedStringArray) -> void:
    _most_choices = most_choices
    _labels = labels
    _list().set_meta("form_height", Callable(self, "fit_width"))


# Any other step: the list as its scene authored it.
func leave() -> void:
    var list := _list()
    if not list.has_meta("form_height"):
        return
    list.remove_meta("form_height")
    # The explanation is not the next step's text.
    get_parent().get_node("Description").render("")
    list.max_columns = _authored.max_columns
    list.fixed_column_width = _authored.fixed_column_width


# The widest a class name is drawn, with the room an item keeps around it.
func _item_width(list: ItemList) -> float:
    var font := list.get_theme_font("font")
    var size := list.get_theme_font_size("font_size")
    var text_width := 0.0
    for label in _labels:
        text_width = maxf(text_width,
            font.get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1, size).x)
    return ceilf(text_width) + list.get_theme_constant("h_separation")


# Sets the list's columns for a list `width` wide and returns the height that
# shows `_most_choices` classes in them. The stacked page asks this for each
# width it gives the list (large_text_form.gd).
func fit_width(width: float) -> float:
    var list := _list()
    var panel := list.get_theme_stylebox("panel")
    var inner := width - panel.get_minimum_size().x
    var h_separation := list.get_theme_constant("h_separation")
    var item_width := _item_width(list)
    var most_columns := maxi(1, int((inner + h_separation) / (item_width + h_separation)))
    var rows := ceili(float(_most_choices) / most_columns)
    # No more columns than those rows need, so the rows are evenly filled.
    var columns := ceili(float(_most_choices) / rows)
    list.max_columns = columns
    list.fixed_column_width = int((inner + h_separation) / columns - h_separation) \
        - h_separation
    # A row is as tall as the list draws its items at the current text size.
    list.force_update_list_size()
    var row_height := list.get_item_rect(0).size.y if list.item_count > 0 else 0.0
    # One pixel more: a scaled page gives the list a fraction less than it is
    # asked for, which would bring out the list's scroll bar.
    return ceilf(rows * row_height) + panel.get_minimum_size().y + 1.0


# The wide page: the list at its fitted height under the instruction and the
# explanation from there to the bottom of the page.
func apply_layout() -> void:
    var view := get_parent() as Control
    var list := _list()
    var description: Control = view.get_node("Description")
    # Retain the normal frame without replaying its list and text offsets.
    view.get_node("CreationLayout").stop(true)
    list.anchor_bottom = 0
    list.offset_bottom = list.offset_top + fit_width(list.size.x)
    description.anchor_top = 0
    description.offset_top = list.offset_bottom + GAP_BELOW_LIST
