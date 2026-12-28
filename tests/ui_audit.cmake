# The UI audit with original files: opengold_expedition_tests writes fresh
# Slums saves, so the town, a story choice and a campaign fight are audited
# with the current rules, along with character creation and the party.
# PART names the part of the audit this check makes (the script's --part).
# Godot's user data goes to WORK.
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/home")
set(fixtures "${FIXTURES}/slums")

if(NOT EXISTS "${fixtures}/hobgoblins.ogs")
    message(FATAL_ERROR "opengold_expedition_fixtures did not write the Slums fixtures")
endif()

# The audit reads the saves from where the expedition test wrote them.
set(ENV{OPENGOLD_SLUMS_FIXTURES} "${fixtures}")
foreach(variable HOME APPDATA XDG_DATA_HOME)
    set(ENV{${variable}} "${WORK}/home")
endforeach()
set(ENV{OPENGOLD_SETTINGS_FILE} "${WORK}/home/settings.cfg")
set(ENV{OPENGOLD_LANG} en)
# The screens the part must have audited; the 200% pass alone audits the
# game picker by keyboard and the fight's conditions.
set(screens "creation-4.*party.*town.*story.*campaign-combat.*campaign-combat-quick")
if(PART STREQUAL "large-text")
    string(APPEND screens ".*keyboard-game-picker.*combat-conditions")
endif()
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
    "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/ui_audit.gd"
    "-DEXPECTED=UI audit passed:.*${screens}" -DTEST_TIMEOUT=900
    "-DARGS=--playtest-fixtures=${PLAYTEST_FIXTURES};--part=${PART}"
    -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "The UI audit failed")
endif()
file(REMOVE_RECURSE "${WORK}")
