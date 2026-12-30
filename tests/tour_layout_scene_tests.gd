extends SceneTree

# The exploration screen's containers at each window size the game supports,
# exploring and shopping, and in each kind of prompt: nothing overlaps or leaves
# the window, the view keeps the original's 5:6 shape and the map is square.
const SIZES := [Vector2i(1120, 800), Vector2i(1440, 900), Vector2i(1600, 900), Vector2i(1600, 1000), Vector2i(1920, 1080)]

func _initialize() -> void:
    call_deferred("run_checks")

func fail(message: String) -> void:
    push_error(message)
    quit(1)

func rect(scene: Control, name: String) -> Rect2:
    return (scene.get_node("%" + name) as Control).get_global_rect()

func settle() -> void:
    for frame in range(3):
        await process_frame

func check_minimap_legend(scene: Control, grow_text: bool) -> void:
    var legend: Container = scene.get_node("%MinimapLegend")
    legend.show()
    var cards := range(6).map(func(slot: int) -> Button: return scene.get_node("%PartyList/Rows/Member" + str(slot)))
    for card: Button in cards:
        card.show()
    var colors := ["40F676", "BB70FF", "4693FF", "FF9B3D", "FF4F83", "F6E437", "31E5F2"]
    for index in colors.size():
        var swatch := legend.get_child(index).get_child(0) as ColorRect
        if not swatch.color.is_equal_approx(Color(colors[index])):
            return fail("Minimap legend color %d must match its approved swatch" % index)
    var display := root.get_node("DisplayLayout")
    if grow_text:
        display.set_text_size(200)
    await settle()
    scene.get_node("Layout").call("fit_party_columns")
    await settle()
    var letters := ["S", "T", "C", "I", "V", "H", "G"]
    var names := ["Shops", "Temples", "Civic", "Inns", "Taverns", "Training", "Travel"]
    var places: Array[Rect2] = []
    for index in legend.get_child_count():
        var entry := legend.get_child(index) as HBoxContainer
        var bounds := entry.get_global_rect()
        var swatch: ColorRect = entry.get_child(0)
        var label: Label = entry.get_child(1)
        if not bounds.encloses(swatch.get_global_rect()) or not bounds.encloses(label.get_global_rect()) \
                or swatch.get_global_rect().end.x >= label.get_global_rect().position.x \
                or label.size.x < label.get_minimum_size().x:
            return fail("Each minimap legend entry must keep its swatch and label together")
        if label.text != "%s %s" % [letters[index], names[index]]:
            return fail("Minimap legend entry %d reads %s" % [index, label.text])
        if not legend.get_global_rect().grow(1).encloses(bounds) or not root.get_visible_rect().encloses(bounds):
            return fail("Minimap legend entry %s leaves the key: %s" % [label.text, bounds])
        for place in places:
            if place.intersects(bounds):
                return fail("Minimap legend entry %s covers another: %s %s" % [label.text, bounds, place])
        places.append(bounds)
    var row_bottom := places[0].end.y
    var row_gaps := 0
    for index in range(1, places.size()):
        var place := places[index]
        var previous := places[index - 1]
        if is_equal_approx(place.position.y, previous.position.y):
            if place.position.x - previous.end.x < 10.0:
                return fail("Minimap legend swatches need space from the preceding entry")
            row_bottom = maxf(row_bottom, place.end.y)
        else:
            if absf(place.position.y - row_bottom) > 0.5:
                return fail("Minimap legend rows should meet with no vertical gap: %s %s" % [row_bottom, place])
            row_bottom = place.end.y
            row_gaps += 1
    if not grow_text and row_gaps != 2:
        return fail("The minimap legend must have three rows at the reference text size")
    var map := rect(scene, "MapBounds")
    var widest: float = places.map(func(place: Rect2) -> float: return place.size.x).max()
    var column_span: float = 3 * widest + 2 * float(legend.get_theme_constant("h_separation"))
    if grow_text:
        var layout := "map=%s legend=%s minimum=%s column span=%s entries=%s" % [
            map, legend.get_global_rect(), legend.get_combined_minimum_size(), column_span, places]
        display.set_text_size(100)
        await settle()
        if is_equal_approx(places[2].position.y, places[0].position.y):
            return fail("Large minimap legend text should wrap at the narrow window size: " + layout)
    elif map.size.x >= column_span:
        for index in places.size():
            if not is_equal_approx(places[index].position.x, places[index % 3].position.x) \
                    or not is_equal_approx(places[index].position.y, places[index - index % 3].position.y):
                return fail("The minimap legend must stand in three columns: %s" % [places])
        var middle := places[1].merge(places[4])
        if absf(places[0].position.x - map.position.x) > 1.0 \
                or absf(middle.get_center().x - map.get_center().x) > 1.0 \
                or absf(places[5].end.x - map.end.x) > 1.0:
            return fail("The minimap legend columns must align with the map's left, center and right: %s %s" % [map, places])
        if (scene.get_node("%PartyList/Rows") as GridContainer).columns != 2:
            return fail("The minimap legend must leave the party two columns")
    for card: Button in cards:
        card.hide()
    legend.hide()

func check_ranks(scene: Control) -> void:
    var rows: GridContainer = scene.get_node("%PartyList/Rows")
    for count: int in [6, 8]:
        for index in range(8):
            (rows.get_node("Member%d" % index) as Button).visible = index < count
        scene.get_node("Layout").call("fit_party_columns")
        await settle()
        var readout: Label = scene.get_node("%Coordinates")
        var map := rect(scene, "MapBounds")
        var front: Label = rows.get_node("FrontRank")
        var rear: Label = rows.get_node("RearRank")
        var half := count >> 1
        var portrait: Rect2 = rows.get_node("Member0").portrait_rect()
        if portrait.size != Vector2(120, 120):
            fail("The exploration portrait stays at its approved size with %d members" % count)
            return
        if not front.visible or not rear.visible:
            fail("A populated party must label both ranks")
            return
        var top_card: Button = rows.get_node("Member0")
        if absf(readout.get_global_rect().position.y - front.get_global_rect().position.y) > 1.0 \
                or absf(map.position.y - top_card.get_global_rect().position.y) > 1.0:
            fail("Minimap %s and readout %s must align with card %s and heading %s" %
                [map, readout.get_global_rect(), top_card.get_global_rect(), front.get_global_rect()])
            return
        var rear_card: Button = rows.get_node("Member%d" % half)
        for pair in [[front, top_card], [rear, rear_card]]:
            var heading: Label = pair[0]
            var card: Button = pair[1]
            var line_bottom := heading.get_global_rect().end.y - heading.get_theme_stylebox("normal").get_margin(SIDE_BOTTOM)
            if heading.vertical_alignment != VERTICAL_ALIGNMENT_BOTTOM or \
                    absf(card.get_global_rect().position.y - line_bottom - 10.0) > 1.0:
                return fail("%s must sit ten pixels above its first card: heading %s, line bottom %s, card %s, alignment %s" %
                    [heading.name, heading.get_global_rect(), line_bottom, card.get_global_rect(), heading.vertical_alignment])
        if rows.columns == 2 and absf(front.get_global_rect().end.y - rear.get_global_rect().end.y) > 1.0:
            return fail("Front and Rear Rank must share a baseline: %s and %s" %
                [front.get_global_rect(), rear.get_global_rect()])
        if rows.columns == 2:
            for index in range(half):
                var first: Button = rows.get_node("Member%d" % index)
                var second: Button = rows.get_node("Member%d" % (index + half))
                if first.position.x != front.position.x or second.position.x != rear.position.x \
                        or not is_equal_approx(first.position.y, second.position.y):
                    fail("Exploration cards read down the Front Rank, then down the Rear Rank")
                    return
        elif rear.get_index() != half + 1:
            fail("The narrow layout places the rear heading after the last front member")
            return
    for index in range(8):
        (rows.get_node("Member%d" % index) as Button).hide()

func run_checks() -> void:
    root.gui_embed_subwindows = true
    for dimensions in SIZES:
        root.size = dimensions
        var scene: Control = load("res://scenes/rolf_tour.tscn").instantiate()
        root.add_child(scene)
        await process_frame
        # The campaign host normally enables Menu on its embedded view.
        scene.get_node("%Menu").show()
        # Below zero it would draw under the character creator beneath the town.
        if (scene.get_node("Backdrop") as Control).z_index < 0:
            return fail("The town's backdrop draws under the screen it covers")
        var window := root.get_visible_rect()
        for shopping in [false, true]:
            scene.get_node("Layout").call("apply_layout", shopping)
            await settle()
            var view := rect(scene, "SceneBounds")
            var party := rect(scene, "PartyList")
            var map := rect(scene, "MapBounds")
            var dialogue := rect(scene, "DialogueBounds")
            if party.position.x < view.end.x or party.end.x > map.position.x:
                return fail("The party list covers the view or the map at %s" % dimensions)
            if dialogue.position.x < view.end.x or dialogue.position.y < maxf(party.end.y, map.end.y) \
                    or not is_equal_approx(dialogue.position.x, party.position.x) \
                    or not is_equal_approx(dialogue.end.x, map.end.x) or not window.encloses(dialogue):
                return fail("Dialogue must span the space below the roster and map at %s: %s" %
                    [dimensions, dialogue])
            if absf(view.size.x / view.size.y - 5.0 / 6.0) > 0.01 or absf(map.size.x - map.size.y) > 1.0:
                return fail("The view is not 5:6 or the map not square at %s: %s %s" % [dimensions, view, map])
            if absf(map.size.x - (scene.get_node("%MapBounds").get_parent() as Control).size.x) > 1.0:
                return fail("The map is not as wide as its column at %s" % dimensions)
            if (scene.get_node("%Footer") as Control).is_visible_in_tree():
                return fail("Ground exploration must not show the keyboard legend at %s" % dimensions)
            var toolbar := scene.get_node("%ExplorationActions")
            var turns := rect(scene, "Turns")
            var action_row := rect(scene, "ExplorationActions")
            var menu := rect(scene, "Menu")
            var gap: int = toolbar.get_parent().get_theme_constant("separation")
            var bottom_margin: int = scene.get_node("Layout").get_theme_constant("margin_bottom")
            if (scene.get_node("%Title") as Control).is_visible_in_tree() \
                    or action_row.end.y > turns.position.y \
                    or absf(action_row.get_center().x - view.get_center().x) > 1.0 \
                    or absf(turns.end.y - (window.end.y - bottom_margin)) > 1.0:
                return fail("Exploration actions must be above the bottom navigation keys: %s %s %s in %s" %
                    [view, action_row, turns, window])
            if absf(action_row.position.y - view.end.y - gap) > 1.0:
                return fail("Exploration actions must stand right under the view at %s: %s %s" % [dimensions, view, action_row])
            if absf(menu.position.y - action_row.end.y - gap) > 1.0 or absf(menu.get_center().x - view.get_center().x) > 1.0 \
                    or menu.end.y > turns.position.y or not menu.size.is_equal_approx(rect(scene, "Camp").size):
                return fail("Menu must have its own line under the actions at %s: %s %s" % [dimensions, action_row, menu])
            var preceding := Rect2()
            for action in ["Camp", "Cast", "Look", "Search", "Wait"]:
                if (scene.get_node("%" + action) as Button).get_parent() != toolbar:
                    return fail("%s is outside the exploration toolbar" % action)
                var bounds := rect(scene, action)
                if not bounds.size.is_equal_approx(rect(scene, "Camp").size):
                    return fail("%s differs in size from the other exploration actions" % action)
                if preceding.has_area() and is_equal_approx(bounds.position.y, preceding.position.y) \
                        and not is_equal_approx(bounds.position.x - preceding.end.x, float(toolbar.get_theme_constant("h_separation"))):
                    return fail("Exploration action spacing differs before %s" % action)
                if not window.encloses(bounds) or (preceding.has_area() and
                        (bounds.position.y < preceding.position.y or
                        (is_equal_approx(bounds.position.y, preceding.position.y) and
                        bounds.position.x < preceding.end.x))):
                    return fail("Exploration action %s precedes %s or leaves the window %s at %s: %s" %
                        [action, preceding, window, dimensions, bounds])
                preceding = bounds
            var menu_button: Button = scene.get_node("%Menu")
            if menu_button.text != "Menu" or menu_button.tooltip_text.get_slice("\n", 0) != "Key: Esc":
                return fail("Menu should show Escape in its tooltip")
            for name in ["Menu", "Continue", "Forward", "Right", "Inventory", "PartyList", "MapBounds"]:
                if not window.encloses(rect(scene, name)):
                    return fail("%s leaves the window at %s (shopping %s)" % [name, dimensions, shopping])
        await check_ranks(scene)
        scene.get_node("Layout").call("apply_layout", false)
        await check_minimap_legend(scene, false)
        if dimensions == SIZES[0]:
            await check_minimap_legend(scene, true)
        var box: Node = scene.get_node("%DialogueBounds")
        var choices: ItemList = scene.get_node("%Choices")
        choices.add_item("Go")
        choices.add_item("Stay")
        choices.visible = true
        box.call("show_mode", "shopping", true)
        await settle()
        var store_list := rect(scene, "Choices")
        var store_log := rect(scene, "ServiceLog")
        if store_list.end.y > store_log.position.y or not window.encloses(store_list) \
                or not window.encloses(store_log) or store_log.position.x >= store_list.position.x:
            return fail("The shop must have a separate full-width log below its stock at %s: %s %s" %
                [dimensions, store_list, store_log])
        box.call("show_mode", "multiple")
        box.call("show_passage", "The city guard asks the party to leave.")
        await settle()
        var modal: Window = scene.get_node("%ChoiceModal")
        var modal_rect := Rect2(Vector2(modal.position), Vector2(modal.size))
        var pane := rect(scene, "DialogueBounds")
        if not modal.visible or choices.get_window() != modal \
                or not window.encloses(modal_rect) or not modal_rect.intersects(pane) \
                or modal_rect.size.x >= pane.size.x:
            return fail("A content-sized choice modal must open over the dialogue: %s in %s" %
                [modal_rect, pane])
        box.call("show_mode", "normal")
        choices.hide()
        var history: RichTextLabel = scene.get_node("%Dialogue")
        for line in range(80):
            box.call("show_passage", "Dialogue history %d" % line)
        await settle()
        var bar := history.get_v_scroll_bar()
        if modal.visible or not history.get_parsed_text().contains("Dialogue history 0") \
                or not history.get_parsed_text().ends_with("Dialogue history 79") \
                or bar.max_value <= bar.page or bar.value < bar.max_value - bar.page - 1:
            return fail("Dialogue history must survive the choice modal and scroll to the latest line")
        bar.value = 0
        box.call("show_passage", "Dialogue history 80")
        await settle()
        if bar.value != 0:
            return fail("New dialogue must preserve the reader's scrollback position")
        var inventory := scene.get_node("InventoryPanel") as Control
        inventory.show()
        inventory.get_node("%OriginalActions").show()
        await settle()
        var previous := Rect2()
        for control in ["Halve", "Join", "Trade"]:
            var button := inventory.get_node("%" + control) as Button
            var bounds := button.get_global_rect()
            if button.focus_mode == Control.FOCUS_NONE or not window.encloses(bounds) or previous.intersects(bounds):
                return fail("The inventory's %s control is unreachable at %s" % [control, dimensions])
            previous = bounds
        if not inventory.get_node("%TradePopup") is PopupPanel or not inventory.get_node("%TradeRecipients") is ItemList:
            return fail("Trade needs its recipient menu")
        if dimensions == Vector2i(1120, 800):
            inventory.hide()
            var display := root.get_node("DisplayLayout")
            display.set_text_size(200)
            await settle()
            var controls: Rect2 = scene.get_node("%ExplorationActions").get_global_rect()
            controls = controls.merge(rect(scene, "Menu"))
            for name in ["Camp", "Cast", "Look", "Search", "Wait", "Menu"]:
                if not scene.get_node("%" + name).is_visible_in_tree() or not controls.grow(1).encloses(rect(scene, name)) \
                        or not root.get_visible_rect().encloses(rect(scene, name)) \
                        or not rect(scene, name).size.is_equal_approx(rect(scene, "Camp").size):
                    return fail("%s is clipped at 200%%: %s in %s, window %s" % [
                        name, rect(scene, name), controls, root.get_visible_rect()])
            var layout := scene.get_node("Layout")
            var keys := rect(scene, "Turns")
            var bottom: int = layout.get_theme_constant("margin_bottom")
            if controls.end.y > keys.position.y or absf(keys.end.y - (window.end.y - bottom)) > 1.0:
                return fail("Wrapped exploration actions must stay above the bottom navigation keys")
            var locale := TranslationServer.get_locale()
            TranslationServer.set_locale("fr")
            for overland in [false, true]:
                layout.call("set_overland_navigation", overland)
                await settle()
                var down: Button = scene.get_node("%TurnAround")
                var expected := "↓ Move south" if overland else "↓ Turn around"
                if down.text != down.tr(expected):
                    return fail("The down key must show the action for the current exploration view")
                for name in ["Forward", "Left", "TurnAround", "Right"]:
                    var key: Button = scene.get_node("%" + name)
                    if not window.encloses(key.get_global_rect()) or key.theme_type_variation != &"NavigationKeycap":
                        return fail("Navigation key %s must fit and use the keyboard style" % name)
                    var font := key.get_theme_font("font")
                    var padding := key.get_theme_stylebox("normal").get_minimum_size()
                    var size := font.get_multiline_string_size(key.tr(key.text), HORIZONTAL_ALIGNMENT_CENTER,
                        key.size.x - padding.x, key.get_theme_font_size("font_size"),
                        TextServer.BREAK_MANDATORY | TextServer.BREAK_WORD_BOUND | TextServer.BREAK_ADAPTIVE)
                    if size.y + padding.y > key.size.y:
                        return fail("Navigation key %s clips its French label at 200%%" % name)
            await check_ranks(scene)
            TranslationServer.set_locale(locale)
            display.set_text_size(100)
            await settle()
        scene.queue_free()
        await process_frame
    print("Tour layout scene passed")
    quit(0)
