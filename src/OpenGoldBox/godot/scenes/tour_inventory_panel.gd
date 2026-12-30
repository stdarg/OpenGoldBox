extends PanelContainer

signal closed
signal equipment_requested(item: int)
signal combat_action_requested(member: int, item: int, command: int)
signal strategy_chosen(index: int)
signal pack_action_requested(member: int, item: int, action: int, retained: int)
signal split_requested(item: int, retained: int)

enum PackAction { DROP, HALVE, JOIN }

var _actions: Array[Button] = []
var _modal := false
var _combat := false
var _member := 0
var _drop_candidate := 0
var _split_candidate := 0
var _split_total := 0
var _pack_actions := false
const INVENTORY_ROWS = preload("res://scenes/tour_inventory_rows.gd")
@onready var _items: INVENTORY_ROWS = %Items


func _ready() -> void:
    for row in [%OriginalActions, %Buttons]:
        for child in row.get_children():
            if child is Button:
                _actions.append(child)
                child.minimum_size_changed.connect(_fit_actions, CONNECT_DEFERRED)
    %Close.pressed.connect(func(): closed.emit())
    %AutoEquipStrategy.item_selected.connect(func(index: int): strategy_chosen.emit(index))
    %Equip.pressed.connect(_apply)
    %UseItem.pressed.connect(_use_selected)
    %UseMenu.id_pressed.connect(_confirm_combat_command)
    %Drop.pressed.connect(_request_drop)
    %DropConfirmation.confirmed.connect(_confirm_drop)
    %DropConfirmation.canceled.connect(func(): _drop_candidate = 0)
    %Halve.pressed.connect(_request_pack_action.bind(PackAction.HALVE))
    %Join.pressed.connect(_request_pack_action.bind(PackAction.JOIN))
    %Split.pressed.connect(_request_split)
    %SplitQuantity.value_changed.connect(_preview_split)
    %SplitConfirmation.confirmed.connect(_confirm_split)
    %SplitConfirmation.canceled.connect(func(): _split_candidate = 0)
    _items.item_selected.connect(func(_index: int): _update_action())
    _items.gui_input.connect(_inventory_click)
    theme_changed.connect(_fit_actions, CONNECT_DEFERRED)
    _fit_actions()


func _fit_actions() -> void:
    var shared := Vector2(get_theme_constant("inventory_action_width", "OpenGoldMetrics"),
        get_theme_constant("inventory_action_height", "OpenGoldMetrics"))
    for action in _actions:
        if not _modal or action.visible:
            shared = shared.max(action.get_minimum_size())
    if _modal:
        var equip: Button = %Equip
        var padding := equip.get_theme_stylebox("normal").get_minimum_size().x
        var width := equip.get_theme_font("font").get_string_size(tr("Unequip selected"),
            HORIZONTAL_ALIGNMENT_LEFT, -1, equip.get_theme_font_size("font_size")).x
        shared.x = maxf(shared.x, ceilf(width + padding))
    for action in _actions:
        action.custom_minimum_size = shared


func show_inventory(member: int, heading: String, entries: Array, strategy: Dictionary,
        combat: bool, manage_pack: bool, load_summary: String) -> void:
    var retain: int = _items.selected_entry().get("id", 0) if _member == member else 0
    if _member != member:
        _items.reset_inventory_sort()
    _member = member
    _combat = combat
    _modal = true
    _pack_actions = manage_pack
    %Header.theme_type_variation = &"InventoryHeading"
    %Header.text = heading
    %Header.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    %Status.custom_minimum_size.y = 0
    for control in [%Unequip, %Identify, %CastIdentify, %Sell, %UndoSale, %Trade]:
        control.hide()
    %OriginalActions.visible = manage_pack
    %Split.visible = manage_pack
    %Drop.visible = manage_pack
    for control in [%Drop, %Halve, %Join]:
        control.set_meta("button_key", control.get_meta("key_hint"))
    %Equip.set_meta("button_key", "E")
    %UseItem.set_meta("button_key", "U")
    %Close.remove_meta("key_hint")
    %Close.text = tr("Close")
    %AutoEquipRow.visible = not strategy.is_empty()
    if not strategy.is_empty():
        %AutoEquipRow.get_node("AutoEquipLabel").text = strategy.label
        %AutoEquipStrategy.clear()
        for choice: String in strategy.choices:
            %AutoEquipStrategy.add_item(choice)
        %AutoEquipStrategy.select(strategy.selected)
    _items.show_inventory_rows(entries, PackedColorArray(), retain)
    show_load(load_summary)
    %Equip.visible = not combat or entries.any(func(row: Dictionary): return row.has("ready_command"))
    %UseItem.visible = combat and entries.any(func(row: Dictionary): return not row.get("uses", []).is_empty())
    _update_action()
    if entries.is_empty():
        show_status(tr("This character carries no items."))


func show_load(summary: String) -> void:
    %LoadSummary.text = summary
    %LoadSummary.visible = not summary.is_empty()


func show_status(message: String) -> void:
    %Status.text = message
    %Status.visible = not message.is_empty()


func select_inventory_id(id: int) -> void:
    if _items.select_inventory_id(id):
        _update_action()


func focus_selection() -> void:
    if _items.item_count:
        _items.grab_focus()
    else:
        %Close.grab_focus()


func reset_inventory() -> void:
    _member = 0
    _drop_candidate = 0
    %DropConfirmation.hide()
    _split_candidate = 0
    %SplitConfirmation.hide()


func handle_accept() -> bool:
    if _combat and _items.has_focus():
        _open_combat_actions(true)
        return true
    return false


func _inventory_click(event: InputEvent) -> void:
    if not _combat or not event is InputEventMouseButton or not event.pressed:
        return
    var equipment: bool = event.button_index == MOUSE_BUTTON_RIGHT
    var use: bool = event.button_index == MOUSE_BUTTON_LEFT and event.double_click
    if not (equipment or use):
        return
    var index: int = _items.get_item_at_position(event.position, true)
    if index < 0:
        return
    _items.accept_event()
    _items.select(index)
    _update_action()
    if equipment:
        _apply()
    else:
        _use_selected()


func _update_action() -> void:
    if not _modal:
        return
    var line: Dictionary = _items.selected_entry()
    var equip: Button = %Equip
    equip.text = line.get("equip_label",
        tr("Unequip selected") if line.get("readied", false) else tr("Equip selected"))
    var explanation: String = line.get("reason", "")
    equip.disabled = line.is_empty() or not explanation.is_empty() or (_combat and not line.has("ready_command"))
    var uses: Array = line.get("uses", [])
    var use: Button = %UseItem
    use.disabled = uses.is_empty()
    use.text = (uses[0].label if uses.size() == 1 else
        tr("Choose spell") if line.get("scroll", false) else tr("Use"))
    use.tooltip_text = "" if uses.is_empty() else tr("Double-click the item to use it.")
    equip.tooltip_text = tr("Right-click the item to equip or unequip it.") \
        if _combat and not equip.disabled else explanation
    show_status(explanation)
    if _pack_actions:
        var reasons: Dictionary = line.get("pack_actions", {})
        var controls := {PackAction.DROP: %Drop, PackAction.HALVE: %Halve, PackAction.JOIN: %Join}
        for action in controls:
            var control: Button = controls[action]
            var reason: String = reasons.get(action, "")
            control.disabled = not reasons.has(action) or not reason.is_empty()
            control.tooltip_text = reason
        %Split.disabled = %Halve.disabled
        %Split.tooltip_text = %Halve.tooltip_text


func _request_drop() -> void:
    if not _pack_actions or %Drop.disabled:
        return
    var line: Dictionary = _items.selected_entry()
    _drop_candidate = line.id
    %DropConfirmation.dialog_text = tr("Drop {item} forever?").format({"item": line.name})
    %DropConfirmation.popup_centered()


func _confirm_drop() -> void:
    if _drop_candidate:
        pack_action_requested.emit(_member, _drop_candidate, PackAction.DROP, 0)
        _drop_candidate = 0


func _request_pack_action(action: PackAction) -> void:
    if _pack_actions:
        var line: Dictionary = _items.selected_entry()
        if line.get("pack_actions", {}).get(action, null) == "":
            pack_action_requested.emit(_member, line.id, action, 0)


func _request_split() -> void:
    if %Split.disabled:
        return
    var line := _items.selected_entry()
    _split_total = line.get("quantity", 0)
    if _split_total < 2:
        return
    _split_candidate = line.id
    %SplitName.text = line.name
    var slider: HSlider = %SplitQuantity
    slider.max_value = _split_total
    slider.set_value_no_signal(_split_total)
    _preview_split(_split_total)
    %SplitConfirmation.popup_centered()
    slider.grab_focus()


func _preview_split(value: float) -> void:
    var retained := int(value)
    %NewBundle.text = tr("New bundle") + "\n" + str(_split_total - retained)
    %OriginalBundle.text = tr("Original bundle") + "\n" + str(retained)
    %SplitConfirmation.get_ok_button().disabled = retained <= 0 or retained >= _split_total


func _confirm_split() -> void:
    var retained := int(%SplitQuantity.value)
    if _split_candidate and retained > 0 and retained < _split_total:
        if _modal:
            pack_action_requested.emit(_member, _split_candidate, PackAction.HALVE, retained)
        else:
            split_requested.emit(_split_candidate, retained)
    _split_candidate = 0


func _apply() -> void:
    if not _modal or %Equip.disabled:
        return
    var line: Dictionary = _items.selected_entry()
    if _combat:
        combat_action_requested.emit(_member, line.id, line.ready_command)
    else:
        equipment_requested.emit(line.id)


func _use_selected() -> void:
    if _combat:
        _open_combat_actions(false)


func _open_combat_actions(include_equip: bool) -> void:
    var line: Dictionary = _items.selected_entry()
    var choices: Array = line.get("uses", []).duplicate()
    if include_equip and not %Equip.disabled:
        choices.push_front({"label": %Equip.text, "index": line.ready_command})
    if choices.is_empty():
        return
    if choices.size() == 1:
        _confirm_combat_command(choices[0].index)
        return
    var menu: PopupMenu = %UseMenu
    menu.clear()
    for action: Dictionary in choices:
        menu.add_item(action.label, action.index)
    var button: Button = %UseItem
    menu.popup(Rect2i(Vector2i(button.get_global_rect().position + Vector2(0, button.size.y)), Vector2i.ZERO))
    menu.grab_focus()


func _confirm_combat_command(index: int) -> void:
    var line: Dictionary = _items.selected_entry()
    if not line.is_empty():
        combat_action_requested.emit(_member, line.id, index)
