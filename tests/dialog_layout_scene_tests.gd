extends SceneTree

const CONTROL_TYPES := {
    "ContinueBattle": {"Text": "Label", "End": "Button", "Continue": "Button"},
    "EquipmentChoice": {"Item": "Label", "HandLabel": "Label", "Hand": "OptionButton", "Explanation": "Label", "Cancel": "Button", "Equip": "Button"},
    "InitiativeChoice": {"ResolveLabel": "Label", "Resolve": "OptionButton", "AllyLabel": "Label", "Ally": "OptionButton", "Text": "Label", "Keep": "Button", "Swap": "Button", "Metabolism": "Button"},
    "NickAttack": {"Text": "Label", "Label": "Label", "Choices": "OptionButton", "Cancel": "Button", "Target": "Button"},
    "OptionalEffect": {"ResolveLabel": "Label", "Resolve": "OptionButton", "Text": "Label", "Skip": "Button", "Use": "Button"},
    "RestDialog": {"KindLabel": "Label", "Kind": "OptionButton", "LengthLabel": "OptionButton", "Days": "OptionButton", "Hours": "OptionButton", "Minutes": "OptionButton", "Members": "ItemList", "Info": "RichTextLabel", "Result": "Label", "Start": "Button", "Fix": "Button", "Crown": "Button", "Heal": "Button", "Save": "Button", "Finish": "Button", "RecoveryLabel": "Label", "RecoveryChoice": "OptionButton", "Recover": "Button", "UseLabel": "Label", "UseAction": "OptionButton", "UseTarget": "OptionButton", "Use": "Button"},
    "RestSpells": {"Title": "Label", "Known": "RichTextLabel", "Choices": "ScrollContainer", "ReplaceLabel": "Label", "WithLabel": "Label", "Replace": "OptionButton", "With": "OptionButton", "Error": "Label", "Cancel": "Button", "Apply": "Button"},
    "RestTraining": {"Title": "Label", "Current": "Label", "Limit": "Label", "Choices": "ScrollContainer", "Error": "Label", "Cancel": "Button", "Apply": "Button", "Save": "Button"},
    "SaveSlots": {"Help": "Label", "Slots": "ItemList", "Name": "LineEdit", "Status": "Label", "Action": "Button", "Cancel": "Button"},
    "ScrollDialog": {"Content/Spell": "Label", "Content/Spells": "OptionButton", "Content/Note": "Label", "Content/Actions/Cast": "Button", "Content/Actions/Cast/Targets": "PopupMenu", "Content/Actions/Write": "Button", "Content/Actions/Close": "Button"},
}

func check_form_rows() -> bool:
    # Layout inspection never enters the tree, so _ready() cannot adopt
    # controls allocated by the creation scene's script initializers.
    var orphans_before := Node.get_orphan_node_ids().size()
    var creation := load("res://scenes/character_creation.tscn").instantiate() as Control
    var form: Control = creation.get_node("LargeTextForm")
    var valid: String = form.row_configuration_error()
    # The dice page stacks its rows only when every other step does.
    var ok: bool = valid.is_empty() and form.reflow_when_visible == null
    if not ok: push_error("Character creation must declare valid rows and no page of its own that always reflows: " + valid)
    var cases := [
        [[], "no form rows"],
        [["Name", " "], "row 2 is empty"],
        [["Name", "Absent"], "row 2 is missing 'Absent'"],
        [["Name FolderQuestions"], "field 'FolderQuestions' is not a Control"],
        [["Name Name"], "row 1 repeats 'Name' from row 1"],
        [["Name", "Name"], "row 2 repeats 'Name' from row 1"],
    ]
    for example in cases:
        form.rows = PackedStringArray(example[0])
        var message: String = form.row_configuration_error()
        if not message.contains(creation.scene_file_path) or not message.contains(example[1]):
            push_error("Expected '%s' and the scene path in '%s'" % [example[1], message])
            ok = false
    creation.free()
    if Node.get_orphan_node_ids().size() > orphans_before:
        push_error("Freeing an unmounted character creation scene left orphan nodes")
        ok = false
    return ok


func _initialize() -> void:
    if not check_form_rows():
        quit(1)
        return
    for group in CONTROL_TYPES:
        var scene: PackedScene = load("res://scenes/dialog_layouts/%s.tscn" % group)
        if scene == null:
            _fail("Missing dialog scene: " + group)
            return
        var layout: Control = scene.instantiate()
        for name in CONTROL_TYPES[group]:
            var control := layout.get_node_or_null(name)
            if control == null or control.get_class() != CONTROL_TYPES[group][name]:
                _fail("Missing or mistyped dialog control: %s/%s" % [group, name])
                return
        layout.free()

    for template in ["cantrip_choice", "training_checkbox", "training_replacement", "spell_choice"]:
        var scene: PackedScene = load("res://scenes/control_templates/%s.tscn" % template)
        if scene == null:
            _fail("Missing generated control template: " + template)
            return
        var control: Control = scene.instantiate()
        if control.custom_minimum_size.y <= 0 or control.focus_mode != Control.FOCUS_ALL:
            _fail("Incomplete generated control template: " + template)
            return
        control.free()

    var defeat: Window = load("res://scenes/dialog_layouts/Defeat.tscn").instantiate()
    if not defeat.get_node("Reload") is Button or not defeat.get_node("Exit") is Button:
        _fail("Defeat controls are missing")
        return
    defeat.free()

    # The dialogs below use Window APIs that need a live scene tree.
    call_deferred("_check_windows")


func _check_windows() -> void:
    var level_up: Window = load("res://scenes/level_up_dialog.tscn").instantiate()
    root.add_child(level_up)
    var positions := []
    var training_layout: AnimationPlayer = level_up.get_node("TrainingLayout")
    for variant in ["primary", "supplemental"]:
        training_layout.play(variant)
        training_layout.advance(0)
        var label: Label = level_up.get_node("AdvancementTrainingLabel")
        var choice: OptionButton = level_up.get_node("AdvancementTraining")
        if label.position.x != choice.position.x or label.position.y >= choice.position.y:
            _fail("Training label and choice are misaligned in " + variant)
            return
        positions.append(choice.position.y)
    if positions[1] <= positions[0]:
        _fail("Supplemental training did not move below the primary position")
        return
    level_up.free()

    for group in ["OptionalEffect", "RestDialog"]:
        var authored: Control = load("res://scenes/dialog_layouts/%s.tscn" % group).instantiate()
        var window := Window.new()
        window.size = Vector2i(authored.size)
        root.add_child(window)
        while authored.get_child_count() > 0:
            var child := authored.get_child(0)
            child.owner = null
            authored.remove_child(child)
            window.add_child(child)
        var layout: Node = window.get_node("Layout")
        var names := ["single", "multiple"] if group == "OptionalEffect" else ["plain", "options"]
        var heights := []
        for variant in names:
            if group == "OptionalEffect":
                layout.arrange(variant == "multiple")
            else:
                layout.play(variant)
                layout.advance(0)
            heights.append(window.size.y if group == "OptionalEffect" else window.get_node("Info").size.y)
        if (group == "OptionalEffect" and heights[1] <= heights[0]) or (group == "RestDialog" and heights[1] >= heights[0]):
            _fail("Dialog state layout did not change: " + group)
            return
        window.free()
        authored.free()

    var guide: Control = load("res://scenes/dialog_layouts/SaveSlots.tscn").instantiate()
    var expected := Rect2(guide.get_node("Slots").position, guide.get_node("Slots").size)
    guide.free()
    var native := SaveSlots.new()
    native.name = "SaveSlots"
    root.add_child(native)
    call_deferred("_check_native", native, expected)

func _check_native(native: SaveSlots, expected: Rect2) -> void:
    if native.get_node_or_null("Slots") == null:
        _fail("Native save dialog did not attach its scene controls")
        return
    var actual := Rect2(native.get_node("Slots").position, native.get_node("Slots").size)
    if actual != expected:
        _fail("Native save dialog ignored its scene rectangle")
        return
    native.free()
    # A different screen may also have a node named DiceHint. Only its
    # explicitly configured control should trigger this form's reflow.
    root.size = Vector2i(1920, 1080)
    var host := Control.new()
    var field := Label.new()
    field.name = "DiceHint"
    host.add_child(field)
    var trigger := Control.new()
    trigger.hide()
    host.add_child(trigger)
    var form := preload("res://scenes/large_text_form.gd").new()
    form.rows = PackedStringArray(["DiceHint"])
    form.reflow_when_visible = trigger
    host.add_child(form)
    root.add_child(host)
    await process_frame
    if form.handles_layout():
        _fail("Unrelated visible control triggered reflow")
        return
    trigger.show()
    for frame in 3: await process_frame
    if not field.has_meta("scrollable_form_field"):
        _fail("Showing the declared trigger did not lay out its form")
        return
    trigger.hide()
    for frame in 3: await process_frame
    if field.has_meta("scrollable_form_field"):
        _fail("Hiding the declared trigger did not restore the authored layout")
        return
    host.free()
    print("Dialog scenes passed")
    quit(0)

func _fail(message: String) -> void:
    push_error(message)
    quit(1)
