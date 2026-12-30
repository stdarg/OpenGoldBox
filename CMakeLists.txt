cmake_minimum_required(VERSION 3.24)

# Lets CMAKE_MSVC_DEBUG_INFORMATION_FORMAT choose /Z7 below; must precede project().
if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
endif()

project(OpenGoldBox VERSION 0.0.1 LANGUAGES CXX)

# A compiler cache lets a fresh worktree reuse objects another tree compiled.
# base_dir makes paths relative so the cache key does not contain the checkout
# location, and hash_dir=false keeps the build directory out of the key.
find_program(OPENGOLD_CCACHE ccache)
if(OPENGOLD_CCACHE)
    execute_process(COMMAND "${OPENGOLD_CCACHE}" --version OUTPUT_VARIABLE ccache_version_text)
    string(REGEX MATCH "[0-9]+\\.[0-9]+" ccache_version "${ccache_version_text}")
    if(ccache_version VERSION_LESS 4.8)
        # Older ccache, such as AlmaLinux 8's 3.7 in the Linux release container,
        # takes its settings only from the environment.
        set(CMAKE_CXX_COMPILER_LAUNCHER "${CMAKE_COMMAND};-E;env;CCACHE_BASEDIR=${PROJECT_SOURCE_DIR}"
            "CCACHE_NOHASHDIR=1;${OPENGOLD_CCACHE}")
    else()
        set(CMAKE_CXX_COMPILER_LAUNCHER
            "${OPENGOLD_CCACHE};base_dir=${PROJECT_SOURCE_DIR};hash_dir=false")
    endif()
    # ccache cannot cache MSVC's shared PDB (/Zi); embedded debug info (/Z7) is cacheable.
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
endif()

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# compile_commands.json for clang-tidy (docs/PROJECT-REFERENCE.md). Ninja and Makefile
# generators write it; Visual Studio ignores the setting.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(MSVC)
    # Keep core, tests and the Godot boundary on the same CRT/iterator ABI.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()

option(OPENGOLD_BUILD_TESTS "Build the native test suite" ${BUILD_TESTING})
option(OPENGOLD_BUILD_GODOT "Build the C++ Godot tour and combat scenes" OFF)
option(OPENGOLD_BUILD_GAME "Build the OpenGoldBox Windows game" OFF)
option(OPENGOLD_BUILD_FUZZERS "Build isolated Clang libFuzzer targets with ASan/UBSan" OFF)
option(OPENGOLD_BUILD_DOS_PROBE "Build the research-only DOS probe (dev_tools/dos_probe)" OFF)

option(OPENGOLD_ENABLE_COVERAGE "Enable Clang coverage for the native test suite" OFF)
option(OPENGOLD_COVERAGE_PLAYTHROUGHS "Include campaign playthroughs in coverage" OFF)

if(OPENGOLD_ENABLE_COVERAGE)
    if(NOT BUILD_TESTING OR NOT OPENGOLD_BUILD_TESTS OR OPENGOLD_BUILD_GAME OR
            OPENGOLD_BUILD_GODOT OR OPENGOLD_BUILD_FUZZERS OR OPENGOLD_BUILD_DOS_PROBE)
        message(FATAL_ERROR "Use the coverage preset for a native-only build with tests enabled")
    endif()
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang)$" OR MSVC)
        message(FATAL_ERROR "Coverage requires the Clang or AppleClang compiler driver")
    endif()
    add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
    add_link_options(-fprofile-instr-generate)
endif()

# Project-owned targets fail on compiler warnings; fetched dependencies retain
# their own flags. Standalone dev tools use the same helper.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/project_warnings.cmake")

if(OPENGOLD_BUILD_FUZZERS)
    if(OPENGOLD_BUILD_GAME OR OPENGOLD_BUILD_GODOT)
        message(FATAL_ERROR "Use a separate native-only build directory for fuzzing")
    endif()
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "Fuzzing requires Clang with libFuzzer, AddressSanitizer, and UBSan")
    endif()
    include(CheckCXXSourceCompiles)
    include(CMakePushCheckState)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_FLAGS "-fsanitize=fuzzer,address,undefined")
    check_cxx_source_compiles("#include <cstddef>\n#include <cstdint>\nextern \"C\" int LLVMFuzzerTestOneInput(const std::uint8_t*, std::size_t) { return 0; }"
        OPENGOLD_HAS_FUZZER_RUNTIME)
    cmake_pop_check_state()
    if(NOT OPENGOLD_HAS_FUZZER_RUNTIME)
        message(FATAL_ERROR "This Clang installation lacks the required fuzzing/sanitizer runtimes")
    endif()
    # Instrument the libraries too; instrumenting only the harness would miss
    # coverage feedback and many memory/undefined-behavior failures in parsers.
    add_compile_options(-fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(opengold_rules STATIC src/OpenGold.Rules/src/rules.cpp src/OpenGold.Rules/src/character_rules.cpp
    src/OpenGold.Rules/src/area_spells.cpp
    src/OpenGold.Rules/src/movement_grid.cpp src/OpenGold.Rules/src/message.cpp)
target_include_directories(opengold_rules PUBLIC src/OpenGold.Rules/include)
add_library(opengold_rules_srd5 STATIC
    src/OpenGold.Rules.Srd5/src/srd5.cpp
    src/OpenGold.Rules.Srd5/src/species_facts.cpp
    src/OpenGold.Rules.Srd5/src/module.cpp
    src/OpenGold.Rules.Srd5/src/session_items.cpp
    src/OpenGold.Rules.Srd5/src/session_movement.cpp
    src/OpenGold.Rules.Srd5/src/session_spells.cpp
    src/OpenGold.Rules.Srd5/src/session_commands.cpp
    src/OpenGold.Rules.Srd5/src/session_attacks.cpp
    src/OpenGold.Rules.Srd5/src/session_zones.cpp
    src/OpenGold.Rules.Srd5/src/session_turns.cpp
    src/OpenGold.Rules.Srd5/src/session_monsters.cpp
    src/OpenGold.Rules.Srd5/src/session_dispatch.cpp
    src/OpenGold.Rules.Srd5/src/session_checkpoint.cpp
    src/OpenGold.Rules.Srd5/src/session_mastery.cpp
    src/OpenGold.Rules.Srd5/src/character_rules.cpp
    src/OpenGold.Rules.Srd5/src/character_class.cpp
    src/OpenGold.Rules.Srd5/src/weapon_mastery.cpp
    src/OpenGold.Rules.Srd5/src/feature_grants.cpp
    src/OpenGold.Rules.Srd5/src/training.cpp
    src/OpenGold.Rules.Srd5/src/spell_access.cpp
    src/OpenGold.Rules.Srd5/src/spell_table.cpp
    src/OpenGold.Rules.Srd5/src/spell_traits.cpp
    src/OpenGold.Rules.Srd5/src/class_spell_lists.cpp
    src/OpenGold.Rules.Srd5/src/equipment_rules.cpp
    src/OpenGold.Rules.Srd5/src/combat_model.cpp
    src/OpenGold.Rules.Srd5/src/spell_costs.cpp
    src/OpenGold.Rules.Srd5/src/actor_state.cpp
    src/OpenGold.Rules.Srd5/src/character_definition.cpp
    src/OpenGold.Rules.Srd5/src/sheet_details.cpp
    src/OpenGold.Rules.Srd5/src/status_effects.cpp
    src/OpenGold.Rules.Srd5/src/life_cycle.cpp
    src/OpenGold.Rules.Srd5/src/damage.cpp
    src/OpenGold.Rules.Srd5/src/recovery_timeline.cpp
)
target_include_directories(opengold_rules_srd5 PUBLIC src/OpenGold.Rules.Srd5/include)
target_link_libraries(opengold_rules_srd5 PUBLIC opengold_rules)
# The original games' systems: what their records, tables and subsystems are
# (characters' numbers, spells, races, Buck Rogers' upkeep, skills, ship
# combat and solar map, combatants from records). Core builds on them; they
# never reach the rules module below (docs/PROJECT-REFERENCE.md).
add_library(opengold_original_systems STATIC
    src/OpenGold.Rules.Original/src/original_game.cpp
    src/OpenGold.Rules.Original/src/original_rules.cpp
    src/OpenGold.Rules.Original/src/class_facts.cpp
    src/OpenGold.Rules.Original/src/ability_tables.cpp
    src/OpenGold.Rules.Original/src/champions_rules.cpp
    src/OpenGold.Rules.Original/src/buck_rogers_characters.cpp
    src/OpenGold.Rules.Original/src/buck_rogers_creation.cpp
    src/OpenGold.Rules.Original/src/buck_rogers_combat.cpp
    src/OpenGold.Rules.Original/src/buck_rogers_terrain.cpp
    src/OpenGold.Rules.Original/src/buck_rogers_rules.cpp
    src/OpenGold.Rules.Original/src/buck_rogers_upkeep.cpp
    src/OpenGold.Rules.Original/src/buck_rogers_solar_map.cpp
    src/OpenGold.Rules.Original/src/death_knights_rules.cpp
    src/OpenGold.Rules.Original/src/buck_rogers_ship_combat.cpp
    src/OpenGold.Rules.Original/src/dark_queen_rules.cpp
    src/OpenGold.Rules.Original/src/combatant.cpp
    src/OpenGold.Rules.Original/src/spells.cpp
    src/OpenGold.Rules.Original/src/history_entries.cpp
)
target_include_directories(opengold_original_systems PUBLIC src/OpenGold.Rules.Original/include)
# The original's monster records come decoded from the Formats library.
target_link_libraries(opengold_original_systems PUBLIC opengold_rules opengold_formats)

# The original rules as a rules module: character creation, advancement, rest
# and camp magic, and the combat session. The game and the tools plug it in;
# Core does not link it.
add_library(opengold_rules_original STATIC
    src/OpenGold.Rules.Original/src/character_rules.cpp
    src/OpenGold.Rules.Original/src/race_facts.cpp
    src/OpenGold.Rules.Original/src/modify.cpp
    src/OpenGold.Rules.Original/src/combat_session.cpp
    src/OpenGold.Rules.Original/src/ground_combat.cpp
    src/OpenGold.Rules.Original/src/ground_ai.cpp
    src/OpenGold.Rules.Original/src/area_forecast.cpp
    src/OpenGold.Rules.Original/src/combat_checkpoint.cpp
    src/OpenGold.Rules.Original/src/game_specials.cpp
    src/OpenGold.Rules.Original/src/monster_ai.cpp
    src/OpenGold.Rules.Original/src/line_walk.cpp
    src/OpenGold.Rules.Original/src/outlook_dice.cpp
    src/OpenGold.Rules.Original/src/rules_module.cpp
    src/OpenGold.Rules.Original/src/sheet_display.cpp
    src/OpenGold.Rules.Original/src/camp_magic.cpp
    src/OpenGold.Rules.Original/src/effect_views.cpp
    src/OpenGold.Rules.Original/src/check_dice.cpp
)
target_link_libraries(opengold_rules_original PUBLIC opengold_original_systems)

add_library(opengold_formats STATIC
    src/OpenGold.Formats/src/formats.cpp
    src/OpenGold.Formats/src/gateway_formats.cpp
    src/OpenGold.Formats/src/pool_radiance.cpp
    src/OpenGold.Formats/src/geo_map.cpp
    src/OpenGold.Formats/src/ecl.cpp
    src/OpenGold.Formats/src/wall_art.cpp
    src/OpenGold.Formats/src/por_sound.cpp
    src/OpenGold.Formats/src/start_executable.cpp
    src/OpenGold.Formats/src/curse_records.cpp
    src/OpenGold.Formats/src/champions_records.cpp
    src/OpenGold.Formats/src/death_knights_records.cpp
    src/OpenGold.Formats/src/buck_rogers_records.cpp
    src/OpenGold.Formats/src/ail_files.cpp
    src/OpenGold.Formats/src/dark_queen_records.cpp
    src/OpenGold.Formats/src/secret_records.cpp
    src/OpenGold.Formats/src/treasures_texts.cpp
    src/OpenGold.Formats/src/vga_picture.cpp
    src/OpenGold.Formats/src/late_records.cpp
    src/OpenGold.Formats/src/vace_film.cpp
    src/OpenGold.Formats/src/music_bank.cpp
    src/OpenGold.Formats/src/champions_music.cpp
    src/OpenGold.Formats/src/gold_box_game.cpp
    src/OpenGold.Formats/src/ua_detail.cpp
    src/OpenGold.Formats/src/ua_glyphs.cpp
    src/OpenGold.Formats/src/ua_records.cpp
    src/OpenGold.Formats/src/ua_media.cpp
)

target_include_directories(opengold_formats
    PUBLIC
        src/OpenGold.Formats/include
)

# Use the bundled Zstandard API to select a compression level per snapshot.
# The shipped game links it statically, including on Windows.
include(FetchContent)
set(ZSTD_BUILD_PROGRAMS OFF)
set(ZSTD_BUILD_SHARED OFF)
set(ZSTD_BUILD_TESTS OFF)
set(ZSTD_BUILD_CONTRIB OFF)
set(ZSTD_LEGACY_SUPPORT OFF)
set(ZSTD_MULTITHREAD_SUPPORT OFF)
FetchContent_Declare(zstd
    GIT_REPOSITORY https://github.com/facebook/zstd.git
    GIT_TAG f8745da6ff1ad1e7bab384bd1f9d742439278e99)
# The source root has no CMake project. Load build/cmake under our own diagnostic scope.
FetchContent_MakeAvailable(zstd)
function(opengold_add_zstd)
    # Zstandard 1.5.7 enables generic ASM with MSVC but only compiles C sources there.
    if(MSVC AND POLICY CMP0194)
        set(CMAKE_POLICY_DEFAULT_CMP0194 OLD)
        # Visual Studio's bundled CMake 4.3.1 also uses the unpadded policy number.
        set(CMAKE_POLICY_DEFAULT_CMP194 OLD)
        # Zstandard sets cache variables also provided by FetchContent.
        set(CMAKE_POLICY_DEFAULT_CMP0126 NEW)
    endif()
    # Keep CMake 4.5's warnings about upstream directory-wide flags visible.
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.5)
        cmake_diagnostic(PUSH)
        cmake_diagnostic(DEMOTE CMD_NON_TARGET_DIRECTIVE WARN)
    endif()
    add_subdirectory("${zstd_SOURCE_DIR}/build/cmake" "${zstd_BINARY_DIR}" EXCLUDE_FROM_ALL)
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.5)
        cmake_diagnostic(POP)
    endif()
endfunction()
opengold_add_zstd()
set_target_properties(libzstd_static PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(opengold_core STATIC
    src/OpenGold.Core/src/character_art.cpp
    src/OpenGold.Core/src/combat_sprite_layers.cpp
    src/OpenGold.Core/src/combat_body_catalog.cpp
    src/OpenGold.Core/src/character_creator.cpp
    src/OpenGold.Core/src/character_pool.cpp
    src/OpenGold.Core/src/companions.cpp
    src/OpenGold.Core/src/default_party.cpp
    src/OpenGold.Core/src/overland.cpp
    src/OpenGold.Core/src/character.cpp
    src/OpenGold.Core/src/campaign_party.cpp
    src/OpenGold.Core/src/item_conversion.cpp
    src/OpenGold.Core/src/ecl_party_host.cpp
    src/OpenGold.Core/src/npc_portraits.cpp
    src/OpenGold.Core/src/shop_data.cpp
    src/OpenGold.Core/src/shop_sale.cpp
    src/OpenGold.Core/src/loot_knapsack.cpp
    src/OpenGold.Core/src/minimap_landmarks.cpp
    src/OpenGold.Core/src/encounter_data.cpp
    src/OpenGold.Core/src/json_document.cpp
    src/OpenGold.Core/src/creature_art.cpp src/OpenGold.Core/src/bow_pose_art.cpp src/OpenGold.Core/src/monster_bundle.cpp
    src/OpenGold.Core/src/coin_purse.cpp
    src/OpenGold.Core/src/script_money.cpp
    src/OpenGold.Core/src/diagnostic_log.cpp
    src/OpenGold.Core/src/training_hall.cpp
    src/OpenGold.Core/src/campaign_rest.cpp
    src/OpenGold.Core/src/campaign_save.cpp
    src/OpenGold.Core/src/save_file.cpp
    src/OpenGold.Core/src/inventory.cpp
    src/OpenGold.Core/src/creature_catalog.cpp
    src/OpenGold.Core/src/creature_factory.cpp
    src/OpenGold.Core/src/map_catalog.cpp
    src/OpenGold.Core/src/game_census.cpp
    src/OpenGold.Core/src/buck_rogers_scripts.cpp
    src/OpenGold.Core/src/game_finder.cpp
    src/OpenGold.Core/src/ua_census.cpp
    src/OpenGold.Core/src/ua_design.cpp
    src/OpenGold.Core/src/ua_view.cpp
    src/OpenGold.Core/src/ua_camp.cpp
    src/OpenGold.Core/src/ua_combat.cpp
    src/OpenGold.Core/src/ua_doors.cpp
    src/OpenGold.Core/src/ua_session.cpp
    src/OpenGold.Core/src/ua_events.cpp
    src/OpenGold.Core/src/ua_services.cpp
    src/OpenGold.Core/src/ua_save.cpp
    src/OpenGold.Core/src/ua_treasure.cpp
    src/OpenGold.Core/src/ecl_address.cpp
    src/OpenGold.Core/src/area_loading.cpp
    src/OpenGold.Core/src/archive_loader.cpp
    src/OpenGold.Core/src/campaign_session.cpp
    src/OpenGold.Core/src/dark_queen_campaign.cpp
    src/OpenGold.Core/src/game_vault.cpp
    src/OpenGold.Core/src/dark_queen_import.cpp
    src/OpenGold.Core/src/original_content.cpp
    src/OpenGold.Core/src/ecl_machine.cpp
    src/OpenGold.Core/src/mersenne_twister.cpp
    src/OpenGold.Core/src/por_effects.cpp
    src/OpenGold.Core/src/rolf_tour.cpp
    src/OpenGold.Core/src/phlan_session.cpp
    src/OpenGold.Core/src/script_damage.cpp
    src/OpenGold.Core/src/host_services.cpp
    src/OpenGold.Core/src/town_service_host.cpp
    src/OpenGold.Core/src/host_halls.cpp
    src/OpenGold.Core/src/host_appraisal.cpp
    src/OpenGold.Core/src/host_temples.cpp
    src/OpenGold.Core/src/host_shops.cpp
    src/OpenGold.Core/src/host_treasure.cpp
    src/OpenGold.Core/src/host_camp.cpp
    src/OpenGold.Core/src/encounter_host.cpp
    src/OpenGold.Core/src/npc_shares.cpp
    src/OpenGold.Core/src/vga_host.cpp
    src/OpenGold.Core/src/buck_rogers_gear.cpp
    src/OpenGold.Core/src/buck_rogers_host.cpp
    src/OpenGold.Core/src/buck_rogers_solar_map.cpp
    src/OpenGold.Core/src/buck_rogers_battlefield.cpp
    src/OpenGold.Core/src/buck_rogers_ship_fight.cpp
    src/OpenGold.Core/src/darkness_area_map.cpp
    src/OpenGold.Core/src/treasures_import.cpp
    src/OpenGold.Core/src/darkness_import.cpp
    src/OpenGold.Core/src/death_knights_import.cpp
    src/OpenGold.Core/src/matrix_import.cpp
    src/OpenGold.Core/src/winner_bank.cpp
    src/OpenGold.Core/src/original_saved_characters.cpp
    src/OpenGold.Core/src/random_treasure.cpp
    src/OpenGold.Core/src/magic_item_catalog.cpp
    src/OpenGold.Core/src/encounter_budget.cpp
    src/OpenGold.Core/src/campaign_encounter.cpp
    src/OpenGold.Core/src/difficulty.cpp
    src/OpenGold.Core/src/combat_geometry.cpp
    src/OpenGold.Core/src/combat_demo.cpp
    src/OpenGold.Core/src/combat_player.cpp
    src/OpenGold.Core/src/dungeon_battlefield.cpp
    src/OpenGold.Core/src/encounter_formation.cpp
    src/OpenGold.Core/src/exploration_view.cpp
    src/OpenGold.Core/src/wall_art_replacements.cpp
    src/OpenGold.Core/src/district_walls.cpp
    src/OpenGold.Core/src/speaker_audio.cpp
    src/OpenGold.Core/src/sound_bank.cpp
    src/OpenGold.Core/src/sound_player.cpp
    src/OpenGold.Core/src/fm_synth.cpp
    src/OpenGold.Core/src/music_render.cpp
    src/OpenGold.Core/src/title_screens.cpp
    src/OpenGold.Core/src/game_traits.cpp
)

target_include_directories(opengold_core
    PUBLIC
        src/OpenGold.Core/include
)

# The diagnostic log's std::call_once and std::mutex need libpthread on glibc
# before 2.34, where the Linux package for players is built; without it,
# call_once throws "Unknown error -1" at run time instead of failing to link.
find_package(Threads REQUIRED)
target_link_libraries(opengold_core
    PUBLIC
        opengold_formats
        opengold_rules
        opengold_original_systems
        Threads::Threads
    PRIVATE
        libzstd_static
)
# Core plays by the rules interface: it never links a rules module, nor
# includes the original module's header (docs/PROJECT-REFERENCE.md, Chosen Stack).
get_target_property(opengold_core_links opengold_core LINK_LIBRARIES)
foreach(module opengold_rules_original opengold_rules_srd5)
    if(module IN_LIST opengold_core_links)
        message(FATAL_ERROR "opengold_core must not link the rules module ${module}")
    endif()
endforeach()
file(GLOB_RECURSE opengold_core_sources CONFIGURE_DEPENDS
    src/OpenGold.Core/*.cpp src/OpenGold.Core/*.h)
foreach(source IN LISTS opengold_core_sources)
    file(STRINGS "${source}" module_includes REGEX "#include \"opengold/(original|srd5)\\.h\"")
    if(module_includes)
        message(FATAL_ERROR "${source} includes a rules module's header: ${module_includes}")
    endif()
endforeach()

if(OPENGOLD_BUILD_TESTS OR OPENGOLD_BUILD_FUZZERS)
    add_library(opengold_fuzz_support STATIC tests/fuzz/fuzz_cases.cpp)
    target_link_libraries(opengold_fuzz_support PUBLIC opengold_core opengold_rules_srd5)
    add_executable(opengold_fuzz_smoke_tests tests/fuzz_smoke_tests.cpp)
    target_link_libraries(opengold_fuzz_smoke_tests PRIVATE opengold_fuzz_support)
endif()

if(OPENGOLD_BUILD_FUZZERS)
    foreach(kind formats checkpoint)
        add_executable(opengold_${kind}_fuzzer tests/fuzz/${kind}_fuzzer.cpp)
        target_link_libraries(opengold_${kind}_fuzzer PRIVATE opengold_fuzz_support)
        target_link_options(opengold_${kind}_fuzzer PRIVATE -fsanitize=fuzzer)
    endforeach()
endif()

if(OPENGOLD_BUILD_TESTS)
    enable_testing()
    add_test(NAME opengold_fuzz_smoke_tests COMMAND opengold_fuzz_smoke_tests)
    set_tests_properties(opengold_fuzz_smoke_tests PROPERTIES TIMEOUT 60 LABELS "fuzz;native")
    add_executable(opengold_original_rules_tests tests/original_rules_tests.cpp)
    target_link_libraries(opengold_original_rules_tests PRIVATE opengold_rules_original)
    target_include_directories(opengold_original_rules_tests PRIVATE src/OpenGold.Rules.Original/src)
    add_test(NAME opengold_original_rules_tests COMMAND opengold_original_rules_tests)
    add_executable(opengold_race_facts_tests tests/race_facts_tests.cpp)
    target_link_libraries(opengold_race_facts_tests PRIVATE opengold_rules_original)
    target_include_directories(opengold_race_facts_tests PRIVATE src/OpenGold.Rules.Original/src)
    add_test(NAME opengold_race_facts_tests COMMAND opengold_race_facts_tests)
    add_executable(opengold_area_spell_tests tests/area_spell_tests.cpp)
    target_link_libraries(opengold_area_spell_tests PRIVATE opengold_rules)
    add_test(NAME opengold_area_spell_tests COMMAND opengold_area_spell_tests)
    add_executable(opengold_message_tests tests/message_tests.cpp)
    target_link_libraries(opengold_message_tests PRIVATE opengold_rules)
    add_test(NAME opengold_message_tests COMMAND opengold_message_tests)
    add_executable(opengold_original_creation_tests tests/original_creation_tests.cpp)
    target_link_libraries(opengold_original_creation_tests PRIVATE opengold_rules_original
        opengold_core)
    add_test(NAME opengold_original_creation_tests COMMAND opengold_original_creation_tests)
    add_executable(opengold_original_modify_tests tests/original_modify_tests.cpp)
    target_link_libraries(opengold_original_modify_tests PRIVATE opengold_rules_original
        opengold_rules_srd5 opengold_core)
    add_test(NAME opengold_original_modify_tests COMMAND opengold_original_modify_tests)
    add_executable(opengold_original_combat_tests tests/original_combat_tests.cpp)
    target_link_libraries(opengold_original_combat_tests PRIVATE opengold_rules_original opengold_core)
    target_compile_definitions(opengold_original_combat_tests PRIVATE OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    if(MSVC)
        # The file has more sections than MSVC's default object format holds (C1128).
        target_compile_options(opengold_original_combat_tests PRIVATE /bigobj)
    endif()
    add_test(NAME opengold_original_combat_tests COMMAND opengold_original_combat_tests)
    # It writes the fight the original rules' combat view check loads.
    set_tests_properties(opengold_original_combat_tests PROPERTIES FIXTURES_SETUP original_combat_fixtures)

    add_executable(opengold_gold_box_games_tests
        tests/gold_box_games_tests.cpp
        tests/dark_queen_route.cpp)
    target_link_libraries(opengold_gold_box_games_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    target_compile_definitions(opengold_gold_box_games_tests PRIVATE
        OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_gold_box_games_tests COMMAND opengold_gold_box_games_tests)
    # Play with Default Party: each game's default parties, under both rule sets.
    add_executable(opengold_default_party_tests tests/default_party_tests.cpp)
    target_link_libraries(opengold_default_party_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    target_compile_definitions(opengold_default_party_tests PRIVATE
        OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_default_party_tests COMMAND opengold_default_party_tests)
    # Each game's own ADD NPC on a party with a free NPC position, with only a
    # free PC position, and of eight (#909, #910).
    add_executable(opengold_scripted_npc_tests tests/scripted_npc_tests.cpp)
    target_link_libraries(opengold_scripted_npc_tests PRIVATE opengold_core
        opengold_rules_original)
    target_compile_definitions(opengold_scripted_npc_tests PRIVATE
        OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_scripted_npc_tests COMMAND opengold_scripted_npc_tests)
    add_executable(opengold_script_money_tests tests/script_money_tests.cpp)
    target_include_directories(opengold_script_money_tests PRIVATE src/OpenGold.Core/src)
    target_link_libraries(opengold_script_money_tests PRIVATE opengold_core)
    add_test(NAME opengold_script_money_tests COMMAND opengold_script_money_tests)
    # Gateway to the Savage Frontier's campaign, played on the real files.
    add_executable(opengold_gateway_tests tests/gateway_tests.cpp)
    target_link_libraries(opengold_gateway_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    add_test(NAME opengold_gateway_tests COMMAND opengold_gateway_tests)
    # Pools of Darkness's campaign, played on the real files.
    add_executable(opengold_darkness_tests tests/darkness_tests.cpp)
    target_link_libraries(opengold_darkness_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    add_test(NAME opengold_darkness_tests COMMAND opengold_darkness_tests)
    # Treasures of the Savage Frontier's campaign, played on the real files.
    add_executable(opengold_treasure_tests tests/treasure_tests.cpp)
    target_link_libraries(opengold_treasure_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    add_test(NAME opengold_treasure_tests COMMAND opengold_treasure_tests)
    add_executable(opengold_champions_tests tests/champions_tests.cpp)
    target_link_libraries(opengold_champions_tests PRIVATE opengold_core opengold_rules_original)
    target_include_directories(opengold_champions_tests PRIVATE src/OpenGold.Rules.Original/src)
    add_test(NAME opengold_champions_tests COMMAND opengold_champions_tests)
    add_executable(opengold_death_knights_tests tests/death_knights_tests.cpp)
    target_link_libraries(opengold_death_knights_tests PRIVATE opengold_core opengold_rules_original)
    target_include_directories(opengold_death_knights_tests PRIVATE src/OpenGold.Rules.Original/src)
    add_test(NAME opengold_death_knights_tests COMMAND opengold_death_knights_tests)
    # The Buck Rogers games' records, scripts and music files (docs/PROJECT-REFERENCE.md, B1).
    add_executable(opengold_countdown_tests tests/countdown_tests.cpp)
    target_link_libraries(opengold_countdown_tests PRIVATE opengold_core opengold_rules_original)
    add_test(NAME opengold_countdown_tests COMMAND opengold_countdown_tests)
    # Countdown played by the engine (B3): its campaign, and the walk of every map.
    add_executable(opengold_countdown_campaign_tests tests/countdown_campaign_tests.cpp)
    target_link_libraries(opengold_countdown_campaign_tests PRIVATE opengold_core
        opengold_rules_original)
    target_compile_definitions(opengold_countdown_campaign_tests PRIVATE
        OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_countdown_campaign_tests COMMAND opengold_countdown_campaign_tests)
    # It writes the team the ship-combat screen's check fights with, and the
    # fight the Buck Rogers combat screen's check plays.
    set_tests_properties(opengold_countdown_campaign_tests PROPERTIES
        FIXTURES_SETUP "countdown_ship_fixtures;buck_combat_fixtures")
    add_test(NAME opengold_countdown_walk COMMAND opengold_countdown_campaign_tests --walk)
    # The save the solar map's screen check loads (src/OpenGoldBox, solar_map).
    add_test(NAME opengold_countdown_solar_map_fixture COMMAND opengold_countdown_campaign_tests
        "--solar-map-fixture=${CMAKE_CURRENT_BINARY_DIR}/countdown-solar-map.ogs")
    set_tests_properties(opengold_countdown_solar_map_fixture PROPERTIES
        FIXTURES_SETUP countdown_solar_map SKIP_REGULAR_EXPRESSION "files are not here")
    # The save the training pages' screen check loads (src/OpenGoldBox,
    # buck_rogers_training).
    add_test(NAME opengold_countdown_training_fixture COMMAND opengold_countdown_campaign_tests
        "--training-fixture=${CMAKE_CURRENT_BINARY_DIR}/countdown-training.ogs")
    set_tests_properties(opengold_countdown_training_fixture PROPERTIES
        FIXTURES_SETUP countdown_training SKIP_REGULAR_EXPRESSION "files are not here")
    set_tests_properties(opengold_countdown_walk PROPERTIES TIMEOUT 1800)
    # A separate earned player: no map placements or assumed combat results.
    add_executable(opengold_countdown_earned_tests tests/countdown_earned_tests.cpp)
    target_link_libraries(opengold_countdown_earned_tests PRIVATE opengold_core
        opengold_rules_original)
    add_test(NAME opengold_countdown_earned_opening COMMAND opengold_countdown_earned_tests)
    add_test(NAME opengold_countdown_camp_service COMMAND opengold_countdown_earned_tests
        --camp-service)
    add_test(NAME opengold_countdown_earned_chicagorg COMMAND opengold_countdown_earned_tests
        --chicagorg)
    add_test(NAME opengold_countdown_earned_upper_ship COMMAND opengold_countdown_earned_tests
        --derelict)
    add_test(NAME opengold_countdown_earned_surgery COMMAND opengold_countdown_earned_tests
        --scot)
    add_test(NAME opengold_countdown_earned_argon COMMAND opengold_countdown_earned_tests
        --argon)
    add_test(NAME opengold_countdown_earned_ship COMMAND opengold_countdown_earned_tests
        --ship-earned)
    add_test(NAME opengold_countdown_earned_solar COMMAND opengold_countdown_earned_tests
        --solar-arrival)
    add_test(NAME opengold_countdown_earned_asteroid_entry COMMAND opengold_countdown_earned_tests
        --asteroid-entry)
    add_test(NAME opengold_countdown_earned_asteroid_lower COMMAND opengold_countdown_earned_tests
        --asteroid-lower)
    add_test(NAME opengold_countdown_earned_talon_clinic COMMAND opengold_countdown_earned_tests
        --talon-clinic)
    add_test(NAME opengold_countdown_earned_talon_escape COMMAND opengold_countdown_earned_tests
        --talon-escape)
    add_test(NAME opengold_countdown_earned_mars_entry COMMAND opengold_countdown_earned_tests
        --mars-entry)
    add_test(NAME opengold_countdown_earned_mars_village COMMAND opengold_countdown_earned_tests
        --mars-village)
    add_test(NAME opengold_countdown_earned_mars_defense COMMAND opengold_countdown_earned_tests
        --mars-defense)
    add_test(NAME opengold_countdown_earned_mars_camp COMMAND opengold_countdown_earned_tests
        --mars-camp)
    add_test(NAME opengold_countdown_earned_mars_base COMMAND opengold_countdown_earned_tests
        --mars-base)
    add_test(NAME opengold_countdown_earned_mars_blue_card COMMAND opengold_countdown_earned_tests
        --mars-blue-card)
    add_test(NAME opengold_countdown_earned_mars_departure COMMAND opengold_countdown_earned_tests
        --mars-departure)
    add_test(NAME opengold_countdown_earned_mars_return COMMAND opengold_countdown_earned_tests
        --mars-return)
    add_test(NAME opengold_countdown_earned_venus_village COMMAND opengold_countdown_earned_tests
        --venus-village)
    add_test(NAME opengold_countdown_earned_venus_outskirts COMMAND opengold_countdown_earned_tests
        --venus-outskirts)
    add_test(NAME opengold_countdown_earned_venus_departure COMMAND opengold_countdown_earned_tests
        --venus-departure)
    add_test(NAME opengold_countdown_earned_mercury_core COMMAND opengold_countdown_earned_tests
        --mercury-core)
    add_test(NAME opengold_countdown_earned_sun_king COMMAND opengold_countdown_earned_tests
        --sun-king)
    add_test(NAME opengold_countdown_earned_finale_power COMMAND opengold_countdown_earned_tests
        --finale-power)
    add_test(NAME opengold_countdown_earned_ending COMMAND opengold_countdown_earned_tests
        --earned-ending)
    add_test(NAME opengold_countdown_ending_protocol COMMAND opengold_countdown_earned_tests
        --ending-protocol)
    # Countdown's earned ending banks its party at the win (winning-party.ogs
    # under this prefix), which Matrix Cubed brings in
    # (opengold_winner_bank_matrix_from_countdown) and plays to its ending
    # (opengold_matrix_cubed_earned_ending_imported).
    set_tests_properties(opengold_countdown_earned_ending PROPERTIES TIMEOUT 600
        FIXTURES_SETUP countdown_earned_winners
        ENVIRONMENT "OPENGOLD_COUNTDOWN_EARNED_SAVES=${CMAKE_CURRENT_BINARY_DIR}/countdown-earned-")
    set_tests_properties(opengold_countdown_earned_opening opengold_countdown_camp_service
        opengold_countdown_earned_chicagorg
        opengold_countdown_earned_upper_ship opengold_countdown_earned_surgery
        opengold_countdown_earned_argon opengold_countdown_earned_ship
        opengold_countdown_earned_solar opengold_countdown_earned_asteroid_entry
        opengold_countdown_earned_asteroid_lower
        opengold_countdown_earned_talon_clinic opengold_countdown_earned_talon_escape
        opengold_countdown_earned_mars_entry opengold_countdown_earned_mars_village
        opengold_countdown_earned_mars_defense opengold_countdown_earned_mars_camp
        opengold_countdown_earned_mars_base opengold_countdown_earned_mars_blue_card
        opengold_countdown_earned_mars_departure opengold_countdown_earned_mars_return
        opengold_countdown_earned_venus_village opengold_countdown_earned_venus_outskirts
        opengold_countdown_earned_venus_departure
        opengold_countdown_earned_mercury_core
        opengold_countdown_earned_sun_king
        opengold_countdown_earned_finale_power
        opengold_countdown_earned_ending
        opengold_countdown_ending_protocol
        PROPERTIES SKIP_RETURN_CODE 77)
    # Creation in the Buck Rogers games through the shared creation pages.
    add_executable(opengold_buck_rogers_creation_tests tests/buck_rogers_creation_tests.cpp)
    target_link_libraries(opengold_buck_rogers_creation_tests PRIVATE opengold_core
        opengold_rules_original)
    add_test(NAME opengold_buck_rogers_creation_tests COMMAND opengold_buck_rogers_creation_tests)
    add_executable(opengold_matrix_cubed_tests tests/matrix_cubed_tests.cpp)
    target_link_libraries(opengold_matrix_cubed_tests PRIVATE opengold_core opengold_rules_original)
    add_test(NAME opengold_matrix_cubed_tests COMMAND opengold_matrix_cubed_tests)
    add_executable(opengold_matrix_campaign_tests tests/matrix_campaign_tests.cpp)
    target_link_libraries(opengold_matrix_campaign_tests PRIVATE opengold_core
        opengold_rules_original)
    add_test(NAME opengold_matrix_campaign_tests COMMAND opengold_matrix_campaign_tests)
    add_test(NAME opengold_matrix_wilderness_fixture COMMAND opengold_matrix_campaign_tests)
    set_tests_properties(opengold_matrix_wilderness_fixture PROPERTIES
        FIXTURES_SETUP matrix_wilderness
        SKIP_REGULAR_EXPRESSION "Matrix Cubed's files are not here"
        ENVIRONMENT "OPENGOLD_MATRIX_WILDERNESS_SAVE=${PROJECT_BINARY_DIR}/matrix-wilderness.ogs")
    add_test(NAME opengold_matrix_cubed_earned_opening
        COMMAND opengold_matrix_campaign_tests --earned-opening)
    add_test(NAME opengold_matrix_cubed_earned_caloris_preparation
        COMMAND opengold_matrix_campaign_tests --earned-caloris-preparation)
    add_test(NAME opengold_matrix_cubed_earned_ending
        COMMAND opengold_matrix_campaign_tests --earned-ending-novice)
    # It also saves the team before a fight beside the allies Leadership leads,
    # for the combat screen's check (src/OpenGoldBox, buck_led_allies).
    # And the team one step before the win, for the running game's winner
    # bank check (src/OpenGoldBox, winner_bank_capture).
    set_tests_properties(opengold_matrix_cubed_earned_ending PROPERTIES TIMEOUT 2700
        ENVIRONMENT "OPENGOLD_MATRIX_LED_ALLIES_SAVE=${PROJECT_BINARY_DIR}/matrix-led-allies.ogs;OPENGOLD_MATRIX_LAST_STEP_SAVE=${PROJECT_BINARY_DIR}/matrix-last-step.ogs"
        FIXTURES_SETUP "matrix_led_allies;matrix_last_step")
    # The same route from Countdown's earned winners, brought in as Add from
    # Countdown brings them (OPENGOLD_COUNTDOWN_WINNERS), also on Novice.
    # About 15 s alone and 18 s beside the other route tests on a Mac.
    add_test(NAME opengold_matrix_cubed_earned_ending_imported
        COMMAND opengold_matrix_campaign_tests --earned-ending-imported)
    set_tests_properties(opengold_matrix_cubed_earned_ending_imported PROPERTIES TIMEOUT 2700
        SKIP_RETURN_CODE 77
        FIXTURES_REQUIRED countdown_earned_winners
        ENVIRONMENT "OPENGOLD_COUNTDOWN_WINNERS=${CMAKE_CURRENT_BINARY_DIR}/countdown-earned-winning-party.ogs")
    add_executable(opengold_buck_rogers_ship_combat_tests tests/buck_rogers_ship_combat_tests.cpp)
    target_link_libraries(opengold_buck_rogers_ship_combat_tests PRIVATE opengold_rules_original
        opengold_core)
    add_test(NAME opengold_buck_rogers_ship_combat_tests COMMAND opengold_buck_rogers_ship_combat_tests)
    # Their upkeep: the wounded after a fight, rest, credits, shops and ammunition.
    add_executable(opengold_buck_rogers_upkeep_tests tests/buck_rogers_upkeep_tests.cpp)
    target_link_libraries(opengold_buck_rogers_upkeep_tests PRIVATE opengold_core)
    add_test(NAME opengold_buck_rogers_upkeep_tests COMMAND opengold_buck_rogers_upkeep_tests)
    # Their solar map: the bodies by phase, the rocket's steps and their days.
    add_executable(opengold_buck_rogers_solar_map_tests tests/buck_rogers_solar_map_tests.cpp)
    target_link_libraries(opengold_buck_rogers_solar_map_tests PRIVATE opengold_rules_original)
    add_test(NAME opengold_buck_rogers_solar_map_tests COMMAND opengold_buck_rogers_solar_map_tests)
    # The winner bank: each game's party banked at its win, brought into the
    # series' next game (docs/CAMPAIGN-GUIDE.md, The winning party).
    add_executable(opengold_dos_transfer_tests tests/dos_transfer_tests.cpp)
    target_link_libraries(opengold_dos_transfer_tests PRIVATE opengold_core opengold_rules_original)
    add_test(NAME opengold_dos_transfer_tests COMMAND opengold_dos_transfer_tests)
    add_executable(opengold_winner_bank_tests tests/winner_bank_tests.cpp)
    target_link_libraries(opengold_winner_bank_tests PRIVATE opengold_core
        opengold_rules_original)
    target_include_directories(opengold_winner_bank_tests PRIVATE src/OpenGold.Rules.Original/src)
    target_compile_definitions(opengold_winner_bank_tests PRIVATE
        OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_winner_bank_tests COMMAND opengold_winner_bank_tests)
    set_tests_properties(opengold_winner_bank_tests PROPERTIES TIMEOUT 600)
    # The same with Countdown's real winners, banked by its earned ending.
    add_test(NAME opengold_winner_bank_matrix_from_countdown COMMAND opengold_winner_bank_tests)
    set_tests_properties(opengold_winner_bank_matrix_from_countdown PROPERTIES TIMEOUT 600
        FIXTURES_REQUIRED countdown_earned_winners
        ENVIRONMENT "OPENGOLD_COUNTDOWN_WINNERS=${CMAKE_CURRENT_BINARY_DIR}/countdown-earned-winning-party.ogs")
    add_executable(opengold_dark_queen_tests tests/dark_queen_tests.cpp)
    target_link_libraries(opengold_dark_queen_tests PRIVATE opengold_core opengold_rules_original)
    target_include_directories(opengold_dark_queen_tests PRIVATE src/OpenGold.Rules.Original/src)
    add_test(NAME opengold_dark_queen_tests COMMAND opengold_dark_queen_tests)
    # Curse's script commands as its own events use them (docs/PROJECT-REFERENCE.md).
    add_executable(opengold_goblin_bow_tests tests/goblin_bow_tests.cpp)
    target_compile_definitions(opengold_goblin_bow_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_link_libraries(opengold_goblin_bow_tests PRIVATE opengold_core opengold_rules_original)
    add_test(NAME opengold_goblin_bow_tests COMMAND opengold_goblin_bow_tests)
    add_executable(opengold_curse_script_tests tests/curse_script_tests.cpp)
    target_link_libraries(opengold_curse_script_tests PRIVATE opengold_core opengold_rules_original)
    add_test(NAME opengold_curse_script_tests COMMAND opengold_curse_script_tests)
    set_tests_properties(opengold_curse_script_tests PROPERTIES TIMEOUT 600)
    # Every map of Curse walked with an original-rules party: each event runs.
    add_test(NAME opengold_curse_walk COMMAND opengold_gold_box_games_tests --curse-walk)
    # Every map of Secret of the Silver Blades walked the same way.
    add_test(NAME opengold_secret_walk COMMAND opengold_gold_box_games_tests --secret-walk)
    # And every map of Gateway to the Savage Frontier, its overland too.
    add_test(NAME opengold_gateway_walk COMMAND opengold_gold_box_games_tests --gateway-walk)
    # And every map of Pools of Darkness.
    add_test(NAME opengold_darkness_walk COMMAND opengold_gold_box_games_tests --darkness-walk)
    # And every map of Treasures of the Savage Frontier, its overland too.
    add_test(NAME opengold_treasure_walk COMMAND opengold_gold_box_games_tests --treasure-walk)
    # About 1,100 s on Linux and 1,400 s alone on Windows: CTest's default
    # 1,500 s ran out under a full parallel run there.
    set_tests_properties(opengold_treasure_walk PROPERTIES TIMEOUT 3600)
    add_test(NAME opengold_champions_walk COMMAND opengold_gold_box_games_tests --champions-walk)
    add_test(NAME opengold_death_knights_walk COMMAND opengold_gold_box_games_tests --death-knights-walk)
    set_tests_properties(opengold_death_knights_walk PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here")
    # Death Knights' earned campaign begins with the party Champions' earned
    # ending banked at its win (OPENGOLD_WINNERS_SAVE, docs/CAMPAIGN-GUIDE.md), and
    # banks its own for Dark Queen.
    add_test(NAME opengold_death_knights_earned_opening COMMAND opengold_gold_box_games_tests --death-knights-earned-opening)
    set_tests_properties(opengold_death_knights_earned_opening PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here|Champions winners are not supplied"
        FIXTURES_REQUIRED champions_earned_winners
        ENVIRONMENT "OPENGOLD_CHAMPIONS_WINNERS=${CMAKE_CURRENT_BINARY_DIR}/champions-earned-winners.ogs")
    add_test(NAME opengold_death_knights_earned_ending COMMAND opengold_gold_box_games_tests --death-knights-earned-ending)
    set_tests_properties(opengold_death_knights_earned_ending PROPERTIES TIMEOUT 7200
        SKIP_REGULAR_EXPRESSION "files are not here|Champions winners are not supplied"
        FIXTURES_REQUIRED champions_earned_winners FIXTURES_SETUP death_knights_earned_winners
        ENVIRONMENT "OPENGOLD_CHAMPIONS_WINNERS=${CMAKE_CURRENT_BINARY_DIR}/champions-earned-winners.ogs;OPENGOLD_WINNERS_SAVE=${CMAKE_CURRENT_BINARY_DIR}/death-knights-earned-winners.ogs")
    set_tests_properties(opengold_champions_walk PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here")
    # Dark Queen's earned campaign begins with the party Death Knights' earned
    # ending banked at its win and earns the Native ending on Easy, each lost
    # fight replayed with fresh dice as the other earned routes do. It banks
    # its own winners, and writes the party as it stood when victory was
    # shown, before Continue, which must resave byte for byte.
    add_test(NAME opengold_dark_queen_earned_ending COMMAND opengold_gold_box_games_tests --dark-queen-earned-ending)
    set_tests_properties(opengold_dark_queen_earned_ending PROPERTIES TIMEOUT 28800
        SKIP_REGULAR_EXPRESSION "files are not here|Champions winners are not supplied"
        FIXTURES_REQUIRED death_knights_earned_winners FIXTURES_SETUP dark_queen_earned_winners
        ENVIRONMENT "OPENGOLD_DEATH_KNIGHTS_WINNERS=${CMAKE_CURRENT_BINARY_DIR}/death-knights-earned-winners.ogs;OPENGOLD_ROUTE_DIFFICULTY=easy;OPENGOLD_WINNERS_SAVE=${CMAKE_CURRENT_BINARY_DIR}/dark-queen-earned-winners.ogs;OPENGOLD_ROUTE_WINNING_PARTY=${CMAKE_CURRENT_BINARY_DIR}/dark-queen-winning-party.ogs")
    # Curse's story, beat by beat, with a party made for it (plan step 7).
    add_test(NAME opengold_curse_route COMMAND opengold_gold_box_games_tests --curse-route)
    # About 1,600 s on Windows, past CTest's default 1,500 s.
    set_tests_properties(opengold_curse_route PROPERTIES TIMEOUT 3600)
    # Earned sewer rewards and training, reached with real sewer movement.
    add_test(NAME opengold_curse_sewers COMMAND opengold_gold_box_games_tests --curse-sewers)
    set_tests_properties(opengold_curse_sewers PROPERTIES TIMEOUT 300
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_curse_first_bond COMMAND opengold_gold_box_games_tests --curse-first-bond)
    set_tests_properties(opengold_curse_first_bond PROPERTIES TIMEOUT 600
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_curse_hap COMMAND opengold_gold_box_games_tests --curse-hap)
    set_tests_properties(opengold_curse_hap PROPERTIES TIMEOUT 900
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_curse_second_bond COMMAND opengold_gold_box_games_tests --curse-second-bond)
    set_tests_properties(opengold_curse_second_bond PROPERTIES TIMEOUT 1200
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_curse_third_bond COMMAND opengold_gold_box_games_tests --curse-third-bond)
    set_tests_properties(opengold_curse_third_bond PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_curse_moander_recovery COMMAND opengold_gold_box_games_tests --curse-moander-recovery)
    set_tests_properties(opengold_curse_moander_recovery PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_curse_fourth_bond COMMAND opengold_gold_box_games_tests --curse-fourth-bond)
    set_tests_properties(opengold_curse_fourth_bond PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_curse_earned_ending COMMAND opengold_gold_box_games_tests --curse-earned-ending)
    set_tests_properties(opengold_curse_earned_ending PROPERTIES TIMEOUT 3600
        SKIP_REGULAR_EXPRESSION "files are not here")
    # Secret of the Silver Blades' story the same way (plan phase 4, step 4).
    add_test(NAME opengold_secret_route COMMAND opengold_gold_box_games_tests --secret-route)
    add_test(NAME opengold_secret_earned_opening COMMAND opengold_gold_box_games_tests --secret-earned-opening)
    set_tests_properties(opengold_secret_earned_opening PROPERTIES TIMEOUT 900
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_secret_earned_well COMMAND opengold_gold_box_games_tests --secret-earned-well)
    set_tests_properties(opengold_secret_earned_well PROPERTIES TIMEOUT 900
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_secret_earned_eldamar COMMAND opengold_gold_box_games_tests --secret-earned-eldamar)
    set_tests_properties(opengold_secret_earned_eldamar PROPERTIES TIMEOUT 900
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_secret_earned_headquarters COMMAND opengold_gold_box_games_tests --secret-earned-headquarters)
    set_tests_properties(opengold_secret_earned_headquarters PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_secret_earned_first_staff COMMAND opengold_gold_box_games_tests --secret-earned-first-staff)
    set_tests_properties(opengold_secret_earned_first_staff PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_secret_earned_staff COMMAND opengold_gold_box_games_tests --secret-earned-staff)
    set_tests_properties(opengold_secret_earned_staff PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_test(NAME opengold_secret_earned_ending COMMAND opengold_gold_box_games_tests --secret-earned-ending)
    set_tests_properties(opengold_secret_earned_ending PROPERTIES TIMEOUT 3600
        SKIP_REGULAR_EXPRESSION "files are not here")
    # Pools of Darkness's story the same way.
    add_test(NAME opengold_darkness_route COMMAND opengold_gold_box_games_tests --darkness-route)
    # It plays the whole game, its finale reloaded until Gothmenes falls.
    set_tests_properties(opengold_darkness_route PROPERTIES TIMEOUT 14400)
    # Gateway to the Savage Frontier's story the same way (plan phase 5, step 4).
    add_test(NAME opengold_gateway_route COMMAND opengold_gold_box_games_tests --gateway-route)
    add_test(NAME opengold_gateway_earned_ending COMMAND opengold_gold_box_games_tests --gateway-earned-ending)
    set_tests_properties(opengold_gateway_earned_ending PROPERTIES TIMEOUT 3600
        SKIP_REGULAR_EXPRESSION "files are not here"
        FIXTURES_SETUP gateway_earned_winners
        ENVIRONMENT "OPENGOLD_WINNERS_SAVE=${CMAKE_CURRENT_BINARY_DIR}/gateway-earned-winners.ogs")
    # Treasures of the Savage Frontier's story the same way.
    add_test(NAME opengold_treasure_route COMMAND opengold_gold_box_games_tests --treasure-route)
    add_test(NAME opengold_treasure_earned_ending COMMAND opengold_gold_box_games_tests --treasure-earned-ending)
    set_tests_properties(opengold_treasure_earned_ending PROPERTIES TIMEOUT 7200
        SKIP_REGULAR_EXPRESSION "files are not here" FIXTURES_REQUIRED gateway_earned_winners
        ENVIRONMENT "OPENGOLD_GATEWAY_WINNERS=${CMAKE_CURRENT_BINARY_DIR}/gateway-earned-winners.ogs")
    # A legal fresh Champions party earns the native ending without grants.
    add_test(NAME opengold_champions_earned_ending COMMAND opengold_gold_box_games_tests --champions-earned-ending)
    set_tests_properties(opengold_champions_earned_ending PROPERTIES TIMEOUT 7200
        SKIP_REGULAR_EXPRESSION "files are not here"
        FIXTURES_SETUP champions_earned_winners
        ENVIRONMENT "OPENGOLD_WINNERS_SAVE=${CMAKE_CURRENT_BINARY_DIR}/champions-earned-winners.ogs")
    # It plays ten towns' fights, each with many dice: about 18 minutes alone.
    set_tests_properties(opengold_treasure_route PROPERTIES TIMEOUT 3600)
    # Each game's title pictures, as its original shows them when it starts.
    add_executable(opengold_title_screens_tests tests/title_screens_tests.cpp)
    target_link_libraries(opengold_title_screens_tests PRIVATE opengold_core)
    add_test(NAME opengold_title_screens_tests COMMAND opengold_title_screens_tests)
    set_tests_properties(opengold_title_screens_tests PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Pools of Darkness' and Treasures' 256-color pictures, read from the games' files.
    add_executable(opengold_vga_graphics_tests tests/vga_graphics_tests.cpp)
    target_link_libraries(opengold_vga_graphics_tests PRIVATE opengold_core)
    add_test(NAME opengold_vga_graphics_tests COMMAND opengold_vga_graphics_tests)
    set_tests_properties(opengold_vga_graphics_tests PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Their scripts, creatures and items.
    add_executable(opengold_late_records_tests tests/late_records_tests.cpp)
    target_link_libraries(opengold_late_records_tests PRIVATE opengold_core)
    add_test(NAME opengold_late_records_tests COMMAND opengold_late_records_tests)
    # Pools of Darkness' opening and ending films, read from the game's files.
    add_executable(opengold_vace_film_tests tests/vace_film_tests.cpp)
    target_link_libraries(opengold_vace_film_tests PRIVATE opengold_core)
    add_test(NAME opengold_vace_film_tests COMMAND opengold_vace_film_tests)
    set_tests_properties(opengold_vace_film_tests PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    # Finding each game's folder by its files, in a made-up home (docs/PROJECT-REFERENCE.md).
    add_executable(opengold_game_finder_tests tests/game_finder_tests.cpp)
    target_link_libraries(opengold_game_finder_tests PRIVATE opengold_core)
    add_test(NAME opengold_game_finder_tests COMMAND opengold_game_finder_tests)
    add_test(NAME opengold_game_census COMMAND "${CMAKE_COMMAND}"
        "-DCENSUS=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/game_census.cmake")
    set_tests_properties(opengold_game_census PROPERTIES TIMEOUT 300
        SKIP_REGULAR_EXPRESSION "Skipped: ")
    # What Gateway to the Savage Frontier's files changed (docs/PROJECT-REFERENCE.md).
    add_executable(opengold_gateway_census_tests tests/gateway_census_tests.cpp)
    target_link_libraries(opengold_gateway_census_tests PRIVATE opengold_core)
    add_test(NAME opengold_gateway_census_tests COMMAND opengold_gateway_census_tests)
    # The later games' music and digitized sounds (docs/PROJECT-REFERENCE.md).
    add_executable(opengold_late_sound_tests tests/late_sound_tests.cpp)
    target_link_libraries(opengold_late_sound_tests PRIVATE opengold_core)
    add_test(NAME opengold_late_sound_tests COMMAND opengold_late_sound_tests)
    # Unlimited Adventures' libraries, glyphs, records, sounds and music (docs/PROJECT-REFERENCE.md).
    add_executable(opengold_ua_census_tests tests/ua_census_tests.cpp)
    target_link_libraries(opengold_ua_census_tests PRIVATE opengold_core)
    add_test(NAME opengold_ua_census_tests COMMAND opengold_ua_census_tests)
    # Playing a design made with Unlimited Adventures' kit (docs/PROJECT-REFERENCE.md).
    add_executable(opengold_ua_session_tests tests/ua_session_tests.cpp)
    target_link_libraries(opengold_ua_session_tests PRIVATE opengold_core opengold_rules_original)
    add_test(NAME opengold_ua_session_tests COMMAND opengold_ua_session_tests)
    # Every square of every area of the test design walked, each event and fight played.
    add_test(NAME opengold_ua_walk COMMAND opengold_ua_session_tests --ua-walk)
    # The test design played by steps from its start to its end event, which wins.
    add_test(NAME opengold_ua_route COMMAND opengold_ua_session_tests --ua-route)
    set_tests_properties(opengold_ua_session_tests opengold_ua_walk opengold_ua_route PROPERTIES
        SKIP_REGULAR_EXPRESSION "Skipped: ")
    # It also writes the test design the game's startup check plays from the menu
    # (opengold_godot_startup_menu_ua).
    set(OPENGOLD_UA_DESIGN_FIXTURE "${CMAKE_BINARY_DIR}/ua-fixtures/TEST.DSN")
    set_tests_properties(opengold_ua_session_tests PROPERTIES FIXTURES_SETUP ua_design_fixture
        ENVIRONMENT "OPENGOLD_UA_DESIGN_FIXTURE=${OPENGOLD_UA_DESIGN_FIXTURE}")

    add_executable(opengold_concentration_tests tests/concentration_tests.cpp)
    target_include_directories(opengold_concentration_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_concentration_tests PRIVATE opengold_rules_srd5)
    add_test(NAME opengold_concentration_tests COMMAND opengold_concentration_tests)

    add_executable(opengold_status_effect_tests tests/status_effect_tests.cpp)
    target_include_directories(opengold_status_effect_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_status_effect_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_status_effect_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_status_effect_tests COMMAND opengold_status_effect_tests)
    # It also writes the Weapon Mastery, Nick, Graze and optional mastery screen fixtures.
    set(mastery_fixture_environment
        "OPENGOLD_MASTERY_FIXTURES=${PROJECT_BINARY_DIR}/mastery-fixtures"
        "OPENGOLD_NICK_FIXTURES=${PROJECT_BINARY_DIR}/nick-fixtures"
        "OPENGOLD_GRAZE_FIXTURES=${PROJECT_BINARY_DIR}/graze-fixtures"
        "OPENGOLD_OPTIONAL_MASTERY_FIXTURES=${PROJECT_BINARY_DIR}/optional-mastery-fixtures")
    set_tests_properties(opengold_status_effect_tests PROPERTIES FIXTURES_SETUP mastery_fixtures
        ENVIRONMENT "${mastery_fixture_environment}")
    add_executable(opengold_combat_grid_tests tests/combat_grid_tests.cpp)
    target_include_directories(opengold_combat_grid_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_combat_grid_tests PRIVATE opengold_rules_srd5)
    add_test(NAME opengold_combat_grid_tests COMMAND opengold_combat_grid_tests)
    add_executable(opengold_archery_tests tests/archery_tests.cpp)
    target_link_libraries(opengold_archery_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_archery_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_archery_tests COMMAND opengold_archery_tests)
    add_executable(opengold_advancement_tests tests/advancement_tests.cpp)
    target_link_libraries(opengold_advancement_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_advancement_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_advancement_tests COMMAND opengold_advancement_tests)
    # With original files it also writes the ASI and Skilled screen fixtures.
    set_tests_properties(opengold_advancement_tests PROPERTIES FIXTURES_SETUP asi_fixtures)
    add_executable(opengold_feature_grant_tests tests/feature_grant_tests.cpp)
    target_link_libraries(opengold_feature_grant_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_feature_grant_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_feature_grant_tests COMMAND opengold_feature_grant_tests)
    # With original files it also writes the pending mastery rest screen fixture.
    set_tests_properties(opengold_feature_grant_tests PROPERTIES FIXTURES_SETUP mastery_rest_fixture
        ENVIRONMENT "OPENGOLD_MASTERY_REST_FIXTURE=${PROJECT_BINARY_DIR}/mastery-rest-pending.ogs")
    add_executable(opengold_action_surge_tests tests/action_surge_tests.cpp)
    target_include_directories(opengold_action_surge_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_action_surge_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_action_surge_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_action_surge_tests COMMAND opengold_action_surge_tests)
    set_tests_properties(opengold_action_surge_tests PROPERTIES FIXTURES_SETUP surge_fixtures)
    add_executable(opengold_ray_of_frost_tests tests/ray_of_frost_tests.cpp)
    target_include_directories(opengold_ray_of_frost_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_ray_of_frost_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_ray_of_frost_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_ray_of_frost_tests COMMAND opengold_ray_of_frost_tests)
    set_tests_properties(opengold_ray_of_frost_tests PROPERTIES FIXTURES_SETUP frost_fixtures TIMEOUT 30)
    add_executable(opengold_sacred_flame_tests tests/sacred_flame_tests.cpp)
    target_include_directories(opengold_sacred_flame_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_sacred_flame_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_sacred_flame_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_sacred_flame_tests COMMAND opengold_sacred_flame_tests)
    set_tests_properties(opengold_sacred_flame_tests PROPERTIES FIXTURES_SETUP sacred_fixtures)
    add_executable(opengold_paladin_spell_tests tests/paladin_spell_tests.cpp)
    target_link_libraries(opengold_paladin_spell_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_paladin_spell_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_paladin_spell_tests COMMAND opengold_paladin_spell_tests)
    set_tests_properties(opengold_paladin_spell_tests PROPERTIES FIXTURES_SETUP bless_fixtures)
    add_executable(opengold_smite_tests tests/smite_tests.cpp)
    target_link_libraries(opengold_smite_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_smite_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_smite_tests COMMAND opengold_smite_tests)
    set_tests_properties(opengold_smite_tests PROPERTIES FIXTURES_SETUP smite_fixtures)
    add_executable(opengold_lay_on_hands_tests tests/lay_on_hands_tests.cpp)
    target_include_directories(opengold_lay_on_hands_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_lay_on_hands_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_lay_on_hands_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_lay_on_hands_tests COMMAND opengold_lay_on_hands_tests)
    set_tests_properties(opengold_lay_on_hands_tests PROPERTIES FIXTURES_SETUP lay_fixtures)
    add_executable(opengold_bard_tests tests/bard_tests.cpp)
    target_include_directories(opengold_bard_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_bard_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_bard_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_bard_tests COMMAND opengold_bard_tests)
    add_executable(opengold_playtest_fixtures tests/playtest_fixtures.cpp)
    target_link_libraries(opengold_playtest_fixtures PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_playtest_fixtures PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_playtest_fixtures COMMAND opengold_playtest_fixtures)
    set_tests_properties(opengold_playtest_fixtures PROPERTIES FIXTURES_SETUP playtest_fixtures)
    add_executable(opengold_fire_and_acid_tests tests/fire_and_acid_tests.cpp)
    target_include_directories(opengold_fire_and_acid_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_fire_and_acid_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_fire_and_acid_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_fire_and_acid_tests COMMAND opengold_fire_and_acid_tests)
    add_executable(opengold_slums_creatures_tests tests/slums_creatures_tests.cpp)
    target_link_libraries(opengold_slums_creatures_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_slums_creatures_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_slums_creatures_tests COMMAND opengold_slums_creatures_tests)
    add_executable(opengold_kutos_well_tests tests/kutos_well_tests.cpp)
    target_link_libraries(opengold_kutos_well_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_kutos_well_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_kutos_well_tests COMMAND opengold_kutos_well_tests)
    add_executable(opengold_footprint_tests tests/footprint_tests.cpp)
    target_link_libraries(opengold_footprint_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_footprint_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_footprint_tests COMMAND opengold_footprint_tests)
    add_executable(opengold_druid_tests tests/druid_tests.cpp)
    target_include_directories(opengold_druid_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_druid_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_druid_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_druid_tests COMMAND opengold_druid_tests)
    add_executable(opengold_warlock_tests tests/warlock_tests.cpp)
    target_link_libraries(opengold_warlock_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_warlock_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_warlock_tests COMMAND opengold_warlock_tests)
    add_executable(opengold_sorcerer_tests tests/sorcerer_tests.cpp)
    target_include_directories(opengold_sorcerer_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_sorcerer_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_sorcerer_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_sorcerer_tests COMMAND opengold_sorcerer_tests)
    add_executable(opengold_monk_tests tests/monk_tests.cpp)
    target_link_libraries(opengold_monk_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_monk_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_monk_tests COMMAND opengold_monk_tests)
    add_executable(opengold_barbarian_tests tests/barbarian_tests.cpp)
    target_include_directories(opengold_barbarian_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_barbarian_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_barbarian_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_barbarian_tests COMMAND opengold_barbarian_tests)
    add_executable(opengold_wizard_spell_tests tests/wizard_spell_tests.cpp)
    target_link_libraries(opengold_wizard_spell_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_wizard_spell_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_wizard_spell_tests COMMAND opengold_wizard_spell_tests)
    set_tests_properties(opengold_wizard_spell_tests PROPERTIES FIXTURES_SETUP wizard_fixtures)
    add_executable(opengold_cleric_channel_tests tests/cleric_channel_tests.cpp)
    target_link_libraries(opengold_cleric_channel_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_cleric_channel_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_cleric_channel_tests COMMAND opengold_cleric_channel_tests)
    set_tests_properties(opengold_cleric_channel_tests PROPERTIES FIXTURES_SETUP cleric_fixtures)
    add_executable(opengold_ranger_spell_tests tests/ranger_spell_tests.cpp)
    target_link_libraries(opengold_ranger_spell_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_ranger_spell_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_ranger_spell_tests COMMAND opengold_ranger_spell_tests)
    set_tests_properties(opengold_ranger_spell_tests PROPERTIES FIXTURES_SETUP ranger_fixtures)
    add_executable(opengold_camp_action_tests tests/camp_action_tests.cpp)
    target_include_directories(opengold_camp_action_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_camp_action_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_camp_action_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_camp_action_tests COMMAND opengold_camp_action_tests)
    add_executable(opengold_inflict_wounds_tests tests/inflict_wounds_tests.cpp)
    target_link_libraries(opengold_inflict_wounds_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_inflict_wounds_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_inflict_wounds_tests COMMAND opengold_inflict_wounds_tests)
    set_tests_properties(opengold_inflict_wounds_tests PROPERTIES FIXTURES_SETUP inflict_fixtures)
    add_executable(opengold_poison_spray_tests tests/poison_spray_tests.cpp)
    target_include_directories(opengold_poison_spray_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_poison_spray_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_poison_spray_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_poison_spray_tests COMMAND opengold_poison_spray_tests)
    set_tests_properties(opengold_poison_spray_tests PROPERTIES FIXTURES_SETUP poison_fixtures)
    add_executable(opengold_sorcerer_cantrip_tests tests/sorcerer_cantrip_tests.cpp)
    target_include_directories(opengold_sorcerer_cantrip_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_sorcerer_cantrip_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_sorcerer_cantrip_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_sorcerer_cantrip_tests COMMAND opengold_sorcerer_cantrip_tests)
    set_tests_properties(opengold_sorcerer_cantrip_tests PROPERTIES FIXTURES_SETUP sorcerer_fixtures)
    add_executable(opengold_eldritch_blast_tests tests/eldritch_blast_tests.cpp)
    target_include_directories(opengold_eldritch_blast_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_eldritch_blast_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_eldritch_blast_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_eldritch_blast_tests COMMAND opengold_eldritch_blast_tests)
    set_tests_properties(opengold_eldritch_blast_tests PROPERTIES FIXTURES_SETUP eldritch_fixtures)
    add_executable(opengold_chill_touch_tests tests/chill_touch_tests.cpp)
    target_include_directories(opengold_chill_touch_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_chill_touch_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_chill_touch_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_chill_touch_tests COMMAND opengold_chill_touch_tests)
    set_tests_properties(opengold_chill_touch_tests PROPERTIES FIXTURES_SETUP chill_fixtures)
    add_executable(opengold_medicine_tests tests/medicine_tests.cpp)
    target_include_directories(opengold_medicine_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_medicine_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_medicine_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_medicine_tests COMMAND opengold_medicine_tests)
    set_tests_properties(opengold_medicine_tests PROPERTIES FIXTURES_SETUP medicine_fixtures)
    add_executable(opengold_monk_levels_tests tests/monk_levels_tests.cpp)
    target_link_libraries(opengold_monk_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_monk_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_monk_levels_tests COMMAND opengold_monk_levels_tests)
    add_executable(opengold_paladin_levels_tests tests/paladin_levels_tests.cpp)
    target_link_libraries(opengold_paladin_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_paladin_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_paladin_levels_tests COMMAND opengold_paladin_levels_tests)
    add_executable(opengold_cleric_levels_tests tests/cleric_levels_tests.cpp)
    target_include_directories(opengold_cleric_levels_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_cleric_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_cleric_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_cleric_levels_tests COMMAND opengold_cleric_levels_tests)
    add_executable(opengold_sorcerer_levels_tests tests/sorcerer_levels_tests.cpp)
    target_link_libraries(opengold_sorcerer_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_sorcerer_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_sorcerer_levels_tests COMMAND opengold_sorcerer_levels_tests)
    add_executable(opengold_warlock_levels_tests tests/warlock_levels_tests.cpp)
    target_link_libraries(opengold_warlock_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_warlock_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_warlock_levels_tests COMMAND opengold_warlock_levels_tests)
    add_executable(opengold_bard_levels_tests tests/bard_levels_tests.cpp)
    target_link_libraries(opengold_bard_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_bard_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_bard_levels_tests COMMAND opengold_bard_levels_tests)
    # It writes Compulsion's combat-window fixture, and with original files the
    # Magical Discoveries swap screen's.
    set_tests_properties(opengold_bard_levels_tests PROPERTIES
        FIXTURES_SETUP "discovery_ui_fixtures;compulsion_fixtures")
    add_executable(opengold_druid_levels_tests tests/druid_levels_tests.cpp)
    target_link_libraries(opengold_druid_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_druid_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_druid_levels_tests COMMAND opengold_druid_levels_tests)
    add_executable(opengold_wizard_levels_tests tests/wizard_levels_tests.cpp)
    target_link_libraries(opengold_wizard_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_wizard_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_wizard_levels_tests COMMAND opengold_wizard_levels_tests)
    add_executable(opengold_wall_art_replacements_tests tests/wall_art_replacements_tests.cpp)
    target_link_libraries(opengold_wall_art_replacements_tests PRIVATE opengold_core)
    target_compile_definitions(opengold_wall_art_replacements_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_wall_art_replacements_tests COMMAND opengold_wall_art_replacements_tests)
    add_executable(opengold_monster_bundle_tests tests/monster_bundle_tests.cpp)
    target_link_libraries(opengold_monster_bundle_tests PRIVATE opengold_core)
    target_compile_definitions(opengold_monster_bundle_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_monster_bundle_tests COMMAND opengold_monster_bundle_tests)
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME opengold_release_tool_tests
                 COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/release_tool_tests.py)
        add_test(NAME opengold_nightly_review_tests
                 COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/nightly_review_tests.py)
        add_test(NAME opengold_asset_pack_release_tests
                 COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/asset_pack_release_tests.py)
        # MSVC gives a lambda its own copy of a plain constexpr local table;
        # every function-local table must be static constexpr.
        add_test(NAME opengold_static_tables
                 COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tools/static_tables.py
                         ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/tests ${PROJECT_SOURCE_DIR}/tools)
    endif()
    add_executable(opengold_creature_edits_tests tests/creature_edits_tests.cpp)
    target_link_libraries(opengold_creature_edits_tests PRIVATE opengold_creature_edits)
    target_compile_definitions(opengold_creature_edits_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_creature_edits_tests COMMAND opengold_creature_edits_tests)
    add_executable(opengold_creature_data_tests tests/creature_data_tests.cpp)
    target_link_libraries(opengold_creature_data_tests PRIVATE opengold_creature_data)
    target_compile_definitions(opengold_creature_data_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_creature_data_tests COMMAND opengold_creature_data_tests)
    set_tests_properties(opengold_creature_data_tests PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_executable(opengold_companion_data_tests tests/companion_data_tests.cpp)
    target_link_libraries(opengold_companion_data_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_companion_data_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_companion_data_tests COMMAND opengold_companion_data_tests)
    add_executable(opengold_encounter_data_tests tests/encounter_data_tests.cpp)
    target_link_libraries(opengold_encounter_data_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_encounter_data_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_encounter_data_tests COMMAND opengold_encounter_data_tests)
    add_executable(opengold_shop_data_tests tests/shop_data_tests.cpp)
    target_link_libraries(opengold_shop_data_tests PRIVATE opengold_core)
    target_compile_definitions(opengold_shop_data_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_shop_data_tests COMMAND opengold_shop_data_tests)
    add_executable(opengold_temple_tests tests/temple_tests.cpp)
    target_include_directories(opengold_temple_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_temple_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_temple_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_temple_tests COMMAND opengold_temple_tests)
    add_executable(opengold_word_of_recall_tests tests/word_of_recall_tests.cpp)
    target_link_libraries(opengold_word_of_recall_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_word_of_recall_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_word_of_recall_tests COMMAND opengold_word_of_recall_tests)
    add_executable(opengold_rogue_shop_tests tests/rogue_shop_tests.cpp)
    target_link_libraries(opengold_rogue_shop_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_rogue_shop_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_rogue_shop_tests COMMAND opengold_rogue_shop_tests)
    add_executable(opengold_ranger_levels_tests tests/ranger_levels_tests.cpp)
    target_link_libraries(opengold_ranger_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_ranger_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_ranger_levels_tests COMMAND opengold_ranger_levels_tests)
    add_executable(opengold_rogue_levels_tests tests/rogue_levels_tests.cpp)
    target_link_libraries(opengold_rogue_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_rogue_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_rogue_levels_tests COMMAND opengold_rogue_levels_tests)
    add_executable(opengold_class_example_tests tests/class_example_tests.cpp)
    target_link_libraries(opengold_class_example_tests PRIVATE opengold_rules_srd5)
    target_compile_definitions(opengold_class_example_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_class_example_tests COMMAND opengold_class_example_tests)
    add_executable(opengold_original_class_facts_tests tests/original_class_facts_tests.cpp)
    target_link_libraries(opengold_original_class_facts_tests PRIVATE opengold_rules_original)
    add_test(NAME opengold_original_class_facts_tests COMMAND opengold_original_class_facts_tests)
    add_executable(opengold_barbarian_levels_tests tests/barbarian_levels_tests.cpp)
    target_link_libraries(opengold_barbarian_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_barbarian_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_barbarian_levels_tests COMMAND opengold_barbarian_levels_tests)
    add_executable(opengold_fighter_levels_tests tests/fighter_levels_tests.cpp)
    target_link_libraries(opengold_fighter_levels_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_fighter_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_fighter_levels_tests COMMAND opengold_fighter_levels_tests)
    add_executable(opengold_champion_tests tests/champion_tests.cpp)
    target_include_directories(opengold_champion_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_champion_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_champion_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_champion_tests COMMAND opengold_champion_tests)
    set_tests_properties(opengold_champion_tests PROPERTIES FIXTURES_SETUP champion_fixtures)
    add_executable(opengold_flee_tests tests/flee_tests.cpp)
    target_link_libraries(opengold_flee_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_flee_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_flee_tests COMMAND opengold_flee_tests)
    add_executable(opengold_combat_rollback_tests tests/combat_rollback_tests.cpp
        tests/failing_allocation.cpp)
    target_link_libraries(opengold_combat_rollback_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_combat_rollback_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_combat_rollback_tests COMMAND opengold_combat_rollback_tests)
    add_executable(opengold_quick_tests tests/quick_tests.cpp)
    target_link_libraries(opengold_quick_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_quick_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_quick_tests COMMAND opengold_quick_tests)
    add_executable(opengold_ai_policy_tests tests/ai_policy_tests.cpp)
    target_link_libraries(opengold_ai_policy_tests PRIVATE opengold_core)
    add_test(NAME opengold_ai_policy_tests COMMAND opengold_ai_policy_tests)
    add_executable(opengold_thrown_weapon_tests tests/thrown_weapon_tests.cpp)
    target_link_libraries(opengold_thrown_weapon_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_thrown_weapon_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_thrown_weapon_tests COMMAND opengold_thrown_weapon_tests)
    set_tests_properties(opengold_thrown_weapon_tests PROPERTIES FIXTURES_SETUP thrown_fixtures)
    add_executable(opengold_arcane_recovery_tests tests/arcane_recovery_tests.cpp)
    target_link_libraries(opengold_arcane_recovery_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_arcane_recovery_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_arcane_recovery_tests COMMAND opengold_arcane_recovery_tests)
    add_executable(opengold_shocking_grasp_tests tests/shocking_grasp_tests.cpp)
    target_include_directories(opengold_shocking_grasp_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_shocking_grasp_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_shocking_grasp_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_shocking_grasp_tests COMMAND opengold_shocking_grasp_tests)
    set_tests_properties(opengold_shocking_grasp_tests PROPERTIES FIXTURES_SETUP shocking_fixtures)
    add_executable(opengold_spell_effects_tests tests/spell_effects_tests.cpp)
    target_include_directories(opengold_spell_effects_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_spell_effects_tests PRIVATE opengold_core opengold_rules_srd5 opengold_rules_original)
    add_test(NAME opengold_spell_effects_tests COMMAND opengold_spell_effects_tests)
    add_executable(opengold_spell_table_tests tests/spell_table_tests.cpp)
    target_include_directories(opengold_spell_table_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_spell_table_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_spell_table_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_spell_table_tests COMMAND opengold_spell_table_tests)
    add_executable(opengold_spell_component_tests tests/spell_component_tests.cpp)
    target_include_directories(opengold_spell_component_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_spell_component_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_spell_component_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_spell_component_tests COMMAND opengold_spell_component_tests)
    set_tests_properties(opengold_spell_component_tests PROPERTIES FIXTURES_SETUP component_fixtures)
    add_executable(opengold_training_tests tests/training_tests.cpp)
    target_link_libraries(opengold_training_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_training_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_training_tests COMMAND opengold_training_tests)
    # With original files it also writes the Fighting Style, Rogue and Scholar
    # level-up screen fixtures; it always writes the Alert and Light ones.
    set_tests_properties(opengold_training_tests PROPERTIES
        FIXTURES_SETUP "cunning_fixtures;advancement_ui_fixtures;alert_fixtures;light_fixtures")
    add_test(NAME opengold_hands_fixture COMMAND opengold_training_tests --hands-ui)
    set_tests_properties(opengold_hands_fixture PROPERTIES FIXTURES_SETUP hands_fixtures)
    add_executable(opengold_rest_resource_tests tests/rest_resource_tests.cpp)
    target_link_libraries(opengold_rest_resource_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_rest_resource_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_rest_resource_tests COMMAND opengold_rest_resource_tests)
    add_executable(opengold_adrenaline_tests tests/adrenaline_tests.cpp)
    target_link_libraries(opengold_adrenaline_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_adrenaline_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_adrenaline_tests COMMAND opengold_adrenaline_tests)
    set_tests_properties(opengold_adrenaline_tests PROPERTIES FIXTURES_SETUP adrenaline_fixtures)
    add_executable(opengold_temporary_hp_tests tests/temporary_hp_tests.cpp)
    target_include_directories(opengold_temporary_hp_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_temporary_hp_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_temporary_hp_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_temporary_hp_tests COMMAND opengold_temporary_hp_tests)
    add_executable(opengold_damage_tests tests/damage_tests.cpp)
    target_include_directories(opengold_damage_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_damage_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_damage_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_damage_tests COMMAND opengold_damage_tests)
    add_executable(opengold_recovery_clock_tests tests/recovery_clock_tests.cpp)
    target_include_directories(opengold_recovery_clock_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_recovery_clock_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_recovery_clock_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_recovery_clock_tests COMMAND opengold_recovery_clock_tests)
    add_executable(opengold_campaign_recovery_tests tests/campaign_recovery_tests.cpp)
    target_link_libraries(opengold_campaign_recovery_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_campaign_recovery_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_campaign_recovery_tests COMMAND opengold_campaign_recovery_tests)
    add_executable(opengold_campaign_rest_tests tests/campaign_rest_tests.cpp)
    target_link_libraries(opengold_campaign_rest_tests PRIVATE
        opengold_core opengold_rules_srd5 opengold_rules_original)
    target_compile_definitions(opengold_campaign_rest_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_campaign_rest_tests COMMAND opengold_campaign_rest_tests)
    add_executable(opengold_battlefield_tests tests/battlefield_tests.cpp)
    target_link_libraries(opengold_battlefield_tests PRIVATE opengold_core)
    add_test(NAME opengold_battlefield_tests COMMAND opengold_battlefield_tests)
    # Curse's, Gateway's and Champions' rough dungeon floor, on their real maps
    # and in a fight under the original rules.
    add_executable(opengold_dungeon_rough_floor_tests tests/dungeon_rough_floor_tests.cpp)
    target_link_libraries(opengold_dungeon_rough_floor_tests PRIVATE opengold_rules_original
        opengold_core)
    add_test(NAME opengold_dungeon_rough_floor_tests COMMAND opengold_dungeon_rough_floor_tests)
    add_executable(opengold_encounter_formation_tests tests/encounter_formation_tests.cpp)
    target_link_libraries(opengold_encounter_formation_tests PRIVATE opengold_core)
    add_test(NAME opengold_encounter_formation_tests COMMAND opengold_encounter_formation_tests)
    add_executable(opengold_core_tests
        tests/core_tests.cpp
    )
    target_link_libraries(opengold_core_tests PRIVATE opengold_core)
    add_test(NAME opengold_core_tests COMMAND opengold_core_tests)
    add_executable(opengold_content_tests tests/content_tests.cpp)
    target_link_libraries(opengold_content_tests PRIVATE opengold_rules_srd5)
    target_compile_definitions(opengold_content_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_content_tests COMMAND opengold_content_tests)
    add_executable(opengold_creature_tests tests/creature_tests.cpp)
    target_link_libraries(opengold_creature_tests PRIVATE opengold_core)
    add_test(NAME opengold_creature_tests COMMAND opengold_creature_tests)
    add_executable(opengold_archive_loader_tests tests/archive_loader_tests.cpp)
    target_link_libraries(opengold_archive_loader_tests PRIVATE opengold_core)
    target_include_directories(opengold_archive_loader_tests PRIVATE src/OpenGold.Core/src)
    add_test(NAME opengold_archive_loader_tests COMMAND opengold_archive_loader_tests)
    # Both Buck Rogers titles' wall sets load, drawn with their disk's BACK
    # backdrops, beside a SKYGRND.DAX that is no archive.
    add_executable(opengold_buck_rogers_walls_tests tests/buck_rogers_walls_tests.cpp)
    target_link_libraries(opengold_buck_rogers_walls_tests PRIVATE opengold_core)
    target_include_directories(opengold_buck_rogers_walls_tests PRIVATE src/OpenGold.Core/src)
    add_test(NAME opengold_buck_rogers_walls_tests COMMAND opengold_buck_rogers_walls_tests)
    set_tests_properties(opengold_buck_rogers_walls_tests PROPERTIES
        SKIP_REGULAR_EXPRESSION "files are not here")
    add_executable(opengold_ecl_tests tests/ecl_tests.cpp)
    target_link_libraries(opengold_ecl_tests PRIVATE opengold_core)
    add_test(NAME opengold_ecl_tests COMMAND opengold_ecl_tests)
    add_executable(opengold_mersenne_twister_tests tests/mersenne_twister_tests.cpp)
    target_link_libraries(opengold_mersenne_twister_tests PRIVATE opengold_core)
    target_compile_definitions(opengold_mersenne_twister_tests PRIVATE
        OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_mersenne_twister_tests COMMAND opengold_mersenne_twister_tests)
    add_executable(opengold_wilderness_field_tests tests/wilderness_field_tests.cpp)
    target_link_libraries(opengold_wilderness_field_tests PRIVATE opengold_core)
    add_test(NAME opengold_wilderness_field_tests COMMAND opengold_wilderness_field_tests)
    add_executable(opengold_tour_tests tests/tour_tests.cpp)
    target_link_libraries(opengold_tour_tests PRIVATE opengold_core opengold_rules_original)
    target_compile_definitions(opengold_tour_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_tour_tests COMMAND opengold_tour_tests)
    add_executable(opengold_savage_attacker_tests tests/savage_attacker_tests.cpp)
    target_link_libraries(opengold_savage_attacker_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_savage_attacker_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_savage_attacker_tests COMMAND opengold_savage_attacker_tests)

    add_executable(opengold_spell_access_tests tests/spell_access_tests.cpp)
    target_link_libraries(opengold_spell_access_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_spell_access_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_spell_access_tests COMMAND opengold_spell_access_tests)
    # With original files it also writes the Wizard, Cleric and Blessed Warrior
    # level-up screen fixtures.
    set_tests_properties(opengold_spell_access_tests PROPERTIES
        FIXTURES_SETUP spell_choice_fixtures)

    add_executable(opengold_magic_initiate_tests tests/magic_initiate_tests.cpp)
    target_link_libraries(opengold_magic_initiate_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_magic_initiate_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_magic_initiate_tests COMMAND opengold_magic_initiate_tests)
    add_executable(opengold_training_hall_tests tests/training_hall_tests.cpp)
    target_link_libraries(opengold_training_hall_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_training_hall_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_training_hall_tests COMMAND opengold_training_hall_tests)
    add_executable(opengold_attained_levels_tests tests/attained_levels_tests.cpp)
    target_link_libraries(opengold_attained_levels_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_attained_levels_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_attained_levels_tests COMMAND opengold_attained_levels_tests)
    add_executable(opengold_healing_spell_tests tests/healing_spell_tests.cpp)
    target_link_libraries(opengold_healing_spell_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_healing_spell_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_healing_spell_tests COMMAND opengold_healing_spell_tests)
    add_executable(opengold_level_swap_tests tests/level_swap_tests.cpp)
    target_link_libraries(opengold_level_swap_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_level_swap_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_level_swap_tests COMMAND opengold_level_swap_tests)
    add_executable(opengold_hide_tests tests/hide_tests.cpp)
    target_include_directories(opengold_hide_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_hide_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_hide_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_hide_tests COMMAND opengold_hide_tests)
    add_executable(opengold_species_tests tests/species_tests.cpp)
    target_include_directories(opengold_species_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_link_libraries(opengold_species_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_species_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_species_tests COMMAND opengold_species_tests)

    add_executable(opengold_armor_catalog_tests tests/armor_catalog_tests.cpp)
    target_link_libraries(opengold_armor_catalog_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_include_directories(opengold_armor_catalog_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_compile_definitions(opengold_armor_catalog_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_armor_catalog_tests COMMAND opengold_armor_catalog_tests)

    add_executable(opengold_weapon_catalog_tests tests/weapon_catalog_tests.cpp)
    target_link_libraries(opengold_weapon_catalog_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_include_directories(opengold_weapon_catalog_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_compile_definitions(opengold_weapon_catalog_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_weapon_catalog_tests COMMAND opengold_weapon_catalog_tests)

    add_executable(opengold_enchanted_item_tests tests/enchanted_item_tests.cpp)
    target_link_libraries(opengold_enchanted_item_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_enchanted_item_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_enchanted_item_tests COMMAND opengold_enchanted_item_tests)
    add_executable(opengold_auto_equip_tests tests/auto_equip_tests.cpp)
    target_link_libraries(opengold_auto_equip_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_auto_equip_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_auto_equip_tests COMMAND opengold_auto_equip_tests)
    add_executable(opengold_sell_drop_tests tests/sell_drop_tests.cpp)
    target_link_libraries(opengold_sell_drop_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_sell_drop_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_sell_drop_tests COMMAND opengold_sell_drop_tests)
    add_executable(opengold_shop_sale_tests tests/shop_sale_tests.cpp)
    target_link_libraries(opengold_shop_sale_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_shop_sale_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_shop_sale_tests COMMAND opengold_shop_sale_tests)
    add_executable(opengold_loot_tests tests/loot_tests.cpp)
    target_link_libraries(opengold_loot_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_loot_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_loot_tests COMMAND opengold_loot_tests)
    add_executable(opengold_minimap_landmark_tests tests/minimap_landmark_tests.cpp)
    target_link_libraries(opengold_minimap_landmark_tests PRIVATE opengold_core)
    target_compile_definitions(opengold_minimap_landmark_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_minimap_landmark_tests COMMAND opengold_minimap_landmark_tests)
    add_executable(opengold_multiclass_tests tests/multiclass_tests.cpp)
    target_link_libraries(opengold_multiclass_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_multiclass_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_multiclass_tests COMMAND opengold_multiclass_tests)
    add_executable(opengold_charged_item_tests tests/charged_item_tests.cpp)
    target_link_libraries(opengold_charged_item_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_charged_item_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_charged_item_tests COMMAND opengold_charged_item_tests)
    add_executable(opengold_worn_item_tests tests/worn_item_tests.cpp)
    target_link_libraries(opengold_worn_item_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_worn_item_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_worn_item_tests COMMAND opengold_worn_item_tests)
    add_executable(opengold_scroll_tests tests/scroll_tests.cpp)
    target_link_libraries(opengold_scroll_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_scroll_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_scroll_tests COMMAND opengold_scroll_tests)

    add_executable(opengold_heavy_weapon_tests tests/heavy_weapon_tests.cpp)
    target_link_libraries(opengold_heavy_weapon_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_heavy_weapon_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_heavy_weapon_tests COMMAND opengold_heavy_weapon_tests)

    add_executable(opengold_versatile_tests tests/versatile_tests.cpp)
    target_link_libraries(opengold_versatile_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_versatile_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
    add_test(NAME opengold_versatile_tests COMMAND opengold_versatile_tests)
    add_executable(opengold_rules_tests tests/rules_tests.cpp)
    target_link_libraries(opengold_rules_tests PRIVATE opengold_rules_srd5 opengold_core)
    target_compile_definitions(opengold_rules_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_rules_tests COMMAND opengold_rules_tests)
    add_executable(opengold_character_tests tests/character_tests.cpp)
    target_link_libraries(opengold_character_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_character_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_character_tests COMMAND opengold_character_tests)
    add_executable(opengold_art_tests tests/art_tests.cpp)
    target_link_libraries(opengold_art_tests PRIVATE opengold_core)
    add_test(NAME opengold_art_tests COMMAND opengold_art_tests)
    add_executable(opengold_diagnostic_log_tests tests/diagnostic_log_tests.cpp)
    target_link_libraries(opengold_diagnostic_log_tests PRIVATE opengold_core)
    add_test(NAME opengold_diagnostic_log_tests COMMAND opengold_diagnostic_log_tests)
    add_executable(opengold_shared_helpers_tests tests/shared_helpers_tests.cpp)
    target_link_libraries(opengold_shared_helpers_tests PRIVATE opengold_core)
    target_include_directories(opengold_shared_helpers_tests PRIVATE src/OpenGold.Core/src)
    add_test(NAME opengold_shared_helpers_tests COMMAND opengold_shared_helpers_tests)
    add_executable(opengold_party_tests tests/party_tests.cpp tests/failing_allocation.cpp)
    target_link_libraries(opengold_party_tests PRIVATE opengold_core opengold_rules_srd5)
    target_compile_definitions(opengold_party_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_party_tests COMMAND opengold_party_tests)
    add_executable(opengold_expedition_tests tests/expedition_tests.cpp
        src/OpenGoldBox/game_rules.cpp)
    target_include_directories(opengold_expedition_tests PRIVATE src/OpenGold.Rules.Srd5/src
        src/OpenGoldBox)
    target_link_libraries(opengold_expedition_tests PRIVATE opengold_ai_scenario opengold_rules_srd5
        opengold_rules_original)
    target_compile_definitions(opengold_expedition_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    if(MSVC)
        # The file has more sections than MSVC's default object format holds (C1128).
        target_compile_options(opengold_expedition_tests PRIVATE /bigobj)
    endif()
    if(OPENGOLD_BUILD_GAME)
        # The game's Godot checks of the other maps' events load saves that
        # only the whole route can write, so this run writes them as it goes
        # and the suite plays the route once (tests/expedition_route.cmake).
        add_test(NAME opengold_expedition_tests COMMAND "${CMAKE_COMMAND}"
            "-DEXPEDITION=$<TARGET_FILE:opengold_expedition_tests>"
            "-DFIXTURES=${CMAKE_BINARY_DIR}/area-fixtures"
            "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
            -P "${PROJECT_SOURCE_DIR}/tests/expedition_route.cmake")
        # The route with its saves took 493 s beside the rest of the suite on
        # Windows (#279).
        set_tests_properties(opengold_expedition_tests PROPERTIES
            FIXTURES_SETUP area_event_fixtures TIMEOUT 2700)
    else()
        add_test(NAME opengold_expedition_tests COMMAND opengold_expedition_tests)
    endif()
    add_test(NAME opengold_temple_exit_tests COMMAND opengold_expedition_tests --temple-exit)
    set_tests_properties(opengold_temple_exit_tests PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_test(NAME opengold_encounter_override_tests
        COMMAND opengold_expedition_tests --encounter-overrides)
    # A party made under the original rules fights the Slums' orcs.
    add_test(NAME opengold_original_campaign_tests COMMAND opengold_expedition_tests --original-rules)
    # A fresh Original Rules party earns its way through the actual ending.
    add_test(NAME opengold_original_campaign_route COMMAND opengold_expedition_tests --original-campaign)
    set_tests_properties(opengold_original_campaign_route PROPERTIES TIMEOUT 1800
        LABELS "playability;original;installed-data" SKIP_REGULAR_EXPRESSION "Skipped: ")
    set_tests_properties(opengold_encounter_override_tests PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    add_executable(opengold_save_tests tests/save_tests.cpp)
    target_link_libraries(opengold_save_tests PRIVATE opengold_core opengold_rules_srd5
        opengold_rules_original)
    target_compile_definitions(opengold_save_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    add_test(NAME opengold_save_tests COMMAND opengold_save_tests)
    add_executable(opengold_encounter_budget_tests tests/encounter_budget_tests.cpp)
    target_link_libraries(opengold_encounter_budget_tests PRIVATE opengold_core)
    add_test(NAME opengold_encounter_budget_tests COMMAND opengold_encounter_budget_tests)
    add_executable(opengold_sound_tests tests/sound_tests.cpp)
    target_link_libraries(opengold_sound_tests PRIVATE opengold_core)
    add_test(NAME opengold_sound_tests COMMAND opengold_sound_tests)
    add_executable(opengold_magic_item_tests tests/magic_item_tests.cpp)
    target_link_libraries(opengold_magic_item_tests PRIVATE opengold_core)
    add_test(NAME opengold_magic_item_tests COMMAND opengold_magic_item_tests)
    # Efficacy tests: each spell, magic item, curse and monster or NPC effect is
    # driven through the rules and its mechanical outcome asserted.
    foreach(efficacy IN ITEMS original_spell later_spell original_item original_effect monster_special
            creature_defense script_effect srd_low_spell srd_high_spell srd_item_condition buck_rogers_effect)
        set(efficacy_test opengold_${efficacy}_efficacy_tests)
        add_executable(${efficacy_test} tests/${efficacy}_efficacy_tests.cpp)
        target_include_directories(${efficacy_test} PRIVATE src/OpenGold.Core/src
            src/OpenGold.Rules.Srd5/src src/OpenGold.Rules.Original/src)
        target_link_libraries(${efficacy_test} PRIVATE opengold_core opengold_rules_srd5
            opengold_rules_original)
        target_compile_definitions(${efficacy_test} PRIVATE
            OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
        add_test(NAME ${efficacy_test} COMMAND ${efficacy_test})
        set_tests_properties(${efficacy_test} PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    # Catalog tests: each goes through a whole catalog (the spells, the items, the
    # scripts, the classes' levels) and fails when an entry has no case of its own.
    foreach(catalog IN ITEMS srd_spell srd_item original_spell original_item script
            srd_level_up original_level_up)
        set(catalog_test opengold_${catalog}_catalog_tests)
        add_executable(${catalog_test} tests/${catalog}_catalog_tests.cpp)
        target_include_directories(${catalog_test} PRIVATE src/OpenGold.Core/src
            src/OpenGold.Rules.Srd5/src src/OpenGold.Rules.Original/src)
        target_link_libraries(${catalog_test} PRIVATE opengold_core opengold_rules_srd5
            opengold_rules_original)
        target_compile_definitions(${catalog_test} PRIVATE
            OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${PROJECT_BINARY_DIR}")
        add_test(NAME ${catalog_test} COMMAND ${catalog_test})
        set_tests_properties(${catalog_test} PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    # Every script of a game played, each game (by its GoldBoxGame number) a test
    # of its own; the longest, The Dark Queen of Krynn, in three parts.
    foreach(script_part IN ITEMS 0 1 2 3 4 5 7 8 10 11
            "--campaign 9" "--even 9" "--odd 9")
        string(REGEX REPLACE "[- ]+" "_" script_test "-${script_part}")
        string(PREPEND script_test opengold_script_catalog_plays)
        separate_arguments(script_part)
        add_test(NAME ${script_test} COMMAND opengold_script_catalog_tests ${script_part})
        set_tests_properties(${script_test} PROPERTIES SKIP_REGULAR_EXPRESSION "Skipped: ")
    endforeach()
    add_executable(opengold_sound_player_tests tests/sound_player_tests.cpp)
    target_link_libraries(opengold_sound_player_tests PRIVATE opengold_core)
    add_test(NAME opengold_sound_player_tests COMMAND opengold_sound_player_tests)
    add_executable(opengold_music_render_tests tests/music_render_tests.cpp)
    target_link_libraries(opengold_music_render_tests PRIVATE opengold_core)
    add_test(NAME opengold_music_render_tests COMMAND opengold_music_render_tests)
    add_executable(opengold_original_inventory_tests tests/original_inventory_tests.cpp)
    target_compile_definitions(opengold_original_inventory_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_link_libraries(opengold_original_inventory_tests PRIVATE opengold_core opengold_rules_original)
    add_test(NAME opengold_original_inventory_tests COMMAND opengold_original_inventory_tests)
    # Every game's row of Core's per-game facts.
    add_executable(opengold_original_reward_tests tests/original_reward_tests.cpp)
    target_compile_definitions(opengold_original_reward_tests PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_link_libraries(opengold_original_reward_tests PRIVATE opengold_core opengold_rules_original)
    add_test(NAME opengold_original_reward_tests COMMAND opengold_original_reward_tests)
    add_executable(opengold_game_traits_tests tests/game_traits_tests.cpp)
    target_link_libraries(opengold_game_traits_tests PRIVATE opengold_core)
    add_test(NAME opengold_game_traits_tests COMMAND opengold_game_traits_tests)

    # Replay committed winners in a fresh build. Searches write only to this
    # build's record directory, so builds can run from a read-only checkout.
    get_property(story_tests DIRECTORY PROPERTY TESTS)
    list(FILTER story_tests INCLUDE REGEX
        "^opengold_(curse|secret|darkness|gateway|treasure|champions|death_knights|dark_queen)_")
    foreach(story_test IN LISTS story_tests)
        set_property(TEST ${story_test} APPEND PROPERTY ENVIRONMENT
            "OPENGOLD_FIGHT_RECORD=${PROJECT_BINARY_DIR}/fight-records/${story_test}.fights"
            "OPENGOLD_FIGHT_RECORD_SEED=${PROJECT_SOURCE_DIR}/tests/fight-records/${story_test}.fights")
    endforeach()
    # The record's rules, on a short route: a fresh search, a replay, a stale
    # score, a play that differs, a record from before fingerprints, and
    # diagnostic runs that must leave the record as it was.
    add_test(NAME opengold_fight_record
        COMMAND ${CMAKE_COMMAND} -DTEST_EXE=$<TARGET_FILE:opengold_gold_box_games_tests>
            -DROUTE=--secret-earned-opening
            -DWORK=${PROJECT_BINARY_DIR}/fight-record-check
            -P ${PROJECT_SOURCE_DIR}/tests/fight_record_check.cmake)
    set_tests_properties(opengold_fight_record PROPERTIES TIMEOUT 1800
        SKIP_REGULAR_EXPRESSION "files are not here")
endif()

add_executable(opengold_creatures tools/creatures.cpp)
target_link_libraries(opengold_creatures PRIVATE opengold_core)
target_include_directories(opengold_creatures PRIVATE src/OpenGold.Rules.Srd5/src)
add_executable(opengold_maps tools/maps.cpp)
target_link_libraries(opengold_maps PRIVATE opengold_core)
# The Creature Stats Editor's importer (dev_tools/combat_sprite_catalog/README.md).
add_library(opengold_creature_edits STATIC tools/creature_edits.cpp)
target_link_libraries(opengold_creature_edits PUBLIC opengold_core opengold_rules_srd5)
add_library(opengold_creature_data STATIC tools/creature_data.cpp)
target_link_libraries(opengold_creature_data PUBLIC opengold_creature_edits)
add_executable(opengold_import_edits tools/import_edits.cpp)
target_link_libraries(opengold_import_edits PRIVATE opengold_creature_edits)
target_compile_definitions(opengold_import_edits PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
add_executable(opengold_census tools/census.cpp)
target_link_libraries(opengold_census PRIVATE opengold_core)
add_executable(opengold_scripts tools/scripts.cpp)
target_link_libraries(opengold_scripts PRIVATE opengold_core)
add_executable(opengold_magic_items tools/magic_items.cpp)
target_link_libraries(opengold_magic_items PRIVATE opengold_core)
add_executable(opengold_campaign_sim tools/campaign_sim.cpp)
target_link_libraries(opengold_campaign_sim PRIVATE opengold_core opengold_rules_srd5)
target_compile_definitions(opengold_campaign_sim PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
add_executable(opengold_encounter_balance tools/encounter_balance.cpp)
target_link_libraries(opengold_encounter_balance PRIVATE opengold_core opengold_rules_srd5)
target_compile_definitions(opengold_encounter_balance PRIVATE OPENGOLD_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
# The balance tools stage fights as the game does; a short run keeps them working.
if(OPENGOLD_BUILD_TESTS)
    add_test(NAME opengold_balance_tools_smoke COMMAND "${CMAKE_COMMAND}"
        "-DSIM=$<TARGET_FILE:opengold_campaign_sim>" "-DBALANCE=$<TARGET_FILE:opengold_encounter_balance>"
        "-DWORK=${CMAKE_BINARY_DIR}/balance-tools-smoke"
        "-DGAME_FINDER=$<TARGET_FILE:opengold_census>"
        -P "${PROJECT_SOURCE_DIR}/tests/balance_tools_smoke.cmake")
    # A debug build takes about six minutes; an optimised one under one.
    set_tests_properties(opengold_balance_tools_smoke PROPERTIES TIMEOUT 900
        SKIP_REGULAR_EXPRESSION "Skipped: ")
endif()
# The game's export refuses to replace a copy of the game that is running,
# which would leave that copy unable to open its screens.
if(OPENGOLD_BUILD_TESTS AND NOT WIN32)
    add_executable(opengold_stand_in_game tests/stand_in_game.cpp)
    add_test(NAME opengold_running_game_guard COMMAND "${CMAKE_COMMAND}"
        "-DSTAND_IN=$<TARGET_FILE:opengold_stand_in_game>"
        "-DGUARD=${PROJECT_SOURCE_DIR}/cmake/refuse_running_game.cmake"
        "-DWORK=${CMAKE_BINARY_DIR}/running-game-guard"
        -P "${PROJECT_SOURCE_DIR}/tests/running_game_guard.cmake")
    set_tests_properties(opengold_running_game_guard PROPERTIES
        PASS_REGULAR_EXPRESSION "Running game guard passed")
endif()
# The launchers delete a build folder a renamed or moved checkout left behind,
# which CMake would otherwise refuse to configure.
if(OPENGOLD_BUILD_TESTS)
    add_test(NAME opengold_moved_build_dir COMMAND "${CMAKE_COMMAND}"
        "-DGUARD=${PROJECT_SOURCE_DIR}/cmake/remove_moved_build_dir.cmake"
        "-DWORK=${CMAKE_BINARY_DIR}/moved-build-dir"
        -P "${PROJECT_SOURCE_DIR}/tests/moved_build_dir.cmake")
    set_tests_properties(opengold_moved_build_dir PROPERTIES
        PASS_REGULAR_EXPRESSION "Moved build folder guard passed")
endif()

if(OPENGOLD_BUILD_GODOT OR OPENGOLD_BUILD_GAME)
    # Every static library linked into a shared extension must be PIC on Linux.
    set_target_properties(opengold_core opengold_formats opengold_rules opengold_rules_srd5
        opengold_original_systems opengold_rules_original opengold_creature_edits
        opengold_creature_data PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

if(OPENGOLD_BUILD_GODOT)
    add_subdirectory(demos/src/OpenGold.Godot)
    add_subdirectory(dev_tools/tile_art_viewer/native)
    add_subdirectory(dev_tools/combat_sprite_catalog/native)
endif()

if(OPENGOLD_BUILD_GAME)
    add_subdirectory(src/OpenGoldBox)
endif()

if(OPENGOLD_BUILD_DOS_PROBE)
    add_subdirectory(dev_tools/dos_probe)
endif()

add_subdirectory(dev_tools/ai_lab)

if(OPENGOLD_BUILD_TESTS)
    add_executable(opengold_posture_tests tests/posture_tests.cpp)
    target_link_libraries(opengold_posture_tests PRIVATE opengold_core opengold_rules_srd5)
    target_include_directories(opengold_posture_tests PRIVATE src/OpenGold.Rules.Srd5/src)
    target_compile_definitions(opengold_posture_tests PRIVATE OPENGOLD_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}" OPENGOLD_BINARY_DIR="${CMAKE_BINARY_DIR}")
    add_test(NAME opengold_posture_tests COMMAND opengold_posture_tests)
    set_tests_properties(opengold_posture_tests PROPERTIES FIXTURES_SETUP posture_fixtures)
endif()

if(OPENGOLD_BUILD_TESTS)
    # The playthrough tests play a campaign, or a long part of one, through the
    # native engine alone: the routes, the walks of every map and the earned
    # endings. They depend only on the campaign and rules code and the game
    # data, and take most of a full run's time, so tools/prepush_tests.py
    # leaves them out when a change touches none of that (CLAUDE.md, 5).
    get_property(opengold_tests DIRECTORY PROPERTY TESTS)
    foreach(test IN LISTS opengold_tests)
        if(test MATCHES "_(walk|route)$" OR test MATCHES "_earned_" OR
                test MATCHES "^opengold_curse_(sewers|first_bond|hap|second_bond|third_bond|moander_recovery|fourth_bond)$")
            set_property(TEST ${test} APPEND PROPERTY LABELS playthrough)
        endif()
    endforeach()
endif()

opengold_enable_warnings("${CMAKE_CURRENT_SOURCE_DIR}")

if(OPENGOLD_ENABLE_COVERAGE)
    include(cmake/native_coverage.cmake)
endif()
