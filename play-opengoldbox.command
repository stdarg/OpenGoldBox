#!/bin/sh
# Builds the game without its tests into mac-package/OpenGoldBox.app, then
# starts it. Made for a desktop shortcut: double-click it, or a link to it, in
# Finder. Terminal shows the build; its window closes once the game starts and
# stays open only when something goes wrong.

# Terminal may run under Rosetta, which makes Godot run as Intel code too and
# stop on an alert; the build runs as the Mac's own code.
if [ "$(sysctl -n sysctl.proc_translated 2>/dev/null)" = 1 ]; then
    exec arch -arm64 /bin/sh "$0" "$@"
fi
cd "$(dirname "$(realpath "$0")")" || exit 1
# Finder starts this without the shell's own profile on some setups.
PATH="$PATH:/opt/homebrew/bin:/usr/local/bin"

failed() {
    echo
    echo "$1"
    echo "Press Return to close this window."
    read -r _
    exit 1
}

if pgrep -f "^$PWD/mac-package/OpenGoldBox.app/Contents/MacOS/" >/dev/null; then
    failed "OpenGoldBox is running. Quit it first: a rebuilt game under a running one breaks it."
fi
command -v cmake >/dev/null 2>&1 || failed "cmake was not found. See docs/PROJECT-REFERENCE.md."

echo "Building OpenGoldBox..."
# A renamed or moved checkout leaves a build folder CMake refuses to reuse.
cmake -DBUILD_DIR=build/macos-universal -P cmake/remove_moved_build_dir.cmake ||
    failed "The old build folder could not be deleted. The messages above say why."
cmake --preset macos-universal -Werror=dev -Werror=deprecated >/dev/null ||
    failed "The game could not be configured. The messages above say why."
cmake --build --preset macos-universal --target OpenGoldBox --parallel "$(sysctl -n hw.ncpu)" ||
    failed "The game could not be built. The messages above say why."
open mac-package/OpenGoldBox.app || failed "The game could not be started."

# Close this Terminal window once this script has ended.
terminal=$(tty)
(sleep 1; osascript -e "tell application \"Terminal\"
    repeat with w in windows
        repeat with t in tabs of w
            if tty of t is \"$terminal\" then
                close w
                return
            end if
        end repeat
    end repeat
end tell") >/dev/null 2>&1 &
exit 0
