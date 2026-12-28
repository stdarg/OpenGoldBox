# opengold_expedition_tests' whole run in the game's build. Only the whole
# route can write the saves the Godot checks of the other maps' events load
# (FIXTURES/area-events, a sample), so this run writes them as it goes and the
# suite plays the route once. Without Pool of Radiance's files the program
# runs its tests that need none and writes no save.
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
file(REMOVE_RECURSE "${FIXTURES}")
file(MAKE_DIRECTORY "${FIXTURES}")

# Every other map's events: the whole route runs to save each map's arrival,
# then a sample of the event squares is written.
set(ENV{OPENGOLD_AREA_EVENT_FIXTURES} "${FIXTURES}/area-events")
set(ENV{OPENGOLD_AREA_EVENT_SAMPLE} 240)
execute_process(COMMAND "${EXPEDITION}" RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "The expedition tests failed (${result})")
endif()
if(NOT DEFINED game_folder_POOLRAD)
    return()
endif()
file(GLOB area_event_saves "${FIXTURES}/area-events/area*.ogs")
if(NOT area_event_saves)
    message(FATAL_ERROR "The expedition route wrote no saves of other maps' events")
endif()
