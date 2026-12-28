extends RichTextLabel

# The active passage belongs to the current prompt. The retained lines also
# serve as the player-readable transcript written beside a campaign save.
var _current := ""
var _lines: Array[String] = []
var _line_sizes := PackedInt32Array()
var _first := 0
var _bytes := 0
var _limit := 512 * 1024


func _ready() -> void:
    _limit = GameLifecycle.dialogue_history_limit_bytes()


func current_passage() -> String:
    return _current


func history_text() -> String:
    return "\n".join(_lines.slice(_first))


func reset_history() -> void:
    _current = ""
    _clear_history()


func _clear_history() -> void:
    _lines.clear()
    _line_sizes.clear()
    _first = 0
    _bytes = 0
    clear()


func restore_history(transcript: String) -> void:
    # The campaign is already restored and has supplied its current passage.
    # Keep that passage for the prompt and duplicate detection.
    _clear_history()
    if not transcript.is_empty():
        _append_lines(transcript)
        _evict_old_lines()
        add_text(history_text())
        get_content_height()
        get_v_scroll_bar().value = get_v_scroll_bar().max_value


func set_history_limit(bytes: int) -> void:
    _limit = maxi(1, bytes)
    var previous_count := _lines.size() - _first
    var removed := _evict_old_lines()
    _remove_paragraphs(removed, previous_count)


func show_passage(passage: String) -> void:
    if passage == _current:
        return
    var addition := passage
    if not _current.is_empty() and passage.begins_with(_current + "\n"):
        addition = passage.substr(_current.length() + 1)
    _current = passage
    if addition.is_empty():
        return
    var old_height := get_content_height()
    var scroll := get_v_scroll_bar()
    var previous := scroll.value
    var reading_earlier := previous < scroll.max_value - scroll.page - 2
    var previous_count := _lines.size() - _first
    _append_lines(addition)
    var removed := _evict_old_lines()
    _remove_paragraphs(removed, previous_count)
    var scroll_offset := get_content_height() - old_height
    var still_visible := maxi(0, previous_count - removed)
    var appended := "\n".join(_lines.slice(_first + still_visible))
    add_text(("\n" if still_visible else "") + appended)
    get_content_height()
    if reading_earlier:
        scroll.value = maxf(0.0, previous + scroll_offset)
    else:
        scroll.value = scroll.max_value - scroll.page


func _append_lines(text: String) -> void:
    for line in text.split("\n"):
        var utf8 := line.to_utf8_buffer()
        if utf8.size() >= _limit:
            # Keep the newest end of an oversized line. Start at a character
            # boundary so the file and the rendered line stay valid UTF-8.
            var start := utf8.size() - _limit + 1
            while start < utf8.size() and (utf8[start] & 0xc0) == 0x80:
                start += 1
            utf8 = utf8.slice(start)
            line = utf8.get_string_from_utf8()
        _lines.append(line)
        _line_sizes.append(utf8.size() + 1)
        _bytes += utf8.size() + 1


func _evict_old_lines() -> int:
    var old_first := _first
    while _bytes > _limit:
        _bytes -= _line_sizes[_first]
        _lines[_first] = ""
        _first += 1
    var removed := _first - old_first
    # Release space in the backing arrays occasionally rather than shifting
    # every retained line each time the FIFO advances.
    if _first >= 1024 and _first * 2 >= _lines.size():
        _lines = _lines.slice(_first)
        _line_sizes = _line_sizes.slice(_first)
        _first = 0
    return removed


func _remove_paragraphs(removed: int, previous_count: int) -> void:
    if removed == 0:
        return
    if removed >= previous_count:
        clear()
    else:
        for index in removed:
            remove_paragraph(0, index < removed - 1)
