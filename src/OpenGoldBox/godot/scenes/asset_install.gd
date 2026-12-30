extends RefCounted

# Only the stored, regular-file ZIP subset produced by tools/asset_packs.py.
# Check the names and lengths before reading content. Reconcile the directory
# with those exact records, so readers cannot disagree on what was installed.
const Pack := preload("res://scenes/asset_pack.gd")
var archive: FileAccess
var records: Array[Dictionary] = []
var info := {}
var inventory := {}
var stage := ""
var installed := ""
var index := 0
var paths: Array = []
# Why the installation failed: a message to translate, and the file it is
# about. See reason().
var failure := ""
var failed_path := ""
var _hash := HashingContext.new()
var _expected := {}
var _game := ""


static func space(root: String, needed: int) -> bool:
    var dir := DirAccess.open(root)
    if not dir:
        return false
    var free := dir.get_space_left()
    # Some platforms cannot report free space. Always check writes as well.
    return free <= 0 or free > needed + 8388608


static func remove_tree(path: String) -> void:
    # An empty or relative path opens the folder the game runs in.
    if not path.is_absolute_path():
        return
    var dir := DirAccess.open(path)
    if not dir:
        return
    for name in dir.get_files():
        dir.remove(name)
    for name in dir.get_directories():
        if dir.is_link(name):
            dir.remove(name)
        else:
            remove_tree(path.path_join(name))
    dir = null
    DirAccess.remove_absolute(path)


func cancel() -> void:
    remove_tree(abandon())


# Stops without deleting: returns the staging folder, now the caller's to
# discard, or "" if there is none.
func abandon() -> String:
    var left := stage
    archive = null
    stage = ""
    return left


# Marks a message for translation without translating it. advance() runs on
# a worker thread, where the translations must not be read: the player may be
# changing the language.
static func N_(text: String) -> String:
    return text


# The failure in the player's language. Call it on the main thread.
func reason() -> String:
    return tr(failure) + (" · " + failed_path if failed_path else "")


func _fail(message: String, path := "") -> bool:
    failure = message
    failed_path = path
    cancel()
    return false


func start(path: String, root: String, game: String, expected := {}) -> bool:
    archive = FileAccess.open(path, FileAccess.READ)
    if not archive or archive.get_length() > Pack.MAX_ZIP or archive.get_length() < 100:
        return _fail(N_("Cannot read this asset pack."))
    if expected and archive.get_length() != expected.bytes:
        return _fail(N_("The download is incomplete."))
    if DirAccess.make_dir_recursive_absolute(root) != OK or not space(root, archive.get_length()):
        return _fail(N_("Check free space and write access."))
    var token := Crypto.new().generate_random_bytes(12).hex_encode()
    stage = root.path_join(".install-" + token)
    installed = root.path_join(("github-" if expected else "local-") + token)
    if DirAccess.make_dir_absolute(stage) != OK:
        stage = ""
        return _fail(N_("Cannot create the installation folder."))
    _game = game
    _expected = expected
    _hash.start(HashingContext.HASH_SHA256)
    return true


func _read(count: int) -> PackedByteArray:
    var bytes := archive.get_buffer(count)
    _hash.update(bytes)
    return bytes


func _file(name: String, limit: int) -> PackedByteArray:
    var offset := archive.get_position()
    var header := _read(30)
    if header.size() != 30 or header.decode_u32(0) != 0x04034b50 or header.decode_u32(6) != 0:
        return []
    var count := header.decode_u32(18)
    if count == 0 or count > limit or count != header.decode_u32(22) \
            or header.decode_u16(26) != name.length() or header.decode_u16(28) != 0 \
            or _read(name.length()) != name.to_ascii_buffer():
        return []
    records.append({"offset": offset, "header": header, "name": name})
    var data := _read(count)
    return data if data.size() == count else PackedByteArray()


func _directory() -> bool:
    var start_offset := archive.get_position()
    for record in records:
        var header := _read(46)
        if header.size() != 46 or header.decode_u32(0) != 0x02014b50 \
                or header.slice(6, 32) != record.header.slice(4, 30) \
                or header.decode_u32(32) != 0 or header.decode_u32(38) != 0x81a40000 \
                or header.decode_u32(42) != record.offset \
                or _read(record.name.length()) != record.name.to_ascii_buffer():
            return false
    var length := archive.get_position() - start_offset
    var end := _read(22)
    return end.size() == 22 and end.decode_u32(0) == 0x06054b50 and end.decode_u32(4) == 0 \
        and end.decode_u16(8) == records.size() and end.decode_u16(10) == records.size() \
        and end.decode_u32(12) == length and end.decode_u32(16) == start_offset \
        and end.decode_u16(20) == 0 and archive.get_position() == archive.get_length()


func _manifest() -> bool:
    var data := _file(Pack.MANIFEST, 2097152)
    info = Pack.parse(data)
    if not Pack.valid(info, _game) or not info.get("files") is Dictionary or not info.get("credits") is Dictionary:
        return _fail(N_("Invalid pack or incompatible game."))
    if _expected:
        for key in ["id", "version", "games", "name", "author", "license", "source", "description"]:
            if info[key] != _expected.get(key):
                return _fail(N_("This pack differs from the catalog."))
    inventory = Pack.groups(info.files)
    if not inventory:
        return _fail(N_("Invalid or incomplete artwork."))
    for key in info.credits:
        if not inventory.has(key) or not info.credits[key] is String \
                or info.credits[key].strip_edges().is_empty() or info.credits[key].length() > 200:
            return _fail(N_("Invalid artwork credit."))
    paths = info.files.keys()
    paths.sort()
    return _store(Pack.MANIFEST, data)


func _store(path: String, data: PackedByteArray) -> bool:
    var target := stage.path_join(path)
    if DirAccess.make_dir_recursive_absolute(target.get_base_dir()) != OK or not Pack.save(target, data):
        return _fail(N_("Check free space and write access."))
    return true


func _asset(path: String) -> bool:
    var data := _file(path, Pack.MAX_FILE)
    var hash := HashingContext.new()
    hash.start(HashingContext.HASH_SHA256)
    hash.update(data)
    if not data or hash.finish().hex_encode() != info.files[path]:
        return _fail(N_("Damaged file"), path)
    if not (Pack.valid_catalog(data, inventory) if path == Pack.PORTRAITS else Pack.image(data, path) != null):
        return _fail(N_("Invalid artwork"), path)
    return _store(path, data)


# Works for about `msec`, and at least one file, then returns whether the
# installation has ended. Everything it calls is safe on a worker thread: it
# touches only this object, its own files and images it decodes itself.
func advance(msec := 10) -> bool:
    if not info and not _manifest():
        return true
    var until := Time.get_ticks_msec() + msec
    while index < paths.size():
        if not _asset(paths[index]):
            return true
        index += 1
        if Time.get_ticks_msec() >= until:
            return false
    if not _directory() or (_expected and _hash.finish().hex_encode() != _expected.sha256):
        _fail(N_("Invalid ZIP or checksum."))
    elif not _activate():
        _fail(N_("Cannot activate the installation."))
    else:
        stage = ""
        archive = null
    return true


# Windows can briefly deny a rename while another process has the staging
# folder or one of its newly written files open. Only retry activation of
# the already verified pack, without reopening the archive or changing load order.
func _activate() -> bool:
    var attempts := 9 if OS.has_feature("windows") else 1
    for attempt in range(attempts):
        if DirAccess.rename_absolute(stage, installed) == OK:
            return true
        if attempt + 1 < attempts:
            OS.delay_msec(25)
    return false
