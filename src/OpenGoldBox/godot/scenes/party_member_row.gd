extends Button

# The exploration card remains a button. The text wraps beside the portrait,
# so the full Armor Class and HP remain available at every text size.
signal opened

const PORTRAIT_SIDE := 100.0
const PORTRAIT_GAP := 10.0

var _portrait: Texture2D
var _identity := PackedStringArray()
var _health := PackedStringArray()
var _health_color := &""
var _condition := PackedStringArray()
var _leader := false
var _hostile := false
var _preferred_height := 0.0
var _name_label: Label
var _large_text: RichTextLabel


func _ready() -> void:
    _name_label = Label.new()
    _name_label.name = "Name"
    _name_label.mouse_filter = Control.MOUSE_FILTER_IGNORE
    _name_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    add_child(_name_label)
    _large_text = RichTextLabel.new()
    _large_text.mouse_filter = Control.MOUSE_FILTER_IGNORE
    _large_text.fit_content = true
    _large_text.scroll_active = false
    add_child(_large_text)
    _name_label.minimum_size_changed.connect(_layout_card, CONNECT_DEFERRED)
    _large_text.minimum_size_changed.connect(_layout_card, CONNECT_DEFERRED)
    resized.connect(_layout_card)
    theme_changed.connect(_format_card, CONNECT_DEFERRED)


func show_member(portrait: Texture2D, identity: PackedStringArray, health: PackedStringArray,
        health_color: StringName, condition: PackedStringArray, leader: bool,
        hostile := false) -> void:
    _portrait = portrait
    _identity = identity
    _health = health
    _health_color = health_color
    _condition = condition
    _leader = leader
    _hostile = hostile
    accessibility_name = identity[0] if not identity.is_empty() else ""
    accessibility_description = "".join(health)
    _format_card()


func set_highlight(active: bool) -> void:
    theme_type_variation = &"SelectedMemberRow" if active else &"ButtonText16"


func _format_card() -> void:
    if not is_instance_valid(_large_text) or _identity.is_empty():
        return
    var font := get_theme_font("font")
    var font_size := get_theme_font_size("font_size")
    _name_label.add_theme_font_override("font", font)
    _name_label.add_theme_font_size_override("font_size", font_size)
    _name_label.add_theme_color_override("font_color", _name_color())
    _name_label.text = _identity[0]
    _large_text.add_theme_font_override("normal_font", font)
    _large_text.add_theme_font_size_override("normal_font_size", font_size)
    _large_text.add_theme_color_override("default_color", get_theme_color("font_color"))
    _large_text.clear()
    if not _health.is_empty():
        for index in _health.size():
            var shaded := index == 1 and not _health_color.is_empty()
            if shaded:
                _large_text.push_color(get_theme_color(_health_color, "OpenGoldPalette"))
            _large_text.add_text(_health[index])
            if shaded:
                _large_text.pop()
    for index in range(1, _identity.size()):
        if index > 1 or not _health.is_empty():
            _large_text.newline()
        _large_text.add_text(_identity[index])
    for condition in _condition:
        _large_text.add_text("\n" + condition)
    _layout_card()


func _name_color() -> Color:
    if _hostile:
        return get_theme_color("hostile", "OpenGoldPalette")
    if _leader:
        return get_theme_color("gold", "OpenGoldPalette")
    return get_theme_color("font_color")


func _preferred_portrait_side() -> float:
    var font := get_theme_font("font")
    return minf(PORTRAIT_SIDE, ceilf(font.get_height(get_theme_font_size("font_size")) * 3))


func _portrait_side() -> float:
    var inner_width := size.x - get_theme_stylebox("normal").get_minimum_size().x
    return clampf(inner_width / 4.0, 0.0, _preferred_portrait_side())


func _arrow_room() -> float:
    var arrow := get_node_or_null("Advance") as Control
    if arrow and arrow.visible:
        return arrow.get_combined_minimum_size().x + PORTRAIT_GAP
    return 0.0


# Width needed for the complete health line beside the portrait. Below this,
# switch to one card per row and let the text wrap if the window is narrower.
func compact_width() -> float:
    var font := get_theme_font("font")
    var line := font.get_string_size("".join(_health), HORIZONTAL_ALIGNMENT_LEFT,
        -1, get_theme_font_size("font_size")).x
    return ceilf(get_theme_stylebox("normal").get_minimum_size().x +
        _preferred_portrait_side() + PORTRAIT_GAP + line)


func set_preferred_height(height: float) -> void:
    _preferred_height = height
    _layout_card()


func _text_left() -> float:
    return get_theme_stylebox("normal").get_margin(SIDE_LEFT) + _portrait_side() + PORTRAIT_GAP


func _layout_card() -> void:
    if not is_instance_valid(_large_text):
        return
    var style := get_theme_stylebox("normal")
    var top := style.get_margin(SIDE_TOP)
    var right := style.get_margin(SIDE_RIGHT)
    var left := _text_left()
    var width := maxf(1, size.x - left - right)
    var font := _name_label.get_theme_font("font")
    var name_width := ceilf(font.get_string_size(_name_label.text, HORIZONTAL_ALIGNMENT_LEFT,
        -1, _name_label.get_theme_font_size("font_size")).x) + 1
    _name_label.position = Vector2(left, top)
    _name_label.size.x = clampf(name_width, 1.0, maxf(1, width - _arrow_room()))
    var heading_height := _name_label.get_minimum_size().y
    _name_label.size.y = heading_height
    var arrow := get_node_or_null("Advance") as Button
    if arrow and arrow.visible:
        arrow.size = arrow.get_combined_minimum_size()
        arrow.position = Vector2(_name_label.position.x + _name_label.size.x + PORTRAIT_GAP, top)
        heading_height = maxf(heading_height, arrow.size.y)
    _large_text.position = Vector2(left, top + heading_height)
    _large_text.size.x = width
    var content := float(_large_text.get_content_height())
    _large_text.size.y = content
    var height := ceilf(maxf(heading_height + content, _portrait_side()) + top + style.get_margin(SIDE_BOTTOM))
    custom_minimum_size.y = maxf(_preferred_height, height)
    queue_redraw()


func _gui_input(event: InputEvent) -> void:
    var click := event as InputEventMouseButton
    if click and click.double_click and click.pressed and click.button_index == MOUSE_BUTTON_LEFT:
        opened.emit()


func _draw() -> void:
    if _portrait:
        var side := _portrait_side()
        var style := get_theme_stylebox("normal")
        draw_texture_rect(_portrait, Rect2(Vector2(style.get_margin(SIDE_LEFT), style.get_margin(SIDE_TOP)),
            Vector2(side, side)), false)
