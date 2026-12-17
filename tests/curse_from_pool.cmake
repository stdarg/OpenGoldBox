# Curse's Add Character from Pool of Radiance and from the original games' saves
# on the party screen
# (curse_from_pool_tests.gd). Skipped unless Pool of Radiance's and Curse's
# files are found (find_games.cmake).
#
# FIXTURE_WRITER (opengold_original_creation_tests) writes a Pool of Radiance
# OpenGoldBox save and DOS characters for both games. The check's installations,
# settings.cfg and user data are all under WORK.
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD OR NOT DEFINED game_folder_CURSE)
    message("Skipped: Pool of Radiance's or Curse's files are not here")
    return()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/home")

# The importer looks in SAVE under each installation. Stage the game files
# at the top level and let the writer build new SAVE directories.
foreach(game POOLRAD CURSE)
    set(destination "${WORK}/games/${game}")
    file(MAKE_DIRECTORY "${destination}")
    file(GLOB game_files LIST_DIRECTORIES false "${game_folder_${game}}/*")
    foreach(source IN LISTS game_files)
        get_filename_component(filename "${source}" NAME)
        string(TOUPPER "${filename}" filename)
        if(NOT filename MATCHES "\\.(CHA|GUY|SAV|ITM|SPC|SWG|FX)$"
           AND NOT filename MATCHES "^SAVGAM[A-J]\\.DAT$")
            file(COPY "${source}" DESTINATION "${destination}")
        endif()
    endforeach()
endforeach()

set(fixture "${WORK}/pool-veterans.ogs")
execute_process(COMMAND "${FIXTURE_WRITER}" --write-curse-import-fixtures "${WORK}"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0" OR NOT EXISTS "${fixture}")
    message(FATAL_ERROR "The Curse import fixtures were not written (${result})")
endif()

foreach(variable HOME APPDATA XDG_DATA_HOME)
    set(ENV{${variable}} "${WORK}/home")
endforeach()
set(settings "${WORK}/home/settings.cfg")
set(ENV{OPENGOLD_SETTINGS_FILE} "${settings}")
set(ENV{OPENGOLD_LANG} en)
file(TO_CMAKE_PATH "${WORK}/games" fixture_games)
set(ENV{OPENGOLD_GOLDBOX_DIR} "${fixture_games}")
set(ENV{OPENGOLD_GAME_DIR} "${fixture_games}/POOLRAD")
file(WRITE "${settings}"
    "[game]\npath=\"${fixture_games}/POOLRAD\"\n\n[games]\nCURSE=\"${fixture_games}/CURSE\"\n\n[interface]\nlanguage=\"en\"\n")

execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DGODOT=${GODOT}" "-DPROJECT=${PROJECT}"
    "-DSCRIPT=${CMAKE_CURRENT_LIST_DIR}/curse_from_pool_tests.gd" "-DEXPECTED=${EXPECTED}"
    "-DARGS=--pool-save=${fixture};${ARGS}" -DTEST_TIMEOUT=150
    -P "${CMAKE_CURRENT_LIST_DIR}/run_godot_test.cmake"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "Godot check failed: curse_from_pool_tests")
endif()
