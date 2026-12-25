# Require both a successful process and the script's completion marker. Godot
# script errors do not consistently produce a nonzero process exit status.
# A headless engine sleeps between frames to spare an idle machine, about 7 ms
# each time, and the checks wait many frames. --fixed-fps ends the sleep; each
# frame then counts as a sixtieth of a second of the game's time, however fast
# the frames come.
set(display_arguments --headless --fixed-fps 60)
set(virtual_display)
if(GRAPHICAL)
    # A check that reads rendered pixels needs a window, but never the speakers.
    set(display_arguments --audio-driver Dummy)
    include("${CMAKE_CURRENT_LIST_DIR}/virtual_display.cmake")
endif()
if(NOT DEFINED TEST_TIMEOUT)
    set(TEST_TIMEOUT 30)
endif()
# GAME_FINDER (opengold_census) finds the games before HOME moves, as the game
# would, and names Pool of Radiance's folder in OPENGOLD_GAME_DIR.
if(DEFINED GAME_FINDER)
    include("${CMAKE_CURRENT_LIST_DIR}/find_games.cmake")
endif()
# USER_HOME gives the check its own, empty Godot user data and settings.cfg,
# so checks run at the same time never share saves or settings.
if(DEFINED USER_HOME)
    file(REMOVE_RECURSE "${USER_HOME}")
    file(MAKE_DIRECTORY "${USER_HOME}")
    foreach(variable HOME APPDATA XDG_DATA_HOME)
        set(ENV{${variable}} "${USER_HOME}")
    endforeach()
    set(ENV{OPENGOLD_SETTINGS_FILE} "${USER_HOME}/settings.cfg")
endif()
# These combat checks measure moves in feet. Pin their isolated preferences
# so a developer's region does not change the expected combat log.
get_filename_component(check_name "${SCRIPT}" NAME_WE)
if(check_name MATCHES "^(action_surge_view|champion_view|opportunity_view|combat_demo_scene)_tests$"
        AND DEFINED ENV{OPENGOLD_SETTINGS_FILE} AND NOT EXISTS "$ENV{OPENGOLD_SETTINGS_FILE}")
    file(WRITE "$ENV{OPENGOLD_SETTINGS_FILE}" "[interface]\nunits=\"imperial\"\n")
endif()
# These checks exercise fixed map cells and expect the whole board to be
# visible. Combat view's zoom check starts from the product's default instead.
set(full_battlefield_checks
    action_surge_view_tests
    bless_view_tests
    buck_combat_view_tests
    champion_view_tests
    command_view_tests
    combat_death_scene_tests
    combat_demo_scene_tests
    combat_hover_scene_tests
    divine_spark_view_tests
    encounter_view_tests
    ensnaring_view_tests
    entangle_view_tests
    hunters_mark_view_tests
    inflict_view_tests
    items_view_tests
    lay_on_hands_view_tests
    medicine_view_tests
    opportunity_view_tests
    optional_mastery_view_tests
    party_shot_view_tests
    poison_view_tests
    sacred_view_tests
    sacred_weapon_view_tests
    smite_view_tests
    sorcerer_view_tests
    spell_effects_view_tests
    thrown_view_tests)
list(FIND full_battlefield_checks "${check_name}" full_battlefield_check)
if(NOT full_battlefield_check EQUAL -1 AND DEFINED ENV{OPENGOLD_SETTINGS_FILE})
    file(APPEND "$ENV{OPENGOLD_SETTINGS_FILE}" "\n[combat]\ncombat_zoom=100\n")
endif()
execute_process(
    COMMAND ${virtual_display} "${GODOT}" ${display_arguments} ${GODOT_ARGS}
        --path "${PROJECT}" --script "${SCRIPT}" -- ${ARGS}
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors TIMEOUT "${TEST_TIMEOUT}")
message("${output}${errors}")
# Godot can report leaked scene nodes or audio playbacks after a script has
# printed its success marker and quit with status zero.
if("${output}${errors}" MATCHES "ObjectDB instances? (was|were) leaked at exit|RIDs? [^\n]*leaked|[Rr]esources? still in use at exit")
    message(FATAL_ERROR "Godot resource leak: ${SCRIPT}")
endif()
if(NOT result STREQUAL "0" OR NOT output MATCHES "${EXPECTED}" OR
        "${output}${errors}" MATCHES "SCRIPT ERROR|Assertion failed")
    message(FATAL_ERROR "Godot check failed (${result}): ${SCRIPT}")
endif()
