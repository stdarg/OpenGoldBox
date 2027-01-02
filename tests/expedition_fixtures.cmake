# The saves the Godot checks with original files load: one run of
# opengold_expedition_tests writes them all into FIXTURES, so each check reads
# them instead of playing the route again while it holds the Godot project.
# The route writes them in its first steps and the run stops there; the other
# maps' event saves need the whole route (expedition_route.cmake).
include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
if(NOT DEFINED game_folder_POOLRAD)
    message("Skipped: Pool of Radiance's files are not here")
    return()
endif()
file(REMOVE_RECURSE "${FIXTURES}")
file(MAKE_DIRECTORY "${FIXTURES}")

if(SLUMS_ONLY)
    set(ENV{OPENGOLD_SLUMS_EVENT_SAMPLE} 8)
    execute_process(COMMAND "${EXPEDITION}" --slums-events "${FIXTURES}/slums-events"
        COMMAND_ERROR_IS_FATAL ANY)
    if(NOT EXISTS "${FIXTURES}/slums-events/slums-3-13-10-3-potion.ogs")
        message(FATAL_ERROR "The Slums event saves are missing")
    endif()
    return()
endif()

set(ENV{OPENGOLD_SHOP_FIXTURE} "${FIXTURES}/shop.ogs")
set(ENV{OPENGOLD_RECRUIT_FIXTURES} "${FIXTURES}/recruits")
set(ENV{OPENGOLD_HALL_FIXTURE} "${FIXTURES}/hall.ogs")
set(ENV{OPENGOLD_ORIGINAL_HALL_FIXTURE} "${FIXTURES}/original-hall.ogs")
set(ENV{OPENGOLD_HALL_PICKER_FIXTURES} "${FIXTURES}/hall-picker")
set(ENV{OPENGOLD_FORTUNE_FIXTURE} "${FIXTURES}/fortune-teller.ogs")
set(ENV{OPENGOLD_GATE_FIXTURE} "${FIXTURES}/west-gate.ogs")
set(ENV{OPENGOLD_OHLO_ACCEPTED_FIXTURE} "${FIXTURES}/ohlo-accepted.ogs")
set(ENV{OPENGOLD_OHLO_FIXTURE} "${FIXTURES}/ohlo-door.ogs")
set(ENV{OPENGOLD_ROPE_GUILD_FIXTURE} "${FIXTURES}/rope-guild-door.ogs")
set(ENV{OPENGOLD_SLUMS_TREASURE_FIXTURE} "${FIXTURES}/slums-treasure.ogs")
set(ENV{OPENGOLD_SLUMS_FIXTURES} "${FIXTURES}/slums")
set(ENV{OPENGOLD_TOWN_SERVICE_FIXTURES} "${FIXTURES}/town")
execute_process(COMMAND "${EXPEDITION}" RESULT_VARIABLE result)
foreach(fixture shop.ogs hall.ogs original-hall.ogs
        recruits/ACOLYTE.ogs recruits/WARRIOR.ogs recruits/THEURGIST.ogs recruits/ROBBER.ogs
        hall-picker/clerics.ogs hall-picker/magic-users.ogs hall-picker/fighters.ogs hall-picker/thieves.ogs
        west-gate.ogs fortune-teller.ogs ohlo-accepted.ogs ohlo-door.ogs rope-guild-door.ogs slums-treasure.ogs slums/hobgoblins.ogs slums/hobgoblins-conditions.ogs slums/orcs.ogs slums/trolls.ogs
        town/shop-9-13.ogs town/temple-11-3-sick.ogs town/inn-4-12-wounded.ogs)
    if(NOT result STREQUAL "0" OR NOT EXISTS "${FIXTURES}/${fixture}")
        message(FATAL_ERROR "The expedition route did not write ${fixture} (${result})")
    endif()
endforeach()
