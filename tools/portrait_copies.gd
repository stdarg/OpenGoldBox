extends SceneTree

# Makes a smaller JPEG copy of each portrait in an art folder, for the screens
# that show one in a box far smaller than the original. The zoom reads the
# original. A copy is named for its original's contents
# (PortraitCatalog::small_copy), so a changed original never shows an old one.
# The hash is MD5: it only names a cache entry, and it reads three times faster
# than SHA-256.
#
#   godot --headless --script tools/portrait_copies.gd -- <art folder>/portraits <copies folder>

# PortraitCatalog::small_copy_size.
const SIZE := 600
const QUALITY := 0.9


func _initialize() -> void:
    var arguments := OS.get_cmdline_user_args()
    if arguments.size() != 2 or not DirAccess.dir_exists_absolute(arguments[0]):
        printerr("Portrait copies need the portraits folder and a folder for the copies")
        quit(1)
        return
    quit(0 if make_copies(arguments[0], arguments[1]) else 1)


func make_copies(portraits: String, copies: String) -> bool:
    DirAccess.make_dir_recursive_absolute(copies)
    # Godot neither imports nor exports what this folder holds.
    if FileAccess.open(copies.path_join(".gdignore"), FileAccess.WRITE) == null:
        printerr("Cannot write into ", copies)
        return false
    var wanted := {}
    var made := 0
    var good := true
    for file in DirAccess.get_files_at(portraits):
        if file.get_extension() != "png":
            continue
        var original := portraits.path_join(file)
        var copy := FileAccess.get_md5(original) + ".jpg"
        wanted[copy] = true
        if FileAccess.file_exists(copies.path_join(copy)):
            continue
        var image := Image.load_from_file(original)
        if image == null:
            printerr("Cannot read portrait ", original)
            good = false
            continue
        # JPEG has no alpha, so a see-through portrait is shown from its original.
        if image.detect_alpha() != Image.ALPHA_NONE:
            continue
        var scale := minf(1.0, float(SIZE) / maxi(image.get_width(), image.get_height()))
        image.resize(roundi(image.get_width() * scale), roundi(image.get_height() * scale),
            Image.INTERPOLATE_LANCZOS)
        if image.save_jpg(copies.path_join(copy), QUALITY) != OK:
            printerr("Cannot write portrait copy ", copy)
            good = false
            continue
        made += 1
    # A copy whose original is gone or changed would otherwise stay.
    for file in DirAccess.get_files_at(copies):
        if file.get_extension() == "jpg" and not wanted.has(file):
            DirAccess.remove_absolute(copies.path_join(file))
    print("Portrait copies: ", made, " made for ", wanted.size(), " portraits")
    return good
