extends Node

var base_tile := 0.0
var _board := Vector2i.ZERO
var _zoom := 1.0
var _page := Vector2.ZERO
var _resize_center := Vector2.ZERO
var _restore_pending := false


func _ready() -> void:
    var log_view := _view().get_node("%Log") as RichTextLabel
    var fit_log := func() -> void:
        var font := log_view.get_theme_font("normal_font")
        log_view.custom_minimum_size.y = ceilf(font.get_height(log_view.get_theme_font_size("normal_font_size")) * 2)
    log_view.theme_changed.connect(fit_log)
    fit_log.call()
    var status := _view().get_node("LogStack/Content") as Control
    var commands := _view().get_node("CommandScroll/Rows") as Control
    status.minimum_size_changed.connect(fit_decision_area, CONNECT_DEFERRED)
    commands.minimum_size_changed.connect(fit_decision_area, CONNECT_DEFERRED)
    _view().resized.connect(fit_decision_area, CONNECT_DEFERRED)
    _scroll().resized.connect(_resize, CONNECT_DEFERRED)
    fit_decision_area.call_deferred()
    get_window().size_changed.connect(_resize, CONNECT_DEFERRED)
    get_window().dpi_changed.connect(_resize, CONNECT_DEFERRED)
    _view().add_to_group("tactical_maps")
    _view().visibility_changed.connect(get_node("/root/DisplayLayout").update_aspect)
    tree_exited.connect(get_node("/root/DisplayLayout").update_aspect, CONNECT_DEFERRED)
    get_node("/root/DisplayLayout").update_aspect()


func _view() -> Control:
    return get_parent() as Control


func _scroll() -> ScrollContainer:
    return _view().get_node("BattlefieldScroll")


func _resize() -> void:
    if is_inside_tree() and _board != Vector2i.ZERO:
        apply_layout(_board, _zoom)


func fit_decision_area() -> void:
    var height := _view().size.y
    if height <= 0:
        return
    var log_stack := _view().get_node("LogStack") as ScrollContainer
    var command_scroll := _view().get_node("CommandScroll") as ScrollContainer
    var commands := command_scroll.get_node("Rows") as VBoxContainer
    var log_height := (log_stack.get_node("Content") as Control).get_combined_minimum_size().y
    var command_height := 0.0
    for name in ["TurnCommands", "ActionChoices"]:
        var row := commands.get_node(name) as Control
        if row.visible:
            command_height += row.get_combined_minimum_size().y + commands.get_theme_constant("separation")
    # Start at the normal map size and give wrapped prompts and commands more
    # room as needed. Both panes still scroll when their content is taller.
    var command_share := clampf((command_height + 10) / height, 0.116851852, 0.25)
    var status_share := clampf(log_height / height, 0.15, minf(0.56, 0.79 - command_share))
    var status_top := 0.99 - status_share
    var map_bottom := status_top - command_share
    log_stack.anchor_top = status_top
    command_scroll.anchor_top = map_bottom
    command_scroll.anchor_bottom = status_top
    _scroll().anchor_bottom = map_bottom


func apply_layout(board: Vector2i, zoom: float) -> void:
    var scroll := _scroll()
    var previous_tile := base_tile * _zoom
    var reference: Rect2 = scroll.get_meta("layout_reference")
    var physical_scale := _view().get_viewport().get_stretch_transform().get_scale().x
    var density := maxf(1, DisplayServer.screen_get_scale(get_window().current_screen))
    base_tile = maxf(reference.size.x / board.x, reference.size.y / board.y) * density / physical_scale
    var tile := base_tile * zoom
    var canvas: Control = scroll.get_node("Canvas")
    canvas.custom_minimum_size = Vector2(board) * tile
    if board != _board or zoom != _zoom:
        _restore_pending = false
    elif not _restore_pending and previous_tile > 0 and (
        _page != scroll.size or not is_equal_approx(tile, previous_tile)):
        # Scroll offsets still belong to the last settled layout. Capture them
        # once, then restore against the final tile and page after layout.
        var offset := Vector2(scroll.scroll_horizontal, scroll.scroll_vertical)
        _resize_center = (offset + 0.5 * _page) / previous_tile
        _restore_pending = true
        _restore_center.call_deferred()
    _page = scroll.size
    _board = board
    _zoom = zoom
    canvas.queue_redraw()


func _restore_center() -> void:
    if not _restore_pending: return
    _restore_pending = false
    var scroll := _scroll()
    var position := _resize_center * cell_pixels(_zoom) - 0.5 * scroll.size
    scroll.scroll_horizontal = roundi(position.x)
    scroll.scroll_vertical = roundi(position.y)


func center_on(cell: Vector2i, zoom: float) -> void:
    _restore_pending = false
    var scroll := _scroll()
    var position := canvas_center_of(cell, zoom) - 0.5 * scroll.size
    scroll.scroll_horizontal = roundi(position.x)
    scroll.scroll_vertical = roundi(position.y)


func cell_pixels(zoom: float) -> float:
    return base_tile * zoom


func cell_at_canvas(point: Vector2, zoom: float) -> Vector2i:
    return Vector2i((point / cell_pixels(zoom)).floor())


func canvas_center_of(cell: Vector2i, zoom: float) -> Vector2:
    return (Vector2(cell) + Vector2(0.5, 0.5)) * cell_pixels(zoom)


func is_on_scrollbar(pointer: Vector2) -> bool:
    for child in _scroll().get_children(true):
        if child is ScrollBar and child.visible:
            var local: Vector2 = child.get_global_transform_with_canvas().affine_inverse() * pointer
            if Rect2(Vector2.ZERO, child.size).has_point(local):
                return true
    return false


func pan_by(delta: Vector2) -> void:
    _restore_pending = false
    var scroll := _scroll()
    scroll.scroll_horizontal -= int(delta.x)
    scroll.scroll_vertical -= int(delta.y)


func place_hover(local: Vector2) -> void:
    var view := _view()
    var panel: PanelContainer = view.get_node("HoverInfo")
    var offset := Vector2(view.get_theme_constant("combat_hover_offset_x", "OpenGoldMetrics"),
        view.get_theme_constant("combat_hover_offset_y", "OpenGoldMetrics"))
    panel.position = (local + offset).clamp(Vector2.ZERO, (view.size - panel.size).max(Vector2.ZERO))
