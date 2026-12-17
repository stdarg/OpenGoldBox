extends ScrollContainer

signal member_selected(slot: int)

# The eight party slots keep their share of the sidebar until wrapped names
# and statistics need taller cards. Then the list scrolls within that region.
const WRAP := TextServer.BREAK_MANDATORY | TextServer.BREAK_WORD_BOUND | TextServer.BREAK_ADAPTIVE

var _rows: Array = []
var _buttons: Array[Button] = []
var _acting_slot := -1
var _actor_scroll_pending := false
@onready var cards: Control = $Cards


func _ready() -> void:
    for slot in 8:
        var button := Button.new()
        button.name = "Member%d" % slot
        button.theme_type_variation = &"ButtonText16"
        button.pressed.connect(member_selected.emit.bind(slot))
        cards.add_child(button)
        cards.move_child(button, slot)
        cards.get_node("PartyHP%d" % slot).reparent(button, false)
        for label_name in ["Name", "Detail"]:
            var label := Label.new()
            label.name = label_name
            label.mouse_filter = Control.MOUSE_FILTER_IGNORE
            label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
            label.add_theme_constant_override("line_spacing", 0)
            button.add_child(label)
        var portrait := TextureRect.new()
        portrait.name = "Portrait"
        portrait.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
        portrait.mouse_filter = Control.MOUSE_FILTER_IGNORE
        button.add_child(portrait)
        var track := ColorRect.new()
        track.name = "HealthBar"
        track.mouse_filter = Control.MOUSE_FILTER_IGNORE
        button.add_child(track)
        var fill := ColorRect.new()
        fill.name = "Fill"
        fill.mouse_filter = Control.MOUSE_FILTER_IGNORE
        track.add_child(fill)
        _buttons.append(button)
    cards.resized.connect(_resize)
    resized.connect(_resize)
    theme_changed.connect(_measure)
    var zoom: Control = get_parent().get_node("ZoomButtons")
    zoom.resized.connect(_fit_below.bind(zoom))
    _fit_below(zoom)
    _measure()


func _fit_below(zoom: Control) -> void:
    offset_top = zoom.get_rect().end.y + 10


func set_rows(rows: Array) -> void:
    if rows != _rows:
        _rows = rows
        _measure()
        var acting_slot := -1
        for slot in _rows.size():
            if not _rows[slot].get("acting", "").is_empty():
                acting_slot = slot
                break
        if acting_slot != _acting_slot:
            _acting_slot = acting_slot
            _show_actor()


func _resize() -> void:
    _measure()
    _show_actor()


func _show_actor() -> void:
    if _acting_slot < 0 or _actor_scroll_pending:
        return
    _actor_scroll_pending = true
    await get_tree().process_frame
    _actor_scroll_pending = false
    if _acting_slot < 0 or not is_visible_in_tree():
        return
    var actor := _buttons[_acting_slot]
    var top := actor.position.y
    var bottom := top + minf(actor.size.y, size.y)
    if top < scroll_vertical or bottom > scroll_vertical + size.y:
        scroll_vertical = roundi(actor.position.y)


func _metric(name: String) -> float:
    return get_theme_constant(name, "OpenGoldMetrics")


func _color(name: String) -> Color:
    return get_theme_color(name, "OpenGoldPalette")


func _name(entry: Dictionary) -> String:
    var title: String = entry.get("name", "")
    var acting: String = entry.get("acting", "")
    if not acting.is_empty():
        title += "  ·  " + acting
    return title


func _text_width() -> float:
    return maxf(1, cards.size.x - _metric("combat_party_text_left") - 5)


func _text_height(value: String, font_size: int) -> float:
    return get_theme_default_font().get_multiline_string_size(value, HORIZONTAL_ALIGNMENT_LEFT,
        _text_width(), font_size, -1, WRAP).y


func _measure() -> void:
    if not cards or not is_inside_tree():
        return
    var display := get_node_or_null("/root/DisplayLayout")
    var large_text: bool = display != null and display.percent > 125
    var total := 0.0
    for slot in range(_rows.size(), _buttons.size()):
        _buttons[slot].hide()
    for slot in _rows.size():
        var entry: Dictionary = _rows[slot]
        var button := _buttons[slot]
        var hp := button.get_child(0) as RichTextLabel
        var title := button.get_node("Name") as Label
        var detail := button.get_node("Detail") as Label
        var portrait := button.get_node("Portrait") as TextureRect
        var bar := button.get_node("HealthBar") as ColorRect
        var fill := bar.get_node("Fill") as ColorRect
        var empty := entry.is_empty()
        var x := _metric("combat_party_text_left")
        var name_size := int(_metric("combat_name_font_size"))
        var detail_size := int(_metric("combat_detail_font_size"))
        title.text = _name(entry)
        var biography: String = entry.get("detail", "")
        var quick: String = entry.get("quick_text", "") if entry.get("quick", false) else ""
        detail.text = quick if large_text else "\n".join(PackedStringArray([quick, biography])).strip_edges()
        detail.visible = not detail.text.is_empty()
        title.add_theme_font_size_override("font_size", name_size)
        detail.add_theme_font_size_override("font_size", detail_size)
        title.add_theme_color_override("font_color", _color("combat_name" if entry.get("acting", "").is_empty() else "gold"))
        detail.add_theme_color_override("font_color", _color("combat_detail"))
        var name_height := ceilf(_text_height(title.text, name_size))
        var side := clampf(maxf(size.y / 8, name_height + 16) - _metric("combat_party_portrait_height_reserve"),
            0, _metric("combat_party_portrait_max"))
        title.position = Vector2(x, 4)
        title.size = Vector2(_text_width(), name_height)
        var stats_left := 6.0 if large_text else x
        var stats_width := maxf(1, cards.size.x - stats_left - 5)
        var title_end := title.position.y + name_height
        if large_text:
            title_end = maxf(title_end, side + _metric("combat_party_portrait_top") +
                _metric("combat_party_hp_gap") + _metric("combat_party_hp_height"))
        hp.position = Vector2(stats_left, title_end + 2)
        hp.size.x = stats_width
        var hp_font_height := hp.get_theme_font("normal_font").get_height(hp.get_theme_font_size("normal_font_size"))
        hp.size.y = ceilf(maxf(hp_font_height, hp.get_content_height())) if hp.visible else 0
        var detail_font := detail.get_theme_font("font")
        var detail_height := ceilf(detail_font.get_multiline_string_size(detail.text,
            HORIZONTAL_ALIGNMENT_LEFT, stats_width, detail_size, -1, WRAP).y) if detail.visible else 0.0
        detail.position = Vector2(stats_left, hp.position.y + hp.size.y + 2)
        detail.size = Vector2(stats_width, detail_height)
        var height := maxf(size.y / 8, detail.position.y + detail_height + 6)
        portrait.texture = entry.get("portrait")
        portrait.position = Vector2(_metric("combat_party_portrait_left"), _metric("combat_party_portrait_top"))
        portrait.size = Vector2.ONE * side
        bar.visible = not empty
        if not empty:
            var ratio := clampf(float(entry["hp"]) / maxi(1, entry["maximum"]), 0, 1)
            bar.position = portrait.position + Vector2(0, side + _metric("combat_party_hp_gap"))
            bar.size = Vector2(side, _metric("combat_party_hp_height"))
            bar.color = _color("combat_hp_track")
            fill.size = Vector2(side * ratio, bar.size.y)
            fill.color = _color(entry["hp_color"])
        button.disabled = empty
        button.theme_type_variation = &"SelectedMemberRow" if entry.get("selected", false) else &"ButtonText16"
        button.accessibility_name = title.text
        button.accessibility_description = hp.get_parsed_text() if hp.visible else ""
        button.tooltip_text = "\n".join(PackedStringArray(
            [title.text, button.accessibility_description, quick, biography])).strip_edges() if not empty else ""
        button.position = Vector2(0, total)
        button.size = Vector2(cards.size.x, height - _metric("combat_party_row_gap"))
        button.show()
        total += height
    cards.custom_minimum_size.y = ceilf(total)
    cards.visible = not _rows.is_empty()
    if _rows.is_empty():
        scroll_vertical = 0
        queue_sort()


func member_has_focus() -> bool:
    var focused := get_viewport().gui_get_focus_owner() as Button
    return focused != null and focused.get_parent() == cards
