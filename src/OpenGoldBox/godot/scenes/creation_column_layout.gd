extends Node

var _authored_column_width := -1
var _authored_portrait_rows := {}


func apply_layout() -> void:
    var view := get_parent() as Control
    var choices: ItemList = view.get_node("Choices")
    var page: Control = view.get_node("PageBounds")
    if _authored_column_width < 0:
        _authored_column_width = choices.fixed_column_width
    var design: Rect2 = page.get_meta("layout_reference")
    choices.fixed_column_width = _authored_column_width + int(
        (page.size.x - design.size.x) / maxi(1, choices.max_columns))
    # Eligible Krynn clerics choose a deity alongside alignment.
    var background: OptionButton = view.get_node("Background")
    if choices.visible and background.visible:
        # Retain the normal frame without replaying its list offset.
        view.get_node("CreationLayout").stop(true)
        choices.offset_top = background.position.y + background.size.y + 12
    # The race text starts beside the race portrait, which is square and as
    # tall as the page allows, so narrower in a short window. Elsewhere the
    # text starts at the page's left margin, like the race list.
    var description: Control = view.get_node("Description")
    var portrait: Control = view.get_node("RacePortraitBounds")
    if view.get_node("RaceSelection").visible and portrait.visible:
        description.offset_left = portrait.position.x + minf(portrait.size.x, portrait.size.y) + 16
    else:
        description.offset_left = choices.offset_left
        # With no portrait and no species choices beside it (the original
        # rules), the race text is as wide as the race list.
        if view.get_node("RaceSelection").visible and description.get_meta("race_full_width", false):
            # Retain the race frame without replaying its text's right edge.
            view.get_node("CreationLayout").stop(true)
            description.anchor_right = choices.anchor_right
            description.offset_right = choices.offset_right
    # Reroll and its hint sit under the attributes table, their bottoms level
    # with the bottom of the hint under the desired classes, which is as tall
    # as its text in each language. Reroll's hint fills the space under the
    # table with its text on the bottom edge, however that text wraps.
    var target_hint: Control = view.get_node("TargetHint")
    if target_hint.visible:
        var bottom := target_hint.position.y + target_hint.size.y
        var roll: Control = view.get_node("Roll")
        roll.position.y = bottom - roll.size.y
        var last_row: Control = view.get_node("BonusScore5")
        var swap_hint: Control = view.get_node("SwapHint")
        swap_hint.position.y = last_row.position.y + last_row.size.y
        swap_hint.size.y = bottom - swap_hint.position.y
    elif view.get_node("Roll").visible:
        # Under the original rules, which roll the scores in place, Roll sits
        # under the scores with the Hit Points, age and gold it rolled beside it.
        var roll: Control = view.get_node("Roll")
        var last_score: Control = view.get_node("Score5")
        roll.position = Vector2((view.get_node("Ability5") as Control).position.x,
            last_score.position.y + last_score.size.y + 24)
        var rolled: Control = view.get_node("SwapHint")
        rolled.position = Vector2(roll.position.x + roll.size.x + 24, roll.position.y)
        rolled.size = Vector2(page.position.x + page.size.x - rolled.position.x - 20, roll.size.y)
        # Unlimited Adventures' Modify, under Roll again.
        var modify: Control = view.get_node("ModifyRoll")
        if modify.visible:
            modify.size = roll.size
            modify.position = Vector2(roll.position.x, roll.position.y + roll.size.y + 10)
    var identity: Label = view.get_node("PortraitIdentity")
    if (view.get_node("PortraitPreview") as Control).visible and (identity.visible
            or (view.get_node("OriginalParts") as Control).visible):
        _place_portrait_rows(view, identity)


# The portrait page: the filters follow the title on its row when they fit
# before the preview at the top right, and otherwise take the line after the
# instruction, their lists narrowed to fit. The character's identity takes the
# next line, wrapping before the preview, and the contact sheet or the
# original's head and body start below it.
func _place_portrait_rows(view: Control, identity: Label) -> void:
    var lists := ["PortraitGender", "PortraitClass", "PortraitRace"]
    var label: Control = view.get_node("PortraitFilters")
    if _authored_portrait_rows.is_empty():
        _authored_portrait_rows["list_width"] = (view.get_node(lists[0]) as Control).size.x
        _authored_portrait_rows["row"] = label.size.y + 10
    var gap := 8.0
    var row: float = _authored_portrait_rows["row"]
    var title: Label = view.get_node("PageTitle")
    var title_end := title.position.x + title.get_theme_font("font").get_string_size(title.text,
        HORIZONTAL_ALIGNMENT_LEFT, -1, title.get_theme_font_size("font_size")).x
    var instructions: Label = view.get_node("Instructions")
    var below_instructions := instructions.position.y + _text_height(instructions) + 12
    var right: float = (view.get_node("PortraitPreview") as Control).position.x - 16
    var list_width: float = _authored_portrait_rows["list_width"]
    var filters_width := label.size.x + gap + 3 * list_width + 2 * gap
    var x := title_end + 32
    var y := title.position.y
    var next_line := below_instructions
    if label.visible and x + filters_width > right:
        x = title.position.x
        y = below_instructions
        next_line = y + row
        list_width = minf(list_width, (right - x - label.size.x - 3 * gap) / 3)
    label.position = Vector2(x, y)
    x += label.size.x + gap
    for name in lists:
        var list: Control = view.get_node(name)
        list.position = Vector2(x, y)
        list.size.x = list_width
        x += list_width + gap
    # The original D&D games name the character in the step list instead.
    var below_identity := next_line
    if identity.visible:
        identity.position.y = next_line
        identity.size.y = _text_height(identity)
        below_identity = identity.position.y + identity.size.y + 12
    (view.get_node("PortraitScroll") as Control).offset_top = below_identity
    (view.get_node("OriginalParts") as Control).position.y = below_identity


# Measured from the font: a label re-wraps only on its next frame.
func _text_height(label: Label) -> float:
    return label.get_theme_font("font").get_multiline_string_size(label.text,
        HORIZONTAL_ALIGNMENT_LEFT, label.size.x, label.get_theme_font_size("font_size")).y
