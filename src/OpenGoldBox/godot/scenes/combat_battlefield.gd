extends Control

# The native view supplies rules-owned cells, legal targets, and art. All canvas
# geometry, colors, and text drawing live with the Godot presentation.


var _sprite_hits: Array = []
var _spell_effects: RefCounted = preload("res://scenes/spell_effects.gd").new()


func _palette(name: String) -> Color:
    return get_theme_color(name, "OpenGoldPalette")


func _metric(name: String) -> float:
    return get_theme_constant(name, "OpenGoldMetrics")


func _cell_rect(cell: Vector2i, tile: float, inset: float = 0.0) -> Rect2:
    return Rect2(Vector2(cell) * tile + Vector2.ONE * inset,
        Vector2.ONE * (tile - 2.0 * inset))


# `area` is the squares the creature fills (FOOT-1): one, or two or four for
# art the original draws over more than one.
func _sprite_rect(texture: Texture2D, visible: Rect2, area: Rect2, tile: float, goliath: bool,
        planted_scale: float = 0.0, ground: float = 0.0) -> Rect2:
    if texture == null or visible.size.x <= 0 or visible.size.y <= 0:
        return Rect2()
    var source := texture.get_size()
    # New monster art stands as the Combat Sprite Catalog previews it: a fixed
    # scale for both poses, centered, its feet on the bottom edge of its squares.
    if planted_scale > 0.0:
        var art_scale := tile / source.x * planted_scale
        return Rect2(Vector2(area.get_center().x - source.x * art_scale * 0.5,
            area.end.y - ground * art_scale), source * art_scale)
    if goliath:
        var extent := area.size * Vector2(1.0, _metric("combat_goliath_height_percent") / 100.0)
        var scale := extent / visible.size
        var top := area.position + Vector2((area.size.x - extent.x) * 0.5,
            area.size.y - extent.y)
        return Rect2(top - visible.position * scale, source * scale)
    var scale := _metric("combat_sprite_fit_percent") / 100.0 \
        * minf(area.size.x / visible.size.x, area.size.y / visible.size.y)
    return Rect2(area.get_center() - visible.get_center() * scale, source * scale)


# Overhanging art follows the same draw order as the creatures themselves.
func sprite_at_canvas(point: Vector2) -> int:
    for index in range(_sprite_hits.size() - 1, -1, -1):
        if _sprite_hits[index].bounds.has_point(point):
            return _sprite_hits[index].id
    return 0


func _remember_sprite(id: int, texture: Texture2D, visible: Rect2, sprite: Rect2,
        zoom: float) -> void:
    var scale := sprite.size / texture.get_size()
    _sprite_hits.append({"id": id, "bounds": Rect2((sprite.position + visible.position * scale) * zoom,
        visible.size * scale * zoom)})


# The original cursor has a one-pixel bevel on a 24-pixel tile.
func _draw_acting_square(rect: Rect2) -> void:
    var edge := rect.size.x / 24.0
    draw_rect(rect, _palette("map_black"))
    draw_rect(Rect2(rect.position, rect.size - Vector2.ONE * edge), _palette("combat_highlight"))
    draw_rect(rect.grow(-edge), _palette("combat_acting"))


# Seven pixels across at normal zoom, with a one-pixel white rim.
func _draw_move_dot(rect: Rect2, zoom: float, can_attack: bool) -> void:
    var pixel := maxf(1.0 / zoom, rect.size.x / 30.0)
    pixel = minf(pixel, rect.size.x / 8.0)
    var center := rect.get_center()
    var rim := _palette("combat_highlight")
    var color := _palette("combat_move_attack" if can_attack else "combat_move_only")
    draw_circle(center, 3.5 * pixel, rim)
    draw_circle(center, 2.5 * pixel, color)


func _draw() -> void:
    _sprite_hits.clear()
    var view := get_parent().get_parent()
    var data: Dictionary = view.battlefield_visuals()
    if data.is_empty():
        return
    var tile: float = view.get_node("CombatLayout").base_tile
    var zoom: float = data["zoom"]
    var inset := _metric("combat_tile_inset")
    var width: int = data["width"]
    draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE * zoom)
    var terrain: Array = data["terrain"]
    var art: Array = data["terrain_textures"]
    # Transparent wall pixels reveal exactly the same floor as open tiles.
    draw_rect(Rect2(Vector2.ZERO, Vector2(width, data["height"]) * tile), _palette("combat_board"))
    for i in terrain.size():
        var cell := Vector2i(i % width, i / width)
        var rect := _cell_rect(cell, tile)
        var kind: int = terrain[i]
        if art[i] is Texture2D:
            draw_texture_rect(art[i], rect, false)
        elif kind != 0:
            # Unillustrated arenas still need visible terrain distinctions.
            var color_name := "terrain_obstacle" if kind == 2 else \
                "terrain_difficult" if kind == 1 else "terrain_overgrown"
            draw_rect(rect, _palette(color_name))
        if kind == 3:
            draw_rect(rect, _palette("combat_overgrowth_overlay"))
    for overlay in data["overlays"]:
        var cell: Vector2i = overlay["cell"]
        var kind: String = overlay["kind"]
        var rect := _cell_rect(cell, tile)
        if kind in ["spiritual", "flame", "guardian"]:
            draw_circle(rect.get_center(),
                tile * _metric("combat_%s_radius_percent" % kind) / 100.0,
                _palette("combat_%s_overlay" % kind))
        elif kind == "acting":
            _draw_acting_square(rect)
        elif kind in ["move_attack", "move_only"]:
            _draw_move_dot(rect, zoom, kind == "move_attack")
        elif kind == "selected" or kind == "area_aim":
            draw_rect(_cell_rect(cell, tile, inset), _palette("combat_selected"), false,
                _metric("combat_selected_border_width"))
        else:
            var color_name: String = {
                "target": "combat_target_overlay",
                "target_focus": "combat_target_focus_overlay",
                "downed_monster": "combat_downed_monster_overlay",
                "silence": "combat_silence_overlay",
                "moonbeam": "combat_moonbeam_overlay",
                "circle": "combat_circle_overlay",
                "spirits": "combat_spirits_overlay",
                "wall": "combat_wall_overlay",
                "obscured": "combat_obscured_overlay",
                "area": "combat_area_overlay",
                "effect_focus": "combat_effect_focus_overlay",
            }.get(kind, "combat_target_overlay")
            draw_rect(rect if kind in ["downed_monster", "silence", "moonbeam", "obscured", "circle", "spirits",
                    "wall"] \
                else _cell_rect(cell, tile, inset), _palette(color_name))
    var route: Array = data["movement_route"]
    if not route.is_empty():
        var green := _palette("combat_move_attack")
        var stroke := _metric("combat_selected_border_width")
        for step in range(1, route.size()):
            var from := _cell_rect(route[step - 1], tile).get_center()
            var to := _cell_rect(route[step], tile).get_center()
            draw_line(from, to, green, stroke)
        draw_rect(_cell_rect(route.back(), tile, inset), green, false, stroke)
    var font := get_theme_default_font()
    var marker_size := int(_metric("combat_marker_font_size"))
    var advance := _metric("combat_marker_digit_advance")
    for actor in data["actors"]:
        var cell: Vector2i = actor["cell"]
        var footprint: Vector2i = actor.get("footprint", Vector2i.ONE)
        var area := Rect2(Vector2(cell) * tile, Vector2(footprint) * tile)
        var rect := Rect2(area.get_center() - Vector2.ONE * tile * 0.5, Vector2.ONE * tile)
        if actor.has("skull"):
            draw_texture_rect(actor["skull"], rect, false)
        elif actor.has("texture"):
            var texture: Texture2D = actor["texture"]
            var sprite := _sprite_rect(texture, actor["visible"], area, tile, actor["goliath"],
                actor.get("planted_scale", 0.0), actor.get("ground", 0.0))
            draw_texture_rect(texture, sprite, false,
                _palette("combat_reachable" if actor["conscious"] else "combat_unconscious"))
            if sprite.has_area() and actor["conscious"]:
                _remember_sprite(actor["id"], texture, actor["visible"], sprite, zoom)
        elif actor.has("number"):
            var number: String = actor["number"]
            var cursor := rect.get_center() + Vector2(-advance * 0.5 * number.length(),
                _metric("combat_marker_baseline"))
            var color := _palette("combat_party" if actor["party"] else "combat_enemy")
            for digit in number:
                draw_char(font, cursor, digit, marker_size, color)
                cursor.x += advance
    for missile in data["missiles"]:
        var center: Vector2 = missile["center"]
        draw_texture_rect(missile["texture"],
            Rect2((center - Vector2.ONE * 0.5) * tile, Vector2.ONE * tile), false)
    for effect in data["spell_effects"]:
        _spell_effects.draw_effect(self, effect, tile, zoom)
