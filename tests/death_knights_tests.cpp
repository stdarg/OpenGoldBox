#include "opengold/champions_records.h"
#include "opengold/creature_art.h"
#include "opengold/death_knights_records.h"
#include "opengold/ecl.h"
#include "opengold/ecl_machine.h"
#include "opengold/formats.h"
#include "opengold/game_census.h"
#include "opengold/por_sound.h"
#include "opengold/start_executable.h"
#include "opengold/original_spells.h"
#include "opengold/original.h"
#include "opengold/campaign_session.h"
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/death_knights_import.h"
#include "opengold/winner_bank.h"
#include "opengold/original_content.h"
#include "opengold/music_render.h"
#include "opengold/training_hall.h"
#include "opengold/character_creator.h"
#include "original_creation_support.h"
#include "opengold/creature_catalog.h"
#include "opengold/original_combat.h"
#include "opengold/wall_art.h"
#include "installed_games.h"
#include "temporary_directory.h"
#include "test_support.h"
#include "tour_access.h"
#include "death_knights_rules.h"
#include "death_knights_effects.h"
#include "champions_rules.h"
#include "rules_module.h"
#include "combat_session.h"
#include "camp_magic.h"
#include "line_walk.h"

#include <algorithm>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace
{
using opengold::test::check;
using Bytes = std::vector<std::uint8_t>;
constexpr auto game = opengold::GoldBoxGame::death_knights_of_krynn;

Bytes read(const std::filesystem::path &path)
{
    std::ifstream input(path, std::ios::binary);
    check(static_cast<bool>(input), "Open " + path.string());
    return {std::istreambuf_iterator<char>(input), {}};
}

void independent_fields_and_separate_spells_survive()
{
    check(static_cast<unsigned>(opengold::GoldBoxGame::champions_of_krynn) == 7 &&
              static_cast<unsigned>(game) == 8,
          "Append Death Knights without renumbering released games");
    Bytes raw(216);
    raw[0] = 6;
    const std::string name = "KNIGHT";
    std::copy(name.begin(), name.end(), raw.begin() + 1);
    raw[16] = 18;
    raw[17] = 17;
    raw[34] = 3;
    raw[35] = 4;
    raw[36] = 1;
    raw[40] = 77;
    raw[76] = 6;
    raw[98] = 0x53;
    raw[99] = 0x34;
    raw[100] = 3;
    auto record = opengold::death_knights::decode_creature(raw);
    check(record && record->raw == raw && record->name == name &&
              record->abilities.strength == 18 && record->current_abilities.strength == 17 &&
              record->max_hit_points == 77 && record->experience == 210003 &&
              record->knight_order == 3 && record->deity == 4 && record->robe_order == 1,
          "Read permanent/current statistics, XP and all three independent Krynn fields");
    Bytes spells(220);
    spells[0] = 114;
    spells[187] = 1;
    spells[219] = 4; // Mage's eighth-level slots, beyond the earlier record's five levels.
    check(opengold::death_knights::attach_spells(*record, spells), "Attach the native WIZ record");
    const auto decoded = opengold::death_knights::decode_spells(record->raw_spell_block);
    check(decoded && decoded->slots[3][7] == 4 && decoded->known[113] == 1 &&
              decoded->memorized[0] == 114 && record->raw_spell_block == spells,
          "High-level slots and all known/memorized entries remain intact");
    spells.pop_back();
    check(!opengold::death_knights::attach_spells(*record, spells) &&
              record->raw_spell_block.size() == 220,
          "Malformed spell blocks fail without replacing the earlier data");
    raw.pop_back();
    check(!opengold::death_knights::decode_creature(raw), "Reject truncated character records");
}

void numbered_templates_and_complete_tile_sheets()
{
    Bytes list(34);
    list[0] = 5;
    list[4] = 255;
    list[17] = 28;
    const auto items = opengold::death_knights::decode_item_list(list);
    check(items && items->size() == 2 && items->front().type == 5 &&
              items->front().magic_bonus == -1 && items->back().type == 28,
          "Numbered 17-byte templates become ordinary carried items in source order");
    list.pop_back();
    check(!opengold::death_knights::decode_item_list(list), "Reject a partial numbered template");
    Bytes sheet(17 + 256 * 32);
    sheet[0] = 8;
    sheet[2] = 1;
    sheet[8] = 255;
    sheet[17 + 255 * 32] = 0xA5;
    const auto tiles = opengold::por::decode_wall_tiles(sheet);
    check(tiles && tiles->size() == 256 && tiles->back()[0] == 10 && tiles->back()[1] == 5,
          "FFh represents all 256 physical tiles, including the final tile's pixels");
    auto earlier = sheet;
    earlier.resize(17 + 255 * 32);
    const auto legacy = opengold::por::decode_wall_tiles(earlier);
    check(legacy && legacy->size() == 255, "Earlier literal 255-frame sheets remain supported");
    sheet.pop_back();
    check(!opengold::por::decode_wall_tiles(sheet), "Reject an incomplete physical tile frame");
}

std::shared_ptr<const opengold::por::EclProgram> script(const Bytes &body)
{
    Bytes record{0, 0};
    for (unsigned entry = 0; entry < 5; ++entry)
    {
        record.insert(record.end(), {1, 1, 0x14, 0x80});
    }
    record.insert(record.end(), body.begin(), body.end());
    return std::make_shared<const opengold::por::EclProgram>(
        opengold::por::EclProgram::decode(record, "Death Knights protocol fixture", game));
}

void later_commands_keep_the_earlier_memory_and_host_protocol()
{
    using namespace opengold::por;
    check(!opengold::vga_engine(game) && opengold::later_ecl_commands(game),
          "The command dialect does not select the VGA renderer or memory map");
    for (const std::uint8_t tag : {std::uint8_t{1}, std::uint8_t{3}})
    {
        EclMachine arithmetic(script({0x05, 0, 1, tag, 0x60, 0x4C, tag, 0x60, 0x4C, 0x13}));
        arithmetic.bind_variable(EclAddress{0x4C60}, 0);
        check(arithmetic.start(0) && arithmetic.run().state == EclState::completed &&
                  arithmetic.variable(EclAddress{0x4C60}) == (tag == 1 ? 255 : 65535),
              "Native byte and word writes preserve their respective arithmetic widths");
    }
    for (const std::size_t answer : {0U, 1U})
    {
        // YES NO; IF EQUAL; SAVE 7 to a game cell; top-level RETURN.
        EclMachine vm(script({0x22, 0x16, 0x09, 0x00, 7, 0x01, 0x60, 0x4C, 0x13}));
        vm.bind_variable(EclAddress{0x4C60}, 0);
        check(vm.start(0), "Start the native command fixture");
        const auto asked = vm.run();
        check(asked.request && asked.request->choices == std::vector<std::string>{"YES", "NO"},
              "YES NO uses its native choices without reading operands");
        check(vm.resume(asked.request->id, answer) && vm.run().state == EclState::completed &&
                  vm.variable(EclAddress{0x4C60}) == (answer == 0 ? 7 : 0),
              "Only YES sets equal; an empty return stack ends the event");
    }
    EclMachine prompts(script({0x1D, 0x1F, 0x00, 42, 0x23, 0xFF}));
    check(prompts.start(0), "Start the prompt fixture");
    const auto waiting = prompts.run();
    check(waiting.request && prompts.resume(waiting.request->id, 0), "WAIT KEY waits for Continue");
    const auto journal = prompts.run();
    check(journal.request && journal.request->text.find("42") != std::string::npos &&
              prompts.resume(journal.request->id, 0),
          "JOURNAL ENTRY displays its actual number");
    const auto cleared = prompts.run();
    check(cleared.request && cleared.request->clear && prompts.resume(cleared.request->id) &&
              prompts.run().state == EclState::completed,
          "CLEAR AND EXIT does not execute the following data byte");

    EclMachine host(
        script({0x27, 2, 0x34, 0x12, 2,    0x45, 0x23, 2,    0x56, 0x34, 0, 1, 0, 96, 0x41, 0,
                1,    2, 0x45, 0x23, 0x3C, 0,    2,    0x37, 0,    1,    0, 2, 0, 3,  0x13}));
    for (const auto opcode : {39, 65, 60, 55})
    {
        host.enable_host(static_cast<std::uint8_t>(opcode));
    }
    check(host.start(0), "Start the host-argument fixture");
    const auto treasure = host.run();
    check(treasure.request && treasure.request->arguments.size() == 5 &&
              treasure.request->arguments[0].number() == 0x1234 &&
              treasure.request->arguments[1].number() == 0x2345 &&
              treasure.request->arguments[2].number() == 0x3456 &&
              treasure.request->arguments[4].number() == 96 &&
              host.resume_host(treasure.request->id, {}),
          "Steel/gems/jewelry keep word values and templates remain numbered");
    const auto experience = host.run();
    check(experience.request && experience.request->arguments[1].number() == 0x2345 &&
              host.resume_host(experience.request->id, {}),
          "The host receives a full XP word without the VGA games' scaling");
    const auto store = host.run();
    check(store.request && store.request->arguments[0].number() == 2 &&
              host.resume_host(store.request->id, {}),
          "STORE receives a stock number rather than an old PROTECTION address");
    const auto files = host.run();
    check(files.request && files.request->arguments.size() == 3 &&
              files.request->arguments[0].number() == 1 &&
              files.request->arguments[2].number() == 3 &&
              host.resume_host(files.request->id, {}) && host.run().state == EclState::completed,
          "Opcode 37 remains a three-number LOAD FILES rather than VGA FIND NPC");
}

// DKK.CFG names a second folder of saves, for Champions of Krynn's to import.
void save_folders_are_not_unread_data()
{
    const opengold::test::TemporaryDirectory folder("opengold-death-knights-saves");
    std::filesystem::create_directory(folder.path() / "SAVE");
    std::filesystem::create_directory(folder.path() / "SAVE_CH");

    const auto holds = [](const std::vector<std::string> &names, std::string_view name)
    {
        return std::ranges::find(names, name) != names.end();
    };

    const auto death_knights = opengold::take_census(folder.path(), game);
    const auto champions =
        opengold::take_census(folder.path(), opengold::GoldBoxGame::champions_of_krynn);

    check(death_knights.unread_files.empty() && holds(death_knights.program_files, "SAVE/") &&
              holds(death_knights.program_files, "SAVE_CH/"),
          "Death Knights counts both folders as the player's saves");
    check(holds(champions.program_files, "SAVE/") && holds(champions.unread_files, "SAVE_CH/") &&
              !holds(champions.unread_files, "SAVE/"),
          "The second folder is Death Knights' alone");
}

void installed_records()
{
    const auto folder = opengold::test::installed_game_folder(game);
    if (!std::filesystem::exists(folder / "DKK.CFG"))
    {
        std::cout << "Death Knights installed-data checks skipped: " << folder << '\n';
        return;
    }
    check(opengold::identify_game(folder) == game, "DKK.CFG takes precedence over SOUND.DAX");
    const auto stores =
        opengold::death_knights::decode_stores(opengold::por::unpack_sound_executable(
            read(opengold::format::find_start_executable(folder).value())));
    check(
        stores && stores->size() == 8 && stores->back().size() == 30 && stores->back().back() == 75,
        "All native shop entries come from the installed program, including its complete final list");
    const auto creatures = opengold::por::CreatureCatalog::load(folder, game);
    unsigned books = 0;
    for (const auto &[id, creature] : creatures.all())
    {
        (void)id;
        books += !creature.stored.raw_spell_block.empty();
    }
    check(creatures.all().size() == 64 && books == 14,
          "Every separate native spell block is attached to its encounter creature");
    const auto campaign = opengold::load_campaign(folder, game);
    check(campaign.resources()->item_definitions.size() == 91 &&
              campaign.resources()->stores.size() == 8,
          "The real campaign loads its complete equipment and shop definitions");
    check(campaign.resources()->gateway_wilderness &&
              campaign.resources()->wilderness_art.size() == 38 &&
              campaign.resources()->area_map_marker &&
              campaign.resources()->area_map_marker->width == 8,
          "The wilderness uses Death Knights' own 38 tiles and native eight-pixel cursor");
    check(campaign.resources()->shared_sprites.size() == 4 &&
              campaign.resources()->animations.contains(83) &&
              !campaign.resources()->animations.at(83).empty(),
          "The native shared sprites and seventh picture bank load across all districts");
    check(opengold::title_music_piece(game) == 1U,
          "The native introduction starts MUSIC.DAX piece one");
    auto music = opengold::load_music_bank(folder, game, 1);
    check(!music.songs.empty() && !music.instruments.empty(),
          "Read the actual introduction music and its instrument bank");
    for (auto &track : music.songs.front().tracks)
    {
        std::erase_if(track.events,
                      [](const auto &event)
                      {
                          return event.start_tick > 150;
                      });
        track.length_ticks = 150;
    }
    const auto samples = opengold::render_music(music, 0, 8000);
    check(std::ranges::any_of(samples,
                              [](auto sample)
                              {
                                  return sample != 0;
                              }),
          "The installed native introduction score produces audible samples");

    const auto monsters = opengold::decode_dax_archive(read(folder / "MON1CHA.DAX"));
    check(monsters && monsters.records.size() == 64, "Read all 64 actual creature records");
    for (const auto &raw : monsters.records)
    {
        const auto creature = opengold::death_knights::decode_creature(raw.bytes);
        check(creature && !creature->name.empty() && creature->raw == raw.bytes,
              "Actual creature fields retain their original record");
        if (raw.id == 32 || raw.id == 2 || raw.id == 1)
        {
            const auto stats = opengold::original::combatant_from_record(*creature);
            check(static_cast<bool>(stats.traits & opengold::original::trait::ranger_foe) == (raw.id == 32),
                  "The shipped weretiger is a ranger foe, the blue dragon and skeletal warrior are not");
        }

    }
    const auto spells = opengold::decode_dax_archive(read(folder / "MON1WIZ.DAX"));
    check(spells && spells.records.size() == 14, "Read all 14 actual spell records");
    for (const auto &raw : spells.records)
    {
        check(opengold::death_knights::decode_spells(raw.bytes).has_value(),
              "Every physical WIZ payload decodes");
    }
    const auto image = opengold::por::unpack_sound_executable(
        read(opengold::format::find_start_executable(folder).value()));
    const auto words = opengold::por::decode_item_words(image, game);
    const auto names = opengold::por::decode_spell_names(image, game);
    check(words && words->size() == 126 && names && names->size() == 115 &&
              (*names)[2] == "Barkskin" && (*names)[36].empty() && !(*names)[37].empty(),
          "Read the changed spell numbering through empty slots and all 125 item words");
    check(opengold::por::ecl_opcode(0x22, game).operands == 0 &&
              opengold::por::ecl_opcode(0x21, game).operands == 3 &&
              opengold::por::ecl_opcode(0x0C, game).operands == 4,
          "Native YES NO, LOAD FILES and SETUP MONSTER differ independently");
    check(opengold::take_census(folder, game).complete(),
          "The entire installed census is complete");
}

void native_creation_and_progression_tables()
{
    using namespace opengold::original;
    using A = opengold::rules::Ability;
    check(starting_experience(Profession::knight, game) == 210003 &&
              starting_experience(Profession::cleric_magic_user, game) == 105002 &&
              starting_experience(Profession::cleric_fighter_magic_user, game) == 70001,
          "Native creation uses its exact rounded XP shares");
    const auto elves = professions_for(Race::silvanesti_elf, game);
    const auto dwarves = professions_for(Race::mountain_dwarf, game);
    check(std::ranges::find(elves, Profession::paladin) != elves.end() &&
              std::ranges::find(dwarves, Profession::paladin) != dwarves.end() &&
              death_knights_alignment_allowed(Profession::thief, Alignment::chaotic_neutral) &&
              !death_knights_alignment_allowed(Profession::knight, Alignment::chaotic_neutral),
          "Death Knights adds its own paladin and alignment choices");
    check(ability_limits(Race::qualinesti_elf, Gender::male, game).minimum[A::wisdom] == 6 &&
              ability_limits(Race::qualinesti_elf, Gender::male,
                             opengold::GoldBoxGame::champions_of_krynn)
                      .minimum[A::wisdom] == 3 &&
              class_minimums(Profession::magic_user, game)[A::charisma] == 6,
          "New class and race floors do not change Champions");
    opengold::rules::AbilityArray<int> scores;
    for (const auto ability : opengold::rules::all_abilities)
    {
        scores[ability] = 18;
    }
    check(racial_level_limit(Race::krynn_human, ClassSlot::fighter, scores, game) == 14 &&
              racial_level_limit(Race::krynn_human, ClassSlot::thief, scores, game) == 18 &&
              racial_level_limit(Race::kender, ClassSlot::ranger, scores, game) == 5 &&
              death_knights_experience_for_level(ClassSlot::monk, 8, {0, 0, 1}) == 220000,
          "Racial caps and knight-order XP use Death Knights' tables");
    ClassLevels levels{};
    levels[static_cast<std::size_t>(ClassSlot::cleric)] = 5;
    const auto cleric = death_knights_base_slots(levels, 18, {1, 0, 0});
    check(cleric[0][0] == 5 && cleric[0][1] == 5 && cleric[0][2] == 2,
          "A good cleric gains the native class slots and Wisdom bonuses once");
    levels = {};
    levels[static_cast<std::size_t>(ClassSlot::magic_user)] = 18;
    check(death_knights_base_slots(levels, 18, {0, 1, 0})[3][7] > 0,
          "The mage progression retains eighth-level spells");
    levels = {};
    levels[static_cast<std::size_t>(ClassSlot::ranger)] = 14;
    const auto ranger = death_knights_base_slots(levels, 18, {});
    check(ranger[1][0] > 0 && ranger[3][0] > 0,
          "Ranger progression separates nature spells from its arcane spells");
}

void native_spell_numbers_reuse_existing_mechanics()
{
    using namespace opengold::original;
    const int barkskin_spell = canonical_spell(2, game);
    const int resurrection_spell = canonical_spell(7, game);
    check(spell(barkskin_spell) && spell(barkskin_spell)->caster_class == SpellClass::druid &&
              spell_id(resurrection_spell) == "cleric:resurrection" &&
              native_spell(barkskin_spell, game) == 2 &&
              native_spell(resurrection_spell, game) == 7,
          "Changed native slots select the correct existing mechanics in both directions");
    check(canonical_spell(36, game) == 0 && !spell(canonical_spell(36, game), game),
          "Empty native slots do not become an unrelated earlier spell");
    const auto offered = castable_spells(game);
    for (int raw = 1; raw <= 114; ++raw)
    {
        const int canonical = canonical_spell(raw, game);
        if (canonical > 0)
        {
            // The powers of charged items are no one's to cast.
            const auto *known = spell(canonical, game);
            const bool castable = known && known->caster_class != SpellClass::item;
            check(known && canonical_spell(native_spell(canonical, game), game) == canonical &&
                      (std::ranges::find(offered, canonical) != offered.end()) == castable,
                  "Every nonempty native spell maps to a supported reversible canonical spell");
        }
    }
    check(canonical_spell(101, game) == 501 && spell(501, game)->level == 0 &&
              native_spell(501, game) == 101,
          "Deity gifts retain their independent allowance and native slot numbers");
    const auto *bolt = spell(canonical_spell(51, game), game);
    check(bolt && bolt->range_per_level == 1 &&
              spell(51, opengold::GoldBoxGame::champions_of_krynn)->range_per_level == 1 &&
              canonical_spell(2, opengold::GoldBoxGame::champions_of_krynn) == 2,
          "Native spell metadata and aliases leave Champions unchanged");
}

void native_creation_profiles_and_training_use_the_right_game()
{
    using namespace opengold;
    using namespace original;
    const auto creation = character_rules(Aging::original, game);
    Content content;
    content.game = game;
    const auto module = rules_module(std::move(content));
    check(game_of(creation->identity()) == game,
          "Death Knights has its own persisted rules identity");
    const auto races = creation->choices(rules::CreationField::race);
    check(races.size() == 7, "Death Knights offers exactly its seven Krynn races");
    RandomState random{271};
    unsigned created = 0;
    for (const auto &race : races)
    {
        for (const auto &profession : creation->choices(rules::CreationField::character_class))
        {
            rules::CharacterDraft draft;
            draft.name = "Native hero";
            draft.race = race.id;
            draft.gender = "male";
            if (!creation->allows(draft, rules::CreationField::character_class, profession.id))
            {
                continue;
            }
            draft.character_class = profession.id;
            draft.background =
                (race.id == "mountain_dwarf" || race.id == "hill_dwarf") ? "reorx" : "mishakal";
            if (!creation->allows(draft, rules::CreationField::background, draft.background))
            {
                draft.background.clear();
            }
            draft.alignment = draft.background == "reorx" ? "neutral" : "lawful_good";
            if (!creation->allows(draft, rules::CreationField::alignment, draft.alignment))
            {
                draft.alignment = "neutral_good";
            }
            creation->roll_in_place(draft, random);
            const auto sheet = creation->evaluate(draft, rules::NameRequirement::required);
            const auto &n = *sheet.original;
            check(game_of(sheet.identity) == game && sheet.hit_points > 0 && n.platinum == 500,
                  "Every eligible native class creates a live character with 500 steel");
            check(record_race(static_cast<Race>(n.race), game) < 7 &&
                      race_from_record(record_race(static_cast<Race>(n.race), game), game) ==
                          static_cast<Race>(n.race),
                  "Native race numbers round-trip through the new rules identity");
            check(n.experience == starting_experience(static_cast<Profession>(n.profession), game),
                  "Creation retains exact rounded native XP shares");
            if (profession.id == "knight")
            {
                check(n.knight_order == 1 && n.class_levels[7] == 7 &&
                          sheet.level_classes.front() == "knight",
                      "A new Crown Knight reaches seven and never becomes a monk");
            }
            if (profession.id == "magic_user")
            {
                check(n.class_levels[5] == 8 && n.robe_order == 1 && n.magic_user_slots[3] > 0 &&
                          std::ranges::find(n.known_spells, canonical_spell(10, game)) !=
                              n.known_spells.end() &&
                          std::ranges::find(n.known_spells, canonical_spell(87, game)) !=
                              n.known_spells.end(),
                      "A white mage starts at eight with native initial and trained spells");
            }
            const auto profile = Combatant::decode(module->character_profile(sheet, {}).data);
            check(profile && profile->max_hit_points == sheet.hit_points && !profile->large,
                  "Every native player character fights as a normal one-square creature");
            ++created;
        }
    }
    check(created > 40, "The creation integration checks every supported race/class combination");
    ClassLevels knight{};
    knight[7] = 14;
    check(thac0(knight, game) == 7 && saving_throws(knight, game)[0] == 5,
          "High-level knights use their own attack and save tables");
}

void ega_constitution_saves_follow_the_class_tables()
{
    using namespace opengold;
    using namespace original;
    for (const auto title : {GoldBoxGame::champions_of_krynn, game})
    {
        const std::shared_ptr<const rules::CharacterRules> creation =
            character_rules(Aging::original, title);
        CharacterCreator creator(creation, 604);
        creator.select(rules::CreationField::race, "hill_dwarf");
        creator.select(rules::CreationField::character_class, "fighter");
        creator.name("Saver");
        test::walk_original_creation(creator);
        auto hero = creator.create_character().sheet();
        auto &n = *hero.original;
        auto &con = hero.scores[rules::Ability::constitution];
        check(n.saving_throws == saving_throws(n.class_levels, title),
              "A newly created dwarf records its class's saves, Constitution raising none");
        n.class_levels[0] = 5;
        const auto base = saving_throws(n.class_levels, title);
        CarriedItem girdle;
        girdle.item.effect_codes[2] = 0x86;
        // The originals raise the number to roll by these (RecalcSaves), a
        // slip that makes the save worse; here they help the roll (the
        // owner, 2026-12-20).
        for (const auto race :
             {Race::hill_dwarf, Race::mountain_dwarf, Race::kender, Race::krynn_human})
        {
            n.race = static_cast<int>(race);
            for (const auto [score, short_folk, anyone] :
                 std::array{std::array{3, 0, 0}, std::array{4, 1, 0}, std::array{6, 1, 0},
                            std::array{7, 2, 0}, std::array{10, 2, 0}, std::array{11, 3, 0},
                            std::array{13, 3, 0}, std::array{14, 4, 0}, std::array{16, 4, 0},
                            std::array{17, 4, 0}, std::array{18, 5, 0}, std::array{19, 5, 1},
                            std::array{20, 5, 1}, std::array{21, 0, 2}, std::array{23, 0, 3},
                            std::array{25, 0, 4}})
            {
                con = score;
                if (title == game)
                {
                    recalculate_death_knights_numbers(n, hero.scores);
                }
                else
                {
                    recalculate_champions_numbers(n, hero.scores);
                }
                const auto fighter = character_combatant(hero, {});
                const int bonus = anyone + (race == Race::krynn_human ? 0 : short_folk);
                check(n.saving_throws == base && fighter.saving_throws == base &&
                          detail::saving_throw_modifier(fighter, Save::paralysis_poison_death, 0, 0,
                                                        title) == bonus,
                      "Constitution helps the roll against poison and raises no number");
            }
            if (race != Race::krynn_human)
            {
                continue;
            }
            con = 17;
            for (bool readied : {false, true})
            {
                girdle.item.readied_raw = static_cast<std::uint8_t>(readied);
                const std::array gear{girdle};
                const auto dressed = worn_sheet(hero, gear);
                const auto combat = character_combatant(hero, gear);
                check(dressed.scores[rules::Ability::constitution] == (readied ? 18 : 17) &&
                          dressed.original->saving_throws[0] == base[0] &&
                          detail::saving_throw_modifier(combat, Save::paralysis_poison_death, 0, 0,
                                                        title) == (readied ? 5 : 0),
                      "A readied Girdle of the Dwarves saves against poison as a dwarf does");
            }
        }
    }
}

void robe_moon_changes_saving_throw_boundaries()
{
    using namespace opengold;
    using namespace original;
    for (const auto robe : {0, 1, 2})
    {
        for (int phase = 0; phase < 4; ++phase)
        {
            Combatant mage;
            mage.class_levels[static_cast<std::size_t>(ClassSlot::magic_user)] = 6;
            mage.saving_throws.fill(10);
            mage.effects.push_back({death_knights_effect::casting_moon, 0, 4 * robe + phase, false});
            const int threshold = 10 + (robe && phase == 0 ? 1 : robe && phase == 2 ? -1 : 0);
            check(detail::makes_saving_throw(mage, game, threshold, Save::spell, 0, {}) &&
                      !detail::makes_saving_throw(mage, game, threshold - 1, Save::spell, 0, {}) &&
                      detail::makes_saving_throw(mage, game, 20, Save::spell, -20, {}) &&
                      !detail::makes_saving_throw(mage, game, 1, Save::spell, 20, {}),
                  "Only the mage's robe moon moves a marginal save; natural 1 and 20 stand");
            mage.class_levels[static_cast<std::size_t>(ClassSlot::magic_user)] = 0;
            check(detail::makes_saving_throw(mage, game, 10, Save::spell, 0, {}) &&
                      !detail::makes_saving_throw(mage, game, 9, Save::spell, 0, {}),
                  "The moon does not affect a nonmage's save");
        }
    }
}

void champions_moon_calendar_and_prepared_spells()
{
    using namespace opengold;
    using namespace original;
    constexpr auto title = GoldBoxGame::champions_of_krynn;
    const std::shared_ptr<const rules::CharacterRules> creation =
        character_rules(Aging::original, title);
    Content content;
    content.game = title;
    auto party = std::make_shared<CampaignParty>(rules_module(content), creation);
    const auto &module = party->rule_module();
    const auto id =
        test::add_original_character(*party, creation, {627, "krynn_human", "magic_user", "Mage"});
    auto hero = party->member(id).character.sheet();
    auto &n = *hero.original;
    const auto number = [](std::string_view spell)
    {
        return *spell_number(spell, title);
    };
    n.class_levels[5] = 6;
    n.magic_user_slots = {1, 1};
    n.known_spells = {number("magic_user:magic_missile"), number("magic_user:stinking_cloud"),
                      number("magic_user:fireball")};
    const auto context = rules::SpellChoiceContext::long_rest;
    for (const int robe : {1, 2})
    {
        n.robe_order = robe;
        for (const int phase : {0, 1, 2, 3})
        {
            n.krynn_moon_phases[robe - 1] = phase;
            const int bonus = phase == 1 || phase == 2 ? phase : 0;
            check(module.spell_choice_options(hero, context).prepared_count ==
                      static_cast<unsigned>(2 + bonus),
                  "Each robe receives one shared preparation allowance at its current moon");
            rules::SpellChoices selected;
            selected.prepared =
                std::vector<std::string>{"magic_user:magic_missile", "magic_user:stinking_cloud"};
            if (bonus >= 1)
            {
                selected.prepared->push_back("magic_user:magic_missile#2");
            }
            if (bonus >= 2)
            {
                selected.prepared->push_back("magic_user:stinking_cloud#2");
            }
            module.validate_rest_preparations(hero, selected, context);
            auto overspent = selected;
            overspent.prepared->push_back("magic_user:fireball");
            bool refused = false;
            try
            {
                module.validate_rest_preparations(hero, overspent, context);
            }
            catch (const std::runtime_error &)
            {
                refused = true;
            }
            check(refused, "Bonus slots spent at one level leave fewer at every other level");
            for (int intelligence : {14, 15})
            {
                for (int mage_level : {5, 6})
                {
                    n.class_levels[5] = mage_level;
                    hero.scores[rules::Ability::intelligence] = intelligence;
                    check(camp_caster_level(hero, *spell(12, title)) ==
                              mage_level + (phase == 0                     ? -1
                                            : phase == 2 && mage_level > 5 ? 1
                                                                           : 0),
                          "The same moon determines spell strength at either Intelligence score");
                }
            }
        }
    }
    n.robe_order = 1;
    krynn_calendar(n, 0);
    rules::SpellChoices chosen;
    chosen.prepared = std::vector<std::string>{"magic_user:fireball"};
    module.validate_rest_preparations(hero, chosen, context);
    module.apply_spell_choices(hero, chosen, context, rules::ChoiceCompleteness::complete);
    check(character_combatant(hero).spells == std::vector<int>{number("magic_user:fireball")},
          "A full moon lets the mage use a known spell even above the highest ordinary slot");
    rules::VitalState held{hero.hit_points};
    const auto waning = module.clock_changes(hero, held, 0, 9 * 1440);
    check(waning.size() == 1 && module.advance_character(hero, held, waning.front()) &&
              n.krynn_moon_phases == std::array<int, 3>{3, 2, 3} &&
              n.krynn_moon_counters == std::array<int, 3>{0, 1, 2} &&
              spells_left(hero, held) == std::vector<int>{number("magic_user:fireball")} &&
              hero.prepared_spells.empty(),
          "Waning stops new bonus preparations but keeps the mage's memorized spell");
    auto historical = party->checkpoint();
    historical.time_minutes = 9 * 1440 - 721;
    party->restore(historical);
    check(party->member(id).character.sheet().original->krynn_moon_counters[0] == 8,
          "A campaign from before moon tracking recovers its calendar from the elapsed minutes");
    const auto before = encode_campaign(*party, nullptr, "Champions moons", title);
    auto loaded = decode_campaign(before, *creation, module, "Champions moons", nullptr);
    party->restore(std::move(loaded.party));
    party->advance_time(std::chrono::minutes{1});
    const auto &after = *party->member(id).character.sheet().original;
    check(after.krynn_moon_phases == std::array<int, 3>{3, 2, 3} &&
              after.krynn_moon_counters[0] == 0,
          "A one-minute walk across midnight advances the white moon after loading");
    const auto saved = encode_campaign(*party, nullptr, "Champions moons", title);
    auto restored = decode_campaign(saved, *creation, module, "Champions moons", nullptr);
    party->restore(std::move(restored.party));
    check(encode_campaign(*party, nullptr, "Champions moons", title) == saved,
          "The new moon state survives a second save and reload without duplicate records");
}

void moon_allowances_follow_the_native_calendar()
{
    using namespace opengold;
    using namespace original;
    const auto creation = character_rules(Aging::original, game);
    Content content;
    content.game = game;
    const auto module = rules_module(std::move(content));
    rules::CharacterDraft draft;
    draft.name = "Moon mage";
    draft.race = "krynn_human";
    draft.gender = "male";
    draft.character_class = "magic_user";
    draft.alignment = "lawful_good";
    RandomState random{991};
    creation->roll_in_place(draft, random);
    auto sheet = creation->evaluate(draft, rules::NameRequirement::required);
    auto &n = *sheet.original;
    check(n.krynn_moon_phases == std::array<int, 3>{2, 2, 2} && krynn_moon_allowance(n) == 2,
          "A new game starts at full moons with two shared bonus preparations");
    const auto options = module->spell_choice_options(sheet, rules::SpellChoiceContext::long_rest);
    unsigned base = 0;
    for (const auto count : n.magic_user_slots)
    {
        base += static_cast<unsigned>(count);
    }
    check(options.prepared_count == base + 2,
          "The moon grants two total slots, never two per spell level");
    rules::SpellChoices selected;
    selected.prepared = std::vector<std::string>{};
    for (int copy = 1; copy <= n.magic_user_slots[0] + 2; ++copy)
    {
        selected.prepared->push_back("magic_user:magic_missile" +
                                     (copy > 1 ? "#" + std::to_string(copy) : ""));
    }
    module->apply_spell_choices(sheet, selected, rules::SpellChoiceContext::long_rest,
                                rules::ChoiceCompleteness::complete);
    auto excessive = selected;
    // Spending both extras at level one leaves none at any other level.
    for (int copy = 1; copy <= n.magic_user_slots[2] + 1; ++copy)
    {
        excessive.prepared->push_back("magic_user:fireball" +
                                      (copy > 1 ? "#" + std::to_string(copy) : ""));
    }
    bool refused = false;
    try
    {
        module->apply_spell_choices(sheet, excessive, rules::SpellChoiceContext::long_rest,
                                    rules::ChoiceCompleteness::complete);
    }
    catch (const std::runtime_error &)
    {
        refused = true;
    }
    check(refused && sheet.prepared_spells == *selected.prepared,
          "Cross-level over-allocation is rejected atomically");
    rules::VitalState state;
    state.hit_points = sheet.hit_points;
    check(module->clock_changes(sheet, state, 0, 719).empty(),
          "Noon-based time has not crossed midnight at minute 719");
    const auto midnight = module->clock_changes(sheet, state, 719, 720);
    check(midnight.size() == 1 && module->advance_character(sheet, state, midnight.front()) &&
              n.krynn_calendar_days == 1,
          "The calendar change is an ordinary replayable rules outcome at midnight");
    const auto after = module->clock_changes(sheet, state, 720, 9 * 1440);
    check(after.size() == 1 && module->advance_character(sheet, state, after.front()) &&
              n.krynn_moon_phases == std::array<int, 3>{3, 2, 3} && krynn_moon_allowance(n) == 0 &&
              sheet.prepared_spells.size() == static_cast<std::size_t>(n.magic_user_slots[0]),
          "The 9/2/7-day moon periods advance independently and unavailable extras are forgotten");
    auto replay = creation->evaluate(draft, rules::NameRequirement::required);
    replay.prepared_spells = *selected.prepared;
    check(module->advance_character(replay, state, after.front()) &&
              replay.original->krynn_moon_phases == n.krynn_moon_phases &&
              replay.prepared_spells == sheet.prepared_spells,
          "A combined calendar outcome replays to the same phase and prepared spells");
    krynn_calendar(n, 27);
    check(krynn_moon_allowance(n) == 1, "The waxing white moon allows one shared extra");
    n.class_levels[5] = 0;
    check(krynn_moon_allowance(n) == 0, "A ranger or non-mage gets no robe-moon allowance");
}

void native_monster_effects_and_casting_survive_combat()
{
    using namespace opengold;
    using namespace original;
    check(
        canonical_effect(67, game) == 85 && canonical_effect(68, game) == 86 &&
            canonical_effect(65, game) == 335 && canonical_effect(93, game) == 115,
        "Native drains, electrical immunity and skeletal weapon resistance select their actual mechanics");
    check(canonical_effect(67, GoldBoxGame::champions_of_krynn) != canonical_effect(67, game),
          "A Death Knights drain never becomes Champions' Baaz weapon seizure");
    ClassLevels mage{};
    mage[5] = 8;
    check(krynn_caster_level(mage, SpellClass::magic_user, 1, 0, game) == 7 &&
              krynn_caster_level(mage, SpellClass::magic_user, 1, 1, game) == 8 &&
              krynn_caster_level(mage, SpellClass::magic_user, 1, 2, game) == 9,
          "Low, waxing and full moons change casting level independently from preparation slots");
    mage[5] = 5;
    check(krynn_caster_level(mage, SpellClass::magic_user, 1, 2, game) == 5,
          "A mage below six receives no full-moon casting-level increase");
    const auto moon_duration = [](std::uint64_t days, GoldBoxGame title)
    {
        const auto creation = character_rules(Aging::original, title);
        rules::CharacterDraft draft;
        draft.name = "Caster";
        draft.race = "krynn_human";
        draft.gender = "male";
        draft.character_class = "magic_user";
        draft.alignment = "lawful_good";
        RandomState random{721};
        creation->roll_in_place(draft, random);
        auto sheet = creation->evaluate(draft, rules::NameRequirement::required);
        sheet.original->class_levels[5] = 8;
        krynn_calendar(*sheet.original, days);
        sheet.prepared_spells = {"magic_user:enlarge"};
        Content content;
        content.game = title;
        const auto module = rules_module(std::move(content));
        rules::VitalState own{sheet.hit_points}, target_state{sheet.hit_points};
        auto companion = sheet;
        module->use_camp_action(sheet, own, companion, target_state, "cast:magic_user:enlarge",
                                random);
        const auto affects = conditions_of(companion, target_state);
        const auto enlarged = std::ranges::find(affects, 12, &Effect::code);
        const auto *spell_info = spell(12, title);
        check(enlarged != affects.end() &&
                  enlarged->minutes == spell_info->minutes_fixed +
                                           (days == 0 ? 9 : 7) * spell_info->minutes_per_level,
              "A prepared camp Enlarge also uses the native high or low moon");
        rules::Encounter encounter;
        encounter.battlefield = {8, 8, std::vector<rules::Terrain>(64, rules::Terrain::open)};
        rules::Participant caster;
        caster.id = 1;
        caster.name = sheet.name;
        caster.side = rules::Side::party;
        caster.cell = {1, 1};
        caster.character_profile = module->character_profile(sheet, {}).data;
        Combatant dummy;
        dummy.hit_points = dummy.max_hit_points = 200;
        dummy.movement = 12;
        rules::Participant target;
        target.id = 2;
        target.name = "Observer";
        target.side = rules::Side::opposition;
        target.cell = {6, 6};
        target.character_profile = dummy.encode();
        encounter.participants = {caster, target};
        encounter.time_minutes = days * 1440;
        auto fight = module->create(std::move(encounter), 59);
        bool casting = false;
        unsigned cast_round = 0;
        for (unsigned step = 0; step < 30; ++step)
        {
            const auto snapshot = fight->snapshot();
            const auto actor = std::ranges::find(snapshot.combatants, rules::EntityId{1},
                                                 &rules::CombatantView::id);
            const auto profile = Combatant::decode(actor->persistent.resources);
            if (profile)
            {
                if (const auto effect = std::ranges::find(profile->effects, 12, &Effect::code);
                    effect != profile->effects.end())
                {
                    auto restored = module->restore(fight->save());
                    check(
                        restored->save() == fight->save(),
                        "A live fight preserves the new native moon context without dropping old profile data");
                    return std::pair{effect->minutes, snapshot.round - cast_round};
                }
            }
            const auto commands = fight->legal_commands();
            const auto command =
                std::ranges::find_if(commands,
                                     [&](const auto &c)
                                     {
                                         return snapshot.actor != 1 ? c.verb == "end"
                                                : !casting ? c.verb == "cast" && c.item == 12
                                                           : c.verb == "aim" && c.target == 1;
                                     });
            check(command != commands.end(),
                  "A native prepared Enlarge is available through legal combat controls");
            const auto verb = command->verb;
            if (verb == "aim")
            {
                cast_round = snapshot.round;
            }
            check(fight->submit(*command), "Execute the actual native spell command");
            casting = casting || verb == "cast";
        }
        throw std::runtime_error("Native Enlarge did not resolve");
    };
    for (const auto title : {game, GoldBoxGame::champions_of_krynn})
    {
        const auto full = moon_duration(0, title), low = moon_duration(18, title);
        const auto *enlarge_spell = spell(12, title);
        check(full.first + static_cast<int>(full.second) ==
                      enlarge_spell->minutes_fixed + 9 * enlarge_spell->minutes_per_level &&
                  low.first + static_cast<int>(low.second) ==
                      enlarge_spell->minutes_fixed + 7 * enlarge_spell->minutes_per_level,
              "A real battle Enlarge uses the robe's high or low moon caster level");
    }

    Content content;
    content.game = game;
    const auto module = rules_module(std::move(content));
    Combatant hero;
    hero.thac0 = -20;
    hero.hit_points = hero.max_hit_points = 200;
    hero.movement = 12;
    hero.saving_throws.fill(21);
    hero.attacks[0] = {2, 1, 1, 5};
    Combatant nightmare = hero;
    nightmare.attacks[0] = {2, 1, 1, 0};
    nightmare.effects = {{canonical_effect(106, game), 0, 255, false}};
    rules::Encounter encounter;
    encounter.battlefield = {6, 6, std::vector<rules::Terrain>(36, rules::Terrain::open)};
    rules::Participant pc;
    pc.id = 1;
    pc.side = rules::Side::party;
    pc.cell = {1, 1};
    pc.name = "Hero";
    pc.character_profile = hero.encode();
    rules::Participant foe;
    foe.id = 2;
    foe.side = rules::Side::opposition;
    foe.cell = {2, 1};
    foe.name = "Nightmare";
    foe.character_profile = nightmare.encode();
    encounter.participants = {pc, foe};
    auto fight = module->create(std::move(encounter), 417);
    bool smoked = false, hit = false;
    for (unsigned step = 0; step < 80 && !hit; ++step)
    {
        const auto before = fight->snapshot();
        const auto victim =
            std::ranges::find(before.combatants, rules::EntityId{1}, &rules::CombatantView::id);
        const auto profile = Combatant::decode(victim->persistent.resources);
        smoked =
            smoked || (profile && std::ranges::find(profile->effects, death_knights_effect::smoked,
                                                    &Effect::code) != profile->effects.end());
        const auto hp =
            std::ranges::find(before.combatants, rules::EntityId{2}, &rules::CombatantView::id)
                ->hit_points;
        const auto commands = fight->legal_commands();
        const auto chosen = std::ranges::find_if(commands,
                                                 [&](const auto &c)
                                                 {
                                                     return before.actor == 2 ? c.verb == "quick"
                                                            : smoked
                                                                ? c.verb == "melee" && c.target == 2
                                                                : c.verb == "end";
                                                 });
        check(chosen != commands.end(),
              "Nightmare smoke and the hero's attack use legal combat commands");
        const bool attacking = chosen->verb == "melee";
        check(fight->submit(*chosen), "Execute the smoke encounter");
        const auto after = fight->snapshot();
        const int damage =
            hp - std::ranges::find(after.combatants, rules::EntityId{2}, &rules::CombatantView::id)
                     ->hit_points;
        if (attacking && damage > 0)
        {
            check(
                damage == 4,
                "Nightmare smoke takes two from actual weapon damage, independently of ordinary Blindness");
            hit = true;
        }
    }
    check(smoked && hit,
          "The real nightmare AI applies smoke and its victim fights with the native penalty");
    const auto restored = module->restore(fight->save());
    check(restored->save() == fight->save(),
          "A smoked fight resumes with identical native effects and RNG continuation");
}

void a_saved_fight_advances_the_native_campaign_calendar()
{
    using namespace opengold;
    using namespace original;
    std::shared_ptr<const rules::CharacterRules> creation = character_rules(Aging::original, game);
    Content content;
    content.game = game;
    auto party = std::make_shared<CampaignParty>(rules_module(std::move(content)), creation);
    const auto member = test::add_original_character(
        *party, creation, {92, "krynn_human", "magic_user", "Calendar mage"});
    constexpr std::uint64_t before_midnight = 9 * 1440 - 720 - 1;
    party->advance_time(std::chrono::minutes{before_midnight});
    check(party->member(member).character.sheet().original->krynn_moon_phases[0] == 2,
          "The campaign is one minute before the white moon wanes");
    rules::Encounter encounter;
    encounter.battlefield = {8, 8, std::vector<rules::Terrain>(64, rules::Terrain::open)};
    encounter.participants = party->participants();
    encounter.participants.front().cell = {1, 1};
    encounter.time_minutes = party->state().time_minutes;
    Combatant dummy;
    dummy.hit_points = dummy.max_hit_points = 200;
    dummy.movement = 12;
    rules::Participant observer;
    observer.id = 1000;
    observer.name = "Observer";
    observer.side = rules::Side::opposition;
    observer.cell = {6, 6};
    observer.character_profile = dummy.encode();
    encounter.participants.push_back(observer);
    const auto &module = party->rule_module();
    auto fight = module.create(std::move(encounter), 599);
    party->begin_combat();
    for (unsigned step = 0; step < 30 && fight->snapshot().elapsed_milliseconds == 0; ++step)
    {
        const auto commands = fight->legal_commands();
        const auto end = std::ranges::find(commands, std::string{"end"}, &rules::Command::verb);
        check(end != commands.end() && fight->submit(*end),
              "Both actors wait through a real completed combat round");
    }
    const auto snapshot = fight->snapshot();
    check(snapshot.elapsed_milliseconds >= 60000,
          "Death Knights advances one native minute for a completed round");
    const auto actor = std::ranges::find(snapshot.combatants, member, &rules::CombatantView::id);
    const auto numbers = Combatant::decode(actor->persistent.resources);
    check(numbers &&
              std::ranges::find(numbers->effects, death_knights_effect::casting_moon, &Effect::code)
                      ->strength == 7,
          "A live mage's casting context follows the moon through midnight");
    party->apply_combat(snapshot);
    check(party->state().time_minutes == before_midnight + snapshot.elapsed_milliseconds / 60000 &&
              party->member(member).character.sheet().original->krynn_calendar_days == 9 &&
              party->member(member).character.sheet().original->krynn_moon_phases[0] == 3,
          "Active party members receive the rules calendar outcome exactly once");
    const auto once = party->state().time_minutes;
    party->apply_combat(snapshot);
    check(party->state().time_minutes == once,
          "Reapplying a combat snapshot does not advance time again");
    const auto save = fight->save();
    check(save.find("OGORIGINALCOMBAT 32") != std::string::npos,
          "The native calendar checkpoint records its context explicitly");
    auto restored = module.restore(save);
    check(restored->save() == save, "Native calendar and new effects round-trip byte-for-byte");
    // One written before the squares' costs (28): width, height, starting
    // time, 64 squares, no plants and no heights, then no costs.
    std::size_t at = 0;
    for (int value = 0; value < 71; ++value)
    {
        at = save.find(' ', at) + 1;
    }
    check(save.compare(at, 2, "0 ") == 0, "The fight records no costs");
    // Format 28 also lacks 32's ending: no ally attacked and no member woken.
    check(save.ends_with("0 0 "), "The fight records no ally attacked or woken");
    auto older = save.substr(0, save.size() - 4);
    older.erase(at, 2);
    older.replace(older.find("OGORIGINALCOMBAT 32"), 19, "OGORIGINALCOMBAT 28");
    check(module.restore(older)->save() == save, "A format 28 checkpoint still reads");
    for (unsigned step = 0; step < 8; ++step)
    {
        const auto commands = fight->legal_commands();
        const auto end = std::ranges::find(commands, std::string{"end"}, &rules::Command::verb);
        check(end != commands.end() && fight->submit(*end) && restored->submit(*end) &&
                  restored->save() == fight->save(),
              "Resumed combat preserves subsequent clock, moon and RNG progression");
    }
    party->end_combat();
}

void death_knights_petitions_offer_change_after_native_advice()
{
    using namespace opengold;
    using namespace original;
    const std::shared_ptr<const rules::CharacterRules> creation = character_rules(Aging::original, game);
    Content content;
    content.game = game;
    auto party = std::make_shared<CampaignParty>(rules_module(content), creation);
    const auto id =
        test::add_original_character(*party, creation, {641, "krynn_human", "knight", "Knight"});
    auto before = party->checkpoint();
    before.roster.front().experience = 0;
    party->restore(before);
    const auto &module = party->rule_module();
    const auto mask = std::array<std::string, 1>{"fighter"};
    for (const int order : {1, 2})
    {
        for (const int cause : {0, 1, 2, 3})
        {
            auto hero = party->member(id).character.sheet();
            hero.original->knight_order = order;
            hero.original->class_levels[7] = cause == 0 ? 2 : 6;
            hero.original->experience = cause == 1 ? 0 : 100000;
            for (const auto stat : rules::all_abilities)
            {
                hero.base[stat] = 18;
            }
            if (cause == 2)
            {
                hero.base[rules::Ability::wisdom] = 8;
            }
            const auto grants = module.hall_training_options(hero, mask).options;
            check(grants.size() == 1 &&
                      grants[0].description.find(cause <= 1 ? "too inexperienced" : cause == 2 ? "does not qualify" : "may become") != std::string::npos,
                  "Each native objection is advice and permits Change for Crown and Sword");
            module.train_at_hall(hero, grants[0].id);
            check(hero.original->knight_order == order + 1, "Change applies the next order despite the warning");
        }
    }
    auto excluded = party->member(id).character.sheet();
    check(module.hall_training_options(excluded, {}).options.empty(), "A zero mask offers no petition");
    excluded.original->knight_order = 3;
    check(module.hall_training_options(excluded, mask).options.empty(), "Rose is already the highest order");
    excluded.original->knight_order = 1;
    excluded.original->class_levels[7] = 0;
    check(module.hall_training_options(excluded, mask).options.empty(), "A nonknight has no petition");

    // A nonzero mask admits Petition even in a hall that only trains fighters.
    const auto cell = por::game_address(por::ecl_training_class_mask, game).location;
    std::vector<std::uint8_t> bytes(por::ecl_memory(game).record_header_size);
    for (unsigned entry = 0; entry < 5; ++entry)
    {
        bytes.insert(bytes.end(), {1, 1, 0x14, 0x80});
    }
    bytes.insert(bytes.end(), {9, 0, 4, 1, static_cast<std::uint8_t>(cell), static_cast<std::uint8_t>(cell >> 8), 56, 0, 0, 0});
    auto program = std::make_shared<const por::EclProgram>(por::EclProgram::decode(bytes, "Petition", game));
    auto resources = std::make_shared<por::PhlanResources>();
    resources->opening_script = 1;
    por::RolfTourSession hall({}, program, {}, 0x8014, {}, resources);
    hall.campaign_party(party);
    hall.advance(1);
    const auto choose = [&](std::string_view label)
    {
        const auto state = hall.snapshot();
        const auto row = std::ranges::find(state.choices, label);
        check(row != state.choices.end() && hall.choose(state.continue_ticket, row - state.choices.begin()),
              "The native petition menu offers " + std::string(label));
    };
    const auto original = encode_campaign(*party, nullptr, "petition", game);
    choose("Knight: Petition for the Order of the Sword");
    check(hall.snapshot().dialogue.find("too inexperienced") != std::string::npos, "The hall explains the printed experience requirement");
    choose("Exit");
    check(encode_campaign(*party, nullptr, "petition", game) == original, "Exit changes no HP, level or order");
    choose("Knight: Petition for the Order of the Sword");
    choose("Change");
    const auto &trained = party->member(id).character.sheet();
    check(trained.original->knight_order == 2 && trained.original->class_levels[7] ==
              before.roster.front().character.sheet().original->class_levels[7] - 1 &&
              trained.hit_points < before.roster.front().character.sheet().hit_points, "Change deducts the unaffordable level and its HP");
    const auto saved = encode_campaign(*party, nullptr, "petition", game);
    auto restored = decode_campaign(saved, *creation, module, "petition", nullptr);
    party->restore(std::move(restored.party));
    check(encode_campaign(*party, nullptr, "petition", game) == saved, "A below-threshold order change replays through an ordinary save");
}

void knight_petitions_use_death_knights_high_level_progression()
{
    using namespace opengold;
    using namespace opengold::original;
    Content content;
    content.game = game;
    const auto module = rules_module(content);
    check(original_training_fee(game) == 0 &&
              original_mask_classes(0x10, game) == std::vector<std::string_view>{"knight"} &&
              original_mask_classes(0x40, game) == std::vector<std::string_view>{"paladin"} &&
              original_mask_classes(0x80, game) == std::vector<std::string_view>{"ranger"},
          "Native training masks distinguish knights, paladins and rangers");
    rules::CharacterSheet knight;
    knight.identity = identity(game);
    knight.name = "Senior knight";
    knight.level = 11;
    knight.hit_points = 144;
    knight.level_classes.assign(11, "knight");
    for (const auto ability : rules::all_abilities)
    {
        knight.base[ability] = knight.scores[ability] = 18;
    }
    knight.original = rules::CharacterSheet::Original{};
    auto &numbers = *knight.original;
    numbers.race = static_cast<int>(Race::krynn_human);
    numbers.profession = static_cast<int>(Profession::knight);
    numbers.class_levels[7] = 11;
    numbers.knight_order = 1;
    numbers.rolled_hit_points = 100;
    const auto threshold = death_knights_experience_for_level(ClassSlot::monk, 11, {0, 0, 2});
    check(threshold.has_value(), "Death Knights retains progression above Champions' level cap");
    numbers.experience = *threshold - 1;
    const auto choices =
        module->hall_training_options(knight, std::array<std::string, 1>{"knight"});
    check(choices.options.size() == 1, "An experienced Crown knight can petition for the Sword");
    module->train_at_hall(knight, choices.options.front().id);
    check(
        knight.original->knight_order == 2 && knight.original->class_levels[7] == 10 &&
            knight.original->rolled_hit_points == 98 && knight.hit_points == 142 &&
            knight.level == 10,
        "Above level nine an unaffordable knight promotion loses exactly two HP, without a Constitution loss");
    rules::AbilityArray<int> prime;
    prime[rules::Ability::wisdom] = 15;
    check(experience_share(Profession::cleric, prime, 100, game) == 110 &&
              experience_share(Profession::knight, prime, 100, game) == 100,
          "Death Knights clerics get their Wisdom-fifteen bonus and knights no prime bonus");
}

// Chooses the host menu's choice of that label and plays on.
void choose_labelled(opengold::por::RolfTourSession &session, const std::string &label)
{
    const auto &snapshot = session.snapshot();
    const auto found = std::ranges::find(snapshot.choices, label);
    check(found != snapshot.choices.end(), "The menu offers " + label);
    check(session.choose(snapshot.continue_ticket,
                         static_cast<std::size_t>(found - snapshot.choices.begin())),
          "Choose " + label);
    session.advance(1);
    check(session.snapshot().diagnostic.empty(), "The game goes on after " + label);
}

// Plays on through words and NEW ECLs until the party is free to move.
void settle(opengold::por::RolfTourSession &session)
{
    for (unsigned step = 0; step < 200 && !session.can_leave(); ++step)
    {
        const auto &snapshot = session.snapshot();
        check(snapshot.phase != opengold::por::TourPhase::faulted,
              "The game goes on: " + snapshot.diagnostic);
        if (snapshot.phase == opengold::por::TourPhase::awaiting_continue)
        {
            check(session.choose(snapshot.continue_ticket, 0), "The words go on");
        }
        session.advance(1);
    }
    check(session.can_leave(), "The party is free to move again");
}

// The party, between events, enters Gargath, whose script (36) the keeper's
// NEW ECL returns to, and asks its bank keeper (ECL1:35 8014h).
void visit_gargaths_bank(opengold::por::RolfTourSession &bank)
{
    using namespace opengold;
    bank.advance(1);
    check(bank.can_leave(), "The bank fixture begins between events");
    const auto maps = test::TourAccess::area_scripts(bank);
    const auto gargath = std::ranges::find_if(maps,
                                              [](const auto &entry)
                                              {
                                                  return entry.second == 36;
                                              });
    check(gargath != maps.end(), "A map is Gargath's");
    test::TourAccess::enter(bank, gargath->first, {0, 1, por::MapDirection::east});
    settle(bank);
    test::TourAccess::run_from(bank, 35, 0x8014);
    bank.advance(1);
}

void krynn_scripts_count_undead_loads_before_multiplying_creatures()
{
    using namespace opengold;
    constexpr auto champions = GoldBoxGame::champions_of_krynn;
    Bytes changed(409);
    changed[215] = 6;
    changed[257] = 6;
    changed[251] = 7;
    const auto earlier = opengold::champions::decode_creature(changed);
    check(earlier && earlier->level_at_class_change == 6 &&
              earlier->levels_before_class_change.cleric == 6 && earlier->levels.fighter == 7,
          "Champions decodes the native previous-class threshold and both levels");
    for (const auto title : {champions, game})
    {
        const auto folder = test::installed_game_folder(title);
        if (folder.empty())
        {
            continue;
        }
        const auto world = load_campaign(folder, title);
        auto resources = std::make_shared<por::PhlanResources>(*world.resources());
        auto monster = std::ranges::find_if(resources->encounter_creatures,
                                            [](const auto &entry)
                                            {
                                                return entry.second.stored.undead_level > 0 &&
                                                       entry.second.stored.hostile;
                                            });
        check(monster != resources->encounter_creatures.end(),
              "The installed Krynn bank includes an opposing undead creature");
        const auto record = static_cast<std::uint8_t>(monster->first);
        unsigned icon = 0;
        while (icon < 128 &&
               !por::creature_art(resources->combat_archive, icon, nullptr, false, title))
        {
            ++icon;
        }
        check(icon < 128, "The installed Krynn bank has a battle icon");
        std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, title);
        auto party = std::make_shared<CampaignParty>(
            original::rules_module(load_original_content(folder, title)), creation);
        (void)test::add_original_character(*party, creation,
                                           {94, "krynn_human", "fighter", "Soldier"});
        Bytes fixture{0, 0};
        for (int i = 0; i < 5; ++i)
        {
            fixture.insert(fixture.end(), {1, 1, 0x14, 0x80});
        }
        const auto art = static_cast<std::uint8_t>(icon);
        fixture.insert(fixture.end(), {0x09, 0, 3, 1, 0xff, 0x4c});
        fixture.insert(fixture.end(), {0x0b, 0, record, 0, 3, 0, art, 0x0b, 0, record, 0, 4, 0, art,
                                       0x24, 0, 0x13});
        const auto program = std::make_shared<const por::EclProgram>(
            por::EclProgram::decode(fixture, "Krynn undead loads", title));
        por::RolfTourSession town(por::GeoMap{}, program, {}, 0, {}, resources);
        town.campaign_party(party);
        for (unsigned step = 0; step < 32 && !town.pending_encounter(); ++step)
        {
            town.advance(1);
            check(town.snapshot().diagnostic.empty(),
                  "Load actual Krynn undead: " + town.snapshot().diagnostic);
            if (town.snapshot().phase == por::TourPhase::awaiting_continue)
            {
                check(town.choose(town.snapshot().continue_ticket, 0),
                      "Continue to the staged battle");
            }
        }
        check(
            town.pending_encounter() && town.pending_encounter()->turning_tries == 2 &&
                town.pending_encounter()->turning_penalty == (title == game ? 3 : 0),
            "Two loads of three and four undead grant exactly two attempts, with Death Knights' area byte");
    }
}

// The value a shipped wilderness instruction stores in Death Knights'
// combat decoration byte (4BF3h): ECL1.DAX record 17 clears it at 826Dh and
// sets it on the coast at 8A17h, before its random encounter at 8B0Fh.
unsigned scripted_decoration(const opengold::por::EclProgram &wilderness, std::uint32_t address)
{
    const auto save = wilderness.instruction(address);
    check(opengold::por::ecl_opcode(save.opcode, game).name == "SAVE" &&
              save.operands.size() == 2 && save.operands[0].tag == 0 && save.operands[1].tag == 1 &&
              save.operands[1].value == 0x4BF3,
          "The wilderness controller stores a number in the combat decoration byte");
    return save.operands[0].value;
}

// A Death Knights field's square by row and column: its art frame and its
// place in the board's arrays.
struct FieldSquare
{
    std::uint8_t frame{};
    std::size_t at{};
};

FieldSquare square_of(const opengold::por::DungeonBattlefield &field, int row, int column)
{
    const auto at = static_cast<std::size_t>(row * field.geometry.width + column);
    return {field.tiles.at(at), at};
}

// Death Knights' fields out of doors from its own START.EXE terrains 1 to 69
// with set dice (combatst.pas BuildWildernessArena, #896): open ground of
// terrain 69 (WILDCOM frame 37); with the script's decoration byte clear no
// river and the game's own trees and scattered features; with it set, the
// wide river and its fords with no chance rolled. Each square's walking,
// cost and sight come from the terrain, whatever its art.
void death_knights_fields_grow_from_their_own_terrains()
{
    using namespace opengold;
    const auto folder = test::installed_game_folder(game);
    if (!std::filesystem::exists(folder / "DKK.CFG"))
    {
        std::cout << "Death Knights' files are not here; its fields are not grown.\n";
        return;
    }
    const auto wilderness = por::death_knights_wilderness(
        por::unpack_sound_executable(read(format::find_start_executable(folder).value())));
    check(wilderness && wilderness->combat_tiles.size() == 70 &&
              wilderness->terrain_classes.at(15) == 4,
          "Death Knights' START.EXE holds terrains 1 to 69, and its fights' class is 4");
    const auto &ground = wilderness->combat_tiles.at(69);
    check(ground.cost == 1 && ground.frame == 37 && ground.blocking == 0,
          "Terrain 69 is open ground on WILDCOM frame 37");
    const auto program = por::EclProgram::decode(*decode_dax_record(read(folder / "ECL1.DAX"), 17),
                                                 "Wilderness", game);
    const auto dry = scripted_decoration(program, 0x826D);
    const auto coast = scripted_decoration(program, 0x8A17);
    check(dry == 0 && coast != 0, "The controller clears the byte inland and sets it on the coast");

    const auto grow = [&](unsigned decoration, std::deque<int> set)
    {
        return por::wide_river_wilderness_battlefield(
            wilderness->combat_tiles, wilderness->terrain_classes.at(15), decoration != 0,
            [&](int count, int sides)
            {
                if (set.empty())
                {
                    return sides == 100 || sides == 20 ? sides : count;
                }
                const int value = set.front();
                set.pop_front();
                return value;
            });
    };
    using rules::Terrain;
    // Class 4 gives trees a chance of 2 in 100: a d100 of 1 starts one, a
    // second of 100 makes it two squares tall, a d5 for each square.
    for (const auto &[top, trunk] : {std::pair{1, 5}, std::pair{5, 1}})
    {
        const auto field = grow(dry, {1, 100, top, trunk});
        const auto &board = field.geometry;
        const auto crown = square_of(field, 0, 0), base = square_of(field, 1, 0);
        check(crown.frame == top - 1 && base.frame == trunk + 4,
              "A tree stands on terrains " + std::to_string(31 + top) + " and " +
                  std::to_string(36 + trunk));
        check(board.terrain.at(crown.at) == Terrain::obstacle &&
                  board.move_cost.at(crown.at) == 255 && board.blocking.at(crown.at) == 2,
              "Its top stops a step and sight");
        check(board.terrain.at(base.at) == Terrain::open && board.move_cost.at(base.at) == 1 &&
                  board.blocking.at(base.at) == 0,
              "Its trunk, terrain 37 too, is walkable");
    }

    // With no tree (1200 d100s over 100), the first column's squares take
    // the scatter's set rolls: class 4's chances are 0, 2, 5, 10 and 5.
    std::deque<int> scatter(1200, 100);
    scatter.insert(scatter.end(), {2, 3, 5, 17, 22, 6, 23});
    const auto scattered = grow(dry, scatter);
    const auto &board = scattered.geometry;

    struct Expected
    {
        int row, frame, cost;
        Terrain terrain;
    };

    for (const auto &[row, frame, cost, terrain] :
         {Expected{0, 12, 2, Terrain::open}, Expected{1, 17, 1, Terrain::open},
          Expected{2, 36, 1, Terrain::open}, Expected{3, 35, 255, Terrain::obstacle},
          Expected{4, 37, 1, Terrain::open}})
    {
        const auto square = square_of(scattered, row, 0);
        check(square.frame == frame && board.move_cost.at(square.at) == cost &&
                  board.terrain.at(square.at) == terrain && board.blocking.at(square.at) == 0,
              "Scattered terrains 44, 49, 68 and 67 lie on the ground, then plain ground");
    }
    const auto last = square_of(scattered, 24, 49);
    check(last.frame == 37 && scattered.summoning_ground.at(last.at) &&
              !scattered.summoning_ground.at(square_of(scattered, 0, 0).at),
          "Elsewhere the field is terrain 69, where summoned creatures may stand");
    for (std::size_t n = 0; n < scattered.tiles.size(); ++n)
    {
        check(scattered.tiles[n] < 20 || scattered.tiles[n] > 29, "No river lies inland");
    }

    // On the coast 5d4 of 5 starts the river at column 26. Row 0's d20 of 2
    // misses the ford's chance of 1, so its water flows between the banks;
    // row 1's d20 of 2 meets the chance, now 2, and a ford crosses.
    const auto river = grow(coast, {5, 2, 1, 2, 2, 1, 2});
    const auto &bed = river.geometry;
    const auto row_of = [&](int row, int first)
    {
        std::vector<std::uint8_t> frames;
        for (int column = first; column < first + 6; ++column)
        {
            frames.push_back(square_of(river, row, column).frame);
        }
        return frames;
    };
    check(row_of(0, 26) == std::vector<std::uint8_t>{20, 21, 23, 23, 25, 20},
          "Row 0: a bank, its edge, open water, the far edge and the far bank");
    check(row_of(1, 27) == std::vector<std::uint8_t>{20, 26, 27, 28, 29, 20},
          "Row 1: a ford crosses, one column on");
    for (int column = 26; column < 32; ++column)
    {
        const auto square = square_of(river, 0, column);
        const bool water = column >= 28 && column <= 30;
        check(bed.terrain.at(square.at) == (water ? Terrain::obstacle : Terrain::open) &&
                  bed.move_cost.at(square.at) == (water ? 255 : 1) &&
                  bed.blocking.at(square.at) == 0,
              "The water stops a step, the banks do not, and none of it stops sight");
    }
    for (int column = 28; column < 32; ++column)
    {
        const auto square = square_of(river, 1, column);
        check(bed.terrain.at(square.at) == Terrain::open && bed.move_cost.at(square.at) == 1,
              "The ford can be walked");
    }
    check(original::detail::clear_line(bed, {25, 0}, {32, 0}),
          "A shot crosses the river from bank to bank");
}

// A Krynn fight staged out of doors with the script's decoration byte
// (4BF3h) set to `decoration`, then one opposing creature loaded, as the
// wilderness controller stages its random encounters.
opengold::por::DungeonBattlefield staged_wilderness_field(opengold::GoldBoxGame title,
                                                          std::uint8_t decoration)
{
    using namespace opengold;
    const auto folder = test::installed_game_folder(title);
    const auto world = load_campaign(folder, title);
    auto resources = std::make_shared<por::PhlanResources>(*world.resources());
    const auto monster = std::ranges::find_if(resources->encounter_creatures,
                                              [](const auto &entry)
                                              {
                                                  return entry.second.stored.hostile;
                                              });
    check(monster != resources->encounter_creatures.end(),
          "The installed Krynn bank has an opposing creature");
    unsigned icon = 0;
    while (icon < 128 && !por::creature_art(resources->combat_archive, icon, nullptr, false, title))
    {
        ++icon;
    }
    check(icon < 128, "The installed Krynn bank has a battle icon");
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, title);
    auto party = std::make_shared<CampaignParty>(
        original::rules_module(load_original_content(folder, title)), creation);
    (void)test::add_original_character(*party, creation, {94, "krynn_human", "fighter", "Scout"});
    Bytes fixture{0, 0};
    for (int i = 0; i < 5; ++i)
    {
        fixture.insert(fixture.end(), {1, 1, 0x14, 0x80});
    }
    // Out of doors: the area's 3D-view cell (4BE6h) clear.
    fixture.insert(fixture.end(), {0x09, 0, 0, 1, 0xE6, 0x4B});
    fixture.insert(fixture.end(), {0x09, 0, decoration, 1, 0xF3, 0x4B});
    fixture.insert(fixture.end(), {0x0b, 0, static_cast<std::uint8_t>(monster->first), 0, 1, 0,
                                   static_cast<std::uint8_t>(icon), 0x24, 0, 0x13});
    const auto program = std::make_shared<const por::EclProgram>(
        por::EclProgram::decode(fixture, "Wilderness fight", title));
    por::RolfTourSession wild(por::GeoMap{}, program, {}, 0, {}, resources);
    wild.campaign_party(party);
    for (unsigned step = 0; step < 32 && !wild.pending_encounter(); ++step)
    {
        wild.advance(1);
        check(wild.snapshot().diagnostic.empty(),
              "Stage the wilderness fight: " + wild.snapshot().diagnostic);
        if (wild.snapshot().phase == por::TourPhase::awaiting_continue)
        {
            check(wild.choose(wild.snapshot().continue_ticket, 0), "Continue to the battle");
        }
    }
    check(wild.pending_encounter() && wild.pending_encounter()->outdoors,
          "The staged fight is out of doors");
    return wild.pending_encounter()->field;
}

// The encounter host grows each Krynn game's field with its own builder: Death
// Knights' river only when the script's byte asks for it (#896), and
// Champions' two-square trees with a blocking top over a walkable trunk
// (#895). The dice are the session's own, so these hold whatever they roll.
void krynn_wilderness_fights_use_their_own_builders()
{
    using namespace opengold;
    if (std::filesystem::exists(test::installed_game_folder(game) / "DKK.CFG"))
    {
        const auto inland = staged_wilderness_field(game, 0);
        const auto coast = staged_wilderness_field(game, 1);
        const auto count = [](const por::DungeonBattlefield &field, std::uint8_t frame)
        {
            return std::ranges::count(field.tiles, frame);
        };
        check(count(inland, 37) > 600 && count(inland, 20) == 0 && count(inland, 23) == 0,
              "Inland, Death Knights fights on terrain 69 with no river");
        bool water_is_open_to_sight = count(coast, 23) > 0;
        for (std::size_t n = 0; n < coast.tiles.size(); ++n)
        {
            if (coast.tiles[n] == 23)
            {
                water_is_open_to_sight = water_is_open_to_sight &&
                                         coast.geometry.terrain.at(n) == rules::Terrain::obstacle &&
                                         coast.geometry.blocking.at(n) == 0;
            }
        }
        check(count(coast, 20) > 0 && water_is_open_to_sight,
              "On the coast its river's water stops steps but not sight");
    }
    constexpr auto champions = GoldBoxGame::champions_of_krynn;
    if (test::installed_game_folder(champions).empty())
    {
        return;
    }
    const auto field = staged_wilderness_field(champions, 0);
    const auto &board = field.geometry;
    // Champions' tree frames: tops 0 to 5 (terrains 32 to 37), trunks 6 to 9.
    int trees = 0;
    for (int row = 0; row < board.height; ++row)
    {
        for (int column = 0; column < board.width; ++column)
        {
            const auto at = static_cast<std::size_t>(row * board.width + column);
            if (field.tiles[at] > 5)
            {
                continue;
            }
            ++trees;
            const auto below = at + static_cast<std::size_t>(board.width);
            check(row + 1 < board.height && field.tiles[below] >= 6 && field.tiles[below] <= 9 &&
                      board.terrain[below] == rules::Terrain::open,
                  "Each Champions tree's top stands over a walkable trunk");
        }
    }
    check(trees > 0, "The Champions field has two-square trees");
}

// A Champions save's bank (its 4C33h, lots of 100 steel) comes with its
// characters into Death Knights (bring_into_sequel), and the new game's vault
// starts with that steel, as the original's LoadVault starts it when it loads
// a Champions game.
void a_champions_bank_starts_the_vault()
{
    using namespace opengold;
    constexpr auto champions = GoldBoxGame::champions_of_krynn;
    const auto folder = test::installed_game_folder(game);
    const auto champions_folder = test::installed_game_folder(champions);
    if (folder.empty() || champions_folder.empty())
    {
        std::cout << "The Krynn games' files are not here; no bank is brought.\n";
        return;
    }
    std::shared_ptr<const rules::CharacterRules> champions_creation =
        original::character_rules(original::Aging::original, champions);
    CampaignParty champions_party(
        original::rules_module(load_original_content(champions_folder, champions)),
        champions_creation);
    const auto banker = test::add_original_character(champions_party, champions_creation,
                                                     {94, "krynn_human", "fighter", "Banker"});

    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::Aging::original, game);
    auto party = std::make_shared<CampaignParty>(
        original::rules_module(load_original_content(folder, game)), creation);
    (void)bring_into_sequel(*party, champions_party.member(banker),
                            {.earlier = champions,
                             .sequel_folder = folder,
                             .player_characters = 1,
                             .champions_bank_lots = 7});
    check(party->state().banked_steel == 700, "The Champions bank's 7 lots come as 700 steel");

    const auto native = load_campaign(folder, game);
    auto resources = std::make_shared<por::PhlanResources>(*native.resources());
    por::RolfTourSession bank(por::GeoMap{}, script({0x13}), {}, 0, {}, resources);
    bank.campaign_party(party);
    check(party->state().banked_steel == 0, "The new game's vault has taken the steel");
    visit_gargaths_bank(bank);
    check(std::ranges::find(bank.snapshot().choices, "Take") != bank.snapshot().choices.end() &&
              bank.snapshot().dialogue.find("700 steel") != std::string::npos,
          "The vault starts with the bank's steel: " + bank.snapshot().dialogue);
    const auto steel = party->state().wealth[4];
    choose_labelled(bank, "Take");
    choose_labelled(bank, "Steel");
    check(party->state().wealth[4] == steel + 700, "And the party takes it");
}

// Gargath's bank keeper (ECL1:35 801Dh) opens the vault when 4CF8h holds 1,
// which the original always reads it as (eclmenu.pas, ReadGbvm), so its
// scripts' bank of 100-steel lots never shows. The vault is the original's
// PoolVault (vault.pas): View, Take once it holds something, Pool, Money,
// Items and Exit; steel, gems and jewelry and any
// number of items, kept with the saved game (saveload.pas, vault<letter>.dat).
void gargaths_bank_opens_the_original_vault()
{
    using namespace opengold;
    const auto folder = test::installed_game_folder(game);
    if (folder.empty())
    {
        std::cout << "Death Knights' files are not here; its vault is not visited.\n";
        return;
    }
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::Aging::original, game);
    const auto content = load_original_content(folder, game);
    auto party = std::make_shared<CampaignParty>(original::rules_module(content), creation);
    const auto hero = test::add_original_character(*party, creation,
                                                   {93, "krynn_human", "fighter", "Vault fighter"});
    const auto native = load_campaign(folder, game);
    const por::DieRoller lowest = [](unsigned)
    {
        return 1U;
    };
    party->take_item(hero, test::TourAccess::random_treasure(native, 1, lowest).front());
    // The purse before the session starts: its scripts read the member's coins.
    auto purse = party->state().wealth;
    purse[0] = 7;
    purse[4] = 500;
    purse[5] = 3;
    purse[6] = 2;
    party->set_wealth(purse);
    const auto held = party->member(hero).character.inventory().items().size();
    auto resources = std::make_shared<por::PhlanResources>(*native.resources());
    por::RolfTourSession bank(por::GeoMap{}, script({0x13}), {}, 0, {}, resources);
    bank.campaign_party(party);
    visit_gargaths_bank(bank);
    check(bank.snapshot().choices ==
              std::vector<std::string>{"View", "Pool", "Money", "Items", "Exit"},
          "The keeper opens the empty vault, not the bank of 100-steel lots: " +
              bank.snapshot().dialogue);
    choose_labelled(bank, "Money");
    check(bank.snapshot().choices == std::vector<std::string>{"Steel", "Gems", "Jewelry", "Back"},
          "Money asks which kind of coin to leave");
    choose_labelled(bank, "Steel");
    check(party->state().wealth[4] == 0 && party->state().wealth[0] == 0 &&
              party->state().wealth[5] == 3,
          "The Steel entry deposits all coin denominations and leaves gems in the purse");
    choose_labelled(bank, "Pool");
    check(party->state().wealth[5] == 0 && party->state().wealth[6] == 0,
          "Pool deposits the remaining gems and jewelry");
    choose_labelled(bank, "Items");
    choose_labelled(bank, bank.snapshot().choices.front());
    check(party->member(hero).character.inventory().items().size() + 1 == held,
          "Items leaves the chosen item in the vault");
    check(bank.snapshot().dialogue.find("500 steel, 3 gems, 2 jewelry and 1 items") !=
              std::string::npos,
          "The vault holds what was left: " + bank.snapshot().dialogue);
    choose_labelled(bank, "Exit");
    check(bank.script_variable(por::EclAddress{0x4D00}) == 0, "Leaving clears the vault's cell");
    settle(bank);

    // The saved game keeps the vault.
    const auto assets = campaign_asset_identity(folder);
    const auto bytes = encode_campaign(*party, &bank, assets, game);
    auto saved = decode_campaign(bytes, *creation, party->rule_module(), assets, &bank);
    party->restore(saved.party);
    saved.town->attach_restored_party(party);
    test::TourAccess::run_from(*saved.town, 35, 0x8014);
    saved.town->advance(1);
    for (const std::string kind : {"Steel", "Gems", "Jewelry"})
    {
        choose_labelled(*saved.town, "Take");
        choose_labelled(*saved.town, kind);
    }
    check(party->state().wealth == purse, "Take brings back each kind of coin after a load");
    choose_labelled(*saved.town, "Take");
    choose_labelled(*saved.town, saved.town->snapshot().choices.front());
    choose_labelled(*saved.town, "Vault fighter");
    check(party->member(hero).character.inventory().items().size() == held,
          "And the item, to the member chosen");
    check(std::ranges::find(saved.town->snapshot().choices, "Take") ==
              saved.town->snapshot().choices.end(),
          "The emptied vault offers no Take");
    choose_labelled(*saved.town, "Exit");
    settle(*saved.town);
}

void actual_champions_winners_keep_their_earned_state()
{
    using namespace opengold;
    using namespace opengold::original;
    const auto *source = std::getenv("OPENGOLD_CHAMPIONS_WINNERS");
    if (!source || !*source)
    {
        std::cout << "Actual Champions-winner import skipped: set OPENGOLD_CHAMPIONS_WINNERS.\n";
        return;
    }
    constexpr auto champions = GoldBoxGame::champions_of_krynn;
    const auto champions_folder = opengold::test::installed_game_folder(champions);
    const auto death_knights_folder = opengold::test::installed_game_folder(game);
    const auto source_creation = character_rules(default_aging, champions);
    const auto source_rules = rules_module(load_original_content(champions_folder, champions));
    const auto source_world = load_campaign(champions_folder, champions);
    const auto saved = decode_campaign(read_campaign_file(source), *source_creation, *source_rules,
                                       campaign_asset_identity(champions_folder), &source_world);
    check(saved.game == champions,
          "Read the real Champions winning campaign under its original rules");
    std::shared_ptr<const rules::CharacterRules> creation = character_rules(default_aging, game);
    const auto content = load_original_content(death_knights_folder, game);
    auto party = std::make_shared<CampaignParty>(rules_module(content), creation);
    const auto convert = champions_items_for_death_knights(death_knights_folder);
    std::vector<const PartyMember *> winners;
    for (const auto slot : saved.party.slots)
    {
        const auto member = std::ranges::find(saved.party.roster, slot, &PartyMember::id);
        if (slot && member != saved.party.roster.end() && member->npc_source.empty())
        {
            winners.push_back(&*member);
        }
    }
    check(winners.size() == 6, "All six actual earned Champions PCs are available for import");
    unsigned wounded = 0;
    for (std::size_t index = 0; index < winners.size(); ++index)
    {
        const auto &from = *winners[index];
        const auto id = party->bring_across(
            from, convert,
            champions_money_for_death_knights(saved.party.wealth, index, winners.size()),
            CampaignParty::ConvertedItems::readied_as_they_were);
        const auto &to = party->member(id);
        const auto &before = from.character.sheet();
        const auto &after = to.character.sheet();
        check(
            to.experience == from.experience &&
                after.original->class_levels == before.original->class_levels &&
                after.original->rolled_hit_points == before.original->rolled_hit_points &&
                after.prepared_spells == before.prepared_spells &&
                after.hit_points == before.hit_points &&
                to.vitals.hit_points == from.vitals.hit_points &&
                to.vitals.dead == from.vitals.dead && after.original->platinum == 0,
            "Imported winners keep earned levels, XP, rolled/max/current HP without fresh-character money");
        wounded += to.vitals.hit_points < after.hit_points;
        std::vector<por::ItemRecord> expected;
        for (const auto &item : from.character.inventory().items())
        {
            if (const auto converted = convert(from.item_sources.at(item.id)))
            {
                expected.push_back(converted->stored);
            }
        }
        const auto &items = to.character.inventory().items();
        check(items.size() == expected.size(),
              "The import retains exactly the surviving original items");
        for (std::size_t item = 0; item < items.size(); ++item)
        {
            check(to.item_sources.at(items[item].id).stored.raw == expected[item].raw,
                  "Each retained item's native record survives byte for byte");
        }
        auto aged = before;
        aged.original->age = 3000;
        const auto draft = creation->imported_draft(aged, from.experience);
        check(draft &&
                  creation->evaluate(*draft, rules::NameRequirement::required).original->age == 50,
              "Native human imports cap age at fifty without changing earned state");
    }
    check(wounded > 0,
          "The real winning party includes a wound, so this check detects an import heal");
    check(party->state().wealth == saved.party.wealth,
          "All seven money denominations survive exactly once, including remainder coins");
    const auto assets = campaign_asset_identity(death_knights_folder);
    // The ordinary party-screen save before the opening battle. Campaign
    // exploration saves additionally require finishing that real battle.
    const auto bytes = encode_campaign(*party, nullptr, assets, game);
    auto reloaded = decode_campaign(bytes, *creation, *rules_module(content), assets, nullptr);
    auto restored = std::make_shared<CampaignParty>(rules_module(content), creation);
    restored->restore(std::move(reloaded.party));
    check(!reloaded.town && encode_campaign(*restored, nullptr, assets, game) == bytes,
          "The actual imported winning party roundtrips in an ordinary party-screen save");
    std::cout << "Imported all six actual Champions winners with exact wounds, items and purse.\n";
    const auto before_opening = party->checkpoint();
    for (const bool rest : {false, true})
    {
        party->restore(before_opening);
        auto opening = load_campaign(death_knights_folder, game);
        opening.campaign_party(party);
        bool battle = false;
        for (unsigned screen = 0; screen < 200; ++screen)
        {
            if (party->state().spell_rest)
            {
                const auto choosing = party->state().spell_rest->members;
                for (const auto id : choosing)
                {
                    const auto from =
                        std::ranges::find(before_opening.roster, id, &PartyMember::id);
                    check(from != before_opening.roster.end(),
                          "The resting caster came from the actual import");
                    party->choose_spells(id, {{}, from->character.sheet().prepared_spells});
                }
            }
            opening.advance(1);
            const auto &snapshot = opening.snapshot();
            check(snapshot.phase != por::TourPhase::faulted,
                  "The actual imported party runs the opening: " + snapshot.diagnostic);
            if (snapshot.phase == por::TourPhase::combat)
            {
                battle = true;
                break;
            }
            if (snapshot.phase == por::TourPhase::awaiting_continue)
            {
                const auto answer = std::ranges::find(snapshot.choices, rest ? "YES" : "NO");
                check(
                    opening.choose(snapshot.continue_ticket,
                                   answer == snapshot.choices.end()
                                       ? 0U
                                       : static_cast<unsigned>(answer - snapshot.choices.begin())),
                    "Continue the native introduction and answer its rest question");
            }
        }
        check(battle, "Both rest answers reach the actual opening battle");
        check(party->state().wealth == before_opening.wealth,
              "Native robe and knight-order fields never change the party's coins");
        check(!rest || party->state().time_minutes >= before_opening.time_minutes + 480,
              "Accepting the initial camp passes the normal night's rest and resumes the script");
        if (rest)
        {
            for (const auto id : party->state().slots)
            {
                if (!id)
                {
                    continue;
                }
                const auto &sheet = party->member(id).character.sheet();
                if (!sheet.prepared_spells.empty())
                {
                    check(!party->memorized_spells(id).empty(),
                          "The native opening rest retains the imported casters' preparation");
                }
            }
        }
    }
    // Isolate the native ending branches here; the earned route separately
    // proves the battles. The pre-battle flag alone must never award a win.
    for (const unsigned previous_script : {17u, 98u})
    {
        party->restore(before_opening);
        const auto native = load_campaign(death_knights_folder, game);
        auto resources = std::make_shared<por::PhlanResources>(*native.resources());
        resources->opening_script = previous_script;
        // An empty fixture entry supplies an idle predecessor. The council
        // itself runs the installed ECL48, without fabricated battle results.
        por::RolfTourSession council(por::GeoMap{}, script({0x13}), {}, 0, {}, resources);
        council.campaign_party(party);
        council.advance(1);
        check(council.can_leave(), "The council fixture begins between events");
        test::TourAccess::set_variable(council, por::EclAddress{0x4C68}, 255);
        test::TourAccess::set_variable(council, por::EclAddress{0x4CD0}, 1);
        test::TourAccess::enter(council, 48, {0, 1, por::MapDirection::east});
        bool won = false, closing_words = false;
        for (unsigned screen = 0; screen < 200; ++screen)
        {
            council.advance(1);
            const auto snapshot = council.snapshot();
            check(snapshot.phase != por::TourPhase::faulted,
                  "Run the native council ending: " + snapshot.diagnostic);
            closing_words = closing_words ||
                            snapshot.dialogue.find("THE MEETING BREAKS UP") != std::string::npos;
            if (snapshot.game_won)
            {
                check(closing_words && previous_script == 98,
                      "Victory waits for the actual council's final closing words");
                won = true;
            }
            if (council.can_leave())
            {
                break;
            }
            if (snapshot.phase == por::TourPhase::awaiting_continue)
            {
                check(council.choose(snapshot.continue_ticket, 0), "Continue the council");
            }
        }
        check(won == (previous_script == 98),
              "Only returning from Dargaard through the closing council announces victory");
        check(council.can_leave() && !council.snapshot().game_won,
              "Continue returns the winners to ordinary exploration");
    }
}
} // namespace

void barkskin_native_saving_throws()
{
    using namespace opengold;
    using namespace opengold::original;
    using enum GoldBoxGame;
    for (const auto title : {pools_of_darkness, treasures_of_the_savage_frontier,
                             death_knights_of_krynn, dark_queen_of_krynn, unlimited_adventures})
    {
        Combatant target;
        target.effects.push_back(
            {canonical_effect(title == death_knights_of_krynn ? 48 : 13, title), 10, 5, false});
        const bool ega = title == death_knights_of_krynn;
        check(
            detail::saving_throw_modifier(target, Save::spell, 0, 0, title) == 1 &&
                detail::saving_throw_modifier(target, Save::spell, 0, 0, title, true) ==
                    (ega ? 0 : 1) &&
                detail::saving_throw_modifier(target, Save::petrification_polymorph, 0, 8, title) ==
                    (ega ? 1 : 0),
            "Death Knights checks the current spell row; the other four inspect the magic element bit");
    }
}

int main()
{
    try
    {
        barkskin_native_saving_throws();
        independent_fields_and_separate_spells_survive();
        numbered_templates_and_complete_tile_sheets();
        later_commands_keep_the_earlier_memory_and_host_protocol();
        native_creation_and_progression_tables();
        native_spell_numbers_reuse_existing_mechanics();
        native_creation_profiles_and_training_use_the_right_game();
        ega_constitution_saves_follow_the_class_tables();
        robe_moon_changes_saving_throw_boundaries();
        champions_moon_calendar_and_prepared_spells();
        moon_allowances_follow_the_native_calendar();
        native_monster_effects_and_casting_survive_combat();
        a_saved_fight_advances_the_native_campaign_calendar();
        death_knights_petitions_offer_change_after_native_advice();
        knight_petitions_use_death_knights_high_level_progression();
        actual_champions_winners_keep_their_earned_state();
        gargaths_bank_opens_the_original_vault();
        krynn_scripts_count_undead_loads_before_multiplying_creatures();
        a_champions_bank_starts_the_vault();
        save_folders_are_not_unread_data();
        installed_records();
        death_knights_fields_grow_from_their_own_terrains();
        krynn_wilderness_fights_use_their_own_builders();
        std::cout << "Death Knights record checks passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
