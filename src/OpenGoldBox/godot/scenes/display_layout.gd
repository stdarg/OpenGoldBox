extends Node

signal text_size_changed(percent: int)

const REFERENCE := Vector2(1920, 1080)
const MIN_TEXT := 16.0
var percent := 100
var authored: Theme = preload("res://themes/opengold.tres")
var active: Theme
var _distance_field_font: FontFile


func _ready() -> void:
    # Made here, after ApplicationLifecycle has given the font its symbol fallback.
    _distance_field_font = _make_distance_field_font()
    percent = GameLifecycle.text_size_percent()
    get_tree().root.size_changed.connect(_apply)
    get_tree().root.size_changed.connect(update_aspect, CONNECT_DEFERRED)
    update_aspect()
    _apply()


static func _make_distance_field_font() -> FontFile:
    var font := ThemeDB.fallback_font.duplicate() as FontFile
    font.multichannel_signed_distance_field = true
    return font


func update_aspect() -> void:
    if not is_inside_tree():
        return
    var window := get_tree().root
    var wide := window.size.x * REFERENCE.y > window.size.y * REFERENCE.x
    var tactical := get_tree().get_nodes_in_group("tactical_maps").any(
        func(view: Control) -> bool: return view.is_visible_in_tree())
    window.content_scale_aspect = Window.CONTENT_SCALE_ASPECT_KEEP if wide and not tactical \
        else Window.CONTENT_SCALE_ASPECT_EXPAND


func set_text_size(value: int) -> bool:
    if not GameLifecycle.save_text_size(value):
        return false
    percent = value
    _apply()
    text_size_changed.emit(percent)
    return true


# Each change to the theme in use re-themes every control in the tree, which
# took seconds per resize; the sizes go into a fresh copy, swapped in once.
func _apply() -> void:
    var ratios := Vector2(get_tree().root.size) / REFERENCE
    var scale_factor := maxf(1120.0 / REFERENCE.x, minf(ratios.x, ratios.y))
    var next: Theme = authored.duplicate()
    _use_distance_field_font(next, minf(ratios.x, ratios.y) < 1.0)
    next.default_font_size = _size(18, scale_factor)
    for type in authored.get_font_size_type_list():
        for key in authored.get_font_size_list(type):
            next.set_font_size(key, type, _size(authored.get_font_size(key, type), scale_factor))
    for key in authored.get_constant_list("OpenGoldMetrics"):
        if key.ends_with("_font_size") or key == "tour_solar_name_size":
            next.set_constant(key, "OpenGoldMetrics",
                _size(authored.get_constant(key, "OpenGoldMetrics"), scale_factor))
    active = next
    get_tree().root.theme = active


# A canvas scaled below 1 draws each letter snapped to the screen's pixels but
# places it at the unscaled size, so rounding opens gaps inside words (#839).
# Distance-field letters scale smoothly. The default rendering is sharper at
# scale 1 and above, so the theme swaps between the default font and a
# distance-field copy of it, and neither font's glyph cache is ever cleared.
# Bold text keeps the default font: emboldened distance fields show holes.
func _use_distance_field_font(theme: Theme, enabled: bool) -> void:
    theme.default_font = _distance_field_font if enabled else authored.default_font


# A theme size is in pixels at the reference window. In a larger window the
# canvas, text included, grows with it. In a smaller one every size keeps its
# reference pixels on screen, so the sizes keep their ratios and a title stays
# bigger than its instruction. No size is drawn under MIN_TEXT pixels.
func _size(reference: int, scale_factor: float) -> int:
    var on_screen := maxf(reference * maxf(scale_factor, 1.0), MIN_TEXT)
    return roundi(on_screen / scale_factor * percent / 100.0)
