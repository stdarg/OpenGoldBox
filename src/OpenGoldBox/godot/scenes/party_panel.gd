extends Control

const MARGIN := 24.0
const ROSTER_EDGE := 8.0
const DETAIL_GUTTER := 12.0
const GAP := 8.0
const TOOLBAR_GAP := 16.0
const MEMBER_ACTIONS := ["ActionRow1/Rejoin", "MakeLeader", "ExportPool"]
const MEMBER_TOOLS := ["InventoryAction", "Spells", "MakeLeader", "ActionRow2/Modifiers", "ActionRow2/SavingThrows",
    "MemberMenu", "LevelUp", "ActionRow1/Modify"]
const FILE_TOOLS := ["Save", "Load", "Pool", "FromPool"]
const NAVIGATION := ["ActionRow2/Close", "ActionRow2/Explore"]

var _queued := false

@onready var _form: Control = $LargeTextForm
@onready var _member_menu: MenuButton = $MemberMenu


func _ready() -> void:
    $Roster.set_meta("form_left_outset", $Roster.card_inset())
    _member_menu.icon = _member_menu.get_theme_icon("arrow", "OptionButton")
    var popup := _member_menu.get_popup()
    popup.theme_type_variation = &"PartyRosterPopup"
    popup.auto_translate_mode = Node.AUTO_TRANSLATE_MODE_DISABLED
    popup.about_to_popup.connect(_populate_member_menu)
    popup.id_pressed.connect(_member_action)
    popup.popup_hide.connect(_member_menu.grab_focus)
    resized.connect(_request_layout)
    theme_changed.connect(_request_layout)
    visibility_changed.connect(_request_layout)
    get_tree().root.size_changed.connect(_request_layout)
    get_node("/root/DisplayLayout").text_size_changed.connect(func(_value: int): _request_layout())
    var paths := MEMBER_TOOLS + FILE_TOOLS + NAVIGATION + ["Status", "ActionRow1/Create"]
    for path in paths:
        var control: Control = get_node(path)
        control.minimum_size_changed.connect(_request_layout)
        control.visibility_changed.connect(_request_layout)
    _request_layout()


# Read the same action state as the native buttons. The popup stays tied to the
# highlighted roster member and invokes the existing guarded handlers.
func _populate_member_menu() -> void:
    var popup := _member_menu.get_popup()
    popup.clear()
    for index in MEMBER_ACTIONS.size():
        var button: Button = get_node(MEMBER_ACTIONS[index])
        if button.name == &"Rejoin" and button.disabled:
            continue
        popup.add_item(tr(button.text), index)
        popup.set_item_disabled(popup.item_count - 1, button.disabled)


func _member_action(index: int) -> void:
    var button: Button = get_node(MEMBER_ACTIONS[index])
    if not button.disabled:
        button.pressed.emit()


func _request_layout() -> void:
    if not _queued:
        _queued = true
        _layout.call_deferred()


func _layout() -> void:
    _queued = false
    if not is_visible_in_tree() or _form.handles_layout():
        return
    var right := size.x - MARGIN
    var content_x: float = $Sheet.position.x
    var roster: ItemList = $Roster
    var card_left := ROSTER_EDGE + float(roster.call("card_inset"))
    $Title.offset_left = card_left
    $Status.offset_left = card_left
    var file_width := _row_size(FILE_TOOLS).x
    var tools_width := _row_size(MEMBER_TOOLS).x
    var file_y := MARGIN
    if content_x + tools_width + TOOLBAR_GAP + file_width > right:
        file_y += _row_size(MEMBER_TOOLS).y + GAP
    var toolbar_end := maxf(_place_row(MEMBER_TOOLS, Vector2(content_x, MARGIN)),
        _place_row(FILE_TOOLS, Vector2(right - file_width, file_y)))
    var body_y := maxf($Title.get_rect().end.y, toolbar_end) + TOOLBAR_GAP
    for field: Control in [$Sheet, $CharacterSheet, $Portrait]:
        field.offset_top = body_y

    var status: Label = $Status
    var footer_end := size.y - MARGIN
    if not status.text.is_empty():
        footer_end = status.position.y - GAP
    var navigation_size := _row_size(NAVIGATION)
    var navigation_y := footer_end - navigation_size.y
    _place_row(NAVIGATION, Vector2(right - navigation_size.x, navigation_y))
    var create: Button = $ActionRow1/Create
    var create_size := create.get_combined_minimum_size()
    create.set_position(Vector2(card_left, footer_end - create_size.y))
    create.set_size(create_size)
    var body_bottom := minf(create.position.y, navigation_y) - GAP - size.y
    for field: Control in [$Sheet, $CharacterSheet, $Portrait]:
        field.offset_bottom = body_bottom
    roster.size = Vector2(content_x - DETAIL_GUTTER - ROSTER_EDGE, size.y + body_bottom - body_y)
    roster.position = Vector2(ROSTER_EDGE, body_y)


func _row_size(paths: Array) -> Vector2:
    var total := Vector2.ZERO
    for path in paths:
        var button: Button = get_node(path)
        if button.visible:
            var minimum := button.get_combined_minimum_size()
            total.x += minimum.x + GAP if total.x > 0 else minimum.x
            total.y = maxf(total.y, minimum.y)
    return total


func _place_row(paths: Array, origin: Vector2) -> float:
    var cursor := origin.x
    var height := _row_size(paths).y
    for path in paths:
        var button: Button = get_node(path)
        if button.visible:
            var minimum := button.get_combined_minimum_size()
            button.set_position(Vector2(cursor, origin.y))
            button.set_size(Vector2(minimum.x, height))
            cursor += minimum.x + GAP
    return origin.y + height
