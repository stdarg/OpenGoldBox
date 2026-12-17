extends Node

# The Alignment step. The list of alignments is one column, just large enough
# to show every alignment offered without scrolling, so it is the same size
# whatever the class allows. What the highlighted alignment means and how
# alignment affects play fills the rest of the page, beside the list.
#
# On the stacked page (large_text_form.gd) the list keeps its columns and is
# as tall as its rows, and the text follows it.
const LIST_TEXT_GAP := 32.0

var _authored := {}


func apply_layout(alignment_step: bool, stacked: bool) -> void:
    var view := get_parent() as Control
    var choices: ItemList = view.get_node("Choices")
    if _authored.is_empty():
        _authored = {"columns": choices.max_columns, "anchor_right": choices.anchor_right,
            "offset_right": choices.offset_right}
    choices.auto_height = alignment_step
    choices.max_columns = 1 if alignment_step and not stacked else _authored.columns
    if stacked:
        return
    if not alignment_step:
        choices.anchor_right = _authored.anchor_right
        choices.offset_right = _authored.offset_right
        return
    # Keep the page's frame without the animation replaying the list's and
    # the text's offsets over these.
    view.get_node("CreationLayout").stop(true)
    # Each row spans the list, so a click anywhere on a row chooses it.
    choices.fixed_column_width = 0
    choices.anchor_right = 0.0
    choices.anchor_bottom = 0.0
    choices.offset_right = choices.offset_left + _list_width(choices)
    choices.offset_bottom = choices.offset_top + 1
    choices.force_update_list_size()
    choices.offset_bottom = choices.offset_top + choices.get_minimum_size().y
    var description: Control = view.get_node("Description")
    description.anchor_top = 0.0
    description.offset_top = choices.offset_top
    description.offset_left = choices.offset_right + LIST_TEXT_GAP


# Wide enough for the longest alignment's name in the language shown.
func _list_width(choices: ItemList) -> float:
    var font := choices.get_theme_font("font")
    var font_size := choices.get_theme_font_size("font_size")
    var widest := 0.0
    for index in choices.item_count:
        widest = maxf(widest, font.get_string_size(choices.get_item_text(index),
            HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x)
    return ceilf(widest + choices.get_theme_stylebox("panel").get_minimum_size().x
        + 2 * choices.get_theme_constant("h_separation"))
