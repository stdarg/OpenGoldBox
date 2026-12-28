extends SceneTree

# Makes a smaller JPEG copy of each portrait in an art folder, for the screens
# that show one in a box far smaller than the original. The zoom reads the
# original. A copy is made again when its original's contents change.
#
#   godot --headless --script tools/portrait_copies.gd -- <art folder>/portraits

const SIZE := 600
const QUALITY := 0.9
const FOLDER := "small"
# The original's hash for each copy, so that an unchanged one is left alone.
const SOURCES := "sources.json"


func _initialize() -> void:
    var arguments := OS.get_cmdline_user_args()
    if arguments.size() != 1 or not DirAccess.dir_exists_absolute(arguments[0]):
        printerr("Portrait copies need the portraits folder")
        quit(1)
        return
    quit(0 if make_copies(arguments[0]) else 1)


func make_copies(portraits: String) -> bool:
    var copies := portraits.path_join(FOLDER)
    DirAccess.make_dir_recursive_absolute(copies)
    var sources_path := copies.path_join(SOURCES)
    var known := {}
    if FileAccess.file_exists(sources_path):
        var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(sources_path))
        if parsed is Dictionary:
            known = parsed
    var sources := {}
    var made := 0
    var good := true
    for file in DirAccess.get_files_at(portraits):
        if file.get_extension() != "png":
            continue
        var original := portraits.path_join(file)
        var copy := copies.path_join(file.get_basename() + ".jpg")
        var hash := FileAccess.get_sha256(original)
        if known.get(file) == hash and FileAccess.file_exists(copy):
            sources[file] = hash
            continue
        var image := Image.load_from_file(original)
        if image == null:
            printerr("Cannot read portrait ", original)
            good = false
            continue
        image.resize(mini(SIZE, image.get_width()), mini(SIZE, image.get_height()),
            Image.INTERPOLATE_LANCZOS)
        if image.save_jpg(copy, QUALITY) != OK:
            printerr("Cannot write portrait copy ", copy)
            good = false
            continue
        sources[file] = hash
        made += 1
    # A copy whose original is gone would otherwise stay.
    for file in DirAccess.get_files_at(copies):
        if file.get_extension() == "jpg" and not sources.has(file.get_basename() + ".png"):
            DirAccess.remove_absolute(copies.path_join(file))
    var out := FileAccess.open(sources_path, FileAccess.WRITE)
    if out == null:
        printerr("Cannot write ", sources_path)
        return false
    out.store_string(JSON.stringify(sources, "", true))
    print("Portrait copies: ", made, " made, ", sources.size(), " current")
    return good
