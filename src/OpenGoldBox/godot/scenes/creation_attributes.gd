extends ColorRect

# The Attributes step fills only the content area of the creation page. The
# page itself supplies the frame, title, instruction, step list, Back, Next and
# credit line, so this step looks like the steps beside it. The rules supply
# both results of each step. Keep the six fields alive so a repeated click,
# keyboard focus and the scroll position survive refreshes.
signal adjust(index: int, raise_score: bool)
signal store
signal restore

const STEPPER := preload("res://scenes/control_templates/attribute_stepper.tscn")
const LEVEL := "LabelText18"
const HEADER := "AttributeColumn"
const STRONG := "AttributeColumn"
const NOTE := "LabelMuted"
const ASIDE := "LabelMutedText14"
const LEFT := HORIZONTAL_ALIGNMENT_LEFT
const CENTER := HORIZONTAL_ALIGNMENT_CENTER
const RIGHT := HORIZONTAL_ALIGNMENT_RIGHT
const HEADER_HEIGHT := 40
const ROW_HEIGHT := 72
const EFFECT_HEIGHT := 40
const DETAIL_HEIGHT := 40
# The page's own controls stay in view: they are this step's chrome.
const CHROME := ["PageTitle", "Instructions", "AttributesArea", "Status", "Back", "Next",
    "Restart", "Party", "StepList", "Footer"]

var _form: Array[Control] = []
var _covered: Array[Control] = []
var _rows: Array[HBoxContainer] = []
var _names: Array[Label] = []
var _step_costs: Array[Label] = []
var _groups: Array[Control] = []
var _active := 0
var _data: Dictionary
var _buttons := {}
var _compact := false
var _budget: HFlowContainer
var _total: HBoxContainer
var _points: HBoxContainer
var _hit_points: HBoxContainer
var _prompt: Label
var _shown_prompt := ""
var _roll_note: Label
var _score_header: HBoxContainer
var _area: Control
var _layout: Control
# Wrapped narrow labels kept at least as wide as their longest word.
var _whole_words: Array[Label] = []
# The strip pinned to the bottom of the window on the stacked page, and the
# space the budget row leaves in its own place while it is pinned.
var _pinned := MarginContainer.new()
var _pinned_lines := VBoxContainer.new()
var _pinned_effects := VBoxContainer.new()
var _budget_place := Control.new()
var _placing_strip := false
# Set by a change of focus or score: the page then scrolls the focused score
# clear of the strip once. Scrolling by the player alone never moves it back.
var _reveal_focus := false


func _label(parent: Control, value: String, style := LEVEL, align := LEFT, weight := 0.0) -> Label:
    var label := Label.new()
    label.auto_translate_mode = AUTO_TRANSLATE_MODE_DISABLED
    label.text = value
    label.theme_type_variation = style
    label.horizontal_alignment = align
    label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
    if weight > 0:
        label.size_flags_horizontal = SIZE_EXPAND_FILL
        label.size_flags_stretch_ratio = weight
        label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    parent.add_child(label)
    return label


func _palette(key: String) -> Color:
    return get_theme_color(key, "OpenGoldPalette")


# A modifier is coloured by whether it helps (benefit > 0) or hurts the
# character, and keeps its sign, so colour is never the only cue; no change
# stays plain (UI style guide, 6.2).
func _tint(label: Label, benefit: int) -> void:
    if benefit == 0:
        label.remove_theme_color_override("font_color")
    else:
        label.add_theme_color_override("font_color",
            _palette("score_positive" if benefit > 0 else "score_negative"))


# A row of a table, with the list's guide line under it. A selected row is
# drawn with the list's selection, like a chosen alignment.
func _strip(parent: Control, height: int, header := false) -> Control:
    var strip := MarginContainer.new()
    strip.mouse_filter = MOUSE_FILTER_IGNORE
    strip.custom_minimum_size.y = height
    for side in ["left", "right"]:
        strip.add_theme_constant_override("margin_" + side, 16)
    strip.set_meta("header", header)
    strip.set_meta("selected", false)
    strip.draw.connect(_draw_strip.bind(strip))
    parent.add_child(strip)
    return strip


func _draw_strip(strip: Control) -> void:
    if strip.get_meta("selected"):
        strip.draw_style_box(get_theme_stylebox("selected", "ItemList"), Rect2(Vector2.ZERO, strip.size))
    elif strip.get_index() < strip.get_parent().get_child_count() - 1:
        strip.draw_line(Vector2(0, strip.size.y - 0.5), Vector2(strip.size.x, strip.size.y - 0.5),
            get_theme_color("guide_color", "ItemList"), 1)


func _mark(strip: Control, selected: bool) -> void:
    strip.set_meta("selected", selected)
    strip.queue_redraw()


func _line(strip: Control) -> HBoxContainer:
    var line := HBoxContainer.new()
    line.theme_type_variation = "HBoxContainerGap16"
    strip.add_child(line)
    return line


func _ready() -> void:
    color = _palette("panel")
    var host := get_parent()
    _layout = host.get_node("LargeTextForm")
    _area = host.get_node("AttributesArea")
    for fields in _layout.rows:
        for path in fields.split(" ", false):
            if not path in CHROME:
                _form.append(host.get_node(path))
    _area.item_rect_changed.connect(_follow_area)
    _buttons.Back = host.get_node("Back")
    _buttons.Next = host.get_node("Next")
    _prompt = host.get_node("Status")
    _score_header = _line(_strip(%Scores, HEADER_HEIGHT, true))
    for weight in [1.5, 0.8, 0.8]:
        _label(_score_header, "", HEADER, LEFT if _score_header.get_child_count() == 0 else CENTER, weight)
    _label(_score_header, "", HEADER, CENTER)
    for index in 6:
        var row := _line(_strip(%Scores, ROW_HEIGHT))
        _rows.append(row)
        # The ability's name, over a line shown when its next step moves more
        # than one point.
        var naming := VBoxContainer.new()
        naming.add_theme_constant_override("separation", 0)
        naming.alignment = BoxContainer.ALIGNMENT_CENTER
        naming.size_flags_horizontal = SIZE_EXPAND_FILL
        naming.size_flags_stretch_ratio = 1.5
        row.add_child(naming)
        _names.append(_label(naming, "", LEVEL, LEFT, 1))
        _step_costs.append(_label(naming, "", ASIDE, LEFT, 1))
        _label(row, "", LEVEL, CENTER, 0.8)
        _label(row, "", LEVEL, CENTER, 0.8)
        var field: Control = STEPPER.instantiate()
        field.size_flags_vertical = SIZE_SHRINK_CENTER
        row.add_child(field)
        field.name = "Score" + str(index)
        field.get_node("Field/Value").theme_type_variation = LEVEL
        field.draw.connect(_draw_focus.bind(field))
        # The stepper draws its focus ring over its field and arrows.
        for part in ["Field", "Buttons"]:
            field.get_node(part).show_behind_parent = true
        field.focus_entered.connect(_select.bind(index))
        field.focus_exited.connect(field.queue_redraw)
        field.gui_input.connect(_key.bind(index))
        for up in [true, false]:
            var button := _arrow(index, up)
            button.pressed.connect(_change.bind(index, up))
    _budget = %Budget
    # Under the scores, the totals and hit points come first, then Roll
    # again; its note, on the line below, says what a reroll discards. The
    # Original rules put Roll first, then Store and Restore, then the facts
    # (present() orders the row). A narrow column wraps the row between its
    # buttons and facts, never inside one.
    _total = _fact()
    _points = _fact()
    _label(_points, "", LEVEL)
    _hit_points = _fact()
    var roll := Button.new()
    roll.name = "Roll"
    roll.size_flags_vertical = SIZE_SHRINK_CENTER
    roll.pressed.connect(func(): host.get_node("Roll").pressed.emit())
    _budget.add_child(roll)
    _buttons.Roll = roll
    for action in ["Store", "Restore"]:
        var button := Button.new()
        button.name = action
        button.size_flags_vertical = SIZE_SHRINK_CENTER
        button.pressed.connect(_store_pressed if action == "Store" else _restore_pressed)
        _budget.add_child(button)
        _buttons[action] = button
    _roll_note = _label(%ScoresColumn, "", NOTE, LEFT, 1)
    for panel in [%ScoresColumn, %EffectsPanel]:
        _keep_fitted(panel)
    %Body.minimum_size_changed.connect(_fit_area)
    $Main.minimum_size_changed.connect(_fit_area)
    resized.connect(_reflow)
    get_node("/root/DisplayLayout").text_size_changed.connect(func(_value): _reflow())
    _make_strip()
    get_viewport().gui_focus_changed.connect(func(_control): _reveal())


# The pinned strip: the budget row over the selected score's effects, on the
# page's own surface, drawn over the page with a line along its top.
func _make_strip() -> void:
    _pinned.top_level = true
    _pinned.mouse_filter = MOUSE_FILTER_STOP
    _pinned.hide()
    for side in ["top", "bottom"]:
        _pinned.add_theme_constant_override("margin_" + side, 8)
    _pinned.draw.connect(func():
        _pinned.draw_rect(Rect2(Vector2.ZERO, _pinned.size), _palette("panel"))
        _pinned.draw_line(Vector2.ZERO, Vector2(_pinned.size.x, 0), _palette("line"), 1))
    add_child(_pinned)
    _pinned_lines.theme_type_variation = "VBoxContainerGap8"
    _pinned.add_child(_pinned_lines)
    var panel := PanelContainer.new()
    panel.theme_type_variation = "CreationChoices"
    _pinned_lines.add_child(panel)
    _pinned_effects.add_theme_constant_override("separation", 0)
    panel.add_child(_pinned_effects)
    _pinned.minimum_size_changed.connect(_queue_strip)


# A fact of the budget row: its label, then its value in bold.
func _fact() -> HBoxContainer:
    var fact := HBoxContainer.new()
    fact.theme_type_variation = "HBoxContainerGap6"
    fact.size_flags_vertical = SIZE_SHRINK_CENTER
    _budget.add_child(fact)
    _label(fact, "", LEVEL)
    _label(fact, "", STRONG)
    return fact


func _store_pressed() -> void:
    store.emit()


func _restore_pressed() -> void:
    restore.emit()


# This step occupies the page's content area wherever the page puts it.
func _follow_area() -> void:
    position = _area.position
    size = _area.size
    _queue_strip()
    # On the stacked large-text page this step scrolls with the area.
    if _area.has_meta("scrollable_form_field"):
        set_meta("scrollable_form_field", true)
    else:
        remove_meta("scrollable_form_field")


# When the page stacks its rows for large text, the whole page scrolls, so the
# area takes the full height of this step instead of scrolling a second time.
func _fit_area() -> void:
    if not visible:
        return
    var needed := 0.0
    if _layout.handles_layout():
        # The scroll adds nothing to the page's minimum, so add what it holds.
        needed = $Main.get_combined_minimum_size().y + %Body.get_combined_minimum_size().y
    if not is_equal_approx(_area.custom_minimum_size.y, needed):
        _area.custom_minimum_size.y = needed


# The chosen attribute's row shows the list's selection; keyboard focus is a
# ring around the stepper itself, as on a button, so the two never look alike.
func _draw_focus(field: Control) -> void:
    if field.has_focus():
        field.draw_style_box(get_theme_stylebox("focus", "Button"), Rect2(Vector2.ZERO, field.size))


func _arrow(index: int, up: bool) -> Button:
    return _rows[index].get_child(3).get_node("Buttons/Raise" if up else "Buttons/Lower")


func _key(event: InputEvent, index: int) -> void:
    if event is InputEventKey and event.pressed and event.keycode in [KEY_UP, KEY_DOWN]:
        accept_event()
        _change(index, event.keycode == KEY_UP)


func _change(index: int, up: bool) -> void:
    if _arrow(index, up).disabled:
        return
    _rows[index].get_child(3).grab_focus()
    adjust.emit(index, up)


func _select(index: int) -> void:
    _active = index
    _rows[index].get_child(3).queue_redraw()
    _highlight()
    if _pinned.visible:
        _strip_effects()


# The chosen attribute's row and its effects are drawn as the list's selection.
func _highlight() -> void:
    for i in _rows.size():
        _mark(_rows[i].get_parent(), i == _active and _data.rolled)
    for group in _groups:
        _mark(group, group.get_meta("ability") == _active)


func _clear(parent: Control) -> void:
    for child in parent.get_children():
        parent.remove_child(child)
        child.queue_free()


# Each ability with an effect names itself once, beside its effects. A long
# list scrolls: rows never shrink to fit.
func _effects() -> void:
    _groups.clear()
    _whole_words.clear()
    _clear(%Effects)
    _effect_header(%Effects)
    var by_ability := _effects_by_ability()
    for ability in by_ability:
        _groups.append(_effect_group(%Effects, ability, by_ability[ability]))
    if by_ability.is_empty():
        _label(_line(_strip(%Effects, EFFECT_HEIGHT)), _data.no_effects, NOTE, LEFT, 1)


func _effects_by_ability() -> Dictionary:
    var by_ability := {}
    for entry in _data.effects:
        if not by_ability.has(entry[0]):
            by_ability[entry[0]] = []
        by_ability[entry[0]].append(entry)
    return by_ability


func _effect_header(parent: Control) -> void:
    var header := _line(_strip(parent, HEADER_HEIGHT, true))
    _label(header, _data.effect_header[0], HEADER, LEFT, 1.15)
    _label(header, _data.effect_header[1], HEADER, LEFT, 1.65)
    _keep_whole(_label(header, _data.effect_header[2], HEADER, RIGHT, 0.6))


func _effect_group(parent: Control, ability: int, entries: Array) -> Control:
    var group := _strip(parent, EFFECT_HEIGHT)
    group.set_meta("ability", ability)
    var line := _line(group)
    var row: Array = _data.rows[ability]
    _label(line, row[0] + " " + row[3], LEVEL, LEFT, 1.15)
    var effects := VBoxContainer.new()
    effects.add_theme_constant_override("separation", 0)
    effects.size_flags_horizontal = SIZE_EXPAND_FILL
    effects.size_flags_stretch_ratio = 2.25
    line.add_child(effects)
    for entry in entries:
        var effect := HBoxContainer.new()
        effect.theme_type_variation = "HBoxContainerGap16"
        effect.custom_minimum_size.y = EFFECT_HEIGHT
        effects.add_child(effect)
        _effect_name(effect, entry[1])
        _tint(_label(effect, entry[2], LEVEL, RIGHT, 0.6), entry[3])
    return group


# The selected score's effects, for the pinned strip; none, no table.
func _strip_effects() -> void:
    _clear(_pinned_effects)
    var entries: Array = _effects_by_ability().get(_active, [])
    _pinned_effects.get_parent().visible = not entries.is_empty()
    if not entries.is_empty():
        _effect_header(_pinned_effects)
        _effect_group(_pinned_effects, _active, entries)


func _steppers() -> Array[Control]:
    var steppers: Array[Control] = []
    for row in _rows:
        steppers.append(row.get_child(3))
    return steppers


func _reveal() -> void:
    _reveal_focus = true
    _queue_strip()


# Placed once a frame, after the page has laid itself out.
func _queue_strip() -> void:
    if not _placing_strip and is_inside_tree():
        _placing_strip = true
        get_tree().process_frame.connect(_place_strip, CONNECT_ONE_SHOT)


# On the stacked page the whole page scrolls, so a score being adjusted can be
# a window away from the budget row and its effects. While a score has focus,
# or a control in the strip does, a strip pinned to the bottom of the window
# holds both, until the page is scrolled to where they are (#824).
func _place_strip() -> void:
    _placing_strip = false
    var focus := get_viewport().gui_get_focus_owner()
    var adjusting := focus != null and (_steppers().has(focus)
        or (_pinned.visible and _pinned.is_ancestor_of(focus)))
    var pin: bool = is_visible_in_tree() and adjusting and _layout.handles_layout() and not _in_view()
    if pin != _pinned.visible:
        _pin(pin)
    if pin:
        _fit_strip(focus)


# Whether the budget row and the selected score's effects are wholly in the
# window where the page puts them.
func _in_view() -> bool:
    var window: Rect2 = get_parent().get_global_rect()
    var shown: Array[Control] = [_budget_place if _pinned.visible else _budget]
    for group in _groups:
        if group.get_meta("ability") == _active:
            shown.append(group)
    for control in shown:
        if not window.encloses(control.get_global_rect()):
            return false
    return true


# The budget row moves into the strip and back; a space of its size keeps
# the page from moving under it.
func _pin(pin: bool) -> void:
    if pin:
        _budget_place.custom_minimum_size.y = _budget.size.y
        %ScoresColumn.add_child(_budget_place)
        %ScoresColumn.move_child(_budget_place, _budget.get_index())
        _budget.reparent(_pinned_lines, false)
        _pinned_lines.move_child(_budget, 0)
        _strip_effects()
    else:
        _budget.reparent(%ScoresColumn, false)
        %ScoresColumn.move_child(_budget, _budget_place.get_index())
        %ScoresColumn.remove_child(_budget_place)
    _pinned.visible = pin


# The strip spans this step at the bottom of the window, and the page scrolls
# so the score being adjusted stays in view above it.
func _fit_strip(focus: Control) -> void:
    var window: Rect2 = get_parent().get_global_rect()
    if not is_equal_approx(_pinned.size.x, size.x):
        _pinned.size = Vector2(size.x, 0)
    var height := _pinned.get_combined_minimum_size().y
    var place := Rect2(global_position.x, window.end.y - height, size.x, height)
    if not place.is_equal_approx(_pinned.get_global_rect()):
        _pinned.size = place.size
        _pinned.global_position = place.position
        _pinned.queue_redraw()
        # Its wrapped rows settle at the new width by the next frame.
        _queue_strip()
        return
    if not _reveal_focus or not _steppers().has(focus) or not _layout._scroll.visible:
        return
    _reveal_focus = false
    var shown := focus.get_global_rect()
    if shown.end.y + 8 > place.position.y:
        _layout._scroll.value += shown.end.y + 8 - place.position.y
    elif shown.position.y < window.position.y + 8:
        _layout._scroll.value -= window.position.y + 8 - shown.position.y


# A closing parenthetical, such as "(lower is better)", is a smaller muted aside.
func _effect_name(parent: Control, value: String) -> void:
    var aside := value.rfind(" (")
    if not value.ends_with(")") or aside < 0:
        _label(parent, value, LEVEL, LEFT, 1.65)
        return
    var name := HBoxContainer.new()
    name.theme_type_variation = "HBoxContainerGap6"
    name.size_flags_horizontal = SIZE_EXPAND_FILL
    name.size_flags_stretch_ratio = 1.65
    parent.add_child(name)
    _label(name, value.left(aside), LEVEL)
    _keep_whole(_label(name, value.substr(aside + 1), ASIDE, LEFT, 1.0))


func _keep_whole(label: Label) -> void:
    # Untyped: a freed label cannot be passed as a Label.
    _whole_words = _whole_words.filter(func(kept) -> bool: return is_instance_valid(kept))
    _whole_words.append(label)
    _keep_whole_words(label)


# A narrow wrapped column is at least as wide as its longest word, so a word
# such as the French "Modificateur" or the aside "(lb)" never breaks inside.
func _keep_whole_words(label: Label) -> void:
    var font := label.get_theme_font("font")
    var font_size := label.get_theme_font_size("font_size")
    var widest := 0.0
    for word in label.text.split(" ", false):
        widest = maxf(widest, font.get_string_size(word, LEFT, -1, font_size).x)
    label.custom_minimum_size.x = ceilf(widest)


# A new wrapped label is first measured with no width, many lines tall. Its
# row of panels lays out with that height, and does not lay out again when the
# label shrinks, since the row's own size has not changed. So a panel left
# taller than its row allows asks the row to lay out again.
func _keep_fitted(panel: Control) -> void:
    panel.resized.connect(func():
        var row: BoxContainer = panel.get_parent()
        var height := panel.get_combined_minimum_size().y if row.vertical else row.size.y
        if panel.size.y > height + 0.5:
            row.queue_sort())


func _number(value: String) -> int:
    return int(value.replace("+", ""))


# How a cell of a detail table helps the character: in a comparison, against
# the current row; elsewhere a signed modifier by its sign.
func _benefit(value: String, column: int, current_row: Array, current: bool) -> int:
    if current_row.is_empty():
        return signi(_number(value)) if value.begins_with("+") or value.begins_with("-") else 0
    if current or column < 3:
        return 0
    return signi(_number(value) - _number(current_row[column]))


# A comparison table in the list's panel. The current row is bold; elsewhere a
# result better or worse than the current one is coloured as a modifier is.
func _detail(headers: Array, values: Array, note := "") -> void:
    var panel := PanelContainer.new()
    panel.theme_type_variation = "CreationChoices"
    _keep_fitted(panel)
    %Details.add_child(panel)
    var lines := VBoxContainer.new()
    lines.add_theme_constant_override("separation", 0)
    panel.add_child(lines)
    var current_row: Array = []
    for entry in values:
        if entry[0] == tr("Current"):
            current_row = entry
    var header := _line(_strip(lines, DETAIL_HEIGHT, true))
    for i in headers.size():
        _label(header, headers[i], HEADER, LEFT if i == 0 else CENTER, 1.65 if i == 0 else 1.0)
    for entry in values:
        var current: bool = entry == current_row
        var line := _line(_strip(lines, DETAIL_HEIGHT))
        for i in entry.size():
            var cell := _label(line, entry[i], STRONG if current else LEVEL,
                LEFT if i == 0 else CENTER, 1.65 if i == 0 else 1.0)
            _tint(cell, _benefit(entry[i], i, current_row, current))
    if not note.is_empty():
        _label(_line(_strip(lines, DETAIL_HEIGHT)), note, NOTE, LEFT, 1)


# The tables stack only when the player's text size makes them too wide to
# sit side by side: at the window's own scale the body text would pass 30 px.
# Smaller windows keep reference text sizes on screen, which alone must not
# stack the tables, so this measures from the unscaled reference size.
func _enlarged_text() -> bool:
    var ratios := Vector2(get_tree().root.size) / DisplayLayout.REFERENCE
    var scale_factor := maxf(1120.0 / DisplayLayout.REFERENCE.x, minf(ratios.x, ratios.y))
    var base := maxf(18.0, DisplayLayout.MIN_TEXT / scale_factor)
    return base * DisplayLayout.percent / 100.0 > 30.0


func _reflow() -> void:
    if not is_inside_tree() or _data.is_empty():
        return
    var font_size := get_theme_font_size("font_size", LEVEL)
    _compact = _enlarged_text()
    %Tables.vertical = _compact
    var field_width := maxf(190.0, font_size * 7.0)
    _score_header.get_child(3).custom_minimum_size.x = field_width
    for row in _rows:
        row.get_child(3).custom_minimum_size.x = field_width
    for label in _whole_words:
        if is_instance_valid(label):
            _keep_whole_words(label)
    _fit_area.call_deferred()


func present(data: Dictionary) -> void:
    var entering := not visible
    # The old form's fields leave focus traversal; their signal handlers stay.
    for child in _form:
        if child.visible:
            if not _covered.has(child):
                _covered.append(child)
            child.hide()
    _data = data
    _area.show()
    _follow_area()
    show()
    for i in 4:
        _score_header.get_child(i).text = data.header[i]
    for i in _rows.size():
        var row := _rows[i]
        var values: Array = data.rows[i]
        _names[i].text = values[0]
        _step_costs[i].text = values[8]
        _step_costs[i].visible = not values[8].is_empty()
        for j in [1, 2]:
            row.get_child(j).text = values[j]
        _tint(row.get_child(2), signi(_number(values[2])))
        var field: Control = row.get_child(3)
        field.get_node("Field/Value").text = values[3]
        field.focus_mode = FOCUS_ALL if data.rolled else FOCUS_NONE
        _arrow(i, true).disabled = not values[4]
        _arrow(i, false).disabled = not values[5]
        _arrow(i, true).tooltip_text = values[0] + " · " + values[6]
        _arrow(i, false).tooltip_text = values[0] + " · " + values[7]
    _effects()
    _clear(%Details)
    if not data.compare.is_empty():
        _detail(data.compare_header, data.compare, data.note)
    if not data.skills.is_empty():
        _detail(data.skill_header, data.skills)
    _buttons.Roll.text = data.roll
    _order_budget(not data.store.is_empty())
    _buttons.Store.text = data.store
    _buttons.Store.disabled = not data.can_store
    _buttons.Restore.text = data.restore
    _buttons.Restore.disabled = not data.can_restore
    for fact in [[_total, data.total_label, data.total], [_points, data.budget_label, data.remaining],
            [_hit_points, data.hp_label, data.hp]]:
        fact[0].get_child(0).text = fact[1]
        fact[0].get_child(1).text = fact[2]
    _points.get_child(2).text = data.remaining_of
    # Only the Original rules roll hit points with the scores.
    _hit_points.visible = not data.hp.is_empty()
    _roll_note.text = data.roll_note
    _roll_note.visible = not data.roll_note.is_empty()
    # The page's status line, between Back and Next, says what Next will do.
    # An error the page reports there takes precedence.
    if _prompt.text.is_empty() or _prompt.text == _shown_prompt:
        _prompt.text = data.prompt
        _shown_prompt = data.prompt
    _highlight()
    if _pinned.visible:
        _strip_effects()
    _reflow()
    _reveal()
    if entering:
        %Scroll.scroll_vertical = 0
        if data.rolled:
            _rows[0].get_child(3).grab_focus()
        else:
            _buttons.Roll.grab_focus()


# Where a roll can be stored, Roll, Store and Restore lead the budget row;
# elsewhere the facts do, then Roll.
func _order_budget(storing: bool) -> void:
    var facts: Array[Control] = [_total, _points, _hit_points]
    var actions: Array[Control] = [_buttons.Roll, _buttons.Store, _buttons.Restore]
    var order := actions + facts if storing else facts + actions
    for place in order.size():
        _budget.move_child(order[place], place)
    _buttons.Store.visible = storing
    _buttons.Restore.visible = storing


func leave() -> void:
    if _pinned.visible:
        _pin(false)
    hide()
    _area.hide()
    _area.custom_minimum_size.y = 0
    if _prompt.text == _shown_prompt:
        _prompt.text = ""
    _shown_prompt = ""
    for control in _covered:
        control.show()
    _covered.clear()
    _active = 0
