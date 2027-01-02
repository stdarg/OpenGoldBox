# New Phlan's hiring hall with original files: opengold_expedition_tests writes
# the original rules' new fighters inside the training hall, and a fresh Godot
# game loads them through Load game, walks them into the arena and hires the
# arena master's candidates. Godot's user data goes to WORK.
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/home")
set(fixture "${FIXTURES}/original-hall.ogs")

if(NOT EXISTS "${fixture}")
    message(FATAL_ERROR "opengold_expedition_fixtures did not write the original hall fixture")
endif()

foreach(variable HOME APPDATA XDG_DATA_HOME)
    set(ENV{${variable}} "${WORK}/home")
endforeach()
set(ENV{OPENGOLD_SETTINGS_FILE} "${WORK}/home/settings.cfg")
set(ENV{OPENGOLD_LANG} en)
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
    "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/hiring_hall_tests.gd"
    "-DEXPECTED=Hiring hall checks passed" -DTEST_TIMEOUT=300
    "-DARGS=--hall-fixture=${fixture}"
    -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "The hiring hall's offers failed in the game")
endif()
file(REMOVE_RECURSE "${WORK}")
