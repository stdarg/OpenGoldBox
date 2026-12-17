extends Node

# The party screen's character sheet under the original rules
# (character_sheet.tscn, issue 862). At 1920 x 1080 the sheet scrolls in its
# own area beside the roster. When the page stacks its rows for large text or
# a narrower window the whole page scrolls, so the sheet takes its full
# height there instead of scrolling a second time.
@onready var _sheet: Control = get_parent().get_node("CharacterSheet")
@onready var _form: Control = get_parent().get_node("LargeTextForm")


func _ready() -> void:
    get_tree().root.size_changed.connect(_follow_page)
    get_node("/root/DisplayLayout").text_size_changed.connect(func(_percent): _follow_page())
    _sheet.visibility_changed.connect(_follow_page)
    _follow_page.call_deferred()


func _follow_page() -> void:
    _sheet.host_scrolls = _form.handles_layout()
