# The training hall service with original files: opengold_expedition_tests writes
# a party at the Fighters' hall, and a fresh Godot game loads it through Load
# game, answers YES and buys from the list. Then the original rules' parties
# it writes at each hall's door train from the lists of members
# (training_hall_picker_tests.gd). Godot's user data goes to WORK.
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/home")
set(fixture "${FIXTURES}/hall.ogs")

if(NOT EXISTS "${fixture}")
    message(FATAL_ERROR "opengold_expedition_fixtures did not write the hall fixture")
endif()

foreach(variable HOME APPDATA XDG_DATA_HOME)
    set(ENV{${variable}} "${WORK}/home")
endforeach()
set(ENV{OPENGOLD_SETTINGS_FILE} "${WORK}/home/settings.cfg")
set(ENV{OPENGOLD_LANG} en)
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
    "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/training_hall_view_tests.gd"
    "-DEXPECTED=Training hall view checks passed" -DTEST_TIMEOUT=240
    "-DARGS=--hall-fixture=${fixture};--recruit-fixtures=${FIXTURES}/recruits"
    -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "The training hall's services failed in the game")
endif()

# The original rules' halls list only whom they train (#1462): once with Pool
# of Radiance's Enable Paladins as a new player has it, on, and once with the
# settings file turning it off.
if(NOT EXISTS "${FIXTURES}/hall-picker/clerics.ogs")
    message(FATAL_ERROR "opengold_expedition_fixtures did not write the hall picker fixtures")
endif()
foreach(paladins on off)
    file(REMOVE_RECURSE "${WORK}/home")
    file(MAKE_DIRECTORY "${WORK}/home")
    set(arguments "--hall-fixtures=${FIXTURES}/hall-picker")
    if(paladins STREQUAL "off")
        file(WRITE "${WORK}/home/settings.cfg" "[pool_of_radiance]\n\nenable_paladins=\"off\"\n")
        list(APPEND arguments --paladins-off)
    endif()
    execute_process(
        COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
        "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/training_hall_picker_tests.gd"
        "-DEXPECTED=Training hall picker checks passed: Paladins ${paladins}" -DTEST_TIMEOUT=240
        "-DARGS=${arguments}"
        -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
        RESULT_VARIABLE result)
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "The halls' lists of members failed in the game, Paladins ${paladins}")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
