extends RefCounted

# A save completes on the worker's wall clock, including in fixed-FPS checks.
# The file changes before the worker has finished, so wait for the game too.
static func wait_for_write(tree: SceneTree, path: String, previous := PackedByteArray()) -> bool:
    var lifecycle := tree.root.get_node("ApplicationLifecycle")
    var deadline := Time.get_ticks_msec() + 30000
    while Time.get_ticks_msec() < deadline:
        if (FileAccess.file_exists(path) and FileAccess.get_file_as_bytes(path) != previous
                and not lifecycle.saving_campaigns()):
            await tree.process_frame
            return true
        await tree.process_frame
    return false
