extends SceneTree

const Pack := preload("res://scenes/asset_pack.gd")
const Library := preload("res://scenes/asset_library.gd")
const Installer := preload("res://scenes/asset_install.gd")
const ART := "missiles/boulder.png"
var fixtures := ""
var folder := ""
var jobs: Node
var server := Server.new()


# Stands in for GitHub: passes a release download on to a file address, then
# serves the file from the byte asked for.
class Server:
    var listener := TCPServer.new()
    var data := PackedByteArray()
    # Send only this many bytes of the file, then hang up.
    var cut := -1
    var silent := false
    var ranges: Array[int] = []
    var catalog_body := "{}".to_utf8_buffer()
    var catalog_requests := 0
    var _peers: Array[Dictionary] = []

    func poll() -> void:
        if listener.is_connection_available():
            _peers.append({"peer": listener.take_connection(), "text": ""})
        for item in _peers.duplicate():
            var peer: StreamPeerTCP = item.peer
            peer.poll()
            if peer.get_status() != StreamPeerTCP.STATUS_CONNECTED:
                _peers.erase(item)
                continue
            if peer.get_available_bytes() > 0:
                item.text += peer.get_data(peer.get_available_bytes())[1].get_string_from_ascii()
            if not silent and item.text.contains("\r\n\r\n"):
                if not _reply(peer, item.text):
                    peer.disconnect_from_host()
                    _peers.erase(item)
                item.text = ""

    func _reply(peer: StreamPeerTCP, request: String) -> bool:
        if request.begins_with("GET /catalog/"):
            catalog_requests += 1
            peer.put_data(("HTTP/1.1 200 OK\r\nContent-Length: %d\r\n\r\n" %
                catalog_body.size()).to_ascii_buffer())
            peer.put_data(catalog_body)
            return true
        if request.begins_with("GET /download/"):
            peer.put_data(("HTTP/1.1 302 Found\r\nLocation: http://127.0.0.1:%d/file\r\nContent-Length: 0\r\n\r\n"
                % listener.get_local_port()).to_ascii_buffer())
            return true
        var asked := RegEx.create_from_string("(?i)range: bytes=([0-9]+)-").search(request)
        var start := asked.get_string(1).to_int() if asked else 0
        ranges.append(start)
        var body := data.slice(start)
        var head := "HTTP/1.1 206 Partial Content\r\nContent-Range: bytes %d-%d/%d\r\n" % [
            start, data.size() - 1, data.size()] if asked else "HTTP/1.1 200 OK\r\n"
        peer.put_data((head + "Content-Length: %d\r\n\r\n" % body.size()).to_ascii_buffer())
        peer.put_data(body if cut < 0 else body.slice(0, cut))
        return cut < 0


# Says when the art may change, as the game's screen does for the installer.
class Host extends Node:
    var allowed := false
    var enabled: Array[String] = []

    func may_change_art() -> bool:
        return allowed

    func asset_pack_enabled(game: String) -> void:
        enabled.append(game)


func _initialize() -> void:
    for arg in OS.get_cmdline_user_args():
        if arg.begins_with("--asset-fixtures="):
            fixtures = arg.trim_prefix("--asset-fixtures=")
    folder = OS.get_environment("OPENGOLD_SETTINGS_FILE").get_base_dir().path_join("Pôol")
    OS.set_environment("OPENGOLD_NEW_ART_DIR", "")
    run.call_deferred()


func check(ok: bool, message: String) -> void:
    if not ok:
        push_error(message)
        quit(1)
        assert(ok, message)


func install(pack: String, game := "POOLRAD", expected := {}) -> Dictionary:
    var job := Installer.new()
    if not job.start(fixtures.path_join(pack + ".zip"), folder, game, expected):
        return {}
    while not job.advance():
        pass
    return {} if job.failure else Pack.local(job.installed, game)


# Runs frames until the condition holds. The limit only ends a check that hangs.
func until(done: Callable, what: String) -> void:
    var limit := Time.get_ticks_msec() + 60000
    while not done.call():
        check(Time.get_ticks_msec() < limit, what)
        server.poll()
        await process_frame


func enabled_in(folder_path: String) -> Array:
    return Library.profile(folder_path, "POOLRAD", "").enabled


func hidden(folder_path: String, prefix: String) -> Array:
    var dir := DirAccess.open(folder_path)
    dir.include_hidden = true
    return Array(dir.get_directories()).filter(func(name): return name.begins_with(prefix))


# What waits for the sweeper: discarded folders and discarded downloads.
func discarded(folder_path: String) -> Array:
    var dir := DirAccess.open(folder_path)
    dir.include_hidden = true
    return hidden(folder_path, ".remove-") \
        + Array(dir.get_files()).filter(func(name): return name.begins_with(".remove-"))


func staging(folder_path: String) -> Array:
    return hidden(folder_path, ".install-")


# The pack folders, without the dot-named ones that wait for the sweeper or
# hold an installation: Windows lists those, where macOS and Linux hide them.
func pack_folders(folder_path: String) -> Array:
    return Array(DirAccess.get_directories_at(folder_path)).filter(func(name): return not name.begins_with("."))


# A catalog signed with a key made here, naming first.zip, and its one entry
# as the game reads it back.
func publish(folder_path: String, manifest: Dictionary, zip: String) -> Dictionary:
    var entry := {"tag": "t1", "coverage": {"missiles": 1}, "previews": [],
        "bytes": FileAccess.open(zip, FileAccess.READ).get_length(), "sha256": FileAccess.get_sha256(zip)}
    for key in ["format", "content", "engine_api", "id", "version", "name", "games", "author",
            "source", "description", "license"]:
        entry[key] = manifest[key]
    var payload := JSON.stringify({"schema": 1, "packs": [entry]}).to_utf8_buffer()
    var crypto := Crypto.new()
    var key := crypto.generate_rsa(2048)
    var hash := HashingContext.new()
    hash.start(HashingContext.HASH_SHA256)
    hash.update(payload)
    var signature := crypto.sign(HashingContext.HASH_SHA256, hash.finish(), key)
    DirAccess.make_dir_recursive_absolute(folder_path)
    Pack.save(folder_path.path_join("catalog.json"), JSON.stringify({
        "payload": Marshalls.raw_to_base64(payload), "signature": Marshalls.raw_to_base64(signature)}).to_utf8_buffer())
    jobs.public_key = key.save_to_string(true)
    var catalog := Library.verify(Pack.read_dict(folder_path.path_join("catalog.json")), jobs.public_key)
    check(catalog.get("packs", []).size() == 1, "The check's own catalog verifies")
    return catalog


func run() -> void:
    jobs = root.get_node("ApplicationLifecycle/AssetPackJobs")
    var first := install("first")
    check(first.has("groups") and first.groups.has(ART), "Complete ZIP installs")
    check(Pack.artist(first, ART) == "Artist" and Pack.artist(first, "other") == "Team",
        "Per-image credit overrides the default")
    var legacy_art := first.duplicate(true)
    legacy_art.id = "opengoldbox-pool-art-misc"
    legacy_art.author = "OpenGoldBox contributors"
    check(Pack.valid(legacy_art, "POOLRAD") and Pack.artist(legacy_art, ART) == "Artist" and
        Pack.artist(legacy_art, "other").is_empty() and Pack.display_license(legacy_art).is_empty(),
        "Older first-party packs remain usable while specific creator credits are preserved")
    var reviewed_art := legacy_art.duplicate(true)
    reviewed_art.author = "Uncredited"
    reviewed_art.license = "See source"
    check(Pack.valid(reviewed_art, "POOLRAD") and Pack.artist(reviewed_art, "other").is_empty() and
        Pack.display_license(reviewed_art).is_empty() and Pack.display_license(first) == "MPL-2.0",
        "Reviewed metadata is compatible with older readers, and third-party licenses remain visible")
    var library := Library.new()
    check(library.select(folder, "POOLRAD", "") and library.add(first), "First enabled")
    var second := install("second")
    check(library.add(second) and library.in_use(ART) == first.folder, "Priority one wins")
    check(library.change(second.folder, -1) and library.in_use(ART) == second.folder, "Move up")
    check(library.change(second.folder, 1) and library.in_use(ART) == first.folder, "Move down")
    check(library.change(first.folder, 0) and library.in_use(ART) == second.folder, "Disable")
    var update := install("update")
    var manifest := Pack.read_dict(first.folder.path_join(Pack.MANIFEST))
    check(library.add(update) and library.disabled == [update.folder], "Update preserves disabled")
    check(not DirAccess.dir_exists_absolute(first.folder) and DirAccess.dir_exists_absolute(update.folder),
        "An update deletes the version it replaces")
    check(library.change(update.folder, 0) and library.enabled == [second.folder, update.folder],
        "Re-enable adds to the bottom")
    var before := Library.profile(folder, "POOLRAD", "")
    for name in ["link", "escape", "script", "case", "broken", "partial", "truncated", "corrupt"]:
        check(install(name).is_empty(), "Rejected invalid ZIP " + name)
    check(install("first", "CURSE").is_empty(), "Incompatible title")
    var job := Installer.new()
    var source := fixtures.path_join("first.zip")
    check(job.start(source, folder, "POOLRAD"), "Start offline import")
    job.cancel()
    check(not job.stage and not FileAccess.file_exists(folder.path_join("outside.png")), "Canceled safely")
    var expected := manifest.duplicate()
    expected.bytes = FileAccess.open(source, FileAccess.READ).get_length()
    expected.sha256 = "0".repeat(64)
    check(install("first", "POOLRAD", expected).is_empty(), "Rejected wrong archive digest")
    check(Library.verify({"payload": "e30=", "signature": "AAAA"}).is_empty(), "Rejected bad catalog signature")
    check(Library.profile(folder, "POOLRAD", "") == before, "Failed updates preserve previous versions")
    for title in ["CURSE", "SECRET", "GATEWAY", "DARKNESS", "TREASURE", "UA", "COK", "DKK", "DQK",
            "buck-rogers-countdown-to-doomsday", "buck-rogers-matrix-cubed"]:
        check(library.select(folder, title, "") and library.enabled.is_empty(), title + " is isolated")
    check(library.select(folder, "POOLRAD", "") and library.enabled == before.enabled, "Order persists")

    await check_uninstall(update)
    await check_jobs()
    await check_download(manifest)

    var view := load("res://scenes/asset_packs.tscn").instantiate() as Control
    root.add_child(view)
    jobs.start(folder, "")
    check(view.get_node_or_null("%PackStatus") is OptionButton and
        view.get_node_or_null("%Browse") == null and view.get_node_or_null("%Order") == null and
        view.get_node_or_null("%Refresh") == null,
        "Asset Packs uses a single list with a status filter and automatic refresh")
    view.set("_catalog_url", "http://127.0.0.1:%d/catalog/current" % server.listener.get_local_port())
    var games := {"POOLRAD": "Pool of Radiance", "COK": "Champions of Krynn"}
    view.call("open_packs", folder, "", games, "POOLRAD")
    await until(func(): return server.catalog_requests == 1, "Opening requests the online catalog")
    await until(func(): return not view.get("_refreshing"), "An unavailable catalog leaves local packs usable")
    var statuses: OptionButton = view.get_node("%PackStatus")
    var labels := Array(range(statuses.item_count)).map(func(i): return statuses.get_item_text(i))
    check(labels == ["All", "Enabled", "Disabled", "Available"],
        "The status filter offers exactly the four approved choices")
    for size_percent in [100, 200]:
        root.get_node("DisplayLayout").set_text_size(size_percent)
        for frame in 4:
            await process_frame
        var title := view.get_node("Frame/Top/Title") as Label
        var surface := view.get_theme_stylebox("panel") as StyleBoxFlat
        check(title.get_line_count() == 1 and surface.draw_center and surface.bg_color.a == 1.0,
            "The full title sits over an opaque panel at text size %d%%" % size_percent)
        for name in ["PackStatus", "Game", "Back"]:
            var button := view.get_node("%" + name) as Button
            check(view.get_global_rect().encloses(button.get_global_rect()),
                "%s remains within the manager at text size %d%%" % [name, size_percent])
        check(title.get_global_rect().end.x <= statuses.get_global_rect().position.x and
            statuses.get_global_rect().end.x <= (view.get_node("%Game") as Control).get_global_rect().position.x,
            "Status sits between the title and the game filter")
    root.get_node("DisplayLayout").set_text_size(100)
    await process_frame
    var rows := view.get_node("%Rows")
    var original_order := enabled_in(folder)
    check(not view.get_node("%Hint").visible and not view.get_node("%Up").is_visible_in_tree(),
        "All shows the flat management list without priority help or reorder controls")
    var first_card := (rows.get_child(0) as PanelContainer).get_global_rect()
    var second_card := (rows.get_child(1) as PanelContainer).get_global_rect()
    var manager_body := (view.get_node("%Body") as BoxContainer).get_global_rect()
    var details := (view.get_node("%DetailsScroll") as Control).get_global_rect()
    check(is_equal_approx(first_card.position.x, second_card.position.x)
        and is_equal_approx(first_card.size.x, second_card.size.x),
        "The cards share the same left and right edges")
    check(absf(first_card.size.x / manager_body.size.x - 0.5) < 0.08
        and details.position.x - first_card.end.x >= 30.0,
        "The list occupies about half the manager, with a gutter beside the details")
    check_card_actions(rows.get_child(0), "Toggle", "Remove")
    check_card_actions(rows.get_child(1), "Toggle", "Remove")
    var all_first := (rows.get_child(0).get_node("Content/Select") as Control).get_global_rect()
    var all_second := (rows.get_child(1).get_node("Content/Select") as Control).get_global_rect()
    await drag_pack(all_second.get_center(), all_first.get_center())
    check(enabled_in(folder) == original_order, "Dragging in All keeps the saved order")

    set_status(view, 1)
    for frame in 5:
        await process_frame
    check(view.get_node("%Hint").visible and view.get_node("%Hint").text.contains("higher pack takes precedence"),
        "Enabled explains precedence")
    var higher := (rows.get_child(0).get_node("Content/Select") as Control).get_global_rect()
    var lower := (rows.get_child(1).get_node("Content/Select") as Control).get_global_rect()
    await drag_pack(lower.get_center(), Vector2(higher.get_center().x, higher.position.y + 8))
    check(view.get("library").in_use(ART) == update.folder
        and enabled_in(folder) == [update.folder, second.folder],
        "Dragging the lower pack above the first saves the order and changes the artwork provider")
    view.get_node("%Back").pressed.emit()
    view.call("open_packs", folder, "", games, "POOLRAD")
    await until(func(): return server.catalog_requests == 2, "Reopening requests the catalog again")
    await until(func(): return not view.get("_refreshing"), "The automatic catalog request completes")
    check(statuses.selected == 0, "Opening the manager starts on All")
    set_status(view, 1)
    check(view.get("library").in_use(ART) == update.folder, "Reopening restores the saved drag order")
    (rows.get_child(0).get_node("Content/Select") as Button).pressed.emit()
    view.get_node("%Down").pressed.emit()
    view.get_node("%Up").pressed.emit()
    check(view.get("selected").folder == update.folder and view.get("library").in_use(ART) == update.folder,
        "Keyboard reorder controls keep selection and change the provider")
    (rows.get_child(0).get_node("Content/Actions/Toggle") as Button).pressed.emit()
    check(view.get("library").in_use(ART) == second.folder, "Disable shows the next provider")
    set_status(view, 2)
    check(rows.get_child_count() == 1 and rows.get_child(0).get_node("Content/Actions/Toggle").text == "Enable",
        "Disabled shows only the disabled card with an Enable action")
    view.get_node("%Game").item_selected.emit(1)
    check(view.get("library").enabled.is_empty(), "Switching game shows the correct profile")
    view.get_node("%Game").item_selected.emit(0)
    await check_screen(view, second, manifest)
    view.get_node("%Back").pressed.emit()
    check(not view.visible and view.get("_refreshing"),
        "Back closes the manager while the stalled catalog request is pending")
    server.silent = false
    await until(func(): return not view.get("_refreshing"), "The catalog can update after the screen closes")
    await check_download_size(view)
    server.listener.stop()
    print("Asset pack checks passed")
    quit(0)


func drag_pack(from: Vector2, to: Vector2) -> void:
    var down := InputEventMouseButton.new()
    down.button_index = MOUSE_BUTTON_LEFT
    down.position = from
    down.global_position = from
    down.pressed = true
    root.push_input(down, true)
    for at in [from + Vector2(0, -16), to]:
        var motion := InputEventMouseMotion.new()
        motion.position = at
        motion.global_position = at
        motion.relative = at - from
        motion.button_mask = MOUSE_BUTTON_MASK_LEFT
        root.push_input(motion, true)
        await process_frame
    var up := InputEventMouseButton.new()
    up.button_index = MOUSE_BUTTON_LEFT
    up.position = to
    up.global_position = to
    root.push_input(up, true)
    await process_frame


# Uninstalling deletes what the game installed and nothing else.
func check_uninstall(installed: Dictionary) -> void:
    var packs := folder.path_join("uninstall")
    var mine := folder.path_join("mine")
    for path in [Pack.MANIFEST, ART]:
        DirAccess.make_dir_recursive_absolute(mine.path_join(path).get_base_dir())
        DirAccess.copy_absolute(installed.folder.path_join(path), mine.path_join(path))
    var job := Installer.new()
    check(job.start(fixtures.path_join("second.zip"), packs, "POOLRAD"), "Start a pack to uninstall")
    while not job.advance():
        pass
    var library := Library.new()
    check(library.select(packs, "POOLRAD", "") and library.add(Pack.local(job.installed, "POOLRAD"))
        and library.add(Pack.local(mine, "POOLRAD")), "An installed pack and the player's folder")
    check(library.remove(job.installed) and not DirAccess.dir_exists_absolute(job.installed),
        "Uninstall deletes an installed pack")
    check(library.remove(mine) and FileAccess.file_exists(mine.path_join(ART)),
        "Removing the player's folder leaves its files")
    check(Library.profile(packs, "POOLRAD", "") == {"enabled": [], "disabled": []}, "Both left the load order")
    # Only a folder directly in the pack folder, with the game's own prefix,
    # may ever be deleted. An empty path is the folder the game runs in.
    check(Library.owned(packs, packs.path_join("github-0123")) and Library.owned(packs, packs.path_join("local-0123")),
        "The game owns the folders it installs")
    for other in ["", "github-0123", mine, packs, packs.path_join("mine"), packs.path_join("sub/github-0123"),
            packs.path_join("github-0123/../../mine"), packs.path_join("github-0123/")]:
        check(not Library.owned(packs, other), "The game does not own '%s'" % other)
    check(not Library.owned("", "github-0123"), "Nothing is owned without a pack folder")


# The installer outlives the screen, an exit and a fight.
func check_jobs() -> void:
    var packs := folder.path_join("jobs")
    var idle := func(): return jobs.job.is_empty()
    jobs.start(packs, "")
    jobs.install_zip("POOLRAD", fixtures.path_join("first.zip"))
    check(FileAccess.file_exists(packs.path_join("pending.json")), "The installation is recorded")
    check(jobs._worker != null, "A worker thread checks the pack, not the game's own thread")
    await until(idle, "A local ZIP installs in the background")
    var old: String = enabled_in(packs)[0]
    check(jobs.message.begins_with("Installed") and old.get_file().begins_with("local-")
        and not FileAccess.file_exists(packs.path_join("pending.json")), "The pack is enabled and the record gone")

    # The game closed during an installation: its record and half-made folder remain.
    var planned := packs.path_join("local-0123456789abcdef01234567")
    DirAccess.make_dir_recursive_absolute(packs.path_join(".install-0123456789abcdef01234567/missiles"))
    Pack.save(packs.path_join(".install-0123456789abcdef01234567/missiles/boulder.png"), "half".to_utf8_buffer())
    Pack.save(packs.path_join("pending.json"), JSON.stringify({"game": "POOLRAD",
        "zip": fixtures.path_join("second.zip"), "folder": planned}).to_utf8_buffer())
    jobs.start(packs, "")
    check(not jobs.job.is_empty() and not DirAccess.dir_exists_absolute(
        packs.path_join(".install-0123456789abcdef01234567")), "A restart clears the leftover and starts again")
    await until(idle, "An interrupted installation finishes after a restart")
    check(enabled_in(packs).size() == 2 and staging(packs).is_empty(), "The resumed pack is enabled")

    jobs.install_zip("POOLRAD", fixtures.path_join("update.zip"))
    await until(idle, "An update installs in the background")
    check(not DirAccess.dir_exists_absolute(old) and enabled_in(packs).size() == 2 and old not in enabled_in(packs),
        "A background update deletes the old version")
    await until(func(): return hidden(packs, ".remove-").is_empty(), "Its files are deleted in the background")

    # The game closes while the worker is installing.
    jobs.install_zip("POOLRAD", fixtures.path_join("first.zip"))
    jobs._exit_tree()
    check(jobs._worker == null and FileAccess.file_exists(packs.path_join("pending.json")),
        "Closing the game stops the worker and keeps the record")
    jobs.start(packs, "")
    await until(idle, "An installation the game closed on finishes after a restart")
    check(enabled_in(packs).size() == 2 and staging(packs).is_empty(), "It is enabled and leaves no staging folder")

    # Cancel may find the worker before, in or after its work: each must leave nothing.
    var before := enabled_in(packs)
    var folders := pack_folders(packs)
    for attempt in 20:
        jobs.install_zip("POOLRAD", fixtures.path_join("first.zip"))
        if attempt % 2:
            await process_frame
        jobs.cancel()
        check(idle.call() and jobs._worker == null and staging(packs).is_empty()
            and not FileAccess.file_exists(packs.path_join("pending.json"))
            and pack_folders(packs) == folders and enabled_in(packs) == before,
            "Cancel leaves nothing behind")
    await until(func(): return discarded(packs).is_empty(), "What cancel left is deleted in the background")
    jobs.install_zip("POOLRAD", fixtures.path_join("broken.zip"))
    await until(idle, "A bad ZIP ends the installation")
    check(jobs.message.begins_with("Invalid artwork") and enabled_in(packs) == before, "A bad ZIP is reported")
    Pack.save(packs.path_join("pending.json"), JSON.stringify({"game": "POOLRAD",
        "zip": fixtures.path_join("first.zip"), "folder": folder.path_join("mine")}).to_utf8_buffer())
    jobs.start(packs, "")
    check(idle.call() and FileAccess.file_exists(folder.path_join("mine").path_join(ART)),
        "A record naming a folder the game did not make is dropped")
    for bad in ["", "github-0123", packs.path_join("github-0123/../../mine"), 7]:
        check(not jobs._valid({"game": "POOLRAD", "zip": fixtures.path_join("first.zip"), "folder": bad}),
            "A record whose folder is '%s' is not valid" % str(bad))

    # Folders discarded before the game closed are deleted after it starts.
    DirAccess.make_dir_recursive_absolute(packs.path_join(".remove-0123456789abcdef01234567/missiles"))
    Pack.save(packs.path_join(".remove-0123456789abcdef01234567/missiles/boulder.png"), "old".to_utf8_buffer())
    jobs.start(packs, "")
    await until(func(): return hidden(packs, ".remove-").is_empty(), "A restart deletes what was discarded")

    # A fight is on: the pack is installed but must not change the art yet.
    var host := Host.new()
    root.add_child(host)
    host.add_to_group("asset_pack_hosts")
    jobs.install_zip("POOLRAD", fixtures.path_join("first.zip"))
    await until(func(): return jobs.status().contains("Finish the fight"), "The pack waits for the fight")
    for i in 5:
        await process_frame
    check(enabled_in(packs) == before and not jobs.job.is_empty(), "No art changes during a fight")
    var waiting: String = jobs.job.folder
    jobs.start(packs, "")
    check(jobs.job.get("folder") == waiting and DirAccess.dir_exists_absolute(waiting),
        "A restart keeps the installed pack")
    host.allowed = true
    await until(idle, "The pack is enabled after the fight")
    check(waiting in enabled_in(packs) and host.enabled == ["POOLRAD"], "The game is told the art changed")
    host.free()


# A download carries on from the byte it reached, after a lost connection and
# a restart, and installs only what the signed catalog names.
func check_download(manifest: Dictionary) -> void:
    var packs := folder.path_join("download")
    var zip := fixtures.path_join("first.zip")
    var idle := func(): return jobs.job.is_empty()
    check(server.listener.listen(0, "127.0.0.1") == OK, "The check's server listens")
    server.data = FileAccess.get_file_as_bytes(zip)
    jobs.start(packs, "")
    jobs.releases = "http://127.0.0.1:%d/" % server.listener.get_local_port()
    var entry: Dictionary = publish(packs, manifest, zip).packs[0]
    server.cut = 1000
    jobs.download("POOLRAD", entry)
    check(jobs._worker != null, "A worker thread downloads the pack, not the game's own thread")
    await until(func(): return jobs.status().contains("Retrying"), "A lost connection is noticed")
    check(FileAccess.get_file_as_bytes(packs.path_join("pack.part")) == server.data.slice(0, 1000)
        and server.ranges == [0], "The bytes received are kept")
    server.cut = -1
    jobs.start(packs, "")
    await until(idle, "The download resumes after a restart")
    var installed: Array = enabled_in(packs)
    check(server.ranges == [0, 1000], "Only the missing bytes are asked for")
    check(installed.size() == 1 and installed[0].get_file().begins_with("github-")
        and FileAccess.file_exists(installed[0].path_join(ART))
        and not FileAccess.file_exists(packs.path_join("pack.part")), "The resumed download installs")
    await until(func(): return discarded(packs).is_empty(), "The download is deleted in the background")

    var forged := entry.duplicate()
    forged.tag = "t2"
    Pack.save(packs.path_join("pack.part"), server.data)
    Pack.save(packs.path_join("pending.json"), JSON.stringify({"game": "POOLRAD", "entry": forged}).to_utf8_buffer())
    jobs.start(packs, "")
    check(idle.call() and not FileAccess.file_exists(packs.path_join("pack.part")),
        "A download the catalog does not name is dropped")

    Pack.save(packs.path_join("pending.json"), JSON.stringify({"game": "POOLRAD", "entry": entry}).to_utf8_buffer())
    Pack.save(packs.path_join("pack.part"), server.data.slice(0, server.data.size() - 1) + PackedByteArray([1]))
    jobs.start(packs, "")
    await until(idle, "A damaged download ends")
    check(enabled_in(packs) == installed and not FileAccess.file_exists(packs.path_join("pack.part"))
        and not jobs.message.is_empty(), "A damaged download is deleted and reported")

    # Cancel at varying moments of the connection, then with bytes on disk.
    server.cut = 1000
    for frames in 6:
        jobs.download("POOLRAD", entry)
        for frame in frames:
            server.poll()
            await process_frame
        jobs.cancel()
        check(idle.call() and jobs._worker == null and not FileAccess.file_exists(packs.path_join("pack.part")),
            "Cancel ends a download after %d frames" % frames)
    jobs.download("POOLRAD", entry)
    await until(func(): return jobs.status().contains("Retrying"), "The connection is lost again")
    jobs.cancel()
    check(idle.call() and not FileAccess.file_exists(packs.path_join("pack.part"))
        and enabled_in(packs) == installed, "Cancel deletes what was downloaded and nothing else")
    await until(func(): return discarded(packs).is_empty(), "A cancelled download is deleted in the background")
    server.cut = -1


func set_status(view: Control, status: int) -> void:
    var filter := view.get_node("%PackStatus") as OptionButton
    filter.select(status)
    filter.item_selected.emit(status)


# Uninstall asks first. Back leaves an installation running; Cancel ends it.
func check_screen(view: Control, pack: Dictionary, manifest: Dictionary) -> void:
    set_status(view, 1)
    var row: Control
    for candidate in view.get_node("%Rows").get_children():
        if str(candidate.get_node("Content/Select").text).contains(pack.name):
            row = candidate
    check(row != null, "The installed pack is in Enabled")
    row.get_node("Content/Select").pressed.emit()
    var local_size := view.get_node("%Size") as Label
    check(local_size.is_visible_in_tree() and local_size.text.begins_with("Installed size"),
        "An installed local pack displays its installed size")
    var remove: Button = row.get_node("Content/Actions/Remove")
    check(remove.text == "Uninstall" and not remove.disabled, "An installed card offers Uninstall")
    remove.pressed.emit()
    var confirm: ConfirmationDialog = view.get_node("%Confirm")
    check(confirm.visible and confirm.dialog_text.contains(pack.name) and DirAccess.dir_exists_absolute(pack.folder),
        "Uninstall asks before deleting")
    confirm.get_cancel_button().pressed.emit()
    check(DirAccess.dir_exists_absolute(pack.folder), "Cancel leaves the installed pack in place")
    remove.pressed.emit()
    confirm.get_ok_button().pressed.emit()
    check(not DirAccess.dir_exists_absolute(pack.folder) and pack.folder not in enabled_in(folder)
        and view.get_node("%Status").text.begins_with("Uninstalled"), "Uninstall deletes the pack")

    set_status(view, 2)
    var disabled_card: Control = view.get_node("%Rows").get_child(0)
    var enable: Button = disabled_card.get_node("Content/Actions/Toggle")
    check(enable.text == "Enable" and not enable.disabled, "A disabled card can be enabled again")
    enable.pressed.emit()
    set_status(view, 1)
    var reenabled_card: Control = view.get_node("%Rows").get_child(0)
    (reenabled_card.get_node("Content/Actions/Toggle") as Button).pressed.emit()
    set_status(view, 2)
    disabled_card = view.get_node("%Rows").get_child(0)
    (disabled_card.get_node("Content/Actions/Remove") as Button).pressed.emit()
    check(confirm.visible and confirm.dialog_text.contains("update"),
        "An installed, disabled card asks before uninstalling too")
    confirm.get_ok_button().pressed.emit()
    check(Library.profile(folder, "POOLRAD", "").disabled.is_empty(), "The disabled pack is uninstalled")

    publish(folder, manifest, fixtures.path_join("first.zip"))
    server.catalog_body = FileAccess.get_file_as_bytes(folder.path_join("catalog.json"))
    view.call("refresh")
    await until(func(): return not view.get("_refreshing"), "The refreshed catalog is available")
    set_status(view, 3)
    var available: Control = view.get_node("%Rows").get_child(0)
    check(available.has_node("Content/Actions/Install") and not available.has_node("Content/Actions/Toggle"),
        "An available card offers Install without Enable or Disable")
    for frame in 4:
        await process_frame
    check_card_actions(available, "Install")
    server.silent = true
    available.get_node("Content/Actions/Install").pressed.emit()
    var cancel: Button = view.get_node("%Cancel")
    check(cancel.visible and not jobs.job.is_empty(), "A download starts")
    view.get_node("%Back").pressed.emit()
    await process_frame
    check(not view.visible and not jobs.job.is_empty(), "Back leaves the installation running")
    check(view.call("summary", folder, "POOLRAD", "").contains("Installing"), "Options says it is installing")
    view.call("open_packs", folder, "", {"POOLRAD": "Pool of Radiance"}, "POOLRAD")
    check(cancel.visible and view.get_node("%Local").disabled, "The reopened screen shows the installation")
    cancel.pressed.emit()
    check(jobs.job.is_empty() and not cancel.visible and not FileAccess.file_exists(folder.path_join("pending.json")),
        "Cancel ends the installation")

func check_card_actions(card: PanelContainer, primary: String, secondary := "") -> void:
    var bounds := card.get_global_rect()
    var button := (card.get_node("Content/Actions/" + primary) as Button).get_global_rect()
    check(bounds.encloses(button) and button.position.y - bounds.position.y <= 12.0
        and bounds.end.x - button.end.x <= 12.0,
        "The primary action sits inside the upper-right corner of the card")
    if not secondary.is_empty():
        var below := (card.get_node("Content/Actions/" + secondary) as Button).get_global_rect()
        check(bounds.encloses(below) and below.position.y >= button.end.y
            and is_equal_approx(below.end.x, button.end.x),
            "Uninstall or Remove sits immediately below the primary action")


func check_download_size(view: Control) -> void:
    var game := {"POOLRAD": "Pool of Radiance"}
    view.call("open_packs", folder, "", game, "POOLRAD")
    await until(func(): return not view.get("_refreshing"), "The test catalog is loaded")
    set_status(view, 3)
    var size := view.get_node("%Size") as Label
    var bytes := FileAccess.get_size(fixtures.path_join("first.zip"))
    var expected := "Download size   " + String.humanize_size(bytes)
    check(size.is_visible_in_tree() and size.text == expected, "The available card shows its archive size")
    var rows := view.get_node("%Rows")
    rows.get_child(0).get_node("Content/Actions/Install").pressed.emit()
    await until(func(): return jobs.job.is_empty(), "The test pack finishes downloading and installing")
    set_status(view, 1)
    check(size.is_visible_in_tree() and size.text == expected, "The enabled card retains its original archive size")
    rows.get_child(0).get_node("Content/Actions/Toggle").pressed.emit()
    set_status(view, 2)
    check(size.is_visible_in_tree() and size.text == expected, "Disabling keeps the archive size visible")

    var installed: String = Library.profile(folder, "POOLRAD", "").disabled[0]
    var catalog: Dictionary = view.get("catalog")
    catalog.packs[0].version = "12.1.0"
    catalog.packs[0].bytes = 900000
    set_status(view, 2)
    check(size.text == expected, "A newer offering's size does not replace the installed version's size")

    view.call("back")
    DirAccess.remove_absolute(folder.path_join("catalog.json"))
    server.catalog_body = "{}".to_utf8_buffer()
    view.call("open_packs", folder, "", game, "POOLRAD")
    set_status(view, 2)
    check(size.is_visible_in_tree() and size.text == expected,
        "Reopening offline remembers the installed archive size")
    check(DirAccess.dir_exists_absolute(installed), "The disabled pack is still installed")
    view.call("back")
    await until(func(): return not view.get("_refreshing"), "The last automatic refresh ends")
