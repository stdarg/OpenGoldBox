# One Godot check with original files; skipped when Pool of Radiance's are
# not found (find_games.cmake). Godot's user data goes to WORK, so checks do
# not share saves with each other or with the player's own game.
#
# CHECK_FLAG runs a check built into SCENE (the character-creation scene by
# default); otherwise SCRIPT names a tests/*.gd check. KEEP_WORK reuses the user data another check
# left in WORK, for a check that reads back what that one saved.
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
if(NOT KEEP_WORK)
    file(REMOVE_RECURSE "${WORK}")
endif()
file(MAKE_DIRECTORY "${WORK}/home")
foreach(variable HOME APPDATA XDG_DATA_HOME)
    set(ENV{${variable}} "${WORK}/home")
endforeach()
set(ENV{OPENGOLD_SETTINGS_FILE} "${WORK}/home/settings.cfg")
set(ENV{OPENGOLD_LANG} en)

if(NOT DEFINED SCENE)
    set(SCENE res://scenes/character_creation.tscn)
endif()
# A check that makes many characters sets a longer limit (TEST_TIMEOUT).
if(NOT DEFINED TEST_TIMEOUT)
    set(TEST_TIMEOUT 300)
endif()
if(DEFINED CHECK_FLAG)
    # --fixed-fps: no sleep between frames, as in run_godot_test.cmake.
    execute_process(
        COMMAND "${GODOT}" --headless --fixed-fps 60 --path "${PROJECT}" "${SCENE}"
        -- ${CHECK_FLAG} ${ARGS}
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors TIMEOUT "${TEST_TIMEOUT}")
    message("${output}${errors}")
    # EXPECTED is literal text ("C++" would not compile as a regular expression).
    string(FIND "${output}" "${EXPECTED}" expected_at)
    if(NOT result STREQUAL "0" OR expected_at EQUAL -1 OR
            "${output}${errors}" MATCHES "SCRIPT ERROR")
        message(FATAL_ERROR "Godot check failed (${result}): ${CHECK_FLAG}")
    endif()
else()
    execute_process(
        COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
        "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/${SCRIPT}.gd" "-DEXPECTED=${EXPECTED}"
        "-DARGS=${ARGS}" "-DGODOT_ARGS=${GODOT_ARGS}" "-DGRAPHICAL=${GRAPHICAL}"
        "-DTEST_TIMEOUT=${TEST_TIMEOUT}"
        -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
        RESULT_VARIABLE result)
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "Godot check failed: ${SCRIPT}")
    endif()
endif()
