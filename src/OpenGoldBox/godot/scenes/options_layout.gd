extends Panel

signal section_selected(index: int)

const MARGIN := 20.0
const GAP := 12.0
const TAB_GAP := 4.0
const TAB_PADDING := Vector2(8, 6)
const TAB_RADIUS := 6
const AUDIO := 2
const DISPLAY := 3
const FIRST_GAME := 4

var _game_tabs := {}
var _selected_section := 0


func _ready() -> void:
    resized.connect(_layout)
    visibility_changed.connect(_layout)
    theme_changed.connect(_layout, CONNECT_DEFERRED)
    for control in [$Header, $Close, $Gameplay/Defaults, $Gameplay/Note]:
        control.minimum_size_changed.connect(_layout, CONNECT_DEFERRED)
    $Gameplay/Defaults.visibility_changed.connect(_layout)
    $Tabs/Row/GameplayTab.pressed.connect(section_selected.emit.bind(0))
    $Tabs/Row/InterfaceTab.pressed.connect(section_selected.emit.bind(1))
    $Tabs/Row/GameplayTab.set_meta("section", 0)
    $Tabs/Row/InterfaceTab.set_meta("section", 1)
    _prepare_tab($Tabs/Row/GameplayTab)
    _prepare_tab($Tabs/Row/InterfaceTab)
    _configure_exploration_dialogue_options()


func _configure_exploration_dialogue_options() -> void:
    var choices := $Gameplay/Scroll/Page/Choices
    var rolls: CheckBox = choices.get_node("ShowExplorationRolls")
    rolls.set_pressed_no_signal(GameLifecycle.show_exploration_rolls())
    rolls.toggled.connect(func(enabled: bool) -> void:
        if GameLifecycle.save_show_exploration_rolls(enabled):
            get_tree().call_group("exploration_dialogue", "refresh_display_settings")
        else:
            rolls.set_pressed_no_signal(GameLifecycle.show_exploration_rolls()))
    var controls := ["ExplorationOrdinaryColor", "ExplorationOriginalColor", "ExplorationRollColor"]
    for kind in controls.size():
        var button := choices.get_node(controls[kind]) as ColorPickerButton
        button.edit_alpha = false
        button.color = GameLifecycle.exploration_text_color(kind)
        # A picker is built when it is first opened. Asking for it here would build
        # three of them for every screen that has these options.
        button.picker_created.connect(_prepare_picker.bind(button))
        button.color_changed.connect(func(color: Color) -> void:
            if GameLifecycle.save_exploration_text_color(kind, color):
                get_tree().call_group("exploration_dialogue", "refresh_display_settings")
            else:
                button.color = GameLifecycle.exploration_text_color(kind))


func _prepare_picker(button: ColorPickerButton) -> void:
    var picker := button.get_picker()
    picker.color_mode = ColorPicker.MODE_RGB
    for hex in ["ffffff", "ffe45c", "59adff", "8fe3a4", "ffc2a6", "e4bcff"]:
        picker.add_preset(Color.html(hex))


func configure_game_tabs(games: Dictionary) -> void:
    _game_tabs = games
    refresh_available_tabs()


func refresh_available_tabs() -> void:
    for child in $Tabs/Row.get_children().slice(2):
        $Tabs/Row.remove_child(child)
        child.queue_free()
    if $Audio/Page.get_child_count() > 0:
        _add_tab("Audio", tr("Audio"), AUDIO)
    if $Display/Page.get_child_count() > 0:
        _add_tab("Display", tr("Display"), DISPLAY)
    var folders := _game_tabs.keys()
    folders.sort_custom(func(a: String, b: String) -> bool:
        return _sort_title(_game_tabs[a]["title"]) < _sort_title(_game_tabs[b]["title"]))
    for folder: String in folders:
        var info: Dictionary = _game_tabs[folder]
        if info["rows"] > 0:
            _add_tab(folder, info["title"], info["section"])
    _layout()


func _sort_title(title: String) -> String:
    return title.to_lower().trim_prefix("the ")


func _add_tab(id: String, title: String, section: int) -> void:
    var tab := Button.new()
    tab.name = id + "Tab"
    tab.text = title
    tab.toggle_mode = true
    tab.set_meta("section", section)
    tab.pressed.connect(section_selected.emit.bind(section))
    $Tabs/Row.add_child(tab)
    _prepare_tab(tab)


func _prepare_tab(tab: Button) -> void:
    tab.clip_text = true
    for color in ["font_color", "font_hover_color", "font_pressed_color", "font_focus_color",
            "font_hover_pressed_color"]:
        tab.add_theme_color_override(color, Color.TRANSPARENT)
    for state in ["normal", "hover", "pressed", "hover_pressed", "focus"]:
        var style := tab.get_theme_stylebox(state).duplicate() as StyleBoxFlat
        style.corner_radius_top_left = TAB_RADIUS
        style.corner_radius_top_right = TAB_RADIUS
        style.corner_radius_bottom_left = 0
        style.corner_radius_bottom_right = 0
        if state in ["pressed", "hover_pressed"]:
            var surface := get_theme_stylebox("panel", "DialogSurface") as StyleBoxFlat
            style.bg_color = surface.bg_color
            style.border_width_bottom = 0
            style.border_color = get_theme_color("creation_panel_border", "OpenGoldPalette")
        tab.add_theme_stylebox_override(state, style)
    var caption := Label.new()
    caption.name = "Caption"
    caption.text = tab.text
    caption.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    caption.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    caption.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
    caption.mouse_filter = MOUSE_FILTER_IGNORE
    tab.add_child(caption)
    caption.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
    caption.offset_left = TAB_PADDING.x
    caption.offset_right = -TAB_PADDING.x


func select_section(section: int) -> void:
    _selected_section = section
    $Gameplay.visible = section == 0 or section >= FIRST_GAME
    $Interface.visible = section == 1
    $Audio.visible = section == AUDIO
    $Display.visible = section == DISPLAY
    for tab: Button in $Tabs/Row.get_children():
        tab.set_pressed_no_signal(tab.get_meta("section") == section)
    $Gameplay/Scroll.scroll_vertical = 0
    _layout()


func focus_gameplay() -> void:
    focus_section(0)


func focus_section(section: int) -> void:
    for tab: Button in $Tabs/Row.get_children():
        if tab.get_meta("section") == section:
            tab.grab_focus()
            return


func _layout() -> void:
    if not is_inside_tree() or not is_visible_in_tree():
        return
    $Header.reset_size()
    $Header.position = Vector2(MARGIN, MARGIN)
    var tabs_top: float = $Header.position.y + $Header.size.y + GAP
    $Tabs.position = Vector2(MARGIN, tabs_top)
    $Tabs.size = _layout_tabs(size.x - 2.0 * MARGIN)
    queue_redraw()
    var body_top: float = tabs_top + $Tabs.size.y + GAP

    var back: Button = $Close
    back.size = back.get_combined_minimum_size().max(Vector2(180, 44))
    back.position = size - Vector2(MARGIN, MARGIN) - back.size
    for page in [$Interface, $Audio, $Display]:
        page.offset_top = body_top
        page.offset_bottom = back.position.y - size.y - GAP

    var defaults: Button = $Gameplay/Defaults
    defaults.size = defaults.get_combined_minimum_size().max(Vector2(200, 44))
    defaults.position = Vector2(back.position.x - GAP - defaults.size.x, size.y - MARGIN - defaults.size.y)
    var note: Label = $Gameplay/Note
    var left_button := defaults.position if defaults.visible else back.position
    note.size.x = maxf(1, left_button.x - GAP - MARGIN)
    note.size.y = note.get_combined_minimum_size().y
    note.position = Vector2(MARGIN, size.y - MARGIN - note.size.y)
    var footer_top := minf(left_button.y, back.position.y)
    if note.visible:
        footer_top = minf(footer_top, note.position.y)
    $Gameplay/Scroll.offset_top = body_top
    $Gameplay/Scroll.offset_bottom = footer_top - size.y - GAP


func _layout_tabs(width: float) -> Vector2:
    var tabs := $Tabs/Row.get_children()
    var split := (tabs.size() + 1) / 2
    var rows := [tabs.slice(0, split), tabs.slice(split)]
    var font_size := ($Tabs/Row/GameplayTab as Button).get_theme_font_size("font_size")
    var height_limit := maxf(44, size.y / 6)
    var row_height := _measure_tab_rows(rows, width, font_size)
    while row_height > height_limit and font_size > 12:
        font_size -= 1
        row_height = _measure_tab_rows(rows, width, font_size)
    var active_row := 0
    for row in 2:
        for tab: Button in rows[row]:
            if tab.get_meta("section") == _selected_section:
                active_row = row
            (tab.get_node("Caption") as Label).add_theme_font_size_override("font_size", font_size)
    for row in 2:
        var count: int = rows[row].size()
        var tab_width := (width - TAB_GAP * (count - 1)) / count
        for index in count:
            var tab: Button = rows[row][index]
            tab.position = Vector2(index * (tab_width + TAB_GAP), (row_height + TAB_GAP) if row == active_row else 0)
            tab.size = Vector2(tab_width, row_height)
    return Vector2(width, row_height * 2.0 + TAB_GAP)


func _measure_tab_rows(rows: Array, width: float, font_size: int) -> float:
    var height := 44.0
    for row: Array in rows:
        var count := row.size()
        var tab_width := (width - TAB_GAP * (count - 1)) / count
        for tab: Button in row:
            var caption := tab.get_node("Caption") as Label
            var paragraph := TextParagraph.new()
            paragraph.width = maxf(1, tab_width - TAB_PADDING.x * 2)
            paragraph.break_flags = TextServer.BREAK_MANDATORY | TextServer.BREAK_WORD_BOUND \
                | TextServer.BREAK_ADAPTIVE
            paragraph.add_string(caption.tr(caption.text), caption.get_theme_font("font"), font_size)
            height = maxf(height, ceilf(paragraph.get_size().y + TAB_PADDING.y * 2))
    return height


func _draw() -> void:
    var baseline: float = $Tabs.position.y + $Tabs.size.y
    var color := get_theme_color("creation_panel_border", "OpenGoldPalette")
    for tab: Button in $Tabs/Row.get_children():
        if tab.get_meta("section") == _selected_section:
            var left: float = $Tabs.position.x + tab.position.x
            draw_line(Vector2(MARGIN, baseline), Vector2(left, baseline), color)
            draw_line(Vector2(left + tab.size.x, baseline), Vector2(size.x - MARGIN, baseline), color)
            return
