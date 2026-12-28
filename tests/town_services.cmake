# New Phlan's shops, temples and inns through the game's town screen, from the
# saves opengold_expedition_tests writes one step from each door
# (FIXTURES/town). SAVES names this check's share of them, as the script's
# --only or --except. Godot's user data goes to WORK.
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/home")
if(NOT EXISTS "${FIXTURES}/town/shop-9-13.ogs")
    message(FATAL_ERROR "opengold_expedition_fixtures did not write the town fixtures")
endif()
foreach(variable HOME APPDATA XDG_DATA_HOME)
    set(ENV{${variable}} "${WORK}/home")
endforeach()
set(ENV{OPENGOLD_SETTINGS_FILE} "${WORK}/home/settings.cfg")
# The shops as their data/shops records describe them: Original shops off
# (rogue_shop_tests checks the original's stock). A step takes six seconds,
# not the original's minute, so the temple's patients are still blind and
# poisoned, conditions of a minute, once they have stepped in.
file(WRITE "${WORK}/home/settings.cfg"
     "[original_shops]\nPOOLRAD=\"off\"\n\n[step_time]\nPOOLRAD=6\n\n[interface]\nunits=\"imperial\"\n")
set(ENV{OPENGOLD_LANG} en)
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
    "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/town_services_tests.gd"
    "-DEXPECTED=Town services passed" -DTEST_TIMEOUT=1200
    "-DARGS=--fixtures=${FIXTURES}/town;${SAVES}"
    -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "New Phlan's shops, temples or inns misbehave")
endif()
file(REMOVE_RECURSE "${WORK}")
