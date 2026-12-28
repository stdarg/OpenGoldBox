extends ItemList

# ItemList owns selection, focus, scrolling, and accessible item names. Draw
# columns over its rows so prices and equipment status stay aligned.
const GAP := 18.0
var _rows: Array = []
var _item_colors := PackedColorArray()
var _cells: Array = []
var _widths := PackedFloat32Array()
var _shopping := false
var _spacer := PlaceholderTexture2D.new()


func _ready() -> void:
    _spacer.size = Vector2.ONE
    resized.connect(_fit)
    theme_changed.connect(_fit, CONNECT_DEFERRED)
    get_v_scroll_bar().value_changed.connect(func(_value): queue_redraw())


func present(rows: Array, shopping: bool, item_colors := PackedColorArray()) -> void:
    _rows = rows
    _item_colors = item_colors
    _shopping = shopping
    for index in item_count:
        set_item_icon(index, _spacer)
        set_item_custom_fg_color(index, Color.TRANSPARENT)
    _fit()


func _fit() -> void:
    var style := get_theme_stylebox("panel")
    var inset := style.get_margin(SIDE_LEFT) + style.get_margin(SIDE_RIGHT)
    var columns := 3 if _shopping else 2
    var available := maxf(1.0, size.x - inset - 12.0 - GAP * (columns - 1)
        - get_v_scroll_bar().get_combined_minimum_size().x)
    _widths = PackedFloat32Array([available * 0.58, available * 0.18, available * 0.24]
        if _shopping else [available * 0.72, available * 0.28])
    var font := get_theme_font("font")
    var font_size := get_theme_font_size("font_size")
    var tallest := font.get_height(font_size)
    _cells.clear()
    for row: PackedStringArray in _rows:
        var cells: Array[TextParagraph] = []
        for column in columns:
            var paragraph := TextParagraph.new()
            paragraph.width = _widths[column]
            paragraph.break_flags = TextServer.BREAK_MANDATORY | TextServer.BREAK_WORD_BOUND \
                | TextServer.BREAK_ADAPTIVE
            var source := column if _shopping else column * 2
            paragraph.add_string(row[source], font, font_size)
            tallest = maxf(tallest, paragraph.get_size().y)
            cells.append(paragraph)
        _cells.append(cells)
    fixed_icon_size = Vector2i(1, ceili(tallest))
    queue_redraw()


func _draw() -> void:
    var scroll := get_v_scroll_bar().value
    for index in mini(_cells.size(), item_count):
        var area := get_item_rect(index)
        var y := area.position.y - scroll
        if y + area.size.y <= 0 or y >= size.y:
            continue
        var point := Vector2(area.position.x + 6.0, y)
        var color := get_theme_color("font_selected_color" if is_selected(index) else "font_color")
        for column in _cells[index].size():
            var paragraph: TextParagraph = _cells[index][column]
            var text_color := color
            if column == 0 and index < _item_colors.size() and _item_colors[index].a > 0.0:
                text_color = _item_colors[index]
            paragraph.draw(get_canvas_item(),
                point + Vector2(0, maxf(0.0, (area.size.y - paragraph.get_size().y) / 2)), text_color)
            point.x += _widths[column] + GAP
