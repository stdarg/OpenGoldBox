extends MarginContainer

# Shops put their scrollback below the main layout. Choice and loot overlays
# borrow the existing actions without entering the underlying container layout.
@export var height := 232.0
@export var shop_height := 312.0

const INSET := 14.0
const CHOICE_MARGIN := 24.0
const SHOP_ROWS := 6

var _reading := false
var _shopping := false
var _choosing := false
var _looting := false
var _reading_height_limit := INF

@onready var _dialogue: RichTextLabel = %Dialogue
@onready var _loot_description: RichTextLabel = %LootDescription
@onready var _choices: ItemList = %Choices
@onready var _choice_headings: Control = %ChoiceColumnTitles
@onready var _loot: Tree = %LootItems
@onready var _loot_overlay: PanelContainer = %LootOverlay
@onready var _loot_contents: VBoxContainer = %LootContents
@onready var _loot_log: RichTextLabel = %LootLog
@onready var _continue: Button = %Continue
@onready var _modal: Window = %ChoiceModal
@onready var _contents: VBoxContainer = %ChoiceContents
@onready var _prompt: RichTextLabel = %ChoicePassage
@onready var _temple_actions: HBoxContainer = %TempleActions
@onready var _leave_temple: Button = %LeaveTemple
@onready var _keep_list_here: Control = %DialogueBottom
@onready var _heading: Control = %Heading
@onready var _service_log: Control = %ServiceLog
@onready var _progress: Label = %Progress
@onready var _keep_button_here: Control = _continue.get_parent()
@onready var _continue_position := _continue.get_index()


func _ready() -> void:
    _dialogue.theme_changed.connect(_fit_text, CONNECT_DEFERRED)
    resized.connect(_fit_modal, CONNECT_DEFERRED)
    visibility_changed.connect(_fit_modal, CONNECT_DEFERRED)
    _modal.window_input.connect(_modal_input)
    _choices.resized.connect(_fit_service_stock, CONNECT_DEFERRED)
    _keep_button_here.resized.connect(_fit_service_stock, CONNECT_DEFERRED)
    _loot_description.resized.connect(_fit_loot_description, CONNECT_DEFERRED)
    _loot_description.theme_changed.connect(_fit_loot_description, CONNECT_DEFERRED)
    _fit_text()


func show_mode(mode: String, service_log := false, loot_description := "") -> void:
    var shopping := mode == "shopping"
    # Give the shop buttons room without letting their shortcut hint wrap the footer.
    _progress.autowrap_mode = TextServer.AUTOWRAP_OFF if shopping else TextServer.AUTOWRAP_WORD_SMART
    _progress.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS if shopping \
        else TextServer.OVERRUN_NO_TRIMMING
    _progress.mouse_filter = MOUSE_FILTER_PASS if shopping else MOUSE_FILTER_IGNORE
    var text_parent: Control = _service_log.get_node("TextBounds") if service_log else _heading
    if _dialogue.get_parent() != text_parent:
        _dialogue.reparent(text_parent, false)
        if not service_log:
            _choices.custom_minimum_size.y = 0
    _service_log.visible = service_log
    if _loot_description.text != loot_description:
        _loot_description.text = loot_description
    _loot_description.visible = not loot_description.is_empty()
    _fit_loot_description.call_deferred()
    (_service_log.get_parent().get_node("Body") as Control).size_flags_vertical = \
        SIZE_FILL if service_log else SIZE_EXPAND_FILL
    size_flags_vertical = SIZE_FILL if service_log else SIZE_EXPAND_FILL
    _heading.size_flags_vertical = SIZE_FILL if shopping else SIZE_EXPAND_FILL
    (%Speaker as Label).autowrap_mode = TextServer.AUTOWRAP_WORD_SMART if service_log \
        else TextServer.AUTOWRAP_OFF
    _dialogue.size_flags_vertical = SIZE_FILL if shopping and not service_log else SIZE_EXPAND_FILL
    for control: Control in [_keep_list_here, _choices]:
        control.size_flags_vertical = SIZE_EXPAND_FILL if shopping else SIZE_FILL
    var temple := mode == "temple"
    var choosing := mode == "multiple" or temple
    if choosing != _choosing:
        _choosing = choosing
        if choosing:
            _choice_headings.reparent(_contents, false)
            _choices.reparent(_contents, false)
            _continue.reparent(_contents, false)
        else:
            _modal.hide()
            _choice_headings.reparent(_keep_list_here, false)
            _choices.reparent(_keep_list_here, false)
            _keep_list_here.move_child(_choice_headings, 0)
            _keep_list_here.move_child(_choices, 1)
            _continue.reparent(_keep_button_here, false)
            _keep_button_here.move_child(_continue, _continue_position)
            _choices.custom_minimum_size.y = 0
    _temple_actions.visible = temple
    if choosing:
        var actions: Control = _temple_actions if temple else _contents
        if _continue.get_parent() != actions:
            _continue.reparent(actions, false)
        if temple:
            _temple_actions.move_child(_continue, 0)
            _contents.move_child(_temple_actions, -1)
    _show_loot(mode == "treasure")
    _fit_text()
    _fit_modal.call_deferred()


func _show_loot(looting: bool) -> void:
    if _looting == looting:
        return
    _looting = looting
    if looting:
        _loot_log.call("reset_history")
        _keep_button_here.reparent(_loot_contents, false)
        _loot_contents.move_child(_keep_button_here, _loot_log.get_index())
        _loot_overlay.show()
        var focus: Control = _loot if _loot.get_root() and _loot.get_root().get_child_count() else %LeaveShop
        focus.grab_focus.call_deferred()
    else:
        _loot_overlay.hide()
        _keep_button_here.reparent(_keep_list_here, false)
        var forward: Button = %Forward
        if not forward.disabled:
            forward.grab_focus.call_deferred()


func _fit_text() -> void:
    if not is_inside_tree():
        return
    var font := _dialogue.get_theme_font("normal_font")
    var line_height := font.get_height(_dialogue.get_theme_font_size("normal_font_size"))
    var display := get_node_or_null("/root/DisplayLayout")
    var enlarged: bool = display != null and display.percent > 125
    _loot_overlay.anchor_top = 0.40 if enlarged else 0.52
    _loot_log.custom_minimum_size.y = ceilf((1 if enlarged else 2) * line_height) + 4
    if _service_log.visible:
        _dialogue.custom_minimum_size.y = ceilf(2 * line_height) + 4
        _fit_service_stock.call_deferred()
    else:
        _dialogue.custom_minimum_size.y = maxf(36 if _shopping else 0, ceilf(line_height) + 4)
    _fit_height()


func _fit_loot_description() -> void:
    if _loot_description.visible:
        var maximum := get_viewport_rect().size.y * 0.18
        _loot_description.custom_minimum_size.y = minf(_loot_description.get_content_height() + 4, maximum)


func _fit_service_stock() -> void:
    if not is_inside_tree() or not _service_log.visible:
        return
    var display := get_node_or_null("/root/DisplayLayout")
    var enlarged: bool = display != null and display.percent > 125
    var rows := 3 if enlarged else SHOP_ROWS
    if enlarged and (_keep_button_here as HFlowContainer).get_line_count() > 1:
        rows -= 1
    # Every stock row contains a single line of text. Reserve the row height
    # even when the current filter leaves some or all of the slots empty.
    var font := _choices.get_theme_font("font")
    var line := font.get_height(_choices.get_theme_font_size("font_size"))
    var gap := maxi(0, _choices.get_theme_constant("v_separation"))
    var frame := _choices.get_theme_stylebox("panel").get_minimum_size().y
    _choices.custom_minimum_size.y = ceilf(frame + rows * ceilf(line + gap))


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


func show_passage(passage: String, new_entry := false, styles: Array = []) -> void:
    _dialogue.call("show_passage", passage, new_entry, styles)
    if _looting:
        _loot_log.call("show_passage", passage, new_entry, styles)
    if _choosing:
        _prompt.clear()
        var cursor := 0
        for span: Vector3i in styles:
            var hidden := span.z == 2 and not GameLifecycle.show_exploration_rolls()
            var before := passage.substr(cursor, span.x - cursor)
            _prompt.push_color(GameLifecycle.exploration_text_color(0))
            _prompt.add_text(before.trim_suffix("\n") if hidden else before)
            _prompt.pop()
            if not hidden:
                _prompt.push_color(GameLifecycle.exploration_text_color(span.z))
                _prompt.add_text(passage.substr(span.x, span.y))
                _prompt.pop()
            cursor = span.x + span.y
        _prompt.push_color(GameLifecycle.exploration_text_color(0))
        _prompt.add_text(passage.substr(cursor))
        _prompt.pop()


func _fit_modal() -> void:
    var has_choices := _choices.visible and _choices.item_count > 0
    if not _choosing or not is_visible_in_tree() or (not has_choices and not _temple_actions.visible):
        _modal.hide()
        return
    var pane := get_global_rect()
    var viewport := get_viewport_rect()
    var maximum := viewport.size - Vector2.ONE * CHOICE_MARGIN
    var minimum := 300.0
    if _temple_actions.visible:
        minimum = maxf(minimum, _temple_actions.get_combined_minimum_size().x + INSET * 2)
    var width := clampf(pane.size.x * 0.76, minf(minimum, maximum.x), maximum.x)
    var inner_width := width - INSET * 2
    var font_size := _choices.get_theme_font_size("font_size")
    var line := _choices.get_theme_font("font").get_height(font_size)
    var available := maximum.y * 0.65
    _prompt.size.x = inner_width
    _prompt.visible = not _prompt.get_parsed_text().is_empty()
    _prompt.custom_minimum_size.y = minf(ceilf(_prompt.get_content_height()) + 4, available * 0.42)
    if has_choices:
        _choices.force_update_list_size()
        var first := _choices.get_item_rect(0)
        var last := _choices.get_item_rect(mini(_choices.item_count, 5) - 1)
        var frame := _choices.get_theme_stylebox("panel").get_minimum_size().y
        _choices.custom_minimum_size.y = minf(
            ceilf(maxf(line, last.end.y - first.position.y) + frame) + 2, available * 0.42)
    var popup_size := Vector2(width, _contents.get_combined_minimum_size().y + INSET * 2)
    _modal.size = Vector2i(popup_size.ceil())
    var origin := pane.get_center() - popup_size * 0.5
    origin = origin.clamp(viewport.position + Vector2.ONE * 2, viewport.end - popup_size - Vector2.ONE * 2)
    _modal.position = Vector2i(origin.round())
    if not _modal.visible:
        _modal.popup()
        var focus: Control = _choices if has_choices else _leave_temple
        focus.grab_focus()
    elif not has_choices and not _leave_temple.has_focus():
        _leave_temple.grab_focus()


func _modal_input(event: InputEvent) -> void:
    if event.is_action_pressed("ui_accept") and _choices.has_focus() and not _continue.disabled:
        _modal.set_input_as_handled()
        _continue.pressed.emit()
