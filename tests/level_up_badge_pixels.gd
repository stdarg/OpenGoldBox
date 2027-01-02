# Finds the level-up badge (scenes/level_up_badge.gd) on the drawn screen, for
# the windowed checks.
const RENDER_ONCE := preload("render_once.gd")


# The badges drawn in `area` of the view, each by a point within two pixels of
# its center. Points in every arm of the plus and in every corner of its plate
# tell it from art. The corners are read two pixels inside the plate, so four
# neighboring centers pass both ways and every fourth pixel is enough.
static func found(root: Window, area: Rect2) -> Array[Vector2i]:
    var screen := RENDER_ONCE.picture(root)
    var scale := Vector2(screen.get_size()) / root.get_visible_rect().size
    var yellow := root.theme.get_color("level_up_badge", "OpenGoldPalette").to_rgba32()
    var plate := root.theme.get_color("background", "OpenGoldPalette").to_rgba32()
    var stroke := root.theme.get_constant("level_up_badge_stroke", "OpenGoldMetrics")
    var edge := root.theme.get_constant("level_up_badge_size", "OpenGoldMetrics") / 2
    var corner := edge - 2
    var inside := Rect2i(area.intersection(root.get_visible_rect())).grow(-edge)
    var color_at := func(at: Vector2i) -> int: return screen.get_pixelv(Vector2i(Vector2(at) * scale)).to_rgba32()
    var badges: Array[Vector2i] = []
    for y in range(inside.position.y, inside.end.y + 1, 4):
        for x in range(inside.position.x, inside.end.x + 1, 4):
            var center := Vector2i(x, y)
            if color_at.call(center) != yellow:
                continue
            var shown := true
            for side: Vector2i in [Vector2i.LEFT, Vector2i.UP, Vector2i.RIGHT, Vector2i.DOWN]:
                shown = shown and color_at.call(center + side * stroke) == yellow \
                    and color_at.call(center + (side + Vector2i(-side.y, side.x)) * corner) == plate
            if shown:
                badges.append(center)
    return badges


# Where a picture shows, whole and in proportion, in the middle of `frame`.
static func picture_in(frame: Rect2, picture: Texture2D) -> Rect2:
    var shown := picture.get_size()
    shown *= minf(frame.size.x / shown.x, frame.size.y / shown.y)
    return Rect2(frame.position + (frame.size - shown) / 2, shown)


# Whether the picture that shows at `portrait` has its one badge, inside its
# upper left corner.
static func marks(root: Window, portrait: Rect2) -> bool:
    var badges := found(root, portrait)
    var inset := root.theme.get_constant("level_up_badge_inset", "OpenGoldMetrics")
    var half := root.theme.get_constant("level_up_badge_size", "OpenGoldMetrics") / 2.0
    return badges.size() == 1 and Vector2(badges[0]).distance_to(portrait.position + Vector2.ONE * (inset + half)) < 4.0


# The same for a member's card (party_member_row.gd).
static func marks_card(root: Window, card: Button) -> bool:
    var frame: Rect2 = card.portrait_rect()
    frame.position += card.get_global_rect().position
    return marks(root, picture_in(frame, card.get("_card")["portrait"]))
