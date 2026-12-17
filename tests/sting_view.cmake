# Pool of Radiance's STING commands with original files: the game runs
# tests/sting_view_tests.gd three times, launched with --sting --game=POOLRAD,
# launched with nothing, and launched with --game=POOLRAD alone. Only the
# first may answer J at the hall and Alt+X in a fight; each run loads its
# hall from a save. Godot's user data goes to WORK.
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
set(hall "${FIXTURES}/original-hall.ogs")
if(NOT EXISTS "${hall}")
    message(FATAL_ERROR "opengold_expedition_fixtures did not write the original hall fixture")
endif()
if(NOT EXISTS "${COMBAT_FIXTURE}")
    message(FATAL_ERROR "opengold_original_combat_tests did not write ${COMBAT_FIXTURE}")
endif()

set(fixtures "--hall-fixture=${hall}" "--combat-fixture=${COMBAT_FIXTURE}")
foreach(launch on off pool)
    file(REMOVE_RECURSE "${WORK}")
    file(MAKE_DIRECTORY "${WORK}/home")
    foreach(variable HOME APPDATA XDG_DATA_HOME)
        set(ENV{${variable}} "${WORK}/home")
    endforeach()
    set(ENV{OPENGOLD_SETTINGS_FILE} "${WORK}/home/settings.cfg")
    set(ENV{OPENGOLD_LANG} en)
    if(launch STREQUAL "on")
        set(arguments --sting --game=POOLRAD ${fixtures})
        set(expected "STING checks passed: on")
    elseif(launch STREQUAL "pool")
        set(arguments --game=POOLRAD ${fixtures})
        set(expected "STING checks passed: off")
    else()
        set(arguments ${fixtures})
        set(expected "STING checks passed: off")
    endif()
    execute_process(
        COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
        "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/sting_view_tests.gd"
        "-DEXPECTED=${expected}" -DTEST_TIMEOUT=120 "-DARGS=${arguments}"
        -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
        RESULT_VARIABLE result)
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "The STING check failed, launched ${launch}")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
