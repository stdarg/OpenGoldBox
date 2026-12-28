extends SceneTree

var originals := {}

func restore_files() -> void:
    for path in originals.keys():
        if originals[path] == null:
            if FileAccess.file_exists(path) and DirAccess.remove_absolute(path) != OK:
                push_error("Could not remove test save: " + path)
                quit(1)
                return
        else:
            var file := FileAccess.open(path, FileAccess.WRITE)
            if not file or not file.store_buffer(originals[path]):
                push_error("Could not restore test save: " + path)
                quit(1)
                return
            file.close()
        originals.erase(path)

func require(ok: bool, message: String) -> void:
    if not ok:
        restore_files()
        push_error(message)
        quit(1)
        assert(ok, message)

func load_fixture_slot(label: String) -> void:
    var open: Button = current_scene.get_node("PartyPanel/Load")
    if open.disabled:
        require(false, "Load button disabled for " + label)
        return
    open.pressed.emit()
    await open_slot(label)

func open_slot(label: String) -> void:
    var error := await select_save_slot(label)
    require(error.is_empty(), error)

func select_save_slot(label: String) -> String:
    var dialog: Window = current_scene.get_node("SaveSlots")
    var slots: ItemList = dialog.get_node("Slots")
    var status: Label = dialog.get_node("Status")
    for index in range(slots.item_count):
        if slots.get_item_text(index) != label:
            continue
        slots.select(index)
        slots.item_selected.emit(index)
        var action: Button = dialog.get_node("Action")
        for step in range(2):
            if action.disabled:
                return "Load action disabled for %s: %s" % [label, status.text]
            action.pressed.emit()
        # The press itself loads the save and closes the dialog, however long
        # that takes, so a few frames are enough.
        var give_up := Engine.get_process_frames() + 300
        while dialog.visible and Engine.get_process_frames() < give_up:
            await process_frame
        if dialog.visible:
            return "Loading %s timed out: %s" % [label, status.text]
        # The roster places its advancement buttons in _process after the dialog closes.
        await create_timer(0.0).timeout
        return ""
    return "Missing save slot %s: %s" % [label, status.text]

func make_roster_leader() -> void:
    var menu: MenuButton = current_scene.get_node("PartyPanel/MemberMenu")
    menu.show_popup()
    var popup := menu.get_popup()
    for index in popup.item_count:
        if popup.get_item_text(index) == TranslationServer.translate("Make leader"):
            require(not popup.is_item_disabled(index), "The highlighted member can become leader")
            popup.id_pressed.emit(popup.get_item_id(index))
            popup.hide()
            await process_frame
            return
    require(false, "The Member menu offers Make leader")
