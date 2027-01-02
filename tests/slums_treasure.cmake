include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/home")
foreach(variable HOME APPDATA XDG_DATA_HOME)
    set(ENV{${variable}} "${WORK}/home")
endforeach()
set(ENV{OPENGOLD_SETTINGS_FILE} "${WORK}/home/settings.cfg")
set(ENV{OPENGOLD_LANG} en)
file(WRITE "$ENV{OPENGOLD_SETTINGS_FILE}" "[game]\ndifficulty=\"easy\"\n")
set(args "--fixture=${FIXTURES}/slums-treasure.ogs;--fixed-seed")
set(expected "Slums treasure checks passed")
set(display)
set(test_timeout 120)
if(PORTAL_MARKERS)
    list(APPEND args --portal-markers)
    set(expected "Slums portal marker colors passed")
    set(display -DGRAPHICAL=ON)
    set(test_timeout 210)
endif()
if(SECRET_DOOR_PREVIEW)
    list(APPEND args --secret-door-preview)
    set(expected "Admin secret door preview passed")
    set(display -DGRAPHICAL=ON)
endif()
# The checks wait in frames. --fixed-fps makes a frame the same game time in a
# window as it is headless, however long the machine takes to draw it.
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
    "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/slums_treasure_tests.gd"
    "-DEXPECTED=${expected}" "-DTEST_TIMEOUT=${test_timeout}" ${display}
    "-DGODOT_ARGS=--fixed-fps;60" "-DARGS=${args}"
    -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "The Slums treasure check failed")
endif()
file(REMOVE_RECURSE "${WORK}")
