extends Button

# A party member's card, the only one: the exploration list, the combat
# sidebar (combat_party_rows.gd) and the party screen's roster
# (party_roster.gd) all show it, filled by party_card.cpp. The
# portrait keeps one size on every card of a list, with the health bar at its
# right and the text beside them; the Armor Class stands in the corner. The
# last line is for conditions and effects, and stays blank without any.
signal opened
signal inventory_requested
signal member_reordered(source: int, destination: int)

const MemberTooltip := preload("res://scenes/member_tooltip.gd")
const LevelUpBadge := preload("res://scenes/level_up_badge.gd")
const PORTRAIT_SIDE := 120.0
const PORTRAIT_GAP := 10.0
const HEALTH_GAP := 4.0
const HEALTH_WIDTH := 8.0
# Beside the portrait the text needs this many times its font size; in less,
# as in the combat sidebar at large text sizes, it goes under the portrait.
const NARROWEST_TEXT := 5.0
# Keep the approved spacing between lines in every roster.
const LINE_PITCH := 0.9

# Whether Enter and Space on the selected member open its sheet. In a fight
# they select the member, and V opens the sheet.
var accept_opens_sheet := true
@export var omit_visible_tooltip_statuses := false
var _card := {}
var _record_pressed := false
var _keyboard_focus := false
var _party_slot := -1
# Where a member dragged over the card would land: above it (-1), below it
# (1) or not here (0).
var _drop_edge := 0
var _name_label: Label
var _armor_class: Label
var _text: Label
var _weapon: Label
var _armor: Label
var _status: Label
var _visible_status_count := 0
# The labels share it; it tells them itself when its font or spacing changes.
var _card_font := FontVariation.new()


func _ready() -> void:
    _name_label = _add_label("Name")
    _name_label.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
    _armor_class = _add_label("ArmorClass")
    _text = _add_label("Detail")
    _text.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
    _weapon = _add_label("Weapon")
    _weapon.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
    _armor = _add_label("Armor")
    _armor.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
    _status = _add_label("Status")
    _status.theme_type_variation = &"PartyStatus"
    _status.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
    resized.connect(_layout_card)
    child_entered_tree.connect(_watch_advance)
    theme_changed.connect(format_card, CONNECT_DEFERRED)


func _watch_advance(child: Node) -> void:
    if child is Button and child.name == &"Advance":
        child.minimum_size_changed.connect(_layout_card, CONNECT_DEFERRED)


func _add_label(label_name: String) -> Label:
    var label := Label.new()
    label.name = label_name
    label.mouse_filter = Control.MOUSE_FILTER_IGNORE
    # The names are the players' own and the rest is translated already.
    label.auto_translate_mode = Node.AUTO_TRANSLATE_MODE_DISABLED
    add_child(label)
    return label


# The card's facts (presentation::party_card), with what only the screen
# knows: selected, leader, hostile, acting.
func show_member(card: Dictionary) -> void:
    _card = card
    mark_selected(card.get("selected", false))
    accessibility_name = _title()
    accessibility_description = "%s\n%s" % [card.get("armor_class", ""), card.get("vitals", "")]
    format_card()


func mark_selected(selected: bool) -> void:
    theme_type_variation = &"SelectedMemberRow" if selected else &"ButtonText16"


# A list can own the keyboard focus while its selected card draws the ring.
func mark_keyboard_focus(focused: bool) -> void:
    if _keyboard_focus != focused:
        _keyboard_focus = focused
        queue_redraw()


# For a list that takes the mouse in the card's place.
func mark_hovered(hovered: bool) -> void:
    if hovered:
        add_theme_stylebox_override("normal", get_theme_stylebox("hover"))
    else:
        remove_theme_stylebox_override("normal")


# Supplemental details are available anywhere on the card.
func _get_tooltip(_at_position: Vector2) -> String:
    return _hover_text()


func _hover_text() -> String:
    var vitals: String = _card.get("vitals", "")
    var lines := PackedStringArray()
    var names: PackedStringArray = _card.get("status", PackedStringArray())
    var shown := names.slice(0, _visible_status_count) if omit_visible_tooltip_statuses else PackedStringArray()
    # The card and rules can capitalize the same condition differently.
    for index in shown.size():
        shown[index] = shown[index].to_lower()
    for line in vitals.split("\n", false):
        if not shown.has(line.trim_suffix(".").to_lower()):
            lines.append(line)
    var hint: String = _card.get("portrait_hint", "")
    if not hint.is_empty():
        lines.append(hint)
    elif _card.get("record_click", true):
        lines.append(tr("Left-click to open Character Record"))
    if _card.get("inventory_click", true):
        lines.append(tr("Right-click to open Inventory"))
    return "\n".join(lines)


func _make_custom_tooltip(_for_text: String) -> Object:
    return MemberTooltip.telling(_hover_text)


func _title() -> String:
    var title: String = _card.get("name", "")
    if _card.get("leader", false):
        title = "★ " + title
    return title


func format_card() -> void:
    if not is_instance_valid(_text) or _card.is_empty():
        return
    var font_size := get_theme_font_size("font_size")
    _card_font.base_font = get_theme_font("font")
    _card_font.spacing_bottom = roundi(line_height() - _card_font.base_font.get_height(font_size))
    for label: Label in [_name_label, _armor_class, _text, _weapon, _armor]:
        # Adding an override again notifies the label even when nothing changed.
        if not label.has_theme_font_override("font"):
            label.add_theme_font_override("font", _card_font)
        label.add_theme_font_size_override("font_size", font_size)
        label.add_theme_constant_override("line_spacing", 0)
    _name_label.add_theme_color_override("font_color", _name_color())
    _name_label.text = _title()
    _armor_class.text = _card.get("armor_class", "")
    for label: Label in [_text, _weapon, _armor]:
        label.add_theme_color_override("font_color", get_theme_color("combat_detail", "OpenGoldPalette"))
    _status.add_theme_color_override("font_color", get_theme_color("score_negative", "OpenGoldPalette"))
    _layout_card()


func _name_color() -> Color:
    if _card.get("hostile", false):
        return get_theme_color("hostile", "OpenGoldPalette")
    if _card.get("leader", false) or _card.get("acting", false):
        return get_theme_color("gold", "OpenGoldPalette")
    return get_theme_color("combat_name", "OpenGoldPalette")


# As many whole names as fit, then an ellipsis for the rest. A first name too
# long for the line keeps its start.
func _status_line(width: float) -> String:
    _visible_status_count = 0
    var names: PackedStringArray = _card.get("status", PackedStringArray())
    var font := _status.get_theme_font("font")
    var font_size := _status.get_theme_font_size("font_size")
    for count in range(names.size(), 0, -1):
        var line := ", ".join(names.slice(0, count)) + ("" if count == names.size() else ", …")
        if font.get_string_size(line, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x <= width:
            _visible_status_count = count
            return line
        if count == 1:
            return line
    return ""


func line_height() -> float:
    return roundf(get_theme_font("font").get_height(get_theme_font_size("font_size")) * LINE_PITCH)


func portrait_rect() -> Rect2:
    var style := get_theme_stylebox("normal")
    return Rect2(style.get_margin(SIDE_LEFT), style.get_margin(SIDE_TOP), PORTRAIT_SIDE, PORTRAIT_SIDE)


func health_rect() -> Rect2:
    var portrait := portrait_rect()
    return Rect2(portrait.end.x + HEALTH_GAP, portrait.position.y, HEALTH_WIDTH, portrait.size.y)


# The red part of the bar, from the bottom: all of it at full hit points,
# none at 0 or below.
func health_fill_rect() -> Rect2:
    var bar := health_rect()
    var share := clampf(float(_card.get("hp", 0)) / maxi(1, _card.get("maximum", 1)), 0.0, 1.0)
    return Rect2(bar.position.x, bar.end.y - bar.size.y * share, bar.size.x, bar.size.y * share)


# The Level up button, while the member may use it.
func _shown_arrow() -> Button:
    var arrow := get_node_or_null("Advance") as Button
    return arrow if arrow and arrow.visible else null


# The narrowest card with room for its text beside the portrait. Below this,
# the exploration list puts one card on a row.
func compact_width() -> float:
    return ceilf(get_theme_stylebox("normal").get_minimum_size().x + PORTRAIT_SIDE +
        HEALTH_GAP + HEALTH_WIDTH + PORTRAIT_GAP + 7.5 * get_theme_font_size("font_size"))


func _place_equipment_row(label: Label, item: String, with_prefix: String, area: Rect2) -> void:
    label.text = with_prefix if not item.is_empty() else ""
    var font := label.get_theme_font("font")
    var font_size := label.get_theme_font_size("font_size")
    if font.get_string_size(label.text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x > area.size.x:
        label.text = item
    label.position = area.position
    label.size = area.size

func _layout_card() -> void:
    if not is_instance_valid(_text):
        return
    var style := get_theme_stylebox("normal")
    var top := style.get_margin(SIDE_TOP)
    var right := size.x - style.get_margin(SIDE_RIGHT)
    var portrait := portrait_rect()
    var left := health_rect().end.x + PORTRAIT_GAP
    _armor_class.size = _armor_class.get_minimum_size()
    _armor_class.position = Vector2(right - _armor_class.size.x, top)
    var under_portrait := right - left < NARROWEST_TEXT * get_theme_font_size("font_size")
    var heading_right := _armor_class.position.x - PORTRAIT_GAP
    if under_portrait:
        left = style.get_margin(SIDE_LEFT)
        top = maxf(portrait.end.y, _armor_class.get_rect().end.y)
        heading_right = right
    var heading_width := maxf(1, heading_right - left)
    var font := _name_label.get_theme_font("font")
    var name_width := ceilf(font.get_string_size(_name_label.text, HORIZONTAL_ALIGNMENT_LEFT,
        -1, _name_label.get_theme_font_size("font_size")).x) + 1
    _name_label.position = Vector2(left, top)
    _name_label.size.x = clampf(name_width, 1.0, heading_width)
    _name_label.size.y = _name_label.get_minimum_size().y
    var heading_height := _name_label.size.y
    # Level up stands beside the whole name, or on a line of its own under it
    # when both do not fit: the name never narrows to make room.
    var arrow := _shown_arrow()
    if arrow:
        arrow.size = arrow.get_combined_minimum_size()
        if name_width + PORTRAIT_GAP + arrow.size.x <= heading_width:
            arrow.position = Vector2(_name_label.get_rect().end.x + PORTRAIT_GAP, top)
            heading_height = maxf(heading_height, arrow.size.y)
        else:
            arrow.position = Vector2(left, top + heading_height)
            heading_height += arrow.size.y
    _text.text = _card.get("identity", "")
    _text.position = Vector2(left, top + heading_height)
    _text.size.x = maxf(1, right - left)
    _text.size.y = _text.get_minimum_size().y
    var row := Rect2(Vector2(left, _text.get_rect().end.y), _text.size)
    var weapon: String = _card.get("weapon", "")
    _place_equipment_row(_weapon, weapon, tr("Weapon: {weapon}").format({"weapon": weapon}), row)
    row.position.y = _weapon.get_rect().end.y
    var armor: String = _card.get("armor", "")
    _place_equipment_row(_armor, armor, tr("Armor: {armor}").format({"armor": armor}), row)
    var status_height := _status.get_theme_font("font").get_height(_status.get_theme_font_size("font_size"))
    var status_top := maxf(_armor.get_rect().end.y, portrait.end.y - status_height)
    var disable_quick := get_node_or_null("DisableQuick") as Button
    if disable_quick and disable_quick.visible:
        disable_quick.accessibility_name = tr("Disable Quick mode")
        disable_quick.tooltip_text = disable_quick.accessibility_name
        disable_quick.position = Vector2(left, status_top)
        disable_quick.size = Vector2.ONE * status_height
        left = disable_quick.get_rect().end.x + HEALTH_GAP
    var status_width := maxf(1.0, right - left)
    _status.text = _status_line(status_width)
    _status.size = Vector2(status_width, status_height)
    _status.position = Vector2(left, status_top)
    custom_minimum_size.y = ceilf(_status.get_rect().end.y + style.get_margin(SIDE_BOTTOM))
    queue_redraw()


# On release a click opens the record. A press may become a roster drag.
func _gui_input(event: InputEvent) -> void:
    var click := event as InputEventMouseButton
    if click:
        if click.button_index == MOUSE_BUTTON_RIGHT and click.pressed and request_inventory():
            accept_event()
        elif click.button_index == MOUSE_BUTTON_LEFT and _card.get("record_click", true):
            var open := _record_pressed and not click.pressed and Rect2(Vector2.ZERO, size).has_point(click.position)
            _record_pressed = click.pressed
            accept_event()
            if open:
                opened.emit()
    elif accept_opens_sheet and event.is_action_pressed("ui_accept") and theme_type_variation == &"SelectedMemberRow":
        accept_event()
        opened.emit()


# The roster ItemList handles the pointer for its overlaid cards.
func request_inventory() -> bool:
    if not _card.get("inventory_click", true):
        return false
    inventory_requested.emit()
    return true


func set_reorder_slot(slot: int) -> void:
    _party_slot = slot


func _get_drag_data(_position: Vector2) -> Variant:
    if _party_slot < 0:
        return null
    var preview := TextureRect.new()
    preview.texture = _card.get("portrait")
    preview.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
    preview.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
    preview.size = portrait_rect().size
    preview.modulate = get_theme_color("drag_preview", "OpenGoldPalette")
    set_drag_preview(preview)
    return {"exploration_member_slot": _party_slot}


func mark_drop(edge: int) -> void:
    if _drop_edge != edge:
        _drop_edge = edge
        queue_redraw()


func _can_drop_data(_position: Vector2, data: Variant) -> bool:
    var source: int = int(data.get("exploration_member_slot", -1)) if data is Dictionary else -1
    var lands_here := _party_slot >= 0 and source >= 0 and source != _party_slot
    mark_drop(0 if not lands_here else 1 if source < _party_slot else -1)
    return lands_here


func _drop_data(_position: Vector2, data: Variant) -> void:
    mark_drop(0)
    member_reordered.emit(int(data["exploration_member_slot"]), _party_slot)


func _notification(what: int) -> void:
    if what == NOTIFICATION_DRAG_BEGIN or what == NOTIFICATION_MOUSE_EXIT:
        _record_pressed = false
    if what == NOTIFICATION_DRAG_END or what == NOTIFICATION_MOUSE_EXIT:
        mark_drop(0)


func _draw() -> void:
    if _card.is_empty():
        return
    var picture: Texture2D = _card.get("portrait")
    if picture:
        var frame := portrait_rect()
        var source := picture.get_size()
        var painted := source * (frame.size.x / maxf(source.x, source.y))
        var shown := Rect2(frame.position + (frame.size - painted) / 2, painted)
        draw_texture_rect(picture, shown, false)
        if _card.get("level_up_badge", false):
            LevelUpBadge.paint(get_canvas_item(), shown, self)
    draw_rect(health_rect(), get_theme_color("combat_hp_track", "OpenGoldPalette"))
    draw_rect(health_fill_rect(), get_theme_color("combat_hp_fill", "OpenGoldPalette"))
    if _keyboard_focus:
        draw_style_box(get_theme_stylebox("focus"), Rect2(Vector2.ZERO, size))
    if _drop_edge != 0:
        var y := size.y - 2 if _drop_edge > 0 else 2.0
        draw_line(Vector2(0, y), Vector2(size.x, y), get_theme_color("gold", "OpenGoldPalette"), 3.0)
