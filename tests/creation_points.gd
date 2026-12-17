extends RefCounted

# Finish the interactive allocation before continuing a creation fixture.
# Choose a legal direction through the same stepper buttons as the player.
static func finish(tree: SceneTree) -> void:
    var page = tree.current_scene.get_node("Attributes")
    assert(page.is_visible_in_tree())
    if not page._data.rolled:
        page._buttons.Roll.pressed.emit()
    for attempt in range(7):
        if not page._buttons.Next.disabled:
            page._buttons.Next.pressed.emit()
            await tree.process_frame
            return
        var raising: bool = not page._data.deduct
        for i in 6:
            var arrow: Button = page._arrow(i, raising)
            if not arrow.disabled:
                arrow.pressed.emit()
                break
    assert(false, "Could not finish attribute allocation")
