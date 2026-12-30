extends Window

signal equipment_requested(item: int)
signal combat_action_requested(member: int, item: int, command: int)
signal strategy_chosen(index: int)
signal pack_action_requested(member: int, item: int, action: int, retained: int)
signal dismissed

const INVENTORY_PANEL = preload("res://scenes/tour_inventory_panel.gd")
@onready var _panel: INVENTORY_PANEL = $Panel


func _ready() -> void:
    close_requested.connect(close)
    window_input.connect(_window_input)
    _panel.closed.connect(close)
    _panel.equipment_requested.connect(func(id: int): equipment_requested.emit(id))
    _panel.combat_action_requested.connect(
        func(member: int, id: int, index: int): combat_action_requested.emit(member, id, index))
    _panel.pack_action_requested.connect(
        func(member: int, id: int, action: int, retained: int):
            pack_action_requested.emit(member, id, action, retained))
    _panel.strategy_chosen.connect(func(index: int): strategy_chosen.emit(index))
    get_parent().visibility_changed.connect(_close_if_roster_hidden)
    get_tree().root.size_changed.connect(_resize_if_visible, CONNECT_DEFERRED)


func show_inventory(member: int, heading: String, entries: Array, strategy: Dictionary,
        combat := false, manage_pack := false, load_summary := "") -> void:
    title = heading
    _panel.show_inventory(member, heading, entries, strategy, combat, manage_pack, load_summary)


func set_inventory_columns(requested: Array) -> void:
    _panel.get_node("%Items").set_inventory_columns(requested)


func select_inventory_id(id: int) -> void:
    _panel.select_inventory_id(id)


func open_inventory() -> void:
    _fit_window()
    popup()
    focus_selection()


func focus_selection() -> void:
    _panel.focus_selection()


func show_status(message: String) -> void:
    _panel.show_status(message)


func _resize_if_visible() -> void:
    if visible:
        _fit_window()


func _fit_window() -> void:
    var available := Vector2i(get_tree().root.get_visible_rect().size) - Vector2i(48, 80)
    var scale: float = get_node("/root/DisplayLayout").percent / 100.0
    size = Vector2i(Vector2(960, 620) * scale).min(available)
    move_to_center()


func close() -> void:
    if visible:
        hide()
        _panel.reset_inventory()
        dismissed.emit()


func _close_if_roster_hidden() -> void:
    var window := get_parent() as Window
    if not (window.visible if window else (get_parent() as Control).is_visible_in_tree()):
        close()


func _window_input(event: InputEvent) -> void:
    if (_panel.get_node("%UseMenu").visible or _panel.get_node("%DropConfirmation").visible
            or _panel.get_node("%SplitConfirmation").visible):
        return
    if event.is_action_pressed("ui_cancel"):
        close()
        set_input_as_handled()
    elif event.is_action_pressed("ui_accept") and _panel.handle_accept():
        set_input_as_handled()
