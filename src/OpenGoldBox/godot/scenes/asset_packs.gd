extends Panel

signal closed(changed: bool)

const Library := preload("res://scenes/asset_library.gd")
const Pack := preload("res://scenes/asset_pack.gd")
var library := Library.new()
var catalog := {}
var selected := {}
enum Filter { ALL, ENABLED, DISABLED, AVAILABLE }

var _filter := Filter.ALL
var overlaps := []
var page := 0
var _legacy := ""
var _active := ""
var _changed := false
var _locked := false
var _refreshing := false
var _catalog_url := Library.CATALOG
var _pending_remove := ""
var _cache := {}
var _selected_row: PackRow
# The installation in progress belongs to the application (asset_jobs.gd), so
# it carries on when this screen closes.
@onready var jobs := get_node("/root/ApplicationLifecycle/AssetPackJobs")


class PackRow extends Button:
    var manager: Panel
    var path: String
    var card: PanelContainer

    func mark_selected(selected: bool) -> void:
        set_pressed_no_signal(selected)
        card.theme_type_variation = &"SelectedAssetPackCard" if selected else &"AssetPackCard"

    func _get_drag_data(_position: Vector2) -> Variant:
        if path.is_empty() or disabled or not manager.can_reorder():
            return null
        var preview := Label.new()
        preview.text = text.get_slice("\n", 0)
        preview.theme_type_variation = &"LabelText16"
        set_drag_preview(preview)
        return {"manager": manager, "pack": path}

    func _can_drop_data(position: Vector2, data: Variant) -> bool:
        return not path.is_empty() and not disabled and manager.can_reorder() and data is Dictionary \
            and data.get("manager") == manager \
            and manager.drop_delta(data["pack"], path, position.y >= size.y * 0.5) != 0

    func _drop_data(position: Vector2, data: Variant) -> void:
        var source: String = data["pack"]
        manager.change_order(source, manager.drop_delta(source, path, position.y >= size.y * 0.5))


func _ready() -> void:
    set_process(false)
    %Back.pressed.connect(back)
    for name in [tr("All"), tr("Enabled"), tr("Disabled"), tr("Available")]:
        %PackStatus.add_item(name)
    %PackStatus.item_selected.connect(_set_filter)
    %RefreshTimer.timeout.connect(refresh)
    %Local.pressed.connect(func(): %File.popup_centered_ratio(0.8))
    %File.dir_selected.connect(add_folder)
    %File.file_selected.connect(_install_zip)
    %Game.item_selected.connect(_game)
    %Up.pressed.connect(change.bind(-1))
    %Down.pressed.connect(change.bind(1))
    %Confirm.confirmed.connect(_uninstall)
    %Confirm.canceled.connect(func(): _pending_remove = "")
    %Previous.pressed.connect(_step.bind(-1))
    %Next.pressed.connect(_step.bind(1))
    %Request.request_completed.connect(_completed)
    %Cancel.pressed.connect(jobs.cancel)
    jobs.ended.connect(_job_ended)
    resized.connect(_layout)
    theme_changed.connect(_layout, CONNECT_DEFERRED)


func _layout() -> void:
    if is_visible_in_tree():
        %Body.vertical = get_theme_default_font_size() >= 32
        %Pictures.custom_minimum_size.y = 250 if %Body.vertical else 340


func summary(root: String, game: String, legacy: String) -> String:
    var state := Library.profile(root, game, legacy)
    var text := tr("%d enabled · %d disabled") % [state.get("enabled", []).size(), state.get("disabled", []).size()]
    return text + " · " + tr("Installing…") if jobs.job else text


func open_packs(root: String, legacy: String, games: Dictionary, active: String) -> void:
    _legacy = legacy
    _active = active
    _changed = false
    _filter = Filter.ALL
    %PackStatus.select(_filter)
    library.root = root
    DirAccess.make_dir_recursive_absolute(root)
    catalog = Library.verify(Pack.read_dict(root.path_join("catalog.json"), Library.MAX_CATALOG),
        jobs.public_key)
    %Game.clear()
    for game in games:
        %Game.add_item(games[game])
        %Game.set_item_metadata(%Game.item_count - 1, game)
    show()
    _layout()
    _game(maxi(0, games.keys().find(active)))
    _report()
    %PackStatus.grab_focus()
    %RefreshTimer.start()
    refresh()


func _game(i: int) -> void:
    %Game.select(i)
    _locked = not library.select(library.root, %Game.get_item_metadata(i), _legacy)
    if _locked:
        %Status.text = tr("Cannot read the saved load order.")
    elif OS.get_environment("OPENGOLD_NEW_ART_DIR"):
        %Status.text = tr("OPENGOLD_NEW_ART_DIR overrides these choices.")
    else:
        %Status.text = ""
    _rows("", false)


func _set_filter(index: int) -> void:
    _filter = index as Filter
    %PackStatus.select(index)
    _rows(_selection_key(selected), false)


func _clear(box: Container) -> void:
    for child in box.get_children():
        box.remove_child(child)
        child.queue_free()


func _selection_key(info: Dictionary) -> String:
    return info.get("id", info.get("folder", ""))


func _entries() -> Array[Dictionary]:
    var published := {}
    for entry in catalog.get("packs", []):
        if library.game in entry.games:
            published[entry.id] = entry

    var entries: Array[Dictionary] = []
    var paths: Array = []
    match _filter:
        Filter.ALL:
            paths = library.enabled + library.disabled
        Filter.ENABLED:
            paths = library.enabled
        Filter.DISABLED:
            paths = library.disabled
    for path in paths:
        var info: Dictionary = library.packs[path].duplicate()
        var entry: Dictionary = published.get(info.get("id", ""), {})
        if entry and info.get("version") != entry.version:
            info["update"] = entry
        if Library.owned(library.root, path) and path.get_file().begins_with("github-"):
            info["download_bytes"] = Pack.download_size(info)
            if not info.download_bytes and entry and info.get("version") == entry.version:
                info.download_bytes = int(entry.bytes)
        else:
            info["download_bytes"] = 0
        entries.append(info)
    if _filter == Filter.ALL or _filter == Filter.AVAILABLE:
        for entry in published.values():
            if library.find_id(entry.id).is_empty():
                entries.append(entry)
    if _filter != Filter.ENABLED:
        entries.sort_custom(func(left: Dictionary, right: Dictionary) -> bool:
            var comparison := str(left.name).naturalnocasecmp_to(str(right.name))
            return comparison < 0 if comparison else _selection_key(left) < _selection_key(right))
    return entries


func _rows(keep := "", preserve_scroll := true) -> void:
    var scroll: int = %Scroll.scroll_vertical if preserve_scroll else 0
    var detail_scroll: int = %DetailsScroll.scroll_vertical if preserve_scroll else 0
    _clear(%Rows)
    _selected_row = null
    selected = {}

    var entries := _entries()
    for info in entries:
        _row(info, _selection_key(info) == keep)
    if entries.is_empty():
        var empty := Label.new()
        empty.text = tr("No packs match this status.")
        empty.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
        %Rows.add_child(empty)
    if _selected_row:
        _selected_row.mark_selected(true)
    %Hint.visible = _filter == Filter.ENABLED
    %Hint.text = tr("Drag enabled packs to reorder them. When packs replace the same asset, the higher pack takes precedence.") if %Hint.visible else ""
    %OrderActions.visible = %Hint.visible
    _details()
    %Scroll.set_deferred("scroll_vertical", scroll)
    %DetailsScroll.set_deferred("scroll_vertical", detail_scroll if _selection_key(selected) == keep else 0)
    _busy()


func _row(info: Dictionary, choose: bool) -> void:
    var card := PanelContainer.new()
    card.theme_type_variation = &"AssetPackCard"
    %Rows.add_child(card)
    var content := HBoxContainer.new()
    content.name = "Content"
    content.add_theme_constant_override("separation", 12)
    card.add_child(content)

    var row := PackRow.new()
    row.card = card
    row.name = "Select"
    row.manager = self
    row.path = info.get("folder", "") if _filter == Filter.ENABLED else ""
    row.size_flags_horizontal = SIZE_EXPAND_FILL
    content.add_child(row)
    row.custom_minimum_size.y = 96
    row.alignment = HORIZONTAL_ALIGNMENT_LEFT
    row.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    row.toggle_mode = true
    row.flat = true
    row.expand_icon = true
    row.add_theme_constant_override("icon_max_width", 88)
    var title := str(info.name)
    var note := tr("Available")
    var actions := VBoxContainer.new()
    actions.name = "Actions"
    actions.custom_minimum_size.x = 136
    actions.size_flags_vertical = SIZE_SHRINK_BEGIN
    actions.add_theme_constant_override("separation", 8)
    content.add_child(actions)
    if info.has("folder"):
        var path: String = info.folder
        var priority := library.enabled.find(path)
        var enabled := priority >= 0
        if _filter == Filter.ENABLED:
            title = "≡  %d   %s" % [priority + 1, title]
        note = tr("Enabled") if enabled else tr("Disabled")
        if info.get("missing", false):
            note += " · " + tr("Folder missing or incompatible")
        elif info.groups:
            var samples: Array = info.previews if info.get("previews") is Array else []
            var key: String = samples[0] if samples and info.groups.has(samples[0]) else info.groups.keys()[0]
            row.icon = _picture(path, key)
        var owned := Library.owned(library.root, path)
        if not owned:
            note += " · " + tr("Local")
        var toggle := _card_action(actions, "Toggle", tr("Disable") if enabled else tr("Enable"),
            change_order.bind(path, 0))
        toggle.set_meta("unavailable", not enabled and info.get("missing", false))
        _card_action(actions, "Remove", tr("Uninstall") if owned else tr("Remove"), _remove.bind(path))
        if info.has("update"):
            _card_action(actions, "Update", tr("Update"), _download.bind(info.update))
    else:
        if info.previews:
            row.icon = _preview(info.previews[0])
        _card_action(actions, "Install", tr("Install"), _download.bind(info))
    row.text = title + "\n" + note
    row.pressed.connect(_select.bind(row, info))
    if choose or not selected:
        selected = info
        _selected_row = row


func _card_action(actions: VBoxContainer, id: String, caption: String, action: Callable) -> Button:
    var control := Button.new()
    control.name = id
    control.text = caption
    control.custom_minimum_size.y = 40
    actions.add_child(control)
    control.pressed.connect(action)
    return control


func _select(row: PackRow, info: Dictionary) -> void:
    if _selected_row:
        _selected_row.mark_selected(false)
    _selected_row = row
    row.mark_selected(true)
    selected = info
    %DetailsScroll.scroll_vertical = 0
    _details()
    _busy()


func _details() -> void:
    %Details.visible = not selected.is_empty()
    if not selected:
        return
    var installed: bool = selected.has("folder")
    %Name.text = str(selected.name) + "   " + str(selected.get("version", ""))
    var author := Pack.display_credit(selected, str(selected.get("author", "")))
    %Source.text = " · ".join(PackedStringArray([author, Pack.display_license(selected),
        str(selected.get("source", "")) if not installed else ""].filter(func(v): return v != "")))
    %Source.visible = not %Source.text.is_empty()
    _show_size(selected, installed)
    %Pager.visible = installed and not selected.groups.is_empty()
    _clear(%Pictures)
    var description := str(selected.get("description", ""))
    %About.visible = not installed or not description.is_empty()
    if not installed:
        var coverage := PackedStringArray()
        for key in selected.coverage:
            var category: String = {"portraits": tr("Portraits"), "walls": tr("Walls"),
                "monsters": tr("Monster poses"), "missiles": tr("Projectiles"),
                "closeups": tr("Close-ups")}.get(key, key)
            coverage.append("%s %d" % [category, selected.coverage[key]])
        %About.text = description + "\n" + " · ".join(coverage)
        for sample in selected.previews:
            _show(_preview(sample), _label(sample.key), Pack.display_credit(selected, sample.artist))
        return
    var path: String = selected.folder
    var count := library.visible_count(path)
    %About.text = description
    if path in library.enabled and selected.groups:
        var note := tr("%d of %d in use") % [count, selected.groups.size()] if count else (
            tr("All artwork is hidden by higher priority packs."))
        %About.text = "\n".join(PackedStringArray([description, note].filter(func(v): return v != "")))
        %About.show()
    overlaps = []
    var others := []
    for key in selected.groups:
        if library.providers.get(key, []).size() > int(path in library.enabled):
            overlaps.append(key)
        else:
            others.append(key)
    overlaps.append_array(others)
    page = 0
    _step(0)


func _show_size(info: Dictionary, installed: bool) -> void:
    var bytes := int(info.download_bytes if installed else info.bytes)
    var caption := tr("Download size")
    if installed and bytes <= 0:
        bytes = Pack.installed_size(info)
        caption = tr("Installed size")
    %Size.visible = bytes > 0
    %Size.text = caption + "   " + String.humanize_size(bytes) if bytes > 0 else ""


func _label(key: String) -> String:
    if key.begins_with("walls/"):
        return tr("Walls") + " · " + key.get_file().trim_prefix("WALLDEF").replace("_DAX_", " / ").replace("_", " / ")
    if key.begins_with("monsters/"):
        return key.get_base_dir().get_file().replace("_dax_", " / ").capitalize() + " · " + key.get_file().capitalize()
    return key.get_file().get_basename().capitalize() if key.ends_with(".png") else key


func _step(delta: int) -> void:
    _clear(%Pictures)
    if not overlaps:
        return
    page = posmod(page + delta, overlaps.size())
    var key: String = overlaps[page]
    %Key.text = _label(key)
    %Position.text = "%d / %d" % [page + 1, overlaps.size()]
    %Next.disabled = overlaps.size() == 1
    %Previous.disabled = %Next.disabled
    var paths: Array = library.providers.get(key, []).duplicate()
    if selected.folder not in paths:
        paths.append(selected.folder)
    if paths.size() > 2:
        paths = [paths[0], selected.folder if selected.folder != paths[0] else paths[1]]
    for path in paths:
        var info: Dictionary = library.packs[path]
        var pos := library.enabled.find(path)
        var status := tr("In use") if path == library.in_use(key) else (
            tr("Disabled") if pos < 0 else tr("Overridden"))
        var title := "%d · %s" % [pos + 1, info.name] if pos >= 0 else str(info.name)
        _show(_picture(path, key), title + " · " + status, Pack.artist(info, key))


func _picture(path: String, key: String) -> Texture2D:
    var filename := path.path_join(Pack.sample(key))
    if not _cache.has(filename):
        var file := FileAccess.open(filename, FileAccess.READ)
        if not file or file.get_length() > Pack.MAX_FILE:
            return null
        _cache_image(filename, Pack.image(file.get_buffer(file.get_length()), Pack.sample(key)))
    return _cache.get(filename)


func _preview(sample: Dictionary) -> Texture2D:
    if not _cache.has(sample.png):
        _cache_image(sample.png, Pack.image(Marshalls.base64_to_raw(sample.png)))
    return _cache.get(sample.png)


func _cache_image(key: String, png: Image) -> void:
    if png:
        if _cache.size() >= 16:
            _cache.erase(_cache.keys()[0])
        _cache[key] = ImageTexture.create_from_image(png)


func _show(texture: Texture2D, title: String, artist: String) -> void:
    var box := VBoxContainer.new()
    box.size_flags_horizontal = SIZE_EXPAND_FILL
    %Pictures.add_child(box)
    var picture := TextureRect.new()
    picture.texture = texture
    picture.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
    picture.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
    picture.size_flags_vertical = SIZE_EXPAND_FILL
    picture.custom_minimum_size.y = 180
    box.add_child(picture)
    var label := Label.new()
    label.text = title + ("\n" + artist if artist else "")
    label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    box.add_child(label)


func _busy() -> void:
    var busy: bool = not jobs.job.is_empty()
    set_process(busy)
    %Local.disabled = busy or _locked
    %Game.disabled = busy
    %Cancel.visible = busy
    for card in %Rows.get_children():
        var actions := card.get_node_or_null("Content/Actions")
        if actions:
            for action in actions.get_children():
                action.disabled = busy or _locked or action.get_meta("unavailable", false)
    var i := library.enabled.find(selected.get("folder", ""))
    %Up.disabled = not can_reorder() or i <= 0
    %Down.disabled = not can_reorder() or i < 0 or i + 1 >= library.enabled.size()


func can_reorder() -> bool:
    return _filter == Filter.ENABLED and not _locked and jobs.job.is_empty()


func drop_delta(source: String, target: String, after: bool) -> int:
    if not can_reorder():
        return 0
    var from := library.enabled.find(source)
    var to := library.enabled.find(target)
    if from < 0 or to < 0:
        return 0
    var at := to + int(after)
    return at - int(from < at) - from


func change(delta: int) -> void:
    if can_reorder() and selected.has("folder"):
        change_order(selected.folder, delta)


func change_order(path: String, delta: int) -> void:
    if not library.change(path, delta):
        %Status.text = tr("Cannot save the load order.")
        return
    var key := _selection_key(library.packs[path])
    _changed = _changed or library.game == _active
    _rows(key)
    _focus_selection("Toggle" if delta == 0 and _selection_key(selected) == key else "")
    %Status.text = ""


func _focus_selection(action := "") -> void:
    if not _selected_row:
        %PackStatus.grab_focus()
        return
    if not action.is_empty():
        var control := _selected_row.get_parent().get_node_or_null("Actions/" + action) as Button
        if control and not control.disabled:
            control.grab_focus()
            return
    _selected_row.grab_focus()


# The game deletes only what it installed. A folder the player added is
# taken out of the list and left alone, so it needs no question.
func _remove(path: String) -> void:
    _pending_remove = path
    if Library.owned(library.root, path):
        %Confirm.dialog_text = tr("Uninstall %s? Its files will be deleted.") % str(library.packs[path].name)
        %Confirm.popup_centered()
    else:
        _uninstall()


func _uninstall() -> void:
    var path := _pending_remove
    _pending_remove = ""
    if not library.packs.has(path):
        return
    var done := tr("Uninstalled") if Library.owned(library.root, path) else tr("Removed")
    var name := str(library.packs[path].name)
    if not library.remove(path):
        %Status.text = tr("Cannot save the load order.")
        return
    jobs.sweep()
    _changed = _changed or library.game == _active
    _cache.clear()
    _rows(_selection_key(selected))
    _focus_selection()
    %Status.text = done + " · " + name


func add_folder(folder: String) -> void:
    var info := Pack.local(folder, library.game)
    if not info or not info.groups:
        %Status.text = tr("Choose a compatible folder containing asset-pack.json and artwork.")
        return
    _activate(info)


func _activate(info: Dictionary) -> bool:
    if _locked or not library.add(info):
        %Status.text = tr("Cannot save the load order.")
        return false
    # A folder with an installed pack's id replaced it.
    jobs.sweep()
    _changed = _changed or library.game == _active
    _cache.clear()
    if _filter == Filter.AVAILABLE or _filter == Filter.DISABLED:
        _filter = Filter.ALL
        %PackStatus.select(_filter)
    _rows(_selection_key(info))
    _focus_selection()
    %Status.text = tr("Installed") + " · " + str(info.name)
    return true


func refresh() -> void:
    if _refreshing:
        return
    _refreshing = true
    if jobs.job.is_empty():
        %Status.text = tr("Refreshing catalog…")
    %Request.body_size_limit = Library.MAX_CATALOG
    if %Request.request(_catalog_url) != OK:
        _completed(HTTPRequest.RESULT_CANT_CONNECT, 0, PackedStringArray(), PackedByteArray())


func _completed(result: int, code: int, _headers: PackedStringArray, body: PackedByteArray) -> void:
    _refreshing = false
    var checked := Library.verify(Pack.parse(body), jobs.public_key) if (
        result == HTTPRequest.RESULT_SUCCESS and code == 200) else {}
    var status := tr("Could not verify the online catalog. Local packs still work.")
    if checked:
        var changed := catalog != checked
        catalog = checked
        status = "" if Pack.save(library.root.path_join("catalog.json"), body) else (
            tr("Cannot save the offline catalog."))
        if changed and is_visible_in_tree():
            var focus: bool = %Rows.is_ancestor_of(get_viewport().gui_get_focus_owner())
            _rows(_selection_key(selected))
            if focus:
                _focus_selection()
    if is_visible_in_tree() and jobs.job.is_empty() and not _locked:
        %Status.text = status


func _download(entry: Dictionary) -> void:
    jobs.download(library.game, entry)
    _started()


func _install_zip(path: String) -> void:
    jobs.install_zip(library.game, path)
    _started()


func _started() -> void:
    _busy()
    if %Cancel.visible:
        %Cancel.grab_focus()


func _process(_delta: float) -> void:
    %Status.text = jobs.status()


func _job_ended(game: String, folder: String) -> void:
    if not is_visible_in_tree():
        return
    var keep := _selection_key(selected)
    _cache.clear()
    _locked = not library.select(library.root, library.game, _legacy)
    if folder and game == library.game and library.packs.has(folder):
        keep = _selection_key(library.packs[folder])
        if _filter == Filter.AVAILABLE or _filter == Filter.DISABLED:
            _filter = Filter.ALL
            %PackStatus.select(_filter)
    _rows(keep)
    _focus_selection()
    _report()


# Shows how the last installation ended, once.
func _report() -> void:
    if jobs.message and not jobs.job:
        %Status.text = jobs.message
        jobs.message = ""


func back() -> void:
    %RefreshTimer.stop()
    # A request in flight can finish updating the cache after this screen
    # closes. Leaving does not wait for the connection.
    set_process(false)
    _cache.clear()
    _clear(%Rows)
    _clear(%Pictures)
    _selected_row = null
    hide()
    closed.emit(_changed)
