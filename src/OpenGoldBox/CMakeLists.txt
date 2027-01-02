if(NOT WIN32 AND NOT APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "The OpenGoldBox executable target supports Windows, macOS and Linux only.")
endif()
include(FetchContent)
if(NOT Python3_EXECUTABLE AND EXISTS "${PROJECT_SOURCE_DIR}/build/_deps/python/python.exe")
    set(Python3_EXECUTABLE "${PROJECT_SOURCE_DIR}/build/_deps/python/python.exe")
endif()
find_package(Python3 3.8 COMPONENTS Interpreter REQUIRED)
set(GODOTCPP_BUILD_PROFILE "${CMAKE_CURRENT_SOURCE_DIR}/build_profile.json" CACHE PATH "" FORCE)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${GODOTCPP_BUILD_PROFILE}")
set(GODOTCPP_DISABLE_EXCEPTIONS OFF CACHE BOOL "" FORCE)
set(GODOTCPP_USE_HOT_RELOAD OFF CACHE BOOL "" FORCE)
FetchContent_Declare(godot_cpp
    GIT_REPOSITORY https://github.com/godotengine/godot-cpp.git
    GIT_TAG e83fd0904c13356ed1d4c3d09f8bb9132bdc6b77)
FetchContent_MakeAvailable(godot_cpp)
if(MSVC)
    # Its generated headers write INT_MIN as -2147483648, which MSVC reads as minus
    # an unsigned literal (C4146). The value is right; the warning is only noise.
    target_compile_options(godot-cpp PRIVATE /wd4146)
endif()
# godot-cpp's headers are third-party; keep their warnings out of the project's.
get_target_property(godot_cpp_includes godot-cpp INTERFACE_INCLUDE_DIRECTORIES)
set_target_properties(godot-cpp PROPERTIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${godot_cpp_includes}")
find_program(OPENGOLDBOX_GODOT NAMES godot_console godot Godot
    HINTS "/Applications/Godot.app/Contents/MacOS" "/Applications/Godot_mono.app/Contents/MacOS" REQUIRED)
include("${PROJECT_SOURCE_DIR}/cmake/godot_out_of_dock.cmake")
opengold_check_godot("${OPENGOLDBOX_GODOT}" OPENGOLDBOX_CHECK_GODOT)
set(game_project "${CMAKE_CURRENT_SOURCE_DIR}/godot")
if(WIN32)
    set(OPENGOLDBOX_DEBUG_TEMPLATE "${PROJECT_SOURCE_DIR}/build/export-templates/windows_debug_x86_64.exe"
        CACHE FILEPATH "Godot Windows x64 debug export template matching the installed editor")
    if(NOT EXISTS "${OPENGOLDBOX_DEBUG_TEMPLATE}")
        message(STATUS "Executable export needs OPENGOLDBOX_DEBUG_TEMPLATE. The game DLL can be built without templates; see docs/PROJECT-REFERENCE.md.")
    endif()
    # Godot builds opengoldbox.console.exe, the CMD launcher, from this sibling template.
    string(REGEX REPLACE "\\.exe$" "_console.exe" console_template "${OPENGOLDBOX_DEBUG_TEMPLATE}")
    if(NOT EXISTS "${console_template}")
        message(STATUS "The CMD launcher opengoldbox.console.exe needs ${console_template}; see docs/PROJECT-REFERENCE.md.")
    endif()
    file(TO_CMAKE_PATH "${OPENGOLDBOX_DEBUG_TEMPLATE}" OPENGOLDBOX_DEBUG_TEMPLATE)
    set(game_output "${PROJECT_SOURCE_DIR}/win-package")
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
    include(InstallRequiredSystemLibraries)
    if(NOT CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
        message(FATAL_ERROR "Visual C++ runtime DLLs were not found for the Windows package.")
    endif()
    set(export_preset "Windows Desktop")
    set(export_path "${game_output}/opengoldbox.exe")
    set(export_config "export_presets.cfg.in")
elseif(APPLE)
    set(game_output "${PROJECT_SOURCE_DIR}/mac-package")
    set(export_preset "macOS")
    set(export_path "${game_output}/OpenGoldBox.app")
    set(export_config "export_presets.macos.cfg.in")
    set(pre_export_commands
        COMMAND "${CMAKE_COMMAND}" "-DEXECUTABLE=${export_path}/Contents/MacOS/OpenGoldBox"
            -P "${PROJECT_SOURCE_DIR}/cmake/refuse_running_game.cmake"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${export_path}")
else()
    # Laid out as on Windows: the executable, its .pck and the GDExtension
    # side by side, with data/ next to them.
    set(game_output "${PROJECT_SOURCE_DIR}/linux-package")
    set(export_preset "Linux")
    set(export_path "${game_output}/opengoldbox.x86_64")
    set(pre_export_commands
        COMMAND "${CMAKE_COMMAND}" "-DEXECUTABLE=${export_path}"
            -P "${PROJECT_SOURCE_DIR}/cmake/refuse_running_game.cmake")
    set(export_config "export_presets.linux.cfg.in")
    # A build links against the newest glibc symbols of the machine it runs
    # on, so the package needs that glibc or newer. The linux-release preset
    # sets the oldest glibc players may have and fails a package that needs more.
    set(OPENGOLD_MAX_GLIBC "" CACHE STRING "Newest glibc the Linux package may need, such as 2.28; empty checks nothing")
endif()
# The Party Tester and the other dev tools include this build in theirs. The
# preset belongs to the game's own build: theirs would name their own template
# and break the next package.
if(PROJECT_IS_TOP_LEVEL)
    configure_file("${export_config}" "${game_project}/export_presets.cfg" @ONLY)
endif()

add_library(opengoldbox_game SHARED rolf_tour_view.cpp rolf_tour_solar_map.cpp rolf_tour_ending.cpp rolf_tour_rest.cpp rolf_tour_scroll_dialog.cpp
    rolf_tour_rest_checks.cpp rolf_tour_checks.cpp combat_view.cpp combat_queries.cpp combat_nick.cpp character_creation_view.cpp creation_race_page.cpp creation_attributes.cpp creation_class_page.cpp
    portrait_picker.cpp portrait_catalog.cpp party_preview.cpp equipment_choice_dialog.cpp level_up_view.cpp level_up_dialog.cpp level_up_lab_view.cpp campaign_save_view.cpp save_slots.cpp
    campaign_save_worker.cpp save_slot_names.cpp
    character_pool_dialog.cpp earlier_game_dialog.cpp modify_character_dialog.cpp town_sheet_dialog.cpp spell_preparation.cpp original_portrait_parts.cpp character_sheet_view.cpp character_sheet_text.cpp party_card.cpp character_sheet_model.cpp character_sheet_data.cpp creation_sheet_model.cpp creation_sheet.cpp creation_alignment_model.cpp creation_alignment_page.cpp class_text.cpp godot_sound_output.cpp register_types.cpp old_user_folder.cpp game_classes.cpp campaign_combat.cpp ship_combat_view.cpp startup_view.cpp game_folder_questions.cpp game_lifecycle.cpp crash_reports.cpp game_log.cpp game_menu_view.cpp game_menu_host.cpp screenshot_service.cpp localization.cpp application_settings.cpp game_rules.cpp buck_rogers_icons.cpp buck_rogers_creation_pages.cpp
    display_units.cpp compass_keys.cpp
    training_control.cpp spell_choice_controls.cpp training_replacement_controls.cpp cantrip_control.cpp
    command_verbs.cpp combat_weapon_controls.cpp initiative_controls.cpp optional_effect_controls.cpp nick_controls.cpp item_page_dialog.cpp
    ally_attack_controls.cpp continue_battle_controls.cpp)
if(NOT PRODUCTION_BUILD)
    target_sources(opengoldbox_game PRIVATE admin_panel.cpp)
endif()
target_link_libraries(opengoldbox_game PRIVATE opengold_core opengold_rules_srd5 opengold_rules_original godot-cpp)
# The commit being built, for the head of the game's log; checked on every build.
add_custom_target(opengoldbox_commit
    COMMAND "${CMAKE_COMMAND}" "-DSOURCE=${PROJECT_SOURCE_DIR}"
        "-DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/opengoldbox_commit.h"
        -P "${PROJECT_SOURCE_DIR}/cmake/write_commit.cmake"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/generated/opengoldbox_commit.h")
add_dependencies(opengoldbox_game opengoldbox_commit)
target_include_directories(opengoldbox_game PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_features(opengoldbox_game PRIVATE cxx_std_20)
target_compile_definitions(opengoldbox_game PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>
    OPENGOLDBOX_VERSION="${PROJECT_VERSION}")
set_target_properties(opengoldbox_game PROPERTIES PREFIX "" RUNTIME_OUTPUT_DIRECTORY "${game_project}/bin" LIBRARY_OUTPUT_DIRECTORY "${game_project}/bin")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # godot-cpp links libstdc++ in statically. Kept private, its copy cannot
    # mix with the system's libstdc++, which a graphics driver loads into the
    # same process: mixed, the two broke the iostreams the log writes with.
    target_link_options(opengoldbox_game PRIVATE "LINKER:--exclude-libs,ALL")
endif()

# The heads of races the original lacks, which their original head-and-body
# portraits need. The new art's portraits are in its own folder.
file(GLOB portrait_sources CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/art/portraits/*.png")
set(portrait_outputs)
foreach(source IN LISTS portrait_sources)
    get_filename_component(name "${source}" NAME)
    set(output "${game_project}/bin/portraits/${name}")
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${game_project}/bin/portraits"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${source}" "${output}"
        DEPENDS "${source}" VERBATIM)
    list(APPEND portrait_outputs "${output}")
endforeach()
# Portraits earlier builds copied, now in the new art's folder, would still be
# packed into the game: everything but the race heads goes.
foreach(stale NPCs shops)
    file(REMOVE_RECURSE "${game_project}/bin/portraits/${stale}")
endforeach()
file(GLOB built_portraits "${game_project}/bin/portraits/*")
foreach(built IN LISTS built_portraits)
    get_filename_component(name "${built}" NAME)
    string(REGEX REPLACE "\\.import$" "" source_name "${name}")
    if(NOT IS_DIRECTORY "${built}" AND NOT EXISTS "${PROJECT_SOURCE_DIR}/data/art/portraits/${source_name}")
        file(REMOVE "${built}")
    endif()
endforeach()
set(splash_outputs)
foreach(name OpenGoldBoxSplashBackground OpenGoldBoxEngineLettering OpenGoldBoxGameLettering
    OpenGoldBoxEngineLettering.es OpenGoldBoxGameLettering.es
    OpenGoldBoxEngineLettering.fr OpenGoldBoxGameLettering.fr OpenGoldBoxIcon)
    set(source "${PROJECT_SOURCE_DIR}/art/${name}.png")
    set(output "${game_project}/bin/splashes/${name}.png")
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${game_project}/bin/splashes"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${source}" "${output}"
        DEPENDS "${source}" VERBATIM)
    list(APPEND splash_outputs "${output}")
endforeach()
set(combat_body_source "${PROJECT_SOURCE_DIR}/data/art/combat-body-looks.tsv")
set(combat_body_output "${game_project}/data/art/combat-body-looks.tsv")
set(combat_weapon_source "${PROJECT_SOURCE_DIR}/data/art/combat-weapon-options.tsv")
set(combat_weapon_output "${game_project}/data/art/combat-weapon-options.tsv")
add_custom_command(OUTPUT "${combat_body_output}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${game_project}/data/art"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${combat_body_source}" "${combat_body_output}"
    DEPENDS "${combat_body_source}" VERBATIM)
add_custom_command(OUTPUT "${combat_weapon_output}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${game_project}/data/art"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${combat_weapon_source}" "${combat_weapon_output}"
    DEPENDS "${combat_weapon_source}" VERBATIM)
add_custom_target(opengoldbox_assets DEPENDS ${portrait_outputs} ${splash_outputs} "${combat_body_output}" "${combat_weapon_output}")
# The new art is a separate download the game reads from the folder chosen in
# Options, so the project holds none of it; copies earlier builds made go.
set(wall_art_project_commands
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_project}/data/art/walls"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_project}/data/art/missiles"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_project}/data/art/closeups"
    # The Combat Sprite Catalog's creature data (data/monsters, #274) is read
    # by the core, not imported by Godot, so its copy is replaced whole and
    # hidden from the importer.
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_project}/data/monsters"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/monsters" "${game_project}/data/monsters"
    COMMAND "${CMAKE_COMMAND}" -E touch "${game_project}/data/monsters/.gdignore")

# The data the Creature Stats Editor's edits change (dev_tools/docs/creature-
# stats-editor-interface.md), copied into the game project without a whole
# build: a game started from it afterwards plays with the edits.
set(game_data_commands
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/rules/srd-5.2.1" "${game_project}/data/rules/srd-5.2.1"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_project}/data/encounters" "${game_project}/data/companions"
        "${game_project}/data/default_parties"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/encounters" "${game_project}/data/encounters"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/companions" "${game_project}/data/companions"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/default_parties" "${game_project}/data/default_parties"
    ${wall_art_project_commands})
add_custom_target(opengoldbox_game_data ${game_data_commands} VERBATIM)
# Imports the editor's edits into data/ (opengold_import_edits), then copies
# them into the game project. A refused edit fails the build and writes nothing.
add_custom_target(opengoldbox_import_edits
    COMMAND "$<TARGET_FILE:opengold_import_edits>"
    ${game_data_commands}
    DEPENDS opengold_import_edits
    VERBATIM)

if(OPENGOLD_BUILD_TESTS)
    add_executable(opengold_combat_sprite_layout_tests "${PROJECT_SOURCE_DIR}/tests/combat_sprite_layout_tests.cpp")
    target_link_libraries(opengold_combat_sprite_layout_tests PRIVATE opengold_rules godot-cpp)
    add_test(NAME opengold_combat_sprite_layout_tests COMMAND opengold_combat_sprite_layout_tests)
    add_executable(opengold_combat_queries_tests "${PROJECT_SOURCE_DIR}/tests/combat_queries_tests.cpp"
        combat_queries.cpp command_verbs.cpp)
    target_include_directories(opengold_combat_queries_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(opengold_combat_queries_tests PRIVATE opengold_rules_original opengold_rules_srd5)
    add_test(NAME opengold_combat_queries_tests COMMAND opengold_combat_queries_tests)
    add_executable(opengold_guarded_handler_tests "${PROJECT_SOURCE_DIR}/tests/guarded_handler_tests.cpp")
    target_compile_definitions(opengold_guarded_handler_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_guarded_handler_tests COMMAND opengold_guarded_handler_tests)
    add_executable(opengold_game_rules_tests "${PROJECT_SOURCE_DIR}/tests/game_rules_tests.cpp"
        game_rules.cpp)
    target_include_directories(opengold_game_rules_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(opengold_game_rules_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    target_compile_definitions(opengold_game_rules_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_game_rules_tests COMMAND opengold_game_rules_tests)
    set_tests_properties(opengold_game_rules_tests PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_executable(opengold_compass_keys_tests "${PROJECT_SOURCE_DIR}/tests/compass_keys_tests.cpp"
        compass_keys.cpp)
    target_include_directories(opengold_compass_keys_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(opengold_compass_keys_tests PRIVATE opengold_core godot-cpp)
    add_test(NAME opengold_compass_keys_tests COMMAND opengold_compass_keys_tests)
    add_executable(opengold_command_verbs_tests "${PROJECT_SOURCE_DIR}/tests/command_verbs_tests.cpp"
        command_verbs.cpp)
    target_include_directories(opengold_command_verbs_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(opengold_command_verbs_tests PRIVATE opengold_rules)
    add_test(NAME opengold_command_verbs_tests COMMAND opengold_command_verbs_tests)
    add_executable(opengold_creation_sheet_tests "${PROJECT_SOURCE_DIR}/tests/creation_sheet_tests.cpp"
        game_rules.cpp creation_sheet_model.cpp)
    target_include_directories(opengold_creation_sheet_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(opengold_creation_sheet_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    target_compile_definitions(opengold_creation_sheet_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_creation_sheet_tests COMMAND opengold_creation_sheet_tests)
    set_tests_properties(opengold_creation_sheet_tests PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_executable(opengold_character_sheet_tests "${PROJECT_SOURCE_DIR}/tests/character_sheet_tests.cpp"
        game_rules.cpp character_sheet_model.cpp creation_sheet_model.cpp)
    target_include_directories(opengold_character_sheet_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(opengold_character_sheet_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    target_compile_definitions(opengold_character_sheet_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_character_sheet_tests COMMAND opengold_character_sheet_tests)
    set_tests_properties(opengold_character_sheet_tests PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_executable(opengold_save_slot_names_tests "${PROJECT_SOURCE_DIR}/tests/save_slot_names_tests.cpp"
        save_slot_names.cpp)
    target_include_directories(opengold_save_slot_names_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME opengold_save_slot_names_tests COMMAND opengold_save_slot_names_tests)
    add_executable(opengold_creation_alignment_tests "${PROJECT_SOURCE_DIR}/tests/creation_alignment_tests.cpp"
        creation_alignment_model.cpp)
    target_include_directories(opengold_creation_alignment_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(opengold_creation_alignment_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    add_test(NAME opengold_creation_alignment_tests COMMAND opengold_creation_alignment_tests)
    add_executable(opengold_campaign_save_worker_tests
        "${PROJECT_SOURCE_DIR}/tests/campaign_save_worker_tests.cpp" campaign_save_worker.cpp)
    target_include_directories(opengold_campaign_save_worker_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(opengold_campaign_save_worker_tests PRIVATE opengold_core)
    add_test(NAME opengold_campaign_save_worker_tests COMMAND opengold_campaign_save_worker_tests)
    add_executable(opengold_cached_combat_tests "${PROJECT_SOURCE_DIR}/tests/cached_combat_tests.cpp")
    target_link_libraries(opengold_cached_combat_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_cached_combat_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_cached_combat_tests COMMAND opengold_cached_combat_tests)
    add_executable(opengold_monster_picture_tests "${PROJECT_SOURCE_DIR}/tests/monster_picture_tests.cpp")
    target_compile_definitions(opengold_monster_picture_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_monster_picture_tests COMMAND opengold_monster_picture_tests)
    add_executable(opengold_godot_path_tests "${PROJECT_SOURCE_DIR}/tests/godot_path_tests.cpp")
    target_link_libraries(opengold_godot_path_tests PRIVATE godot-cpp)
    target_compile_definitions(opengold_godot_path_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_godot_path_tests COMMAND opengold_godot_path_tests)
    add_test(NAME opengold_screenshot_tool_tests
        COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tests/screenshot_tool_tests.py")
    # The catalogs must list every message the game shows, with current references.
    add_test(NAME opengold_localization_check
        COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/localization.py" --check)
    # The portraits' small copies, which only a checkout with the new art can
    # make. The stamp lies with them, so deleting the folder remakes them.
    set(portrait_folder "${PROJECT_SOURCE_DIR}/asset-pack/portraits")
    set(portrait_copy_folder "${game_project}/bin/portrait_copies")
    set(portrait_copy_outputs)
    if(IS_DIRECTORY "${portrait_folder}")
        set(portrait_copy_outputs "${portrait_copy_folder}/.stamp")
        file(GLOB portrait_originals CONFIGURE_DEPENDS "${portrait_folder}/*.png")
        add_custom_command(OUTPUT "${portrait_copy_outputs}"
            COMMAND "${OPENGOLDBOX_GODOT}" --headless --script "${PROJECT_SOURCE_DIR}/tools/portrait_copies.gd"
                -- "${portrait_folder}" "${portrait_copy_folder}"
            COMMAND "${CMAKE_COMMAND}" -E touch "${portrait_copy_outputs}"
            DEPENDS "${PROJECT_SOURCE_DIR}/tools/portrait_copies.gd" ${portrait_originals} VERBATIM)
    endif()
    add_custom_target(opengoldbox_portrait_copies DEPENDS ${portrait_copy_outputs})
    # These checks use synthetic combat and first-run setup, without original
    # game files, export templates, or a packaged application.
    add_custom_target(opengoldbox_test_project
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/opengold.gdextension" "${game_project}/bin/opengold.gdextension"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/rules/srd-5.2.1" "${game_project}/data/rules/srd-5.2.1"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/shops" "${game_project}/data/shops"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/encounters" "${game_project}/data/encounters"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/companions" "${game_project}/data/companions"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/default_parties" "${game_project}/data/default_parties"
        ${wall_art_project_commands}
        COMMAND "${OPENGOLDBOX_GODOT}" --headless --editor --path "${game_project}" --import --quit
        DEPENDS opengoldbox_game opengoldbox_assets opengoldbox_portrait_copies VERBATIM)
    add_test(NAME opengold_godot_prepare COMMAND "${CMAKE_COMMAND}" --build "${CMAKE_BINARY_DIR}"
        --target opengoldbox_test_project --config $<CONFIG>)
    set_tests_properties(opengold_godot_prepare PROPERTIES FIXTURES_SETUP godot_project TIMEOUT 600 LABELS godot)
    function(opengold_godot_test name script expected)
        add_test(NAME "opengold_godot_${name}" COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DSCRIPT=${PROJECT_SOURCE_DIR}/tests/${script}.gd" "-DEXPECTED=${expected}" "-DARGS=${ARGN}"
            "-DUSER_HOME=${CMAKE_BINARY_DIR}/godot-home/${name}" -DTEST_TIMEOUT=300
            -P "${PROJECT_SOURCE_DIR}/tests/run_godot_test.cmake")
        # Most take seconds; the limit leaves room for slow machines such as CI's.
        set_tests_properties("opengold_godot_${name}" PROPERTIES FIXTURES_REQUIRED godot_project
            TIMEOUT 330 LABELS godot
            ENVIRONMENT "OPENGOLD_GAME_DIR=;OPENGOLD_GOLDBOX_DIR=;OPENGOLD_LANG=en;OPENGOLD_SCREENSHOT_DIR=${CMAKE_BINARY_DIR}/screenshots-test/${name}")
    endfunction()
    opengold_godot_test(save_fixture save_fixture_tests "Save fixture checks passed")
    opengold_godot_test(scene_files scene_files_tests "Scene files are read once")
    add_test(NAME opengold_asset_pack_fixtures COMMAND "${Python3_EXECUTABLE}" -B
        "${PROJECT_SOURCE_DIR}/tests/asset_pack_fixtures.py" "${CMAKE_BINARY_DIR}/asset-pack-fixtures")
    set_tests_properties(opengold_asset_pack_fixtures PROPERTIES FIXTURES_SETUP asset_pack_fixtures)
    opengold_godot_test(asset_packs asset_pack_tests "Asset pack checks passed"
        "--asset-fixtures=${CMAKE_BINARY_DIR}/asset-pack-fixtures")
    set_tests_properties(opengold_godot_asset_packs PROPERTIES FIXTURES_REQUIRED "godot_project;asset_pack_fixtures")
    opengold_godot_test(rest rest_view_tests "Godot rest controls passed" "--rest-check")
    opengold_godot_test(combat_view combat_view_tests "Game combat view checks passed")
    opengold_godot_test(adrenaline adrenaline_view_tests "Adrenaline view checks passed" "--adrenaline-fixtures=${PROJECT_BINARY_DIR}/adrenaline-fixtures")
    set_tests_properties(opengold_godot_adrenaline PROPERTIES FIXTURES_REQUIRED "godot_project;adrenaline_fixtures")
    opengold_godot_test(components spell_component_view_tests "Spell component view checks passed" "--component-fixtures=${PROJECT_BINARY_DIR}/component-fixtures")
    set_tests_properties(opengold_godot_components PROPERTIES FIXTURES_REQUIRED "godot_project;component_fixtures")
    # Drawn to a real window: the check reads the pixels a player would see.
    add_test(NAME opengold_godot_spell_effects COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DSCRIPT=${PROJECT_SOURCE_DIR}/tests/spell_effects_view_tests.gd"
        "-DEXPECTED=Spell effect view checks passed" -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        -DTEST_TIMEOUT=300
        "-DARGS=--component-fixtures=${PROJECT_BINARY_DIR}/component-fixtures"
        "-DUSER_HOME=${CMAKE_BINARY_DIR}/godot-home/spell_effects"
        -P "${PROJECT_SOURCE_DIR}/tests/run_godot_test.cmake")
    set_tests_properties(opengold_godot_spell_effects PROPERTIES
        FIXTURES_REQUIRED "godot_project;component_fixtures" TIMEOUT 330 LABELS godot
        ENVIRONMENT "OPENGOLD_GAME_DIR=;OPENGOLD_GOLDBOX_DIR=;OPENGOLD_LANG=en")
    opengold_godot_test(posture posture_view_tests "Posture controls passed" "--posture-fixtures=${PROJECT_BINARY_DIR}/posture-fixtures")
    set_tests_properties(opengold_godot_posture PROPERTIES FIXTURES_REQUIRED "godot_project;posture_fixtures")
    opengold_godot_test(rogue_attack rogue_attack_view_tests "Rogue attack UI checks passed" "--rogue-fixtures=${PROJECT_BINARY_DIR}/rogue-fixtures")
    set_tests_properties(opengold_godot_rogue_attack PROPERTIES FIXTURES_REQUIRED "godot_project;cunning_fixtures")
    opengold_godot_test(cunning cunning_action_view_tests "Cunning Action controls passed" "--cunning-fixtures=${PROJECT_BINARY_DIR}/cunning-fixtures")
    set_tests_properties(opengold_godot_cunning PROPERTIES FIXTURES_REQUIRED "godot_project;cunning_fixtures")
    opengold_godot_test(surge action_surge_view_tests "Action Surge existing keyboard checks passed" "--surge-fixtures=${PROJECT_BINARY_DIR}/surge-fixtures")
    set_tests_properties(opengold_godot_surge PROPERTIES FIXTURES_REQUIRED "godot_project;surge_fixtures")
    opengold_godot_test(sorcerer sorcerer_view_tests "Sorcerer cantrip view checks passed" "--sorcerer-fixtures=${PROJECT_BINARY_DIR}/sorcerer-fixtures")
    set_tests_properties(opengold_godot_sorcerer PROPERTIES FIXTURES_REQUIRED "godot_project;sorcerer_fixtures")
    opengold_godot_test(eldritch eldritch_view_tests "Eldritch Blast view checks passed" "--eldritch-fixtures=${PROJECT_BINARY_DIR}/eldritch-fixtures")
    set_tests_properties(opengold_godot_eldritch PROPERTIES FIXTURES_REQUIRED "godot_project;eldritch_fixtures")
    opengold_godot_test(chill chill_view_tests "Chill Touch view checks passed" "--chill-fixtures=${PROJECT_BINARY_DIR}/chill-fixtures")
    set_tests_properties(opengold_godot_chill PROPERTIES FIXTURES_REQUIRED "godot_project;chill_fixtures")
    opengold_godot_test(medicine medicine_view_tests "Medicine and Tactical Mind controls passed" "--medicine-fixtures=${PROJECT_BINARY_DIR}/medicine-fixtures")
    set_tests_properties(opengold_godot_medicine PROPERTIES FIXTURES_REQUIRED "godot_project;medicine_fixtures")
    opengold_godot_test(thrown thrown_view_tests "Thrown weapon controls passed" "--thrown-fixtures=${PROJECT_BINARY_DIR}/thrown-fixtures")
    set_tests_properties(opengold_godot_thrown PROPERTIES FIXTURES_REQUIRED "godot_project;thrown_fixtures")
    opengold_godot_test(items items_view_tests "Items controls passed" "--playtest-fixtures=${PROJECT_BINARY_DIR}/playtest-fixtures")
    set_tests_properties(opengold_godot_items PROPERTIES FIXTURES_REQUIRED "godot_project;playtest_fixtures")
    opengold_godot_test(flee flee_view_tests "Flee controls passed" "--playtest-fixtures=${PROJECT_BINARY_DIR}/playtest-fixtures")
    set_tests_properties(opengold_godot_flee PROPERTIES FIXTURES_REQUIRED "godot_project;playtest_fixtures")
    opengold_godot_test(quick quick_view_tests "Quick combat controls passed" "--playtest-fixtures=${PROJECT_BINARY_DIR}/playtest-fixtures")
    set_tests_properties(opengold_godot_quick PROPERTIES FIXTURES_REQUIRED "godot_project;playtest_fixtures")
    opengold_godot_test(button_shortcuts button_shortcut_tests "Button shortcuts passed")
    opengold_godot_test(ui_audit ui_audit "UI audit passed" "--playtest-fixtures=${PROJECT_BINARY_DIR}/playtest-fixtures")
    set_tests_properties(opengold_godot_ui_audit PROPERTIES FIXTURES_REQUIRED "godot_project;playtest_fixtures")
    opengold_godot_test(level_up_lab level_up_lab_tests "Level-up lab passed")
    opengold_godot_test(champion champion_view_tests "Champion controls passed" "--champion-fixtures=${PROJECT_BINARY_DIR}/champion-fixtures")
    set_tests_properties(opengold_godot_champion PROPERTIES FIXTURES_REQUIRED "godot_project;champion_fixtures")
    opengold_godot_test(shocking shocking_view_tests "Shocking Grasp view checks passed" "--shocking-fixtures=${PROJECT_BINARY_DIR}/shocking-fixtures")
    set_tests_properties(opengold_godot_shocking PROPERTIES FIXTURES_REQUIRED "godot_project;shocking_fixtures")
    opengold_godot_test(frost frost_view_tests "Ray of Frost view checks passed" "--frost-fixtures=${PROJECT_BINARY_DIR}/frost-fixtures")
    set_tests_properties(opengold_godot_frost PROPERTIES FIXTURES_REQUIRED "godot_project;frost_fixtures")
    opengold_godot_test(sacred sacred_view_tests "Sacred Flame view checks passed" "--sacred-fixtures=${PROJECT_BINARY_DIR}/sacred-fixtures")
    set_tests_properties(opengold_godot_sacred PROPERTIES FIXTURES_REQUIRED "godot_project;sacred_fixtures")
    opengold_godot_test(inflict inflict_view_tests "Inflict Wounds view checks passed" "--inflict-fixtures=${PROJECT_BINARY_DIR}/inflict-fixtures")
    set_tests_properties(opengold_godot_inflict PROPERTIES FIXTURES_REQUIRED "godot_project;inflict_fixtures")
    opengold_godot_test(lay_on_hands lay_on_hands_view_tests "Lay On Hands view checks passed" "--lay-fixtures=${PROJECT_BINARY_DIR}/lay-fixtures")
    set_tests_properties(opengold_godot_lay_on_hands PROPERTIES FIXTURES_REQUIRED "godot_project;lay_fixtures")
    opengold_godot_test(smite smite_view_tests "Smite view checks passed" "--smite-fixtures=${PROJECT_BINARY_DIR}/smite-fixtures")
    set_tests_properties(opengold_godot_smite PROPERTIES FIXTURES_REQUIRED "godot_project;smite_fixtures")
    opengold_godot_test(bless bless_view_tests "Bless view checks passed" "--bless-fixtures=${PROJECT_BINARY_DIR}/bless-fixtures")
    set_tests_properties(opengold_godot_bless PROPERTIES FIXTURES_REQUIRED "godot_project;bless_fixtures")
    opengold_godot_test(original_combat original_combat_view_tests "Original combat view checks passed" "--original-fixtures=${PROJECT_BINARY_DIR}/original-combat-fixtures")
    set_tests_properties(opengold_godot_original_combat PROPERTIES FIXTURES_REQUIRED "godot_project;original_combat_fixtures")
    opengold_godot_test(original_due_spells original_due_spells_tests "Due spells passed" "--original-fixtures=${PROJECT_BINARY_DIR}/original-combat-fixtures")
    set_tests_properties(opengold_godot_original_due_spells PROPERTIES FIXTURES_REQUIRED "godot_project;original_combat_fixtures")
    # The Buck Rogers ship combat screen, clicked through seeded fights of the
    # Countdown walk's team; skipped without Countdown's files.
    add_test(NAME opengold_godot_ship_combat COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DSCRIPT=${PROJECT_SOURCE_DIR}/tests/ship_combat_view_tests.gd"
        "-DEXPECTED=Ship combat view checks passed" -DTEST_TIMEOUT=150
        "-DARGS=--fixtures=${PROJECT_BINARY_DIR}/countdown-ship-fixtures"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        "-DUSER_HOME=${CMAKE_BINARY_DIR}/godot-home/ship_combat"
        -P "${PROJECT_SOURCE_DIR}/tests/run_godot_test.cmake")
    set_tests_properties(opengold_godot_ship_combat PROPERTIES
        FIXTURES_REQUIRED "godot_project;countdown_ship_fixtures" TIMEOUT 160 LABELS godot
        SKIP_REGULAR_EXPRESSION "Skipped: " ENVIRONMENT "OPENGOLD_LANG=en")
    opengold_godot_test(command command_view_tests "Command view checks passed" "--command-fixtures=${PROJECT_BINARY_DIR}/bless-fixtures")
    set_tests_properties(opengold_godot_command PROPERTIES FIXTURES_REQUIRED "godot_project;bless_fixtures")
    opengold_godot_test(sacred_weapon sacred_weapon_view_tests "Sacred Weapon view checks passed" "--sacred-fixtures=${PROJECT_BINARY_DIR}/bless-fixtures")
    set_tests_properties(opengold_godot_sacred_weapon PROPERTIES FIXTURES_REQUIRED "godot_project;bless_fixtures")
    opengold_godot_test(hunters_mark hunters_mark_view_tests "Hunter's Mark view checks passed" "--ranger-fixtures=${PROJECT_BINARY_DIR}/ranger-fixtures")
    set_tests_properties(opengold_godot_hunters_mark PROPERTIES FIXTURES_REQUIRED "godot_project;ranger_fixtures")
    opengold_godot_test(ensnaring ensnaring_view_tests "Ensnaring Strike view checks passed" "--ensnare-fixtures=${PROJECT_BINARY_DIR}/ranger-fixtures")
    set_tests_properties(opengold_godot_ensnaring PROPERTIES FIXTURES_REQUIRED "godot_project;ranger_fixtures")
    opengold_godot_test(compulsion compulsion_view_tests "Compulsion view checks passed" "--compulsion-fixtures=${PROJECT_BINARY_DIR}/compulsion-fixtures")
    set_tests_properties(opengold_godot_compulsion PROPERTIES FIXTURES_REQUIRED "godot_project;compulsion_fixtures")
    opengold_godot_test(entangle entangle_view_tests "Entangle view checks passed" "--entangle-fixtures=${PROJECT_BINARY_DIR}/ranger-fixtures")
    set_tests_properties(opengold_godot_entangle PROPERTIES FIXTURES_REQUIRED "godot_project;ranger_fixtures")
    opengold_godot_test(encounter encounter_view_tests "Encounter view checks passed" "--wizard-fixtures=${PROJECT_BINARY_DIR}/wizard-fixtures")
    set_tests_properties(opengold_godot_encounter PROPERTIES FIXTURES_REQUIRED "godot_project;wizard_fixtures")
    opengold_godot_test(counterspell counterspell_view_tests "Counterspell view checks passed" "--wizard-fixtures=${PROJECT_BINARY_DIR}/wizard-fixtures")
    set_tests_properties(opengold_godot_counterspell PROPERTIES FIXTURES_REQUIRED "godot_project;wizard_fixtures")
    opengold_godot_test(divine_spark divine_spark_view_tests "Divine Spark view checks passed" "--spark-fixtures=${PROJECT_BINARY_DIR}/cleric-fixtures")
    set_tests_properties(opengold_godot_divine_spark PROPERTIES FIXTURES_REQUIRED "godot_project;cleric_fixtures")
    opengold_godot_test(poison poison_view_tests "Poison Spray view checks passed" "--poison-fixtures=${PROJECT_BINARY_DIR}/poison-fixtures")
    set_tests_properties(opengold_godot_poison PROPERTIES FIXTURES_REQUIRED "godot_project;poison_fixtures")
    opengold_godot_test(mastery_combat mastery_combat_view_tests "Sap/Vex UI/native checks passed"
        "--mastery-fixtures=${PROJECT_BINARY_DIR}/mastery-fixtures")
    set_tests_properties(opengold_godot_mastery_combat PROPERTIES
        FIXTURES_REQUIRED "godot_project;mastery_fixtures")
    opengold_godot_test(nick nick_view_tests "Nick UI/native checks passed"
        "--nick-fixtures=${PROJECT_BINARY_DIR}/nick-fixtures")
    set_tests_properties(opengold_godot_nick PROPERTIES
        FIXTURES_REQUIRED "godot_project;mastery_fixtures")
    opengold_godot_test(graze graze_view_tests "Graze controls passed"
        "--nick-fixtures=${PROJECT_BINARY_DIR}/graze-fixtures")
    set_tests_properties(opengold_godot_graze PROPERTIES
        FIXTURES_REQUIRED "godot_project;mastery_fixtures")
    opengold_godot_test(optional_mastery optional_mastery_view_tests
        "Optional mastery controls passed"
        "--nick-fixtures=${PROJECT_BINARY_DIR}/optional-mastery-fixtures")
    set_tests_properties(opengold_godot_optional_mastery PROPERTIES
        FIXTURES_REQUIRED "godot_project;mastery_fixtures")
    opengold_godot_test(alert alert_view_tests "Alert UI tests passed"
        "--nick-fixtures=${PROJECT_BINARY_DIR}/alert-fixtures")
    set_tests_properties(opengold_godot_alert PROPERTIES
        FIXTURES_REQUIRED "godot_project;alert_fixtures")
    opengold_godot_test(light_attack light_attack_view_tests "Light attack UI/native checks passed"
        "--light-fixtures=${PROJECT_BINARY_DIR}/light-fixtures")
    set_tests_properties(opengold_godot_light_attack PROPERTIES
        FIXTURES_REQUIRED "godot_project;light_fixtures")
    # The tour scene runs the mastery rest check.
    opengold_godot_test(mastery_rest mastery_rest_view_tests "Weapon Mastery rest controls passed"
        --mastery-rest-check)
    opengold_godot_test(opportunity opportunity_view_tests "Opportunity view checks passed")
    opengold_godot_test(conditions condition_view_tests "Condition view checks passed" --conditions)
    opengold_godot_test(node_ownership node_ownership_tests "Native node ownership checks passed")
    opengold_godot_test(dialog_layouts dialog_layout_scene_tests "Dialog scenes passed")
    opengold_godot_test(startup_layout startup_layout_scene_tests "Startup layout scene passed")
    opengold_godot_test(tour_layout tour_layout_scene_tests "Tour layout scene passed")
    opengold_godot_test(embedded_view_layout embedded_view_layout_tests "Embedded view layout passed")
    opengold_godot_test(party_inventory party_inventory_view_tests "Party inventory modal checks passed")
    opengold_godot_test(party_card party_card_tests "Party card checks passed")
    opengold_godot_test(party_advance_layout party_advance_layout_tests "Party advance layout passed")
    opengold_godot_test(party_roster_wrapping party_roster_wrapping_tests "Party roster wrapping passed")
    opengold_godot_test(window_layout window_layout_scene_tests "Window layout scene passed")
    opengold_godot_test(screenshots screenshot_tests "Screenshot checks passed")
    add_test(NAME opengold_godot_old_user_folder COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DSCRIPT=${PROJECT_SOURCE_DIR}/tests/old_user_folder_tests.gd"
        "-DWORK=${CMAKE_BINARY_DIR}/godot-home/old_user_folder"
        -P "${PROJECT_SOURCE_DIR}/tests/old_user_folder.cmake")
    set_tests_properties(opengold_godot_old_user_folder PROPERTIES FIXTURES_REQUIRED godot_project
        TIMEOUT 260 LABELS godot PASS_REGULAR_EXPRESSION "Old user folder moved")
    opengold_godot_test(shutdown_key shutdown_tests "Shutdown check passed" --reset-game-path --shutdown-key)
    opengold_godot_test(shutdown_close shutdown_tests "Shutdown check passed" --reset-game-path --shutdown-close)
    opengold_godot_test(shutdown_dialog_paused shutdown_tests "Shutdown check passed"
        --reset-game-path --shutdown-dialog --shutdown-paused)
    # Needs original files; skipped without Pool of Radiance's files. The
    # saves the checks below load, written once rather than once per check.
    # The route writes them in its first steps and this run stops there, so
    # the checks do not wait for the whole route. The other maps' event saves
    # need all of it: opengold_expedition_tests writes those (area_event_fixtures).
    add_test(NAME opengold_expedition_fixtures COMMAND "${CMAKE_COMMAND}"
        "-DEXPEDITION=$<TARGET_FILE:opengold_expedition_tests>"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/expedition_fixtures.cmake")
    set_tests_properties(opengold_expedition_fixtures PROPERTIES FIXTURES_SETUP expedition_fixtures
        TIMEOUT 1300 SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Every one of those saves loads as the game loads it and saves again byte
    # for byte (#399), and so does every save of the other maps' events.
    add_test(NAME opengold_expedition_saves_resave
        COMMAND opengold_expedition_tests --resave "${CMAKE_BINARY_DIR}/expedition-fixtures")
    set_tests_properties(opengold_expedition_saves_resave PROPERTIES FIXTURES_REQUIRED expedition_fixtures
        TIMEOUT 600 SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_test(NAME opengold_area_event_resave
        COMMAND opengold_expedition_tests --resave "${CMAKE_BINARY_DIR}/area-fixtures")
    set_tests_properties(opengold_area_event_resave PROPERTIES FIXTURES_REQUIRED area_event_fixtures
        TIMEOUT 600 SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_test(NAME opengold_godot_ohlo_save_route COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DEXPEDITION=$<TARGET_FILE:opengold_expedition_tests>"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/ohlo-save-route"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/ohlo_save_route.cmake")
    set_tests_properties(opengold_godot_ohlo_save_route PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 240 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_test(NAME opengold_godot_slums_treasure COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/slums-treasure"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/slums_treasure.cmake")
    set_tests_properties(opengold_godot_slums_treasure PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 240 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    if(NOT PRODUCTION_BUILD)
        add_test(NAME opengold_godot_admin_secret_doors COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
            "-DWORK=${CMAKE_BINARY_DIR}/admin-secret-doors" -DSECRET_DOOR_PREVIEW=ON
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/slums_treasure.cmake")
        set_tests_properties(opengold_godot_admin_secret_doors PROPERTIES
            FIXTURES_REQUIRED "godot_project;expedition_fixtures"
            TIMEOUT 240 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    endif()
    add_test(NAME opengold_godot_portal_markers COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/portal-markers" -DPORTAL_MARKERS=ON
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/slums_treasure.cmake")
    set_tests_properties(opengold_godot_portal_markers PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 240 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_test(NAME opengold_godot_area_crossing COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DEXPEDITION=$<TARGET_FILE:opengold_expedition_tests>"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/area-crossing"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/area_crossing.cmake")
    set_tests_properties(opengold_godot_area_crossing PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 240 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    if(PRODUCTION_BUILD)
        set(check_admin_credit OFF)
    else()
        set(check_admin_credit ON)
    endif()
    add_test(NAME opengold_godot_shop_disclosure COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/shop-disclosure"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        "-DCHECK_ADMIN_CREDIT=${check_admin_credit}"
        -P "${PROJECT_SOURCE_DIR}/tests/shop_disclosure.cmake")
    set_tests_properties(opengold_godot_shop_disclosure PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 240 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Every New Phlan shop, temple and inn, with original files, as three
    # checks side by side: the shops (1), the temples (2), and the inns, the
    # notices, the city watch and whatever else the folder holds (0). The
    # first's --except must name every --only of the others, so that no save
    # is left out.
    set(town_service_saves "--except=shop,temple" "--only=shop" "--only=temple")
    foreach(shard RANGE 2)
        list(GET town_service_saves ${shard} saves)
        add_test(NAME opengold_godot_town_services_${shard} COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
            "-DWORK=${CMAKE_BINARY_DIR}/town-services-${shard}" "-DSAVES=${saves}"
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/town_services.cmake")
        set_tests_properties(opengold_godot_town_services_${shard} PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
            TIMEOUT 1300 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    # A sample of the Slums' event squares, every branch of each event, the
    # first fight of each played out, with original files.
    # These saves need only the Slums. Generate and resave them separately
    # so the events can run while the full expedition visits other maps.
    set(slums_folder "${CMAKE_BINARY_DIR}/slums-fixtures")
    add_test(NAME opengold_slums_event_fixtures COMMAND "${CMAKE_COMMAND}"
        "-DEXPEDITION=$<TARGET_FILE:opengold_expedition_tests>"
        "-DFIXTURES=${slums_folder}" -DSLUMS_ONLY=ON
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/expedition_fixtures.cmake")
    set_tests_properties(opengold_slums_event_fixtures PROPERTIES FIXTURES_SETUP slums_event_fixtures
        TIMEOUT 1300 SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_test(NAME opengold_slums_event_resave COMMAND opengold_expedition_tests --resave "${slums_folder}")
    set_tests_properties(opengold_slums_event_resave PROPERTIES FIXTURES_REQUIRED slums_event_fixtures
        TIMEOUT 600 SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Partition the same sorted saves by index, each with its own user directory.
    set(slums_shards 4)
    math(EXPR last_shard "${slums_shards} - 1")
    foreach(shard RANGE ${last_shard})
        add_test(NAME opengold_godot_slums_events_${shard} COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DFIXTURES=${slums_folder}"
            "-DWORK=${CMAKE_BINARY_DIR}/slums-events-${shard}" "-DSHARD=${shard}" "-DSHARDS=${slums_shards}"
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/slums_events.cmake")
        set_tests_properties(opengold_godot_slums_events_${shard} PROPERTIES FIXTURES_REQUIRED "godot_project;slums_event_fixtures"
            TIMEOUT 1300 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    # A sample of every other map's event squares, the same way, partitioned
    # by index as the Slums' saves are.
    set(area_shards 4)
    math(EXPR last_shard "${area_shards} - 1")
    foreach(shard RANGE ${last_shard})
        add_test(NAME opengold_godot_area_events_${shard} COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DFIXTURES=${CMAKE_BINARY_DIR}/area-fixtures"
            "-DWORK=${CMAKE_BINARY_DIR}/area-events-${shard}" "-DSHARD=${shard}" "-DSHARDS=${area_shards}"
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/area_events.cmake")
        set_tests_properties(opengold_godot_area_events_${shard} PROPERTIES FIXTURES_REQUIRED "godot_project;area_event_fixtures"
            TIMEOUT 1300 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    add_test(NAME opengold_godot_training_hall COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/training-hall"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/training_hall_view.cmake")
    set_tests_properties(opengold_godot_training_hall PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 720 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # New Phlan's arena master hires partners out while the party has room (#1458).
    add_test(NAME opengold_godot_hiring_hall COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/hiring-hall"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/hiring_hall.cmake")
    set_tests_properties(opengold_godot_hiring_hall PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 420 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Pool of Radiance's STING keys, launched with --sting and without (#891).
    add_test(NAME opengold_godot_sting COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DCOMBAT_FIXTURE=${PROJECT_BINARY_DIR}/original-combat-fixtures/move.save"
        "-DWORK=${CMAKE_BINARY_DIR}/sting"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/sting_view.cmake")
    set_tests_properties(opengold_godot_sting PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures;original_combat_fixtures"
        TIMEOUT 420 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_test(NAME opengold_godot_slums_encounter COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/slums-encounter"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/slums_encounter.cmake")
    set_tests_properties(opengold_godot_slums_encounter PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 450 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Wandering goblins walk up through every distance frame (issue 1249).
    add_test(NAME opengold_godot_slums_approach COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/slums-approach"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>" -DSAVE=goblins
        -DSCRIPT=approach_view_tests "-DEXPECTED=Approach checks passed"
        -P "${PROJECT_SOURCE_DIR}/tests/weapon_sets.cmake")
    set_tests_properties(opengold_godot_slums_approach PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 300 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # The Slums' two Goblin Leaders with original combat art (issue 1255).
    add_test(NAME opengold_godot_goblin_bow COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_goblin_bow_tests>"
        "-DWORK=${CMAKE_BINARY_DIR}/goblin-bow"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/goblin_bow.cmake")
    set_tests_properties(opengold_godot_goblin_bow PROPERTIES FIXTURES_REQUIRED godot_project
        TIMEOUT 320 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_test(NAME opengold_godot_player_weapon_pose COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_goblin_bow_tests>"
        "-DWORK=${CMAKE_BINARY_DIR}/player-weapon-pose"
        -DSCRIPT=player_weapon_pose_tests "-DEXPECTED=Player weapon pose passed"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/goblin_bow.cmake")
    set_tests_properties(opengold_godot_player_weapon_pose PROPERTIES FIXTURES_REQUIRED godot_project
        TIMEOUT 320 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # A member's record opened while it fights (issue 1259).
    add_test(NAME opengold_godot_fight_record COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_goblin_bow_tests>"
        "-DWORK=${CMAKE_BINARY_DIR}/fight-record"
        -DSCRIPT=fight_record_view_tests "-DEXPECTED=Fight record passed"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/goblin_bow.cmake")
    set_tests_properties(opengold_godot_fight_record PROPERTIES FIXTURES_REQUIRED godot_project
        TIMEOUT 320 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # A member's character sheet under the original rules (issue 862).
    add_test(NAME opengold_godot_town_sheet COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_character_sheet_tests>"
        "-DWORK=${CMAKE_BINARY_DIR}/town-sheet-view"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/town_sheet_view.cmake")
    set_tests_properties(opengold_godot_town_sheet PROPERTIES FIXTURES_REQUIRED godot_project
        TIMEOUT 460 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # The same sheet on the party screen and in the character pool (issue 862),
    # and what the card and the sheet tell of a member's effects (issues 1258, 1259).
    foreach(host party pool effects)
        add_test(NAME opengold_godot_${host}_sheet COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_character_sheet_tests>"
            "-DWORK=${CMAKE_BINARY_DIR}/${host}-sheet-view"
            "-DSCRIPT=${host}_sheet_view_tests" "-DEXPECTED=Sheet view passed: ${host}"
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/town_sheet_view.cmake")
        set_tests_properties(opengold_godot_${host}_sheet PROPERTIES FIXTURES_REQUIRED godot_project
            TIMEOUT 460 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    add_test(NAME opengold_godot_weapon_sets COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/weapon-sets"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/weapon_sets.cmake")
    set_tests_properties(opengold_godot_weapon_sets PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 300 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # The member's sheet by keyboard in the Slums, where Enter on another
    # member's row selects that member.
    add_test(NAME opengold_godot_sheet_keys_slums COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
        "-DWORK=${CMAKE_BINARY_DIR}/sheet-keys-slums"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -DSCRIPT=sheet_keys_tests "-DEXPECTED=Sheet keys passed"
        -P "${PROJECT_SOURCE_DIR}/tests/weapon_sets.cmake")
    set_tests_properties(opengold_godot_sheet_keys_slums PROPERTIES FIXTURES_REQUIRED "godot_project;expedition_fixtures"
        TIMEOUT 300 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # The UI audit, a check for each of its parts: English (0), Spanish (1)
    # and French (2), and the 200% text pass (3).
    set(ui_audit_parts en es fr large-text)
    foreach(shard RANGE 3)
        list(GET ui_audit_parts ${shard} part)
        add_test(NAME opengold_godot_slums_ui_audit_${shard} COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DFIXTURES=${CMAKE_BINARY_DIR}/expedition-fixtures"
            "-DPLAYTEST_FIXTURES=${PROJECT_BINARY_DIR}/playtest-fixtures"
            "-DWORK=${CMAKE_BINARY_DIR}/slums-ui-audit-${shard}" "-DPART=${part}"
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/ui_audit.cmake")
        # The whole audit took about three and a half minutes alone on a debug
        # build, more beside other checks.
        set_tests_properties(opengold_godot_slums_ui_audit_${shard} PROPERTIES
            FIXTURES_REQUIRED "godot_project;playtest_fixtures;expedition_fixtures"
            TIMEOUT 1000 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    # Godot checks with original files; skipped without Pool of Radiance's files. Each
    # keeps its Godot user data under WORK (see original_view_check.cmake).
    function(opengold_original_check name expected)
        add_test(NAME "opengold_godot_${name}" COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}" "-DEXPECTED=${expected}"
            "-DWORK=${CMAKE_BINARY_DIR}/original-checks/${name}" ${ARGN}
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/original_view_check.cmake")
        set_tests_properties("opengold_godot_${name}" PROPERTIES
            FIXTURES_REQUIRED godot_project TIMEOUT 320 LABELS godot
            SKIP_REGULAR_EXPRESSION "Skipped: ")
    endfunction()
    # Character-creation screens. Arguments holding an escaped ";" must call
    # opengold_original_check directly: a second function call unescapes it.
    function(opengold_creation_check name expected)
        opengold_original_check("creation_${name}" "${expected}" ${ARGN})
    endfunction()
    opengold_original_check(character_pool_save "Character Pool save passed"
        -DSCRIPT=character_pool_persistence_tests -DARGS=--original-rules)
    opengold_original_check(character_pool_restart "Character Pool restart passed"
        -DSCRIPT=character_pool_persistence_tests -DKEEP_WORK=ON
        "-DWORK=${CMAKE_BINARY_DIR}/original-checks/character_pool_save"
        "-DARGS=--original-rules\;--restore-pool")
    set_tests_properties(opengold_godot_character_pool_save PROPERTIES
        FIXTURES_SETUP character_pool_saved)
    set_tests_properties(opengold_godot_character_pool_restart PROPERTIES
        FIXTURES_REQUIRED "godot_project;character_pool_saved")
    opengold_original_check(spell_preparation "Shared spell preparation view passed"
        -DSCRIPT=spell_preparation_view_tests -DARGS=--original-rules)
    # The character check makes every class and race (about 95 seconds alone):
    # under a full run's load it needs more than the default 300.
    opengold_creation_check(character "Godot C++ character check passed" -DCHECK_FLAG=--character-check
        -DTEST_TIMEOUT=1200)
    set_tests_properties(opengold_godot_creation_character PROPERTIES TIMEOUT 1260)
    # The party check saves a campaign that the restart check then loads.
    opengold_creation_check(party "Godot party check passed"
        -DCHECK_FLAG=--party-check "-DARGS=--save-check-write"
        "-DWORK=${CMAKE_BINARY_DIR}/creation-checks/saves")
    set_tests_properties(opengold_godot_creation_party PROPERTIES FIXTURES_SETUP creation_save)
    # The same route with an Orc, who also uses Adrenaline Rush in camp.
    opengold_creation_check(party_orc "Godot party check passed"
        -DCHECK_FLAG=--party-check "-DARGS=--adrenaline-check")
    opengold_creation_check(save_read "Godot campaign restart check passed"
        -DCHECK_FLAG=--save-check-read -DKEEP_WORK=ON
        "-DWORK=${CMAKE_BINARY_DIR}/creation-checks/saves")
    set_tests_properties(opengold_godot_creation_save_read PROPERTIES
        FIXTURES_REQUIRED "godot_project;creation_save")
    opengold_creation_check(advancement "Godot advancement passed" -DCHECK_FLAG=--advancement-check)
    opengold_creation_check(equipment_art "Equipment artwork checks passed"
        -DCHECK_FLAG=--equipment-art-check)
    opengold_creation_check(defeat "Godot defeat check passed" -DCHECK_FLAG=--defeat-check)
    opengold_creation_check(expedition "Godot expedition passed" -DCHECK_FLAG=--expedition-check)
    # The same expedition under the original rules, fought on screen.
    opengold_creation_check(expedition_original "Godot expedition passed"
        -DCHECK_FLAG=--expedition-check -DARGS=--original-rules)
    opengold_creation_check(reincarnate "Godot reincarnation passed" -DCHECK_FLAG=--reincarnate-check)
    opengold_creation_check(training "Training UI checks passed" -DSCRIPT=training_view_tests)
    # The SRD dice and Adjust scores pages: frame, keyboard assignment, Tab order.
    opengold_creation_check(srd_scores "SRD creation view passed" -DSCRIPT=srd_creation_view_tests
        -DARGS=--fixed-seed)
    # A character made under the original rules, page by page.
    opengold_creation_check(original "Original creation view passed"
        -DSCRIPT=original_creation_view_tests -DARGS=--original-rules)
    # Modify Character on the party screen, by keyboard and mouse: Pool of
    # Radiance's here, the other games' below (with their files); the SRD's
    # party screen offers none.
    opengold_creation_check(original_modify "Modify view passed: POOLRAD"
        -DSCRIPT=original_modify_view_tests -DARGS=--original-rules)
    opengold_creation_check(srd_modify "Modify view passed: the SRD offers none"
        -DSCRIPT=original_modify_view_tests -DARGS=--rules=srd)
    # A sample of every Human the screen can make, one screen after another,
    # with both fill orders and changes of background, class and species, some
    # made again on a fresh screen; the script explores every species when
    # run by hand.
    # A player's creation clicks, from their game log, repeated on the screen.
    opengold_original_check(creation_replay "Creation replay passed"
        -DSCRIPT=creation_explorer_tests
        "-DARGS=--replay=${PROJECT_SOURCE_DIR}/tests/fixtures/creation_clicks.log")
    # Two checks make the sample between them, every second character each.
    # Among four, one would begin with a character that --fresh makes again:
    # made on a fresh screen both times, it would compare nothing.
    foreach(shard RANGE 1)
        opengold_original_check(creation_explorer_${shard} "Creation explorer passed"
            -DSCRIPT=creation_explorer_tests -DTEST_TIMEOUT=1200
            "-DARGS=--race=Human\\;--policy=1\\;--detours\\;--shuffle=17\\;--sample=7\\;--fresh=3\\;--shard=${shard}/2")
        # All sixteen characters took about 90 s alone and over 300 s beside
        # the suite's heavier checks.
        set_tests_properties(opengold_godot_creation_explorer_${shard} PROPERTIES TIMEOUT 1260)
    endforeach()
    add_test(NAME opengold_godot_creation_portrait_fallback COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_character_sheet_tests>"
        "-DWORK=${CMAKE_BINARY_DIR}/portrait-record-view"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -DSCRIPT=portrait_fallback_tests -DFIXTURE_NAME=portrait
        "-DEXPECTED=Portrait fallback checks passed"
        -P "${PROJECT_SOURCE_DIR}/tests/town_sheet_view.cmake")
    set_tests_properties(opengold_godot_creation_portrait_fallback PROPERTIES
        FIXTURES_REQUIRED godot_project TIMEOUT 460 LABELS godot
        SKIP_REGULAR_EXPRESSION "Skipped: ")
    opengold_creation_check(handoff "Combat handoff checks passed" -DSCRIPT=combat_handoff_tests)
    # The Options screen's Sound effects and Music volumes.
    opengold_original_check(volume_options "Volume options passed"
        -DSCRIPT=volume_options_tests)
    opengold_creation_check(roster_layout "Roster layout checks passed"
        -DSCRIPT=roster_layout_tests
        "-DARGS=--roster-overflow=${CMAKE_BINARY_DIR}/expedition-fixtures/roster-overflow.ogs")
    set_tests_properties(opengold_godot_creation_roster_layout PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    # Reads rendered pixels, so it needs a real window rather than --headless.
    opengold_original_check(creation_goliath "Goliath game rendering checks passed"
        -DSCRIPT=goliath_render_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60")
    opengold_creation_check(hands "Equipment hand view checks passed"
        -DSCRIPT=equipment_hand_view_tests "-DARGS=--hands-fixture=${PROJECT_BINARY_DIR}/hands-ui.ogs"
        -DOUTPUT_FLAG=--hands-output "-DVERIFIER=$<TARGET_FILE:opengold_training_tests>"
        -DVERIFY_ARGS=--verify-hands-ui)
    set_tests_properties(opengold_godot_creation_hands PROPERTIES
        FIXTURES_REQUIRED "godot_project;hands_fixtures")
    foreach(klass cleric fighter paladin ranger rogue wizard)
        opengold_original_check(creation_asi_${klass} "ASI controls passed" -DSCRIPT=asi_view_tests
            "-DARGS=--style-class=${klass}\;--style-fixture=${PROJECT_BINARY_DIR}/asi-${klass}-ui.ogs"
            -DOUTPUT_FLAG=--style-output "-DVERIFIER=$<TARGET_FILE:opengold_advancement_tests>"
            "-DVERIFY_ARGS=--verify-asi-ui\;${klass}")
        set_tests_properties(opengold_godot_creation_asi_${klass} PROPERTIES
            FIXTURES_REQUIRED "godot_project;asi_fixtures")
    endforeach()
    # The Level up buttons in the roster, the exploration party list and the
    # member's sheet, and Escape in the level-up window.
    opengold_original_check(creation_level_up_buttons "Level up buttons passed"
        -DSCRIPT=level_up_buttons_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        "-DARGS=--level-up-fixture=${PROJECT_BINARY_DIR}/level-up-ui.ogs")
    set_tests_properties(opengold_godot_creation_level_up_buttons PROPERTIES
        FIXTURES_REQUIRED "godot_project;asi_fixtures")
    foreach(klass fighter wizard)
        opengold_original_check(creation_skilled_${klass} "Skilled controls passed" -DSCRIPT=skilled_view_tests
            "-DARGS=--style-class=${klass}\;--style-fixture=${PROJECT_BINARY_DIR}/asi-${klass}-ui.ogs")
        set_tests_properties(opengold_godot_creation_skilled_${klass} PROPERTIES
            FIXTURES_REQUIRED "godot_project;asi_fixtures")
    endforeach()
    # Spell and cantrip choices while creating a character.
    opengold_creation_check(cantrip "Cantrip creator checks passed" -DSCRIPT=cantrip_view_tests)
    opengold_creation_check(cleric_cantrip "Cleric cantrip creator checks passed"
        -DSCRIPT=cleric_cantrip_view_tests)
    opengold_creation_check(sorcerer "Sorcerer creator checks passed"
        -DSCRIPT=sorcerer_cantrip_view_tests)
    opengold_creation_check(warlock "Warlock creator checks passed"
        -DSCRIPT=warlock_cantrip_view_tests)
    opengold_creation_check(localization "Localization UI passed" -DSCRIPT=localization_tests)
    # Level-up screens loaded from fixtures the native tests write with original files.
    opengold_creation_check(blessed_warrior "Blessed Warrior view checks passed"
        -DSCRIPT=blessed_warrior_view_tests
        "-DARGS=--blessed-fixture=${PROJECT_BINARY_DIR}/blessed-warrior-ui.ogs")
    opengold_creation_check(cleric_preparation "Cleric choices view checks passed"
        -DSCRIPT=cleric_preparation_view_tests
        "-DARGS=--cleric-fixture=${PROJECT_BINARY_DIR}/cleric-choices-ui.ogs")
    opengold_creation_check(wizard_choices "Wizard choices view checks passed"
        -DSCRIPT=wizard_choices_view_tests
        "-DARGS=--wizard-fixture=${PROJECT_BINARY_DIR}/wizard-choices-ui.ogs")
    foreach(name blessed_warrior cleric_preparation wizard_choices)
        set_tests_properties(opengold_godot_creation_${name} PROPERTIES
            FIXTURES_REQUIRED "godot_project;spell_choice_fixtures")
    endforeach()
    opengold_creation_check(scholar "Scholar view checks passed" -DSCRIPT=scholar_view_tests
        "-DARGS=--scholar-fixture=${PROJECT_BINARY_DIR}/scholar-ui.ogs"
        -DOUTPUT_FLAG=--scholar-output "-DVERIFIER=$<TARGET_FILE:opengold_training_tests>"
        -DVERIFY_ARGS=--verify-scholar)
    opengold_creation_check(rogue_advancement "Rogue advancement UI checks passed"
        -DSCRIPT=rogue_advancement_view_tests
        "-DARGS=--rogue-fixture=${PROJECT_BINARY_DIR}/rogue-advancement-ui.ogs"
        -DOUTPUT_FLAG=--rogue-output "-DVERIFIER=$<TARGET_FILE:opengold_training_tests>"
        -DVERIFY_ARGS=--verify-rogue-ui)
    foreach(name scholar rogue_advancement)
        set_tests_properties(opengold_godot_creation_${name} PROPERTIES
            FIXTURES_REQUIRED "godot_project;advancement_ui_fixtures")
    endforeach()
    opengold_creation_check(discovery_swap "Discovery swap view checks passed"
        -DSCRIPT=discovery_swap_view_tests
        "-DARGS=--discovery-fixture=${PROJECT_BINARY_DIR}/discovery-swap-ui.ogs")
    set_tests_properties(opengold_godot_creation_discovery_swap PROPERTIES
        FIXTURES_REQUIRED "godot_project;discovery_ui_fixtures")
    foreach(klass fighter paladin ranger)
        set(fixture "${PROJECT_BINARY_DIR}/style-${klass}-ui.ogs")
        opengold_original_check(creation_style_${klass}
            "Fighting Style advancement UI checks passed" -DSCRIPT=style_advancement_view_tests
            "-DARGS=--style-class=${klass}\;--style-fixture=${fixture}"
            -DOUTPUT_FLAG=--style-output "-DVERIFIER=$<TARGET_FILE:opengold_training_tests>"
            "-DVERIFY_ARGS=--verify-style-ui\;${klass}")
        set_tests_properties(opengold_godot_creation_style_${klass} PROPERTIES
            FIXTURES_REQUIRED "godot_project;advancement_ui_fixtures")
        # The same route, choosing Two-Weapon Fighting.
        opengold_original_check(creation_style_light_${klass}
            "Fighting Style advancement UI checks passed" -DSCRIPT=style_advancement_view_tests
            "-DARGS=--style-class=${klass}\;--style-fixture=${fixture}\;--style-light"
            -DOUTPUT_FLAG=--style-output "-DVERIFIER=$<TARGET_FILE:opengold_training_tests>"
            "-DVERIFY_ARGS=--verify-light-style-ui\;${klass}")
        set_tests_properties(opengold_godot_creation_style_light_${klass} PROPERTIES
            FIXTURES_REQUIRED "godot_project;advancement_ui_fixtures")
    endforeach()
    # A pending Weapon Mastery choice survives saving from the rest dialog.
    opengold_original_check(mastery_rest_save "Weapon Mastery rest saving controls passed"
        -DSCRIPT=mastery_rest_save_view_tests
        "-DARGS=--style-fixture=${PROJECT_BINARY_DIR}/mastery-rest-pending.ogs")
    set_tests_properties(opengold_godot_mastery_rest_save PROPERTIES
        FIXTURES_REQUIRED "godot_project;mastery_rest_fixture")
    opengold_original_check(combat_opening_frame "Campaign combat opening frame passed"
        -DSCRIPT=combat_opening_frame_tests
        "-DARGS=--slums-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums/orcs-strong.ogs")
    set_tests_properties(opengold_godot_combat_opening_frame PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    opengold_original_check(combat_manual_movement "Campaign manual movement passed"
        -DSCRIPT=combat_manual_movement_tests
        "-DARGS=--slums-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums/orcs-strong.ogs\;--fixed-seed")
    set_tests_properties(opengold_godot_combat_manual_movement PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    opengold_original_check(combat_projectile_wall "Campaign projectile wall checks passed"
        -DSCRIPT=combat_projectile_wall_tests
        "-DARGS=--slums-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums/orcs.ogs\;--fixed-seed")
    set_tests_properties(opengold_godot_combat_projectile_wall PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    opengold_original_check(combat_loot_save "Loot save UI passed"
        -DSCRIPT=combat_loot_save_tests
        "-DARGS=--slums-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums/orcs-strong.ogs\;--mixed-loot-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums/orcs-mixed-loot.ogs")
    set_tests_properties(opengold_godot_combat_loot_save PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    opengold_original_check(slums_take_all "Slums Take All passed"
        -DSCRIPT=slums_take_all_tests
        "-DARGS=--fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums-take-all.ogs\;--fixed-seed")
    set_tests_properties(opengold_godot_slums_take_all PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    opengold_original_check(loot_checkbox "Loot class restriction rendering passed"
        -DSCRIPT=combat_loot_save_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        "-DARGS=--slums-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums/orcs-strong.ogs\;--mixed-loot-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums/orcs-mixed-loot.ogs\;--loot-checkbox\;--fixed-seed")
    set_tests_properties(opengold_godot_loot_checkbox PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures" RESOURCE_LOCK godot_window)
    opengold_original_check(loot_filter "Loot filter passed"
        -DSCRIPT=loot_filter_tests
        "-DARGS=--fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums-take-all.ogs\;--fixed-seed")
    set_tests_properties(opengold_godot_loot_filter PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    opengold_original_check(adventure_clock "Adventure clock checks passed"
        -DSCRIPT=adventure_clock_tests
        "-DARGS=--clock-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/original-hall.ogs")
    set_tests_properties(opengold_godot_adventure_clock PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    opengold_original_check(dialogue_history "Exploration dialogue history passed"
        -DSCRIPT=exploration_dialogue_history_tests
        "-DARGS=--dialogue-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/original-hall.ogs\;--save-worker-check")
    set_tests_properties(opengold_godot_dialogue_history PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    # The combat demo's heroes and Kobolds use art decoded from the original
    # files. These read rendered pixels, so they need a real window.
    opengold_original_check(combat_demo_scene "Combat demo checks passed"
        -DSCRIPT=combat_demo_scene_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        -DARGS=--combat-demo)
    opengold_original_check(original_skull "Original skull cue passed"
        -DSCRIPT=original_skull_view_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        "-DARGS=--original-fixtures=${PROJECT_BINARY_DIR}/original-combat-fixtures")
    set_tests_properties(opengold_godot_original_skull PROPERTIES
        FIXTURES_REQUIRED "godot_project;original_combat_fixtures" RESOURCE_LOCK godot_window)
    opengold_original_check(original_due_spell_sounds "Due spells passed"
        -DSCRIPT=original_due_spells_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        "-DARGS=--original-fixtures=${PROJECT_BINARY_DIR}/original-combat-fixtures\\;--sounds")
    set_tests_properties(opengold_godot_original_due_spell_sounds PROPERTIES
        FIXTURES_REQUIRED "godot_project;original_combat_fixtures" RESOURCE_LOCK godot_window)
    opengold_original_check(original_bow_flight "Original bow flight passed"
        -DSCRIPT=original_bow_flight_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        "-DARGS=--original-fixtures=${PROJECT_BINARY_DIR}/original-combat-fixtures")
    set_tests_properties(opengold_godot_original_bow_flight PROPERTIES
        FIXTURES_REQUIRED "godot_project;original_combat_fixtures" RESOURCE_LOCK godot_window)
    opengold_original_check(dart_flight "Dart flight checks passed"
        -DSCRIPT=dart_flight_tests
        "-DARGS=--original-fixtures=${PROJECT_BINARY_DIR}/original-combat-fixtures\\;--thrown-fixtures=${PROJECT_BINARY_DIR}/thrown-fixtures")
    set_tests_properties(opengold_godot_dart_flight PROPERTIES
        FIXTURES_REQUIRED "godot_project;original_combat_fixtures;thrown_fixtures")
    opengold_original_check(original_enemy_bow "Enemy bow shots passed"
        -DSCRIPT=original_enemy_bow_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        "-DARGS=--original-fixtures=${PROJECT_BINARY_DIR}/original-combat-fixtures")
    set_tests_properties(opengold_godot_original_enemy_bow PROPERTIES
        FIXTURES_REQUIRED "godot_project;original_combat_fixtures" RESOURCE_LOCK godot_window)
    opengold_original_check(combat_death_scene "Combat death presentation checks passed"
        -DSCRIPT=combat_death_scene_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        -DARGS=--combat-demo)
    opengold_original_check(party_shot "Party shot checks passed" -DSCRIPT=party_shot_view_tests
        "-DARGS=--combat-demo\\;--combat-demo-party=rogue\\;--combat-demo-enemies=ogre")
    opengold_original_check(combat_hover_scene "Combat hover checks passed"
        -DSCRIPT=combat_hover_scene_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        -DARGS=--combat-demo)
    opengold_original_check(combat_unconscious_scene "Unconscious combatant captured"
        -DSCRIPT=combat_unconscious_scene_tests -DGRAPHICAL=ON "-DGODOT_ARGS=--fixed-fps\;60"
        -DARGS=--combat-demo)
    # The checks drawn in a window get their own invisible display
    # (tests/virtual_display.cmake). Under cage each display is private, so they
    # run side by side; xvfb-run, the fallback, can give two checks started
    # together the same display, so there they run one at a time.
    find_program(OPENGOLD_CAGE cage)
    if(NOT OPENGOLD_CAGE)
        set_tests_properties(opengold_godot_spell_effects opengold_godot_creation_goliath
            opengold_godot_creation_level_up_buttons
            opengold_godot_portal_markers opengold_godot_slums_approach
            opengold_godot_goblin_bow opengold_godot_player_weapon_pose
            opengold_godot_fight_record
            opengold_godot_weapon_sets opengold_godot_combat_demo_scene
            opengold_godot_combat_death_scene opengold_godot_combat_hover_scene
            opengold_godot_combat_unconscious_scene opengold_godot_sheet_keys_slums
            PROPERTIES RESOURCE_LOCK godot_window)
        if(NOT PRODUCTION_BUILD)
            set_tests_properties(opengold_godot_admin_secret_doors
                PROPERTIES RESOURCE_LOCK godot_window)
        endif()
    endif()
    # Startup and setup checks, each with its own settings.cfg. Skipped without
    # Pool of Radiance's files.
    function(opengold_settings_check name script expected)
        add_test(NAME "opengold_godot_${name}" COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DSCRIPT=${PROJECT_SOURCE_DIR}/tests/${script}.gd" "-DEXPECTED=${expected}"
            "-DWORK=${CMAKE_BINARY_DIR}/settings-checks/${name}" ${ARGN}
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/settings_check.cmake")
        # Room for both of its runs, a restart included, at their own limit.
        set_tests_properties("opengold_godot_${name}" PROPERTIES
            FIXTURES_REQUIRED godot_project TIMEOUT 860 LABELS godot
            SKIP_REGULAR_EXPRESSION "Skipped: ")
    endfunction()
    # OpenGoldBox's title, the main menu, the games, Pool of Radiance's title and
    # its menu (the user's design, 2026-11-14).
    opengold_settings_check(unit_options unit_options_tests "Unit options passed"
        -DRESTART_ARGS=--units-restart "-DRESTART_EXPECTED=Unit preferences restored")
    set(ai_movement_fixture "--slums-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/slums/trolls.ogs")
    opengold_settings_check(ai_movement ai_movement_tests "AI movement passed at 150 ms"
        "-DARGS=${ai_movement_fixture}\;--fixed-seed"
        "-DRESTART_ARGS=${ai_movement_fixture}\;--fixed-seed\;--movement-pause-restart"
        "-DRESTART_EXPECTED=AI movement passed at 80 ms")
    set_tests_properties(opengold_godot_ai_movement PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    set(rope_guild_fixture "--load-save=${CMAKE_BINARY_DIR}/expedition-fixtures/rope-guild-door.ogs")
    opengold_settings_check(rope_guild_minimap rope_guild_minimap_tests "Rope Guild minimap defaults on"
        "-DARGS=--game=POOLRAD\;--rules=original\;--fixed-seed\;${rope_guild_fixture}"
        "-DRESTART_ARGS=--game=POOLRAD\;--rules=original\;--fixed-seed\;${rope_guild_fixture}\;--position-off"
        "-DRESTART_EXPECTED=Rope Guild minimap off preference restored")
    set_tests_properties(opengold_godot_rope_guild_minimap PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    opengold_settings_check(pool_paladin pool_paladin_view_tests "Pool Paladin default passed"
        -DRESTART_ARGS=--pool-paladins-off "-DRESTART_EXPECTED=Pool Paladin Off restored")
    opengold_settings_check(startup startup_tests "Startup check passed: OpenGoldBox's title")
    # The startup menu: Options, a button for each game and Exit to desktop.
    opengold_settings_check(startup_menu startup_menu_tests "Startup menu passed: Options")
    opengold_settings_check(startup_menu_exit startup_menu_tests
        "Startup menu passed: Exit to desktop" -DARGS=--menu-exit)
    opengold_settings_check(startup_menu_secret startup_menu_tests
        "Startup menu passed: Secret" -DARGS=--secret)
    opengold_settings_check(startup_menu_gateway startup_menu_tests
        "Startup menu passed: Gateway" -DARGS=--gateway)
    opengold_settings_check(startup_menu_darkness startup_menu_tests
        "Startup menu passed: Pools of Darkness" -DARGS=--darkness)
    opengold_settings_check(startup_menu_treasure startup_menu_tests
        "Startup menu passed: Treasures" -DARGS=--treasure)
    # Countdown's solar map on the exploration screen, from the save
    # opengold_countdown_solar_map_fixture writes: the pad and the keys fly,
    # the Options' Fly at once and Course flown change it, the pointer names
    # a body and a body's menu is its script's.
    opengold_settings_check(solar_map solar_map_tests "Solar map passed"
        "-DARGS=--game=buck-rogers-countdown-to-doomsday\;--rules=original\;--load-save=${CMAKE_BINARY_DIR}/countdown-solar-map.ogs")
    set_tests_properties(opengold_godot_solar_map PROPERTIES
        FIXTURES_REQUIRED "godot_project;countdown_solar_map")
    opengold_settings_check(wilderness_movement wilderness_movement_tests "Wilderness movement passed"
        "-DARGS=--game=buck-rogers-matrix-cubed\;--rules=original\;--load-save=${CMAKE_BINARY_DIR}/matrix-wilderness.ogs")
    set_tests_properties(opengold_godot_wilderness_movement PROPERTIES
        FIXTURES_REQUIRED "godot_project;matrix_wilderness")
    # A Buck Rogers ground fight on the combat screen, with Countdown's item
    # names: a chaff grenade readied, launched and spent.
    opengold_settings_check(buck_combat buck_combat_view_tests "Buck Rogers combat view checks passed"
        "-DARGS=--buck-fixtures=${PROJECT_BINARY_DIR}/buck-combat-fixtures")
    set_tests_properties(opengold_godot_buck_combat PROPERTIES
        FIXTURES_REQUIRED "godot_project;buck_combat_fixtures")
    # Matrix Cubed's surveillance-room fight from the earned route's save: the
    # allies Leadership leads are the player's, the others stay on Quick.
    opengold_settings_check(buck_led_allies buck_led_allies_tests "Buck Rogers led allies passed"
        "-DARGS=--game=buck-rogers-matrix-cubed\;--rules=original\;--load-save=${PROJECT_BINARY_DIR}/matrix-led-allies.ogs")
    set_tests_properties(opengold_godot_buck_led_allies PROPERTIES
        FIXTURES_REQUIRED "godot_project;matrix_led_allies")
    # A Countdown training's specialization page and skill screen after
    # HQ's Train, from the save opengold_countdown_training_fixture writes.
    opengold_settings_check(buck_rogers_training buck_rogers_training_tests
        "Buck Rogers training passed"
        "-DARGS=--game=buck-rogers-countdown-to-doomsday\;--rules=original\;--load-save=${CMAKE_BINARY_DIR}/countdown-training.ogs")
    set_tests_properties(opengold_godot_buck_rogers_training PROPERTIES
        FIXTURES_REQUIRED "godot_project;countdown_training")
    # The Buck Rogers games' ship-combat options on the Options screen.
    opengold_settings_check(startup_menu_buck_rogers startup_menu_tests
        "Startup menu passed: Buck Rogers" -DARGS=--buck-rogers)
    opengold_settings_check(startup_menu_dark_queen startup_menu_tests
        "Startup menu passed: Dark Queen" -DARGS=--dark-queen)
    # Unlimited Adventures: the kit's folder, the test design's folder (written
    # by opengold_ua_session_tests), a party made under the kit's rules and the
    # design's start.
    opengold_settings_check(startup_menu_ua startup_menu_tests
        "Startup menu passed: Unlimited Adventures"
        "-DARGS=--ua\;--ua-design=${OPENGOLD_UA_DESIGN_FIXTURE}")
    set_property(TEST opengold_godot_startup_menu_ua APPEND PROPERTY
        FIXTURES_REQUIRED ua_design_fixture)
    # Each later game's creation uses the budget instead of Modify Character.
    # Skipped without a game's files. The Krynn games' cleric checks below make
    # the same checks and more.
    foreach(folder CURSE SECRET GATEWAY DARKNESS TREASURE)
        string(TOLOWER "${folder}" lower)
        opengold_settings_check(original_modify_${lower} original_modify_view_tests
            "Modify view passed: ${folder}" "-DARGS=--game=${folder}\;--rules=original")
    endforeach()
    opengold_settings_check(champions_cleric original_modify_view_tests
        "Modify view passed: COK" "-DARGS=--game=COK\;--rules=original\;--cleric-deity-check")
    opengold_settings_check(death_knights_cleric original_modify_view_tests
        "Modify view passed: DKK" "-DARGS=--game=DKK\;--rules=original\;--cleric-deity-check")
    opengold_settings_check(dark_queen_cleric original_modify_view_tests
        "Modify view passed: DQK" "-DARGS=--game=DQK\;--rules=original\;--cleric-deity-check")
    opengold_settings_check(original_modify_ua original_modify_view_tests
        "Modify view passed: UA"
        "-DARGS=--game=UA\;--rules=original\;--ua-design=${OPENGOLD_UA_DESIGN_FIXTURE}")
    set_property(TEST opengold_godot_original_modify_ua APPEND PROPERTY
        FIXTURES_REQUIRED ua_design_fixture)
    # Creation in the Buck Rogers games: a character made page by page in the
    # smallest window (docs/PROJECT-REFERENCE.md, "The Buck Rogers games").
    # Skipped without a game's files.
    foreach(folder buck-rogers-countdown-to-doomsday buck-rogers-matrix-cubed)
        string(REPLACE "buck-rogers-" "" short "${folder}")
        string(REPLACE "-" "_" short "${short}")
        opengold_settings_check(buck_rogers_creation_${short} buck_rogers_creation_view_tests
            "Buck Rogers creation passed" "-DARGS=--game=${folder}\;--rules=original")
    endforeach()
    # The same Warrior at 200% text, where the stacked layout once left the
    # specialization and skill lists empty (issue #817).
    opengold_settings_check(buck_rogers_creation_countdown_large_text
        buck_rogers_creation_view_tests "Buck Rogers creation passed"
        "-DARGS=--game=buck-rogers-countdown-to-doomsday\;--rules=original\;--text-size=200")
    # Each game's save and load screens list its own saves, and a save of
    # another game starts that game. Skipped without Curse's files.
    opengold_settings_check(saves_by_game saves_by_game_tests "Saves by game passed")
    # Another game's save loaded in play, from a folder the search found: the
    # game asks about it as startup does.
    foreach(found_load confirm decline)
        opengold_settings_check(saves_by_game_found_${found_load} saves_by_game_tests
            "Saves by game passed: found folder ${found_load}"
            "-DARGS=--found-load=${found_load}")
    endforeach()
    # Quick save and quick load, F5 and F9 and the in-game menu's entries, in
    # Pool of Radiance under the SRD and Curse under the original rules.
    opengold_settings_check(exit_save exit_save_tests "Exit save written through the desktop button"
        "-DARGS=--game=POOLRAD\;--default-party\;--save-worker-check"
        "-DRESTART_ARGS=--verify-exit-save"
        "-DRESTART_EXPECTED=Exit save restored")
    opengold_settings_check(autosave autosave_tests "Map and timed autosave triggers passed"
        "-DARGS=--gate-fixture=${CMAKE_BINARY_DIR}/expedition-fixtures/west-gate.ogs"
        "-DRESTART_ARGS=--verify-autosave"
        "-DRESTART_EXPECTED=Autosave preferences and destination restored")
    set_tests_properties(opengold_godot_autosave PROPERTIES
        FIXTURES_REQUIRED "godot_project;expedition_fixtures")
    foreach(rules original srd)
        opengold_settings_check(equipment_reload_${rules} equipment_reload_tests "Saved two distinct loadouts"
            "-DARGS=--game=POOLRAD\;--rules=${rules}\;--default-party"
            "-DRESTART_ARGS=--verify-equipment-reload"
            "-DRESTART_EXPECTED=Equipment reload restored both loadouts")
    endforeach()
    if(PRODUCTION_BUILD)
        opengold_settings_check(production_shortcut admin_panel_tests "Production test shortcut absent"
            "-DARGS=--game=POOLRAD\;--rules=original\;--default-party\;--production-check")
        add_test(NAME opengold_production_export
            COMMAND "${CMAKE_COMMAND}" "-DOUTPUT=${game_output}" "-DEXPORT=${export_path}"
                "-DLIBRARY=$<TARGET_FILE:opengoldbox_game>"
                -P "${PROJECT_SOURCE_DIR}/tests/production_export.cmake")
    else()
        # --fixed-fps: the check runs the game's clock eight times faster, and in
        # a window that clock otherwise follows the wall, where eight slow
        # frames outlast the note the check reads after them.
        foreach(rules original srd)
            opengold_settings_check(admin_panel_${rules} admin_panel_tests "Admin panel checks passed"
                "-DARGS=--game=POOLRAD\;--rules=${rules}\;--default-party"
                "-DGRAPHICAL=$<STREQUAL:${rules},original>"
                "-DGODOT_ARGS=--resolution\;1120x800\;--fixed-fps\;60")
        endforeach()
        # The original rules' run is drawn in a window: see godot_window above.
        if(NOT OPENGOLD_CAGE)
            set_tests_properties(opengold_godot_admin_panel_original
                PROPERTIES RESOURCE_LOCK godot_window)
        endif()
    endif()
    opengold_settings_check(ally_spell_cancel ally_spell_cancel_tests "Hostile spell cancellation passed"
        "-DARGS=--game=POOLRAD\;--rules=original\;--default-party\;--original-fixtures=${CMAKE_BINARY_DIR}/original-combat-fixtures")
    set_tests_properties(opengold_godot_ally_spell_cancel PROPERTIES
        FIXTURES_REQUIRED "godot_project;original_combat_fixtures")
    opengold_settings_check(quick_save_pool quick_save_tests "Quick save passed: POOLRAD"
        "-DARGS=--game=POOLRAD\;--rules=srd\;--default-party")
    opengold_settings_check(quick_save_curse quick_save_tests "Quick save passed: CURSE"
        "-DARGS=--game=CURSE\;--rules=original\;--default-party")
    # The checks' save wait ends when the game has finished a save, not when
    # the save's file changes.
    opengold_settings_check(save_wait save_wait_tests "Save wait passed"
        "-DARGS=--game=POOLRAD\;--rules=srd\;--default-party\;--save-worker-check")
    # The town on its own, which needs Pool of Radiance's files: Enter, Space
    # and V open its member sheet, Escape closes it.
    opengold_settings_check(tour_sheet_keys tour_sheet_keys_tests "Tour sheet keys passed")
    # The member's sheet by keyboard, exploring and in a fight, which shows it
    # to read only: Pool of Radiance's text sheet under the SRD in the checks'
    # fight, Death Knights of Krynn's character sheet under the original
    # rules in its opening's fight, and Countdown to Doomsday's text sheet.
    opengold_settings_check(sheet_keys_srd sheet_keys_tests "Sheet keys passed"
        "-DARGS=--game=POOLRAD\;--rules=srd\;--default-party\;--check-fight")
    opengold_settings_check(sheet_keys_dkk sheet_keys_tests "Sheet keys passed"
        "-DARGS=--game=DKK\;--rules=original\;--default-party\;--opening-fight")
    opengold_settings_check(sheet_keys_buck sheet_keys_tests "Sheet keys passed"
        "-DARGS=--game=buck-rogers-countdown-to-doomsday\;--rules=original\;--default-party")
    # Play with Default Party: each game begun with its default party, under
    # the original rules and under the SRD, explores with its six members and
    # plays its opening; Curse's game under the original rules is then saved
    # and continued from the save (--load-save, as Continue starts it).
    # Skipped without a game's files.
    foreach(rules original srd)
        opengold_settings_check(default_party_pool_${rules} default_party_tests
            "Default party passed: POOLRAD began"
            "-DARGS=--game=POOLRAD\;--rules=${rules}\;--default-party\;--opening=PHLAN")
        opengold_settings_check(default_party_secret_${rules} default_party_tests
            "Default party passed: SECRET began"
            "-DARGS=--game=SECRET\;--rules=${rules}\;--default-party\;--opening=GLACIER")
    endforeach()
    opengold_settings_check(default_party_curse_original default_party_tests
        "Default party passed: CURSE began"
        "-DARGS=--game=CURSE\;--rules=original\;--default-party\;--opening=AWAKEN\;--save-as=Tilverton"
        "-DRESTART_ARGS=--game=CURSE\;--rules=original\;--load-save=user://saves/CURSE/54696c766572746f6e.ogs"
        "-DRESTART_EXPECTED=Default party passed: CURSE continued")
    opengold_settings_check(default_party_curse_srd default_party_tests
        "Default party passed: CURSE began"
        "-DARGS=--game=CURSE\;--rules=srd\;--default-party\;--opening=AWAKEN")
    # Gateway, Pools of Darkness and Treasures have only their original-rules
    # party so far, begun as a player begins it: from the menus, past the
    # game's title, Play with Default Party and the original rules.
    opengold_settings_check(default_party_gateway_original default_party_tests
        "Default party passed: GATEWAY began"
        "-DARGS=--menu=GATEWAY\;--opening=AWAKEN TO DESPAIR")
    opengold_settings_check(default_party_darkness_original default_party_tests
        "Default party passed: DARKNESS began"
        "-DARGS=--menu=DARKNESS\;--opening=I AM ROLF, PORTMASTER")
    opengold_settings_check(default_party_treasure_original default_party_tests
        "Default party passed: TREASURE began"
        "-DARGS=--menu=TREASURE\;--opening=LATE SUMMER IN THE VALLEY OF DESSARIN")
    # So have the Krynn and Buck Rogers games, which have no SRD rules.
    # Death Knights' opening asks to rest: its casters' spell choices come up
    # before the text goes on to the battle, which must begin.
    set(opening_COK "AT THE INN OF THE LAST HOME IN SOLACE")
    set(opening_DKK "THE BATTLE IS JOINED")
    set(fight_DKK "\;--fight")
    set(opening_DQK "YOU ARRIVE IN PALANTHAS")
    set(opening_buck-rogers-countdown-to-doomsday "YOU HAVE DECIDED TO JOIN NEO")
    set(opening_buck-rogers-matrix-cubed "YOU EASE INTO ORBIT AROUND MERCURY")
    foreach(game COK DKK DQK buck-rogers-countdown-to-doomsday buck-rogers-matrix-cubed)
        opengold_settings_check(default_party_${game}_original default_party_tests
            "Default party passed: ${game} began"
            "-DARGS=--menu=${game}\;--opening=${opening_${game}}${fight_${game}}")
    endforeach()
    # A loaded game's own fault shows without the data folder advice.
    opengold_settings_check(default_party_DKK_fault default_party_tests
        "Default party fault passed: DKK"
        "-DARGS=--menu=DKK\;--fault")
    # Curse's party screen brings characters from a Pool of Radiance save;
    # Pool of Radiance's does not offer it. Skipped without Curse's files.
    foreach(case curse pool)
        if(case STREQUAL "pool")
            set(case_arguments -DARGS=--pool-game "-DEXPECTED=Curse from Pool passed: Pool")
        else()
            set(case_arguments "-DEXPECTED=Curse from Pool passed: the save")
        endif()
        add_test(NAME "opengold_godot_curse_from_pool_${case}" COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_original_creation_tests>"
            "-DWORK=${CMAKE_BINARY_DIR}/settings-checks/curse_from_pool_${case}" ${case_arguments}
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/curse_from_pool.cmake")
        set_tests_properties("opengold_godot_curse_from_pool_${case}" PROPERTIES
            FIXTURES_REQUIRED godot_project TIMEOUT 320 LABELS godot
            SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    # Treasures' party screen brings a character from a Gateway save, with
    # its money when the Gateway's-money option is on. Skipped without
    # Treasures' and Gateway's files.
    # The found cases forget Gateway's folder, which the search finds: the
    # import asks about it first, as startup does.
    foreach(found_import confirm decline)
        set(case "_found_${found_import}")
        add_test(NAME "opengold_godot_treasure_from_gateway${case}" COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_treasure_tests>"
            "-DWORK=${CMAKE_BINARY_DIR}/settings-checks/treasure_from_gateway${case}"
            "-DARGS=--found-import=${found_import}"
            "-DEXPECTED=Treasures from Gateway passed: found folder ${found_import}"
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/treasure_from_gateway.cmake")
        set_tests_properties("opengold_godot_treasure_from_gateway${case}" PROPERTIES
            FIXTURES_REQUIRED godot_project TIMEOUT 320 LABELS godot
            SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    # Pools of Darkness's party screen brings a character from a Secret save,
    # with its money, as its LoadChar does. Skipped without Pools of
    # Darkness's and Secret's files.
    add_test(NAME opengold_godot_darkness_from_secret COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_darkness_tests>"
        "-DWORK=${CMAKE_BINARY_DIR}/settings-checks/darkness_from_secret"
        "-DEXPECTED=Pools of Darkness from Secret passed"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/darkness_from_secret.cmake")
    set_tests_properties(opengold_godot_darkness_from_secret PROPERTIES
        FIXTURES_REQUIRED godot_project TIMEOUT 320 LABELS godot
        SKIP_REGULAR_EXPRESSION "Skipped: ")
    # The series' next game's party screen brings in the winning party the
    # game before banked at its win, its permanent NPC too (docs/CAMPAIGN-GUIDE.md,
    # The winning party): Secret's Add from Curse and Matrix Cubed's Add from
    # Countdown. Skipped without both games' files.
    function(opengold_winner_bank_check name earlier sequel button title)
        add_test(NAME "opengold_godot_${name}" COMMAND "${CMAKE_COMMAND}"
            "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
            "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_winner_bank_tests>"
            "-DWORK=${CMAKE_BINARY_DIR}/settings-checks/${name}"
            "-DEARLIER=${earlier}" "-DSEQUEL=${sequel}"
            "-DBUTTON=${button}" "-DTITLE=${title}" ${ARGN}
            "-DEXPECTED=Winner bank import passed: ${earlier}"
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/winner_bank_import.cmake")
        set_tests_properties("opengold_godot_${name}" PROPERTIES
            FIXTURES_REQUIRED godot_project TIMEOUT 320 LABELS godot
            SKIP_REGULAR_EXPRESSION "Skipped: ")
        if(NOT earlier STREQUAL "POOLRAD")
            set(dos_cases "dos_${name}")
            if(earlier STREQUAL "SECRET")
                list(APPEND dos_cases "dos_${name}_empty")
            endif()
            foreach(dos_case IN LISTS dos_cases)
                set(empty OFF)
                if(dos_case MATCHES "_empty$")
                    set(empty ON)
                endif()
                add_test(NAME "opengold_godot_${dos_case}" COMMAND "${CMAKE_COMMAND}"
                    "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
                    "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_dos_transfer_tests>"
                    "-DWORK=${CMAKE_BINARY_DIR}/settings-checks/${dos_case}"
                    "-DEARLIER=${earlier}" "-DSEQUEL=${sequel}" "-DSTART_EMPTY=${empty}"
                    "-DBUTTON=${button}" "-DTITLE=${title}" "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
                    -P "${PROJECT_SOURCE_DIR}/tests/dos_transfer.cmake")
                set_tests_properties("opengold_godot_${dos_case}" PROPERTIES
                    FIXTURES_REQUIRED godot_project TIMEOUT 260 LABELS godot
                    SKIP_REGULAR_EXPRESSION "Skipped: ")
            endforeach()
        endif()
    endfunction()
    opengold_winner_bank_check(secret_from_curse CURSE SECRET "Add from Curse"
        "Add character from Curse of the Azure Bonds" -DNPC=ON)
    opengold_winner_bank_check(winner_curse_from_pool POOLRAD CURSE "Add from Pool or Curse"
        "Add character from Pool of Radiance or Curse" -DNPC=ON)
    opengold_winner_bank_check(winner_darkness_from_secret SECRET DARKNESS "Add from Secret"
        "Add character from Secret of the Silver Blades" -DNPC=ON)
    opengold_winner_bank_check(winner_treasure_from_gateway GATEWAY TREASURE "Add from Gateway"
        "Add character from Gateway to the Savage Frontier" -DNPC=ON)
    opengold_winner_bank_check(winner_death_knights_from_champions COK DKK "Add from Champions"
        "Add character from Champions of Krynn" -DNPC=ON)
    opengold_winner_bank_check(winner_native_from_death_knights DKK DQK "Add from Death Knights"
        "Add character from Death Knights of Krynn" -DNPC=ON)
    opengold_winner_bank_check(matrix_from_countdown buck-rogers-countdown-to-doomsday
        buck-rogers-matrix-cubed "Add from Countdown" "Add character from Countdown to Doomsday")
    add_test(NAME opengold_inventory_control_fixtures COMMAND opengold_original_inventory_tests
        --write-control-fixtures "${CMAKE_BINARY_DIR}/original-inventory-fixtures")
    set_tests_properties(opengold_inventory_control_fixtures PROPERTIES
        FIXTURES_SETUP original_inventory_controls)
    foreach(folder IN ITEMS POOLRAD CURSE SECRET GATEWAY DARKNESS TREASURE COK DKK DQK)
        opengold_settings_check(original_inventory_${folder} original_inventory_controls_tests
            "Original inventory controls (passed|skipped)"
            "-DARGS=--game=${folder}\;--rules=original\;--inventory-fixtures=${CMAKE_BINARY_DIR}/original-inventory-fixtures")
        set_tests_properties(opengold_godot_original_inventory_${folder} PROPERTIES
            FIXTURES_REQUIRED "godot_project;original_inventory_controls"
            SKIP_REGULAR_EXPRESSION "Skipped: |Original inventory controls skipped")
    endforeach()
    opengold_settings_check(original_shop_trade original_inventory_controls_tests
        "Original shop trade passed"
        "-DARGS=--game=POOLRAD\;--rules=original\;--shop-trade\;--inventory-fixtures=${CMAKE_BINARY_DIR}/original-inventory-fixtures"
        "-DRESTART_ARGS=--drop-warning-restart" "-DRESTART_EXPECTED=Drop warning preference restored")
    set_tests_properties(opengold_godot_original_shop_trade PROPERTIES
        FIXTURES_REQUIRED "godot_project;original_inventory_controls"
        SKIP_REGULAR_EXPRESSION "Skipped: |Original inventory controls skipped")
    opengold_settings_check(original_scroll_dialog original_inventory_controls_tests
        "Original scroll dialog passed"
        "-DARGS=--game=POOLRAD\;--rules=original\;--scroll-dialog\;--inventory-fixtures=${CMAKE_BINARY_DIR}/original-inventory-fixtures")
    set_tests_properties(opengold_godot_original_scroll_dialog PROPERTIES
        FIXTURES_REQUIRED "godot_project;original_inventory_controls"
        SKIP_REGULAR_EXPRESSION "Skipped: |Original inventory controls skipped")
    add_test(NAME opengold_scribe_control_fixtures COMMAND opengold_original_creation_tests
        --write-scribe-fixtures "${CMAKE_BINARY_DIR}/original-scribe-fixtures" "${OPENGOLD_UA_DESIGN_FIXTURE}")
    set_tests_properties(opengold_scribe_control_fixtures PROPERTIES
        FIXTURES_REQUIRED ua_design_fixture FIXTURES_SETUP original_scribe_controls)
    foreach(folder IN ITEMS SECRET DQK UA)
        opengold_settings_check(original_scribe_${folder} original_inventory_controls_tests
            "Original (linked scroll scribing passed|inventory controls skipped)"
            "-DARGS=--game=${folder}\;--rules=original\;--scribe\;--ua-design=${OPENGOLD_UA_DESIGN_FIXTURE}\;--inventory-fixtures=${CMAKE_BINARY_DIR}/original-scribe-fixtures")
        set_tests_properties(opengold_godot_original_scribe_${folder} PROPERTIES
            FIXTURES_REQUIRED "godot_project;original_scribe_controls"
            SKIP_REGULAR_EXPRESSION "Skipped: |Original inventory controls skipped")
    endforeach()
    # The actual earned Death Knights party on ordinary sheets: its Native
    # import and Death Knights itself show the recorded orders and deities.
    opengold_settings_check(native_sheet_import native_sheet_view_tests
        "Native sheet view passed: imported"
        "-DARGS=--game=DQK\;--rules=original\;--sheet-source=${PROJECT_BINARY_DIR}/death-knights-earned-winners.ogs")
    opengold_settings_check(native_sheet_dkk native_sheet_view_tests
        "Native sheet view passed: non-Native"
        "-DARGS=--game=DKK\;--rules=original\;--load-save=${PROJECT_BINARY_DIR}/death-knights-earned-winners.ogs\;--sheet-loaded\;--sheet-non-native")
    set_tests_properties(opengold_godot_native_sheet_import opengold_godot_native_sheet_dkk
        PROPERTIES FIXTURES_REQUIRED "godot_project;death_knights_earned_winners")
    # The running game banks its winning party at Matrix Cubed's actual win,
    # from the earned route's save one step before it; Load game lists it,
    # and the native check reloads it byte for byte.
    opengold_settings_check(winner_bank_capture winner_bank_capture_tests
        "Winner bank capture passed"
        "-DARGS=--game=buck-rogers-matrix-cubed\;--rules=original\;--load-save=${PROJECT_BINARY_DIR}/matrix-last-step.ogs\;--bank-out=${PROJECT_BINARY_DIR}/matrix-running-game-winning-party.ogs")
    set_tests_properties(opengold_godot_winner_bank_capture PROPERTIES
        FIXTURES_REQUIRED "godot_project;matrix_last_step" FIXTURES_SETUP matrix_running_game_bank)
    add_test(NAME opengold_winner_bank_matrix_capture_reload COMMAND opengold_winner_bank_tests)
    set_tests_properties(opengold_winner_bank_matrix_capture_reload PROPERTIES
        FIXTURES_REQUIRED matrix_running_game_bank TIMEOUT 300
        SKIP_REGULAR_EXPRESSION "files are not here"
        ENVIRONMENT "OPENGOLD_WINNER_BANK_CHECK=${PROJECT_BINARY_DIR}/matrix-running-game-winning-party.ogs;OPENGOLD_WINNER_BANK_REFERENCE=${PROJECT_BINARY_DIR}/matrix-last-step.ogs")
    # Treasures' camp dialog offers Fix and Crown, as its camp menu does.
    # Skipped without Treasures' files.
    add_test(NAME opengold_godot_treasure_camp COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_treasure_tests>"
        "-DWORK=${CMAKE_BINARY_DIR}/settings-checks/treasure_camp"
        "-DEXPECTED=Treasures camp passed"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/treasure_camp.cmake")
    set_tests_properties(opengold_godot_treasure_camp PROPERTIES
        FIXTURES_REQUIRED godot_project TIMEOUT 320 LABELS godot
        SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Curse's camp dialog offers Fix, as its camp menu does. Skipped without
    # Curse's files.
    add_test(NAME opengold_godot_curse_camp COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_gold_box_games_tests>"
        "-DWORK=${CMAKE_BINARY_DIR}/settings-checks/curse_camp"
        "-DEXPECTED=Curse camp passed"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/curse_camp.cmake")
    set_tests_properties(opengold_godot_curse_camp PROPERTIES
        FIXTURES_REQUIRED godot_project TIMEOUT 320 LABELS godot
        SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Curse's training hall changes a human's class, as its party menu does.
    # Skipped without Curse's files.
    add_test(NAME opengold_godot_curse_class_change COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${game_project}"
        "-DFIXTURE_WRITER=$<TARGET_FILE:opengold_gold_box_games_tests>"
        "-DWORK=${CMAKE_BINARY_DIR}/settings-checks/curse_class_change"
        "-DEXPECTED=Curse class change passed"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/curse_class_change.cmake")
    set_tests_properties(opengold_godot_curse_class_change PROPERTIES
        FIXTURES_REQUIRED godot_project TIMEOUT 320 LABELS godot
        SKIP_REGULAR_EXPRESSION "Skipped: ")
    # The main check leaves Spanish saved for a second process to restore.
    opengold_settings_check(language language_dialog_tests "Language dialog passed"
        -DARGS=--reset-lang -DRESTART_ARGS=--language-restore
        "-DRESTART_EXPECTED=Language restore passed across process restart")
    opengold_settings_check(language_close language_dialog_tests
        "Language dialog close: scene teardown passed" "-DARGS=--reset-lang\;--language-close")
    opengold_settings_check(language_ctrl_x language_dialog_tests
        "Language dialog Ctrl.X: scene teardown passed" "-DARGS=--reset-lang\;--language-ctrl-x")
    # Setup completes before Pool of Radiance's title, which these cases check
    # starts. The reset flags make a complete config ask again.
    foreach(setup_case first first-warning save-error missing-path valid override missing-lang)
        string(REPLACE "-" "_" test_name "setup_${setup_case}")
        opengold_settings_check(${test_name} setup_config_tests
            "Setup config passed: ${setup_case}" "-DARGS=--setup-case=${setup_case}")
    endforeach()
    foreach(setup_case mismatch missing-file)
        string(REPLACE "-" "_" test_name "setup_${setup_case}")
        opengold_settings_check(${test_name} setup_config_tests
            "Setup config passed: ${setup_case}"
            "-DARGS=--setup-case=${setup_case}\;--reset-game-path")
    endforeach()
    # A folder the search finds is shown for the player to confirm, and saved
    # once confirmed: a second process finds it saved and asks nothing.
    opengold_settings_check(setup_found_confirm setup_config_tests
        "Setup config passed: found-confirm" "-DARGS=--setup-case=found-confirm"
        -DRESTART_ARGS=--setup-case=found-again
        "-DRESTART_EXPECTED=Setup config passed: found-again")
    foreach(setup_case found-decline found-stale found-curse)
        string(REPLACE "-" "_" test_name "setup_${setup_case}")
        opengold_settings_check(${test_name} setup_config_tests
            "Setup config passed: ${setup_case}" "-DARGS=--setup-case=${setup_case}")
    endforeach()
    opengold_settings_check(setup_reset setup_config_tests "Setup config passed: reset"
        "-DARGS=--setup-case=reset\;--reset-lang\;--reset-game-path")
    opengold_settings_check(setup_cancel_path setup_config_tests "Setup cancel-path passed"
        "-DARGS=--setup-case=cancel-path")
    opengold_settings_check(setup_cancel_lang setup_config_tests "Setup cancel-language passed"
        "-DARGS=--setup-case=cancel-lang\;--reset-lang")
    opengold_settings_check(setup_warning_quit setup_config_tests "Setup checksum-quit passed"
        "-DARGS=--setup-case=warning-quit\;--reset-game-path")
endif()

# Godot exports the executable; the C++ game code is its GDExtension.
# Rules remain loose files because the engine-independent loader uses filesystem I/O.
if(WIN32)
    set(package_commands
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/rules/srd-5.2.1" "${game_output}/data/rules/srd-5.2.1"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/shops" "${game_output}/data/shops"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/encounters" "${game_output}/data/encounters"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/companions" "${game_output}/data/companions"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/default_parties" "${game_output}/data/default_parties"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_output}/data/art/walls"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_output}/data/art/missiles"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_output}/data/art/closeups"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/monsters" "${game_output}/data/monsters"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${game_output}/data/art"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${combat_body_source}" "${game_output}/data/art/combat-body-looks.tsv"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${combat_weapon_source}" "${game_output}/data/art/combat-weapon-options.tsv"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS} "${game_output}"
        COMMAND "${CMAKE_COMMAND}" "-DEXPORT=${game_output}" "-DSTAGE=${CMAKE_BINARY_DIR}/package"
            "-DZIP=${CMAKE_BINARY_DIR}/OpenGoldBox-${PROJECT_VERSION}-windows-x86_64.zip"
            "-DSYMBOLS=${CMAKE_BINARY_DIR}/OpenGoldBox-${PROJECT_VERSION}-windows-symbols.zip"
            "-DGAME_PDB=$<TARGET_PDB_FILE:opengoldbox_game>" "-DGODOT=${OPENGOLDBOX_GODOT}"
            "-DNOTICES_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/write_engine_notices.gd"
            "-DPROJECT_LICENSE=${PROJECT_SOURCE_DIR}/LICENSE"
            "-DGODOT_CPP_LICENSE=${godot_cpp_SOURCE_DIR}/LICENSE.md"
            "-DZSTD_LICENSE=${zstd_SOURCE_DIR}/LICENSE"
            "-DMD5_MANIFEST=${game_project}/config/por-pc13-md5.json"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/package_windows.cmake")
elseif(APPLE)
    set(package_commands
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/rules/srd-5.2.1" "${export_path}/Contents/Resources/data/rules/srd-5.2.1"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/shops" "${export_path}/Contents/Resources/data/shops"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/encounters" "${export_path}/Contents/Resources/data/encounters"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/companions" "${export_path}/Contents/Resources/data/companions"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/default_parties" "${export_path}/Contents/Resources/data/default_parties"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${export_path}/Contents/Resources/data/art/walls"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${export_path}/Contents/Resources/data/art/missiles"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${export_path}/Contents/Resources/data/art/closeups"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/monsters" "${export_path}/Contents/Resources/data/monsters"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${export_path}/Contents/Resources/data/art"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${combat_body_source}" "${export_path}/Contents/Resources/data/art/combat-body-looks.tsv"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${combat_weapon_source}" "${export_path}/Contents/Resources/data/art/combat-weapon-options.tsv"
        COMMAND "${CMAKE_COMMAND}" "-DAPP_BUNDLE=${export_path}" "-DGODOT=${OPENGOLDBOX_GODOT}"
            "-DNOTICES_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/write_engine_notices.gd"
            "-DPROJECT_LICENSE=${PROJECT_SOURCE_DIR}/LICENSE"
            "-DGODOT_CPP_LICENSE=${godot_cpp_SOURCE_DIR}/LICENSE.md"
            "-DZSTD_LICENSE=${zstd_SOURCE_DIR}/LICENSE"
            "-DMD5_MANIFEST=${game_project}/config/por-pc13-md5.json"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/package_macos.cmake"
        COMMAND codesign --force --deep --sign - "${export_path}")
else()
    set(package_commands
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/rules/srd-5.2.1" "${game_output}/data/rules/srd-5.2.1"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/shops" "${game_output}/data/shops"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/encounters" "${game_output}/data/encounters"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/companions" "${game_output}/data/companions"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/default_parties" "${game_output}/data/default_parties"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_output}/data/art/walls"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_output}/data/art/missiles"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${game_output}/data/art/closeups"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/monsters" "${game_output}/data/monsters"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${game_output}/data/art"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${combat_body_source}" "${game_output}/data/art/combat-body-looks.tsv"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${combat_weapon_source}" "${game_output}/data/art/combat-weapon-options.tsv"
        COMMAND "${CMAKE_COMMAND}" "-DEXPORT=${game_output}" "-DSTAGE=${CMAKE_BINARY_DIR}/package"
            "-DARCHIVE=${CMAKE_BINARY_DIR}/OpenGoldBox-${PROJECT_VERSION}-linux-x86_64.tar.gz"
            "-DSYMBOLS=${CMAKE_BINARY_DIR}/OpenGoldBox-${PROJECT_VERSION}-linux-symbols.tar.gz"
            "-DSTRIP=${CMAKE_STRIP}" "-DOBJDUMP=${CMAKE_OBJDUMP}" "-DMAX_GLIBC=${OPENGOLD_MAX_GLIBC}"
            "-DGODOT=${OPENGOLDBOX_GODOT}"
            "-DNOTICES_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/write_engine_notices.gd"
            "-DPROJECT_LICENSE=${PROJECT_SOURCE_DIR}/LICENSE"
            "-DGODOT_CPP_LICENSE=${godot_cpp_SOURCE_DIR}/LICENSE.md"
            "-DZSTD_LICENSE=${zstd_SOURCE_DIR}/LICENSE"
            "-DMD5_MANIFEST=${game_project}/config/por-pc13-md5.json"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/package_linux.cmake")
endif()
if(OPENGOLD_BUILD_TESTS)
    # The game ships data/monsters, the Combat Sprite Catalog's export; catalog
    # changes committed without exporting would never reach the game.
    add_test(NAME opengold_monster_export_check COMMAND "${CMAKE_COMMAND}"
        "-DGODOT=${OPENGOLDBOX_CHECK_GODOT}" "-DPROJECT=${PROJECT_SOURCE_DIR}/dev_tools/combat_sprite_catalog/godot"
        "-DSCRIPT=${PROJECT_SOURCE_DIR}/tests/monster_export_tests.gd"
        "-DEXPECTED=Monster export checks passed" "-DUSER_HOME=${CMAKE_BINARY_DIR}/godot-home/monster_export"
        -DTEST_TIMEOUT=100
        -P "${PROJECT_SOURCE_DIR}/tests/run_godot_test.cmake")
    set_tests_properties(opengold_monster_export_check PROPERTIES TIMEOUT 120 LABELS godot)
endif()
if(WIN32 AND OPENGOLD_BUILD_TESTS)
    add_test(NAME opengold_windows_package_smoke COMMAND "${CMAKE_COMMAND}"
        "-DPACKAGE=${CMAKE_BINARY_DIR}/package/OpenGoldBox" "-DWORK=${CMAKE_BINARY_DIR}/package-smoke"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/windows_package_smoke.cmake")
    set_tests_properties(opengold_windows_package_smoke PROPERTIES
        TIMEOUT 900 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
endif()
if(APPLE AND OPENGOLD_BUILD_TESTS)
    add_test(NAME opengold_macos_package_smoke COMMAND "${CMAKE_COMMAND}"
        "-DAPP_BUNDLE=${export_path}" "-DWORK=${CMAKE_BINARY_DIR}/package-smoke"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/macos_package_smoke.cmake")
    set_tests_properties(opengold_macos_package_smoke PROPERTIES
        TIMEOUT 900 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND OPENGOLD_BUILD_TESTS)
    add_test(NAME opengold_linux_package_smoke COMMAND "${CMAKE_COMMAND}"
        "-DPACKAGE=${CMAKE_BINARY_DIR}/package/OpenGoldBox" "-DWORK=${CMAKE_BINARY_DIR}/package-smoke"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/linux_package_smoke.cmake")
    set_tests_properties(opengold_linux_package_smoke PROPERTIES
        TIMEOUT 900 LABELS godot SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Its run in a window shares xvfb-run's displays where there is no cage.
    find_program(OPENGOLD_CAGE cage)
    if(NOT OPENGOLD_CAGE)
        set_tests_properties(opengold_linux_package_smoke PROPERTIES RESOURCE_LOCK godot_window)
    endif()
endif()
add_custom_target(OpenGoldBox ALL
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/opengold.gdextension" "${game_project}/bin/opengold.gdextension"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/rules/srd-5.2.1" "${game_project}/data/rules/srd-5.2.1"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/shops" "${game_project}/data/shops"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/encounters" "${game_project}/data/encounters"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/companions" "${game_project}/data/companions"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/data/default_parties" "${game_project}/data/default_parties"
    ${wall_art_project_commands}
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${game_output}"
    COMMAND "${OPENGOLDBOX_GODOT}" --headless --editor --path "${game_project}" --import --quit
    ${pre_export_commands}
    COMMAND "${OPENGOLDBOX_GODOT}" --headless --path "${game_project}" --export-debug "${export_preset}" "${export_path}"
    ${package_commands}
    DEPENDS opengoldbox_game opengoldbox_assets
    VERBATIM)
if(APPLE)
    # Not part of every build: compressing the disk image takes a few minutes.
    add_custom_target(opengoldbox_macos_dmg
        COMMAND "${CMAKE_COMMAND}" "-DAPP_BUNDLE=${export_path}" "-DLIBRARY=$<TARGET_FILE:opengoldbox_game>"
            "-DDMG=${CMAKE_BINARY_DIR}/OpenGoldBox-${PROJECT_VERSION}-macos.dmg"
            "-DSYMBOLS=${CMAKE_BINARY_DIR}/OpenGoldBox-${PROJECT_VERSION}-macos-symbols.zip"
            "-DWORK=${CMAKE_BINARY_DIR}/dmg"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/make_macos_dmg.cmake"
        VERBATIM)
    add_dependencies(opengoldbox_macos_dmg OpenGoldBox)
endif()

opengold_enable_warnings("${CMAKE_CURRENT_SOURCE_DIR}")

# A check plays with the original art alone, as a player without the new art
# does, whatever folder the developer's own OPENGOLD_NEW_ART_DIR names: the new
# art is a separate download, and a check that reads it pays for it, some
# seconds wherever a screen of portraits opens. These check the new art itself
# (the portrait picker and the pages around it, the Options' art folder, a
# game's packs, the creatures' and walls' new pictures, and the screens the
# audit measures with them), so they play with the repository's, as a player
# who chose its folder. A name stands for its numbered parts too. A check of
# one part of the new art sets OPENGOLD_NEW_ART_DIR itself.
set(new_art_checks
    godot_creation_character godot_creation_party godot_creation_party_orc
    godot_creation_save_read godot_creation_replay godot_creation_explorer
    godot_creation_cantrip godot_creation_localization
    godot_slums_treasure godot_portal_markers godot_slums_encounter
    godot_weapon_sets godot_combat_demo_scene godot_town_services
    godot_slums_ui_audit
    # Its pools of one game's own pack are stale, and run only without this.
    godot_saves_by_game
    linux_package_smoke macos_package_smoke windows_package_smoke)
get_property(game_tests DIRECTORY PROPERTY TESTS)
foreach(game_test IN LISTS game_tests)
    string(REGEX REPLACE "^opengold_|_[0-9]+$" "" game_check "${game_test}")
    set(game_check_art "")
    if(game_check IN_LIST new_art_checks)
        set(game_check_art "${PROJECT_SOURCE_DIR}/asset-pack")
    endif()
    set_property(TEST ${game_test} APPEND PROPERTY ENVIRONMENT
        "OPENGOLD_NEW_ART_DIR=${game_check_art}")
endforeach()
