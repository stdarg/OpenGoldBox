extends MarginContainer

# Shops and post-combat loot put their scrollback below the main layout. A scripted decision
# borrows the same choice list and button inside its own modal.
@export var height := 232.0
@export var shop_height := 312.0

const INSET := 14.0
const CHOICE_MARGIN := 24.0
const SHOP_ROWS := 5
const LOOT_ROWS := 2

var _reading := false
var _shopping := false
var _choosing := false
var _reading_height_limit := INF

@onready var _dialogue: RichTextLabel = %Dialogue
@onready var _choices: ItemList = %Choices
@onready var _loot: Tree = %LootItems
@onready var _continue: Button = %Continue
@onready var _modal: Window = %ChoiceModal
@onready var _contents: VBoxContainer = %ChoiceContents
@onready var _prompt: RichTextLabel = %ChoicePassage
@onready var _keep_list_here: Control = %DialogueBottom
@onready var _heading: Control = %Heading
@onready var _service_log: Control = %ServiceLog
@onready var _keep_button_here: Control = _continue.get_parent()
@onready var _continue_position := _continue.get_index()


func _ready() -> void:
    theme_changed.connect(_fit_text)
    resized.connect(_fit_modal, CONNECT_DEFERRED)
    visibility_changed.connect(_fit_modal, CONNECT_DEFERRED)
    _modal.window_input.connect(_modal_input)
    _choices.item_selected.connect(_update_shop_item_guidance)
    _choices.resized.connect(_fit_service_stock, CONNECT_DEFERRED)
    _loot.resized.connect(_fit_service_stock, CONNECT_DEFERRED)
    _fit_text()


func show_mode(mode: String, service_log := false, in_shop := false) -> void:
    var shopping := mode == "shopping"
    var text_parent: Control = _service_log.get_node("TextBounds") if service_log else _heading
    if _dialogue.get_parent() != text_parent:
        _dialogue.reparent(text_parent, false)
        if not service_log:
            _choices.custom_minimum_size.y = 0
            _loot.custom_minimum_size.y = 88
    _service_log.visible = service_log
    (_service_log.get_parent().get_node("Body") as Control).size_flags_vertical = \
        SIZE_FILL if service_log else SIZE_EXPAND_FILL
    size_flags_vertical = SIZE_FILL if service_log else SIZE_EXPAND_FILL
    _heading.size_flags_vertical = SIZE_FILL if shopping else SIZE_EXPAND_FILL
    (%Speaker as Label).autowrap_mode = TextServer.AUTOWRAP_WORD_SMART if service_log \
        else TextServer.AUTOWRAP_OFF
    _dialogue.size_flags_vertical = SIZE_FILL if shopping and not service_log else SIZE_EXPAND_FILL
    for control: Control in [_keep_list_here, _choices]:
        control.size_flags_vertical = SIZE_EXPAND_FILL if shopping else SIZE_FILL
    (%ShopItemGuidance as Label).visible = in_shop and _choices.item_count > 0
    var selected := _choices.get_selected_items()
    _update_shop_item_guidance(selected[0] if not selected.is_empty() else -1)
    var choosing := mode == "multiple"
    if choosing != _choosing:
        _choosing = choosing
        if choosing:
            _choices.reparent(_contents, false)
            _continue.reparent(_contents, false)
        else:
            _modal.hide()
            _choices.reparent(_keep_list_here, false)
            _keep_list_here.move_child(_choices, 0)
            _continue.reparent(_keep_button_here, false)
            _keep_button_here.move_child(_continue, _continue_position)
            _choices.custom_minimum_size.y = 0
    _fit_text()
    _fit_modal.call_deferred()


func _update_shop_item_guidance(index: int) -> void:
    var label: Label = %ShopItemGuidance
    if not label.visible:
        return
    var guidance: Variant = _choices.get_item_metadata(index) if index >= 0 else null
    label.text = guidance if guidance is String and not guidance.is_empty() \
        else tr("Prices are per listed item or bundle.")


func _fit_text() -> void:
    var font := _dialogue.get_theme_font("normal_font")
    var line_height := font.get_height(_dialogue.get_theme_font_size("normal_font_size"))
    if _service_log.visible:
        _dialogue.custom_minimum_size.y = ceilf(2 * line_height) + 4
        _fit_service_stock.call_deferred()
    else:
        _dialogue.custom_minimum_size.y = maxf(36 if _shopping else 0, ceilf(line_height) + 4)
    _fit_height()


func _fit_service_stock() -> void:
    if not _service_log.visible:
        return
    var display := get_node_or_null("/root/DisplayLayout")
    var enlarged: bool = display != null and display.percent > 125
    if _loot.visible:
        var top := _loot.get_root()
        var count := top.get_child_count() if top else 0
        if count:
            var last := top.get_child(mini(count, 1 if enlarged else LOOT_ROWS) - 1)
            var first := _loot.get_item_area_rect(top.get_first_child(), 0)
            var last_rect := _loot.get_item_area_rect(last, 0)
            var font := _loot.get_theme_font("title_button_font")
            var title := font.get_height(_loot.get_theme_font_size("title_button_font_size"))
            title += _loot.get_theme_stylebox("title_button_normal").get_minimum_size().y
            var frame := _loot.get_theme_stylebox("panel").get_minimum_size().y
            var wanted := ceilf(last_rect.end.y - first.position.y + title + frame)
            # At large text sizes even one wrapped row can grow much taller
            # than its pane. Scroll it and keep the actions in reach.
            _loot.custom_minimum_size.y = minf(wanted, get_viewport_rect().size.y * 0.18) \
                if enlarged else wanted
        else:
            _loot.custom_minimum_size.y = 88
        return
    if not _choices.item_count:
        _choices.custom_minimum_size.y = 0
        return
    var rows := 3 if enlarged else SHOP_ROWS
    _choices.force_update_list_size()
    var last := mini(_choices.item_count, rows * _choices.max_columns) - 1
    var bottom := _choices.get_theme_stylebox("panel").get_margin(SIDE_BOTTOM)
    _choices.custom_minimum_size.y = ceilf(_choices.get_item_rect(last).end.y + bottom)


func fit_shop(shopping: bool) -> void:
    _shopping = shopping
    _fit_height()


func read_passage(reading: bool) -> void:
    _reading = reading
    _dialogue.focus_mode = FOCUS_ALL
    _fit_height()
    _fit_modal.call_deferred()


func limit_reading_height(limit: float) -> void:
    if not is_equal_approx(_reading_height_limit, limit):
        _reading_height_limit = limit
        if _reading:
            _fit_height()


func _fit_height() -> void:
    if _service_log.visible:
        custom_minimum_size.y = 0.0
        return
    var preferred := shop_height if _shopping else height
    if _reading and not (_shopping or _choosing):
        var rows: Control = $DialogueRows
        var surrounding := rows.get_combined_minimum_size().y - _dialogue.get_combined_minimum_size().y
        surrounding += get_theme_constant("margin_top") + get_theme_constant("margin_bottom")
        var font := _dialogue.get_theme_font("normal_font")
        var current := str(_dialogue.call("current_passage"))
        var text_size := _dialogue.get_theme_font_size("normal_font_size")
        var text_height := font.get_multiline_string_size(current, HORIZONTAL_ALIGNMENT_LEFT,
            maxf(1, _dialogue.size.x), text_size, -1,
            TextServer.BREAK_MANDATORY | TextServer.BREAK_WORD_BOUND | TextServer.BREAK_ADAPTIVE).y
        var ceiling := minf(get_viewport_rect().size.y * 0.55, _reading_height_limit)
        preferred = maxf(preferred, minf(surrounding + text_height + 4, ceiling))
    custom_minimum_size.y = ceilf(preferred)


func show_passage(passage: String) -> void:
    _dialogue.call("show_passage", passage)
    if _choosing:
        _prompt.text = passage


func _fit_modal() -> void:
    if not _choosing or not is_visible_in_tree() or not _choices.visible or _choices.item_count == 0:
        _modal.hide()
        return
    var pane := get_global_rect()
    var viewport := get_viewport_rect()
    var maximum := viewport.size - Vector2.ONE * CHOICE_MARGIN
    var width := clampf(pane.size.x * 0.76, minf(300, maximum.x), maximum.x)
    var inner_width := width - INSET * 2
    var font_size := _choices.get_theme_font_size("font_size")
    var line := _choices.get_theme_font("font").get_height(font_size)
    var available := maximum.y * 0.65
    _prompt.size.x = inner_width
    _prompt.visible = not _prompt.text.is_empty()
    _prompt.custom_minimum_size.y = minf(ceilf(_prompt.get_content_height()) + 4, available * 0.42)
    _choices.force_update_list_size()
    var first := _choices.get_item_rect(0)
    var last := _choices.get_item_rect(mini(_choices.item_count, 5) - 1)
    var frame := _choices.get_theme_stylebox("panel").get_minimum_size().y
    _choices.custom_minimum_size.y = minf(ceilf(maxf(line, last.end.y - first.position.y) + frame) + 2,
        available * 0.42)
    var popup_size := Vector2(width, _contents.get_combined_minimum_size().y + INSET * 2)
    _modal.size = Vector2i(popup_size.ceil())
    var origin := pane.get_center() - popup_size * 0.5
    origin = origin.clamp(viewport.position + Vector2.ONE * 2, viewport.end - popup_size - Vector2.ONE * 2)
    _modal.position = Vector2i(origin.round())
    if not _modal.visible:
        _modal.popup()
        _choices.grab_focus()


func _modal_input(event: InputEvent) -> void:
    if event.is_action_pressed("ui_accept") and _choices.has_focus() and not _continue.disabled:
        _modal.set_input_as_handled()
        _continue.pressed.emit()
