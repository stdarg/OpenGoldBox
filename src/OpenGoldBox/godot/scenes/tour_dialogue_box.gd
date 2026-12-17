extends MarginContainer

# The exploration screen's dialogue box: the speaker and text, a typed answer,
# then the list of choices and the buttons. Each kind of prompt arranges them
# as MODES says:
#
# - choices_beside_buttons: a menu's list runs down beside Continue, so a few
#   options show without scrolling; otherwise the buttons sit on a row below.
# - text_height: the text's height when a list is shown and fills the rest of
#   the box; 0 when the text fills the box itself.
const MODES := {
    "normal": {"choices_beside_buttons": false, "text_height": 0},
    "answer": {"choices_beside_buttons": false, "text_height": 0},
    "multiple": {"choices_beside_buttons": true, "text_height": 1},
    "shopping": {"choices_beside_buttons": false, "text_height": 36},
}

# The box's height while exploring, and in a shop or at a treasure pile, whose
# list of goods needs more room.
@export var height := 232.0
@export var shop_height := 312.0


# The bar that parts a shop's or a treasure pile's news from the header.
const NEWS_DIVIDER := "  |  "

# The news shown in the text's place in a shop or at a treasure pile.
var _news := ""
var _text_height := 0.0
var _reading := false
var _shopping := false
var _choice_menu := false


func _ready() -> void:
    (get_node("%Heading") as Control).resized.connect(_place_news)
    theme_changed.connect(_fit_text)
    (get_node("%Dialogue") as Control).resized.connect(_fit_height, CONNECT_DEFERRED)
    get_parent().resized.connect(_fit_height, CONNECT_DEFERRED)
    _fit_text()


func show_mode(mode: String) -> void:
    if mode != "shopping":
        _news = ""
        (get_node("%Heading") as BoxContainer).vertical = true
    var rules: Dictionary = MODES[mode]
    _choice_menu = rules["choices_beside_buttons"]
    var text_fills: bool = rules["text_height"] == 0
    var fill := Control.SIZE_EXPAND_FILL
    for name in ["Heading", "Dialogue"]:
        (get_node("%" + name) as Control).size_flags_vertical = (
            fill if text_fills else Control.SIZE_FILL)
    for name in ["DialogueBottom", "Choices"]:
        (get_node("%" + name) as Control).size_flags_vertical = (
            Control.SIZE_FILL if text_fills else fill)
    _text_height = rules["text_height"]
    _fit_text()
    (get_node("%DialogueBottom") as BoxContainer).vertical = not _choice_menu


func _fit_text() -> void:
    var dialogue: RichTextLabel = get_node("%Dialogue")
    var font := dialogue.get_theme_font("normal_font")
    var line_height := font.get_height(dialogue.get_theme_font_size("normal_font_size"))
    dialogue.custom_minimum_size.y = maxf(_text_height, ceilf(line_height) + 4)
    _fit_height.call_deferred()


func fit_shop(shopping: bool) -> void:
    _shopping = shopping
    _fit_height()


func read_passage(reading: bool) -> void:
    _reading = reading
    (get_node("%Dialogue") as RichTextLabel).focus_mode = FOCUS_ALL if reading else FOCUS_NONE
    _fit_height.call_deferred()


func _fit_height() -> void:
    var choices: ItemList = get_node("%Choices")
    if _choice_menu and choices.item_count > 0:
        choices.force_update_list_size()
        var first := choices.get_item_rect(0)
        var last := choices.get_item_rect(mini(choices.item_count, 3) - 1)
        var panel := choices.get_theme_stylebox("panel")
        choices.custom_minimum_size.y = ceilf(last.end.y - first.position.y + panel.get_minimum_size().y) + 1
    else:
        choices.custom_minimum_size.y = 0
    var preferred := shop_height if _shopping else height
    if _reading and not _shopping:
        var dialogue: RichTextLabel = get_node("%Dialogue")
        var rows: Control = $DialogueRows
        var surrounding := rows.get_combined_minimum_size().y - dialogue.get_combined_minimum_size().y
        surrounding += get_theme_constant("margin_top") + get_theme_constant("margin_bottom")
        var text_height := dialogue.get_content_height() + 2
        if _choice_menu:
            var line := dialogue.get_theme_font("normal_font").get_height(dialogue.get_theme_font_size("normal_font_size"))
            text_height = minf(text_height, ceilf(line * 3) + 6)
            dialogue.custom_minimum_size.y = text_height
        var passage := surrounding + text_height
        # Leave room for the scene and the party even when the passage scrolls.
        preferred = maxf(preferred, minf(passage, get_viewport_rect().size.y * 0.55))
    custom_minimum_size.y = ceilf(preferred)


# A shop's or a treasure pile's news follows the header on its line, after a
# muted bar, when it fits there; otherwise it takes its own line under the
# header. A new window width can move it either way.
func show_news(news: String) -> void:
    _news = news
    _place_news()


func _place_news() -> void:
    if _news.is_empty():
        return
    var heading: BoxContainer = get_node("%Heading")
    var header: Label = get_node("%Speaker")
    var text: RichTextLabel = get_node("%Dialogue")
    var font := text.get_theme_font("normal_font")
    var font_size := text.get_theme_font_size("normal_font_size")
    var room := heading.size.x - header.get_minimum_size().x - heading.get_theme_constant("separation")
    var beside := font.get_string_size(NEWS_DIVIDER + _news, HORIZONTAL_ALIGNMENT_LEFT, -1,
        font_size).x <= room
    heading.vertical = not beside
    # Emptied first: set_text ignores the text the label already holds.
    text.text = ""
    if beside:
        text.push_color(text.get_theme_color("font_color", "LabelMuted"))
        text.add_text(NEWS_DIVIDER)
        text.pop()
    text.add_text(_news)
