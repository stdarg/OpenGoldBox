#!/usr/bin/env bash
# Builds the editor and runs its headless check (godot/test_editor.gd).
# Godot exits 0 when a script fails to load, so the pass line decides.
set -euo pipefail
tool_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$tool_dir/../../build/creature-stats-editor/project"
mkdir -p "$project_dir"
cp "$tool_dir/godot/test_editor.gd" "$project_dir/"
log="$(mktemp)"
trap 'rm -f "$log"' EXIT
"$tool_dir/run.sh" "${1:-}" --headless --script res://test_editor.gd 2>&1 | tee "$log"
grep -q '^Creature Stats Editor checks: passed$' "$log"
