extends Control

# A party member's portrait outside its card, a picture or a picture button:
# hovering it tells the member's hit points and conditions, as the card does.
const MemberTooltip := preload("res://scenes/member_tooltip.gd")
const LevelUpBadge := preload("res://scenes/level_up_badge.gd")

var vitals := ""
var portrait_hint := ""
# Whether the member has a level to gain, which a badge on the portrait says.
var level_up_badge := false:
    set(due):
        level_up_badge = due
        queue_redraw()


func _draw() -> void:
    if level_up_badge:
        LevelUpBadge.paint(get_canvas_item(), _shown_picture(), self)


# Where the picture or picture button draws its picture, whole and in
# proportion: in the middle, or at the upper left.
func _shown_picture() -> Rect2:
    var picture: Texture2D = get("texture_normal") if is_class("TextureButton") else get("texture")
    var shown := picture.get_size()
    shown *= minf(size.x / shown.x, size.y / shown.y)
    var centered: bool = get("stretch_mode") == TextureRect.STRETCH_KEEP_ASPECT_CENTERED
    return Rect2((size - shown) / 2 if centered else Vector2.ZERO, shown)


func _get_tooltip(_at_position: Vector2) -> String:
    return _tooltip()


func _tooltip() -> String:
    var status := vitals if not vitals.is_empty() else tooltip_text
    if not portrait_hint.is_empty():
        return portrait_hint if status.is_empty() else status + "\n" + portrait_hint
    return status


func _make_custom_tooltip(_for_text: String) -> Object:
    return null if vitals.is_empty() else MemberTooltip.telling(_tooltip)
