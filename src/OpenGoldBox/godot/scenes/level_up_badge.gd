extends Texture2D

# The yellow plus that marks a player character with a level to gain, drawn
# the same on every portrait: inside its upper left corner, on a dark plate,
# at one size whatever the portrait's. paint() puts it over a portrait already
# drawn. A RichTextLabel does not tell where it draws an inline image, so the
# texture itself is a portrait with its badge, for such a label to draw.
var _portrait: Texture2D
var _themed: Control


func _init(portrait: Texture2D, themed: Control) -> void:
    _portrait = portrait
    _themed = themed


# `portrait` is where the picture shows in `item`; `themed` has the theme.
static func paint(item: RID, portrait: Rect2, themed: Control) -> void:
    var side := themed.get_theme_constant("level_up_badge_size", "OpenGoldMetrics")
    var inset := themed.get_theme_constant("level_up_badge_inset", "OpenGoldMetrics")
    var stroke := themed.get_theme_constant("level_up_badge_stroke", "OpenGoldMetrics")
    var plate := Rect2(portrait.position + Vector2.ONE * inset, Vector2.ONE * side)
    var across := Vector2(3 * stroke, stroke)
    var yellow := themed.get_theme_color("level_up_badge", "OpenGoldPalette")
    RenderingServer.canvas_item_add_rect(item, plate, themed.get_theme_color("background", "OpenGoldPalette"))
    for bar: Vector2 in [across, Vector2(across.y, across.x)]:
        RenderingServer.canvas_item_add_rect(item, Rect2(plate.get_center() - bar / 2, bar), yellow)


func _get_width() -> int:
    return _portrait.get_width()


func _get_height() -> int:
    return _portrait.get_height()


func _has_alpha() -> bool:
    return _portrait.has_alpha()


func _draw_rect(item: RID, rect: Rect2, tile: bool, tint: Color, transpose: bool) -> void:
    _portrait.draw_rect(item, rect, tile, tint, transpose)
    paint(item, rect, _themed)
