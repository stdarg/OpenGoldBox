extends Tree

const MAX_ITEMS_PER_ROW := 4
const COLUMNS_PER_ITEM := 2
const PAIR_GUTTER := 18

var _pairs := 1
var _entries: Array = []
var _order: Array[int] = []
var _pair_highlight: StyleBoxFlat


func _ready() -> void:
    columns = _pairs * COLUMNS_PER_ITEM
    _pair_highlight = get_theme_stylebox("selected").duplicate() as StyleBoxFlat
    for state in ["selected", "selected_focus", "hovered_selected", "hovered_selected_focus"]:
        add_theme_stylebox_override(state, _pair_highlight)
    item_activated.connect(_take)
    theme_changed.connect(_fit_columns, CONNECT_DEFERRED)
    resized.connect(_fit_columns, CONNECT_DEFERRED)


func show_items(entries: Array, keep_selected: bool) -> void:
    var previous := selected_index() if keep_selected else -1
    _entries = entries
    _order.clear()
    for index in entries.size():
        _order.append(index)
    _order.sort_custom(func(a: int, b: int) -> bool:
        var comparison: int = entries[a][2].naturalnocasecmp_to(entries[b][2])
        return a < b if comparison == 0 else comparison < 0)
    _fit_columns(true, previous)


func _populate(previous: int) -> void:
    clear()
    set_column_titles_visible(true)
    for column in columns:
        var is_name := column % COLUMNS_PER_ITEM == 0
        set_column_expand(column, is_name)
        set_column_clip_content(column, true)
        set_column_title_alignment(column, HORIZONTAL_ALIGNMENT_LEFT)
        set_column_title(column, tr("Item") if column % COLUMNS_PER_ITEM == 0 else tr("Value"))

    var top := create_item()
    var row: TreeItem
    for position in _order.size():
        var item_index := _order[position]
        var column := (position % _pairs) * COLUMNS_PER_ITEM
        if column == 0:
            row = create_item(top)
            for cell in columns:
                row.set_selectable(cell, false)
        row.set_selectable(column, true)
        row.set_metadata(column, item_index)
        for offset in COLUMNS_PER_ITEM:
            row.set_text(column + offset, _entries[item_index][offset])
        row.set_text_overrun_behavior(column, TextServer.OVERRUN_TRIM_ELLIPSIS)
        row.set_tooltip_text(column, _entries[item_index][0])
    if not _order.is_empty():
        select_row(maxi(0, _order.find(previous)))


func _fit_columns(repopulate := false, previous := -1) -> void:
    var font := get_theme_font("font")
    var font_size := get_theme_font_size("font_size")
    var title_font := get_theme_font("title_button_font")
    var title_size := get_theme_font_size("title_button_font_size")
    var title_name := title_font.get_string_size(tr("Item"), HORIZONTAL_ALIGNMENT_LEFT, -1, title_size).x
    var title_value := title_font.get_string_size(tr("Value"), HORIZONTAL_ALIGNMENT_LEFT, -1, title_size).x
    var value_width := title_value
    for entry in _entries:
        value_width = maxf(value_width, font.get_string_size(entry[1], HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x)

    var scrollbar_width := get_theme_stylebox("scroll", "VScrollBar").get_minimum_size().x
    var available := size.x - get_theme_stylebox("panel").get_minimum_size().x - scrollbar_width
    var gap := get_theme_constant("h_separation")
    var padding := get_theme_constant("inner_item_margin_left") + get_theme_constant("inner_item_margin_right")
    var name_min := ceili(title_name) + padding + get_theme_constant("item_margin")
    var price_min := ceili(title_value) + padding
    var min_span := name_min + price_min + gap * COLUMNS_PER_ITEM + PAIR_GUTTER
    var fitting := maxi(1, floori((available + gap + PAIR_GUTTER) / min_span))
    var pairs := clampi(_entries.size(), 1, mini(MAX_ITEMS_PER_ROW, fitting))
    if pairs != _pairs:
        if not repopulate:
            previous = selected_index()
        _pairs = pairs
        columns = _pairs * COLUMNS_PER_ITEM
        repopulate = true
    if repopulate:
        _populate(previous)
    # The expanding name cells divide the width left by the fixed price cells.
    # Reserve a gutter only between items and keep names eligible for ellipsis.
    var budget := available - gap * (columns - 1) - PAIR_GUTTER * (_pairs - 1)
    var price_max := maxi(price_min, floori(budget / _pairs) - name_min)
    var price_width := clampi(ceili(value_width) + padding, price_min, price_max)
    for pair in _pairs:
        set_column_custom_minimum_width(pair * COLUMNS_PER_ITEM, name_min)
        var gutter := PAIR_GUTTER if pair + 1 < _pairs else 0
        set_column_custom_minimum_width(pair * COLUMNS_PER_ITEM + 1, price_width + gutter)
    # The selected background covers the price and stops at the gutter.
    var extension := float(price_width)
    if not is_equal_approx(_pair_highlight.expand_margin_right, extension):
        _pair_highlight.expand_margin_right = extension


func _gui_input(event: InputEvent) -> void:
    if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
        var column := get_column_at_position(event.position)
        if column >= 0 and column % COLUMNS_PER_ITEM == 1:
            var row := get_item_at_position(event.position)
            if row and row.is_selectable(column - 1):
                grab_focus()
                set_selected(row, column - 1)
                if event.double_click:
                    _take.call_deferred()
            accept_event()
    elif event is InputEventKey and event.pressed and get_selected():
        var step := int(event.is_action_pressed("ui_right", true)) - int(event.is_action_pressed("ui_left", true))
        if step:
            @warning_ignore("integer_division")
            var position := get_selected().get_index() * _pairs + get_selected_column() / COLUMNS_PER_ITEM
            select_row(position + step)
            accept_event()


func select_row(position: int) -> void:
    if position < 0 or position >= _order.size():
        return
    @warning_ignore("integer_division")
    var row := get_root().get_child(position / _pairs)
    set_selected(row, (position % _pairs) * COLUMNS_PER_ITEM)
    scroll_to_item(row)


func select_item_index(index: int) -> void:
    select_row(_order.find(index))


func selected_index() -> int:
    var row := get_selected()
    var column := get_selected_column()
    return int(row.get_metadata(column)) if row and row.is_selectable(column) else -1


func item_count() -> int:
    return _order.size()


func _take() -> void:
    var take: Button = %Continue
    if is_visible_in_tree() and not take.disabled:
        take.pressed.emit()
