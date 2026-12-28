extends Logger

# The engine's errors between OS.add_logger and OS.remove_logger, such as a
# signal connected twice.
var messages: Array[String] = []

func _log_error(_function: String, _file: String, _line: int, code: String, rationale: String, _editor_notify: bool, _error_type: int, _script_backtraces: Array[ScriptBacktrace]) -> void:
	messages.append(rationale if not rationale.is_empty() else code)
