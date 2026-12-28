# Every event of every map but New Phlan's and the Slums' through the game's
# town screen, from the saves opengold_expedition_tests writes one step from
# each event's squares (FIXTURES/area-events, a sample). This check takes
# every SHARDS-th save in name order, from the SHARD-th, so SHARDS checks take
# them all between them. Godot's user data goes to WORK.
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/home")
file(GLOB saves "${FIXTURES}/area-events/area*.ogs")
if(NOT saves)
    message(FATAL_ERROR "opengold_expedition_tests did not write the other maps' event fixtures")
endif()
foreach(variable HOME APPDATA XDG_DATA_HOME)
    set(ENV{${variable}} "${WORK}/home")
endforeach()
set(ENV{OPENGOLD_SETTINGS_FILE} "${WORK}/home/settings.cfg")
set(ENV{OPENGOLD_LANG} en)
# The limit catches a hang. Alone the events take about six minutes; beside
# the rest of the suite they took more than eight on Windows (#279).
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
    "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/area_events_tests.gd"
    "-DEXPECTED=Events passed" -DTEST_TIMEOUT=1200
    "-DARGS=--fixtures=${FIXTURES}/area-events;--sample=${SHARDS};--offset=${SHARD};--finish-fights;--full-branches=1"
    -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "An event of another map misbehaves")
endif()
file(REMOVE_RECURSE "${WORK}")
