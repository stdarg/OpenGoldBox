extends Window

signal equipment_requested(item: int)
signal combat_action_requested(member: int, item: int, command: int)
signal strategy_chosen(index: int)
signal dismissed

@onready var _items: Tree = %Items
@onready var _action: Button = %Action
@onready var _status: Label = %Status

var _member := 0
var _combat := false


func _ready() -> void:
    close_requested.connect(close)
    window_input.connect(_window_input)
    %Close.pressed.connect(close)
    %Strategy.item_selected.connect(func(index: int): strategy_chosen.emit(index))
    _items.item_selected.connect(_update_action)
    _items.gui_input.connect(_inventory_click)
    _action.theme_changed.connect(_fit_action, CONNECT_DEFERRED)
    _action.pressed.connect(_apply)
    %Use.pressed.connect(_use_selected)
    %UseMenu.id_pressed.connect(_confirm_combat_command)
    get_parent().visibility_changed.connect(_close_if_roster_hidden)
    get_tree().root.size_changed.connect(_resize_if_visible, CONNECT_DEFERRED)


func show_inventory(member: int, heading: String, entries: Array, strategy: Dictionary,
        read_only := false) -> void:
    _fit_action()
    title = heading
    %Heading.text = heading
    _combat = read_only
    _action.visible = not read_only or entries.any(func(line: Dictionary): return line.has("ready_command"))
    %Use.visible = read_only and entries.any(func(line: Dictionary): return not line.get("uses", []).is_empty())
    var previous: TreeItem = _items.get_selected()
    var retain := int(previous.get_metadata(0)) if previous and _member == member else 0
    _member = member

    _items.clear()
    _items.set_column_title(0, tr("Item"))
    _items.set_column_title(1, tr("Status"))
    for column in _items.columns:
        _items.set_column_title_alignment(column, HORIZONTAL_ALIGNMENT_LEFT)
    _items.set_column_expand_ratio(0, 3)
    var top := _items.create_item()
    var selected: TreeItem
    for line: Dictionary in entries:
        var row := _items.create_item(top)
        row.set_text(0, line.name)
        row.set_text(1, line.status)
        for column in _items.columns:
            row.set_text_alignment(column, HORIZONTAL_ALIGNMENT_LEFT)
        row.set_metadata(0, line.id)
        row.set_metadata(1, line)
        row.set_autowrap_mode(0, TextServer.AUTOWRAP_WORD_SMART)
        row.set_autowrap_mode(1, TextServer.AUTOWRAP_WORD_SMART)
        row.set_tooltip_text(0, line.reason)
        if line.id == retain:
            selected = row
    if not selected:
        selected = top.get_first_child()
    if selected:
        _select(selected)
    %Empty.visible = entries.is_empty()
    %StrategyRow.visible = not strategy.is_empty()
    if not strategy.is_empty():
        %StrategyLabel.text = strategy.label
        %Strategy.clear()
        for choice: String in strategy.choices:
            %Strategy.add_item(choice)
        %Strategy.select(strategy.selected)
    _update_action()


func open_inventory() -> void:
    _fit_window()
    popup()
    focus_selection()


func _resize_if_visible() -> void:
    if visible:
        _fit_window()


func _fit_window() -> void:
    var available := Vector2i(get_tree().root.get_visible_rect().size) - Vector2i(48, 80)
    var scale: float = get_node("/root/DisplayLayout").percent / 100.0
    size = Vector2i(Vector2(960, 620) * scale).min(available)
    var heading: Label = %Heading
    var text_width := heading.get_theme_font("font").get_string_size(heading.text,
        HORIZONTAL_ALIGNMENT_LEFT, -1, heading.get_theme_font_size("font_size")).x
    heading.custom_minimum_size.x = ceilf(minf(text_width, (size.x - 40) * 0.55))
    move_to_center()


func focus_selection() -> void:
    if _items.get_selected():
        _items.grab_focus()
    else:
        %Close.grab_focus()


func close() -> void:
    if visible:
        hide()
        _member = 0
        dismissed.emit()


func _close_if_roster_hidden() -> void:
    var window := get_parent() as Window
    if not (window.visible if window else (get_parent() as Control).is_visible_in_tree()):
        close()


func _window_input(event: InputEvent) -> void:
    if %UseMenu.visible:
        return
    if event.is_action_pressed("ui_cancel"):
        close()
        set_input_as_handled()
    elif _combat and event.is_action_pressed("ui_accept") and _items.has_focus():
        _open_combat_actions(true)
        set_input_as_handled()


func _inventory_click(event: InputEvent) -> void:
    if not _combat or not event is InputEventMouseButton or not event.pressed:
        return
    var equipment: bool = event.button_index == MOUSE_BUTTON_RIGHT
    var use: bool = event.button_index == MOUSE_BUTTON_LEFT and event.double_click
    if not (equipment or use):
        return
    var row := _items.get_item_at_position(event.position)
    if not row:
        return
    _items.accept_event()
    _select(row)
    _update_action()
    if equipment:
        _apply()
    else:
        _use_selected()


func _select(row: TreeItem) -> void:
    row.select(0)
    _items.scroll_to_item(row)


func select_inventory_id(item: int) -> void:
    var top := _items.get_root()
    if not top:
        return
    for row in top.get_children():
        if row.get_metadata(0) == item:
            _select(row)
            _update_action()
            return


func _fit_action() -> void:
    var current := _action.text
    _action.text = tr("Equip selected")
    var equip := _action.get_minimum_size().x
    _action.text = tr("Unequip selected")
    _action.custom_minimum_size.x = maxf(equip, _action.get_minimum_size().x)
    _action.text = current


func _update_action() -> void:
    var row := _items.get_selected()
    var line: Dictionary = row.get_metadata(1) if row else {}
    _action.text = line.get("equip_label",
        tr("Unequip selected") if line.get("readied", false) else tr("Equip selected"))
    var explanation: String = line.get("reason", "")
    _action.disabled = not row or not explanation.is_empty() or (_combat and not line.has("ready_command"))
    var uses: Array = line.get("uses", [])
    var use_button: Button = %Use
    use_button.disabled = uses.is_empty()
    use_button.text = (uses[0].label if uses.size() == 1 else
        tr("Choose spell") if line.get("scroll", false) else tr("Use"))
    use_button.tooltip_text = "" if uses.is_empty() else tr("Double-click the item to use it.")
    _action.tooltip_text = tr("Right-click the item to equip or unequip it.") \
        if _combat and not _action.disabled else explanation
    show_status(explanation)


func show_status(message: String) -> void:
    _status.text = message
    _status.visible = not message.is_empty()


func _apply() -> void:
    var row := _items.get_selected()
    if row and not _action.disabled:
        if _combat:
            combat_action_requested.emit(_member, row.get_metadata(0), row.get_metadata(1).ready_command)
        else:
            equipment_requested.emit(row.get_metadata(0))


func _use_selected() -> void:
    _open_combat_actions(false)


func _open_combat_actions(include_equip: bool) -> void:
    var row := _items.get_selected()
    if not row:
        return
    var line: Dictionary = row.get_metadata(1)
    var choices: Array = line.get("uses", []).duplicate()
    if include_equip and not _action.disabled:
        choices.push_front({"label": _action.text, "index": line.ready_command})
    if choices.is_empty():
        return
    if choices.size() == 1:
        _confirm_combat_command(choices[0].index)
        return
    var menu: PopupMenu = %UseMenu
    menu.clear()
    for action: Dictionary in choices:
        menu.add_item(action.label, action.index)
    var button: Button = %Use
    menu.popup(Rect2i(Vector2i(button.get_global_rect().position + Vector2(0, button.size.y)), Vector2i.ZERO))
    menu.grab_focus()


func _confirm_combat_command(index: int) -> void:
    var row := _items.get_selected()
    if row:
        combat_action_requested.emit(_member, row.get_metadata(0), index)
