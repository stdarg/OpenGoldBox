extends Window

signal choice_confirmed(index: int)

@onready var _choices: ItemList = %Choices
@onready var _confirm: Button = %Confirm


func _ready() -> void:
    close_requested.connect(hide)
    window_input.connect(_window_input)
    %Cancel.pressed.connect(hide)
    _confirm.pressed.connect(_confirm_selection)
    _choices.item_activated.connect(_activate)
    _choices.item_selected.connect(func(_index: int): _update_confirm())


func open_choices(heading: String, action: String, empty: String, entries: Array) -> void:
    title = heading
    %Heading.text = heading
    %Empty.text = empty
    %Empty.visible = entries.is_empty()
    _confirm.text = action
    _choices.clear()
    var first_enabled := -1
    for entry: Dictionary in entries:
        var row := _choices.add_item(entry.label)
        var available: bool = entry.available
        _choices.set_item_disabled(row, not available)
        if available and first_enabled < 0:
            first_enabled = row
    if first_enabled >= 0:
        _choices.select(first_enabled)
    _update_confirm()
    var area := Vector2i(get_tree().root.get_visible_rect().size) - Vector2i(48, 80)
    var scale: float = get_node("/root/DisplayLayout").percent / 100.0
    size = Vector2i(Vector2(510, 360) * scale).min(area)
    popup_centered()
    if first_enabled >= 0:
        _choices.grab_focus()
    else:
        %Cancel.grab_focus()


func _window_input(event: InputEvent) -> void:
    if event.is_action_pressed("ui_cancel"):
        hide()
        set_input_as_handled()


func _update_confirm() -> void:
    _confirm.disabled = _choices.get_selected_items().is_empty()


func _confirm_selection() -> void:
    var selected := _choices.get_selected_items()
    if not selected.is_empty():
        _activate(selected[0])


func _activate(index: int) -> void:
    if index < 0 or index >= _choices.item_count or _choices.is_item_disabled(index):
        return
    hide()
    choice_confirmed.emit(index)
