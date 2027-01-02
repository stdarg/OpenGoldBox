extends Node

# Sizes the scroll dialog before it opens. Its authored size is for the
# reference text size; larger text grows the dialog by the same factor, so its
# lines break as authored, as far as the window allows. The size then stays
# while the player changes the selected spell: the note's room is part of it.

# The theme's default font size at the reference (display_layout.gd).
const REFERENCE_FONT_SIZE := 18.0
# Room the window keeps free around a dialog, its title bar included
# (large_text_form.gd).
const SCREEN_MARGIN := Vector2(32, 80)

var _authored := Vector2.ZERO


# rolf_tour_scroll_dialog.cpp calls this before it shows the dialog.
func fit() -> void:
    var window := get_parent() as Window
    if _authored == Vector2.ZERO:
        _authored = Vector2(window.min_size)
    var content := window.get_node("Content") as Control
    var margins := Vector2(content.offset_left - content.offset_right, content.offset_top - content.offset_bottom)
    var scale := window.get_theme_default_font_size() / REFERENCE_FONT_SIZE
    var wanted := (_authored * scale).max(content.get_combined_minimum_size() + margins)
    var room := get_tree().root.get_visible_rect().size - SCREEN_MARGIN
    var fitted := Vector2i(wanted.min(room).ceil())
    window.min_size = fitted
    window.size = fitted
