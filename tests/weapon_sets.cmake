# The Slums' four orcs with original files: opengold_expedition_tests writes the
# party beside them, and a fresh Godot game loads it through Load game and
# fights them until one shoots. Godot's user data goes to WORK. SCRIPT and
# EXPECTED name another check of the same party (sheet_keys_tests).
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/home")
set(fixtures "${FIXTURES}/slums")

if(NOT EXISTS "${fixtures}/orcs.ogs")
    message(FATAL_ERROR "opengold_expedition_fixtures did not write the Slums fixtures")
endif()

set(arguments "--slums-fixture=${fixtures}/orcs.ogs")

if(NOT DEFINED SCRIPT)
    set(SCRIPT weapon_set_tests)
    set(EXPECTED "Weapon set checks passed")
    list(APPEND arguments --fixed-seed)
endif()

foreach(variable HOME APPDATA XDG_DATA_HOME)
    set(ENV{${variable}} "${WORK}/home")
endforeach()
set(ENV{OPENGOLD_SETTINGS_FILE} "${WORK}/home/settings.cfg")
set(ENV{OPENGOLD_LANG} en)
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
    "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/${SCRIPT}.gd"
    "-DEXPECTED=${EXPECTED}" -DTEST_TIMEOUT=270
    -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps;60"
    "-DARGS=${arguments}"
    -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "The checks failed: ${SCRIPT}")
endif()
file(REMOVE_RECURSE "${WORK}")
