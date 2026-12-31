extends RefCounted

# A save completes on the worker's wall clock, including in fixed-FPS checks.
# The file changes before the worker has finished, so wait for the game too,
# and read the file only once the game is idle.
static func wait_for_write(tree: SceneTree, path: String, previous := PackedByteArray()) -> bool:
    var lifecycle := tree.root.get_node("ApplicationLifecycle") as GameLifecycle
    var deadline := Time.get_ticks_msec() + 30000
    var saving := true
    while Time.get_ticks_msec() < deadline:
        saving = lifecycle.saving_campaigns()
        if (not saving and FileAccess.file_exists(path)
                and FileAccess.get_file_as_bytes(path) != previous):
            await tree.process_frame
            return true
        await tree.process_frame
    push_error(("The game was still saving after 30 seconds: " if saving
        else "The game is idle and never changed ") + path)
    return false
