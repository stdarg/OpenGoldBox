// Buck Rogers: Countdown to Doomsday, plan steps B1 and B2 (docs/PROJECT-REFERENCE.md):
// its script commands, its records, what its scripts ask of the engine and
// the rules of its characters (careers, skills, creation, training), first
// on made-up bytes, then on the game's own files when its folder is found
// (installed_games.h, docs/PROJECT-REFERENCE.md). The whole census
// of the real files also runs in tests/game_census.cmake.
#include "opengold/buck_rogers_battlefield.h"
#include "opengold/buck_rogers_combat.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_records.h"
#include "opengold/buck_rogers_rules.h"
#include "opengold/buck_rogers_ship_fight.h"
#include "opengold/campaign_session.h"
#include "opengold/buck_rogers_upkeep.h"
#include "opengold/buck_rogers_scripts.h"
#include "opengold/campaign_encounter.h"
#include "opengold/campaign_save.h"
#include "opengold/rolf_tour.h"
#include "opengold/difficulty.h"
#include "opengold/dice.h"
#include "opengold/ecl.h"
#include "opengold/ecl_machine.h"
#include "opengold/formats.h"
#include "opengold/game_census.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/pool_radiance.h"
#include "opengold/por_sound.h"
#include "opengold/start_executable.h"
#include "installed_games.h"
#include "test_support.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
using opengold::GoldBoxGame;
using opengold::test::check;
using Bytes = std::vector<std::uint8_t>;

constexpr auto countdown = GoldBoxGame::countdown_to_doomsday;

// A script record: two bytes the game skips, five entry jumps to the body at
// 8014h, then the body.
Bytes script_with_body(const Bytes &body)
{
    Bytes record{0, 0};
    for (int entry = 0; entry < 5; ++entry)
    {
        record.insert(record.end(), {0x01, 0x02, 0x14, 0x80}); // GOTO 8014h
    }
    record.insert(record.end(), body.begin(), body.end());
    return record;
}

void the_commands_follow_the_buck_rogers_table()
{
    using opengold::por::ecl_opcode;
    check(ecl_opcode(0x1F, countdown).name == "SHIP COMBAT" &&
              ecl_opcode(0x1F, countdown).operands == 4,
          "1Fh starts a ship combat with four operands");
    check(ecl_opcode(0x22, countdown).name == "SKILL CHECK" &&
              ecl_opcode(0x22, countdown).operands == 3 &&
              ecl_opcode(0x49, countdown).name == "SKILL CHECK WITH DAMAGE" &&
              ecl_opcode(0x49, countdown).operands == 6,
          "The skill checks take three operands, the one with damage six");
    check(ecl_opcode(0x27, countdown).operands == 2 && ecl_opcode(0x27, countdown).variable_list,
          "TREASURE gives credits, then a list of item templates");
    check(ecl_opcode(0x4B, countdown).name == "SHOP" &&
              ecl_opcode(0x4C, countdown).name == "PICTURE MODE",
          "4Bh opens a shop and 4Ch sets the picture mode");
    check(opengold::test::throws(
              []
              {
                  static_cast<void>(ecl_opcode(0x4D, countdown));
              }),
          "The table ends at 4Ch");
    check(ecl_opcode(0x0C, GoldBoxGame::secret_of_the_silver_blades).operands == 3,
          "Secret of the Silver Blades keeps its own SETUP MONSTER");
    const auto memory = opengold::por::ecl_memory(countdown);
    check(memory.origin == 0x8000 && memory.limit == 0xA401,
          "Scripts load at 8000h and may run to A400h");
}

void four_byte_operands_decode()
{
    // SAVE #12345678h [4CE6h] with a four-byte cell; then EXIT.
    const auto record =
        script_with_body({0x09, 0x04, 0x78, 0x56, 0x34, 0x12, 0x05, 0xE6, 0x4C, 0x00});
    const auto program = opengold::por::EclProgram::decode(record, "made", countdown);
    const auto save = program.instruction(0x8014);
    check(save.opcode == 0x09 && save.operands[0].tag == 4 && save.operands[0].value == 0x5678 &&
              save.operands[0].high_word == 0x1234,
          "Tag 4 is a four-byte number");
    check(save.operands[1].tag == 5 && save.operands[1].value == 0x4CE6,
          "Tag 5 names a four-byte cell");
    check(program.instruction(save.next).opcode == 0x00, "The next command follows the operands");
    check(opengold::test::throws(
              [&]
              {
                  static_cast<void>(opengold::por::EclProgram::decode(
                                        record, "made", GoldBoxGame::secret_of_the_silver_blades)
                                        .instruction(0x8014));
              }),
          "The earlier games have no tag 4");
}

void the_empty_commands_never_go_on()
{
    // 3Bh, then a command the walk must never reach.
    const auto record = script_with_body({0x3B, 0x4D});
    const auto program = opengold::por::EclProgram::decode(record, "made", countdown);
    const auto walk = opengold::por::walk_reachable(program);
    check(walk.errors.empty() && walk.instructions.size() == 1 &&
              walk.instructions.back().opcode == 0x3B,
          "3Bh stays where it is: the walk stops on it");
}

void yes_and_no_replace_the_previous_comparison()
{
    using namespace opengold::por;
    const EclAddress result{0x4C60};
    for (const auto game : {countdown, GoldBoxGame::matrix_cubed})
    {
        for (const std::uint8_t previous : std::to_array<std::uint8_t>({0, 1}))
        {
            // COMPARE 0 with previous; YES NO; IF =; SAVE 7 to4C60h; EXIT.
            // Both menu answers must replace either old comparison.
            const auto bytes = script_with_body(
                {0x03, 0, 0, 0, previous, 0x2C, 0x16, 0x09, 0, 7, 1, 0x60, 0x4C, 0});
            for (const std::size_t choice : {0U, 1U})
            {
                EclMachine machine(std::make_shared<const EclProgram>(
                    EclProgram::decode(bytes, "yes-no-comparison", game)));
                machine.bind_variable(result, 0);
                check(machine.start(4), "The Buck Rogers menu test starts");
                const auto asked = machine.run();
                check(asked.state == EclState::waiting && asked.request &&
                          asked.request->choices == std::vector<std::string>{"YES", "NO"},
                      "The actual Buck Rogers opcode asks Yes or No");
                check(machine.resume(asked.request->id, choice), "The player answers the menu");
                check(machine.run().state == EclState::completed,
                      "The authored branch finishes after the answer");
                check(machine.variable(result) == (choice == 0 ? 7 : 0),
                      "Yes sets equal and No sets not equal, replacing the old comparison");
            }
        }
    }
}

Bytes made_creature()
{
    Bytes record(opengold::buck_rogers::Creature::size + 4);
    const std::string name = "HEXADILLO";
    record[0] = static_cast<std::uint8_t>(name.size());
    std::copy(name.begin(), name.end(), record.begin() + 1);
    for (std::uint8_t ability = 0; ability < 7; ++ability)
    {
        record[16 + ability] = static_cast<std::uint8_t>(10 + ability);
    }
    record[39] = 0;  // A monster's race.
    record[40] = 3;  // Warrior.
    record[41] = 6;  // Level.
    record[55] = 59; // Armor Class.
    record[69] = 36; // Hit Points.
    record[77 + 9] = 40;
    record[178] = 0xC2; // 450 experience for defeating it.
    record[179] = 0x01;
    record[212] = 1; // Okay.
    record[227] = 36;
    return record;
}

void creatures_are_read_from_their_layout()
{
    const auto record = made_creature();
    const auto creature = opengold::buck_rogers::decode_creature(record);
    check(creature && creature->name == "HEXADILLO", "A 263-byte entry holds a creature");
    check(creature->abilities[0] == 10 && creature->abilities[6] == 16,
          "Seven abilities follow the name, Tech last");
    check(creature->career == 3 && creature->level == 6 && creature->base_armor_class == 59 &&
              creature->hit_point_maximum == 36 && creature->hit_points == 36,
          "Career, level, Armor Class and Hit Points sit at their places");
    check(creature->skills[9] == 40 && creature->experience_award == 450,
          "Skill 10's level and the experience it is worth");
    check(creature->raw.size() == opengold::buck_rogers::Creature::size,
          "The game reads 259 of the entry's bytes");
    auto wrong = record;
    wrong[40] = 7;
    check(!opengold::buck_rogers::decode_creature(wrong), "There are six careers");
    check(!opengold::buck_rogers::decode_creature(Bytes(300)), "Other sizes are not creatures");
}

void items_ships_and_types_are_read()
{
    Bytes templates(32);
    templates[0] = 7;
    templates[2] = 7;
    templates[3] = 8;
    templates[10] = 10;
    templates[11] = 210;
    templates[16] = opengold::buck_rogers::Item::no_type;
    const auto read = opengold::buck_rogers::decode_item_templates(templates);
    check(read && read->size() == 2 && read->front().type == 7 &&
              read->front().name_parts[2] == 8 && read->front().quantity == 10 &&
              read->front().value == 210,
          "A template is 16 bytes: type, name parts, then quantity and value");
    templates[0] = 129;
    check(!opengold::buck_rogers::decode_item_templates(templates), "ITEMS has 129 rows");

    Bytes items(opengold::buck_rogers::Item::size);
    items[0] = 200; // The name's leftover bytes are never read.
    items[46] = 13;
    const auto carried = opengold::buck_rogers::decode_items(items);
    check(carried && carried->size() == 1 && carried->front().type == 13,
          "An item's template is its last 16 bytes");

    const auto types = opengold::buck_rogers::decode_item_types(Bytes(18, 1));
    check(types && types->size() == 2 && types->back().dice_sides == 1, "ITEMS rows are 9 bytes");

    Bytes ship(opengold::buck_rogers::Ship::size);
    const std::string name = "Adder";
    ship[0] = static_cast<std::uint8_t>(name.size());
    std::copy(name.begin(), name.end(), ship.begin() + 1);
    ship[22 + 8] = 0xC2; // Fuel 450.
    ship[22 + 9] = 0x01;
    ship[57] = 6;
    ship[60] = 0x81;
    const auto decoded = opengold::buck_rogers::decode_ship(ship);
    check(decoded && decoded->name == "Adder" && decoded->system_status[4] == 450 &&
              decoded->type == 6 && decoded->weapons[0].kind == 0x81,
          "A ship holds six systems, its type and eight weapon mounts");
}

// The rules of step B2 (docs/PROJECT-REFERENCE.md, "Rules"). Each test names
// the routine of the original it follows.

namespace br = opengold::buck_rogers;
namespace og = opengold::original;
using og::BuckRogersAbility;
using og::Profession;
using og::Race;
using og::Skill;
using og::SkillRefusal;

int score(const br::Creature &character, BuckRogersAbility ability)
{
    return character.abilities[static_cast<std::size_t>(ability)];
}

// A made character of a career at a level, with these skill levels.
br::Creature made_character(Profession career, int level, Race race = Race::terran)
{
    br::Creature character;
    character.race = static_cast<std::uint8_t>(og::record_race(race, countdown));
    character.career = og::record_career(career);
    character.level = level;
    character.enabled = 1;
    character.status = 1;
    character.abilities = {12, 14, 12, 13, 11, 10, 15};
    return character;
}

void the_menus_pair_races_and_careers()
{
    // chargen.pas CreateCharacterMenu; gdconsts.pas raceCareers.
    const auto races = og::buck_rogers_creation_races();
    check(std::vector<Race>(races.begin(), races.end()) ==
              std::vector<Race>{Race::terran, Race::martian, Race::venusian, Race::mercurian,
                                Race::tinker, Race::desert_runner},
          "Creation offers Terran, Martian, Venusian, Mercurian, Tinker and Desert Runner");
    const auto tinker = og::professions_for(Race::tinker, countdown);
    check(std::vector<Profession>(tinker.begin(), tinker.end()) ==
              std::vector<Profession>{Profession::medic, Profession::engineer},
          "A Tinker may be a Medic or an Engineer");
    const auto runner = og::professions_for(Race::desert_runner, countdown);
    check(std::vector<Profession>(runner.begin(), runner.end()) ==
              std::vector<Profession>{Profession::rocket_jock, Profession::warrior,
                                      Profession::engineer},
          "A Desert Runner may be a Rocketjock, a Warrior or an Engineer");
    for (const auto race : {Race::terran, Race::martian, Race::venusian, Race::mercurian})
    {
        const auto careers = og::professions_for(race, countdown);
        check(careers.size() == 5 && std::ranges::find(careers, Profession::scout) == careers.end(),
              "The human races take five careers, never the Scout");
    }
    check(og::professions_for(Race::lunarian, countdown).empty() &&
              og::professions_for(Race::human, countdown).empty() &&
              og::professions_for(Race::terran, GoldBoxGame::pool_of_radiance).empty(),
          "No other race is offered, and the other games offer no Buck Rogers race");
    check(og::record_race(Race::terran, countdown) == 1 &&
              og::record_race(Race::lowlander, countdown) == 8 &&
              og::race_from_record(6, countdown) == Race::desert_runner &&
              og::race_from_record(0, countdown) == Race::monster,
          "Races keep the record's numbers, 0 the monsters'");
    check(og::record_career(Profession::rocket_jock) == 1 &&
              og::career_from_record(3) == Profession::warrior && !og::career_from_record(0) &&
              !og::career_from_record(7),
          "Careers are numbered 1 to 6, Rocketjock first");
    check(og::record_race(Race::human, GoldBoxGame::pool_of_radiance) == 7 &&
              og::race_from_record(1, GoldBoxGame::curse_of_the_azure_bonds) == Race::dwarf,
          "The other games keep their race numbers");
}

void abilities_are_rolled_and_raised()
{
    // chargen.pas CreateCharacterMenu; gdconsts.pas raceStatAdjust, careerStatMinimum.
    check(og::race_ability_adjustments(Race::tinker) == og::BuckRogersScores{-2, 3, -2, 0, 0, 0, 3},
          "A Tinker is weaker and tougher-handed: -2 Strength, +3 Dexterity, +3 Tech");
    check(og::career_ability_minimums(Profession::engineer) ==
              og::BuckRogersScores{10, 1, 12, 8, 1, 1, 13},
          "An Engineer needs 10 Strength, 12 Constitution, 8 Intelligence and 13 Tech");
    opengold::RandomState random{17};
    for (int roll = 0; roll < 200; ++roll)
    {
        const auto scores =
            og::roll_buck_rogers_abilities(Race::tinker, Profession::engineer, random);
        const auto minimums = og::career_ability_minimums(Profession::engineer);
        const auto adjustments = og::race_ability_adjustments(Race::tinker);
        for (std::size_t ability = 0; ability < 7; ++ability)
        {
            check(scores[ability] >= std::max(1, minimums[ability]) &&
                      scores[ability] <= std::max(18 + adjustments[ability], minimums[ability]),
                  "Each score is the best 3d6 with the race's adjustment, raised to the minimum");
        }
    }
}

void the_tables_run_to_the_level_limit()
{
    // gdconsts.pas experienceNeeded, careerBaseCombat; c_career.pas MAX_LEVEL.
    check(og::buck_rogers_level_limit(countdown) == 8 &&
              og::buck_rogers_starting_level(countdown) == 2,
          "Countdown starts at level 2 and stops at 8");
    check(og::career_experience_for_level(Profession::rocket_jock, 2, countdown) == 1250U &&
              og::career_experience_for_level(Profession::warrior, 9, countdown) == 250000U &&
              og::career_experience_for_level(Profession::medic, 1, countdown) == 0U &&
              !og::career_experience_for_level(Profession::warrior, 10, countdown),
          "Each career has its own table, to level 9");
    check(og::career_base_combat(Profession::warrior, 9, countdown) == 48 &&
              og::career_base_combat(Profession::rocket_jock, 9, countdown) == 44 &&
              og::career_base_combat(Profession::medic, 2, countdown) == 40,
          "Combat value rises from 40 to 44, or 48 for a Warrior");
    check(opengold::test::throws(
              []
              {
                  static_cast<void>(og::career_base_combat(Profession::warrior, 10, countdown));
              }),
          "Countdown's combat values stop at level 9");
}

void hit_points_follow_the_career()
{
    // chargen.pas AddLevelHitPoints; gdconsts.pas constitutionLevelBonus.
    check(og::constitution_level_bonus(14) == 0 && og::constitution_level_bonus(18) == 4 &&
              og::constitution_level_bonus(3) == -2,
          "Constitution adds from 15 and takes away below 7");
    opengold::RandomState random{5};
    for (int roll = 0; roll < 300; ++roll)
    {
        const int warrior =
            og::roll_level_hit_points(Profession::warrior, 3, 18, countdown, random);
        const int medic = og::roll_level_hit_points(Profession::medic, 3, 18, countdown, random);
        const int engineer =
            og::roll_level_hit_points(Profession::engineer, 3, 3, countdown, random);
        check(warrior >= 5 && warrior <= 14, "A Warrior rolls a d10 with the whole bonus");
        check(medic >= 3 && medic <= 8, "Others roll a d6 with at most 2");
        check(engineer >= 1 && engineer <= 6, "An Engineer's d8 less 2, at least 1");
    }
    check(og::roll_level_hit_points(Profession::warrior, 9, 10, countdown, random) == 3 &&
              og::roll_level_hit_points(Profession::rogue, 9, 10, countdown, random) == 2,
          "From level 9 the gain is fixed: 3 for a Warrior, 2 for the rest");
}

void saving_throws_follow_race_and_level()
{
    // chargen.pas InitializeSaves, TrainingMenu; gdconsts.pas baseSavingThrows, raceSaveAdjust.
    check(og::starting_saving_throws(Race::terran) ==
              std::array<int, 8>{14, 14, 14, 13, 13, 16, 13, 13},
          "A Terran's first save is one better than the base");
    check(og::starting_saving_throws(Race::mercurian) ==
              std::array<int, 8>{14, 14, 14, 13, 10, 15, 9, 16},
          "Each race adjusts the eight saves");
    check(og::buck_rogers_saving_throws(Race::terran, 6) ==
              std::array<int, 8>{12, 12, 12, 11, 11, 14, 11, 11},
          "Every third level improves each save by one");
    check(og::buck_rogers_movement(Race::tinker) == 9 &&
              og::buck_rogers_movement(Race::desert_runner) == 15 &&
              og::buck_rogers_movement(Race::venusian) == 12,
          "Tinkers move 9, Desert Runners 15, the rest 12");
}

void creation_makes_every_pair()
{
    // chargen.pas CreateCharacterMenu, TrainingMenu (free training), HpMinimum, HpMaximum.
    opengold::RandomState random{2026};
    for (const auto race : og::buck_rogers_creation_races())
    {
        for (const auto career : og::professions_for(race, countdown))
        {
            for (const auto gender : {og::Gender::male, og::Gender::female})
            {
                const auto made =
                    og::new_buck_rogers_character(race, gender, career, countdown, random);
                check(made.level == 2 &&
                          made.experience ==
                              og::career_experience_for_level(career, 2, countdown) &&
                          made.credits == 1000 && made.age >= 19 && made.age <= 24 &&
                          made.base_armor_class == 50 && made.armor_class[0] == 50 &&
                          made.status == 1 && made.enabled == 1,
                      "A new character is level 2 with its career's experience, 1,000 credits, "
                      "age 1d6 + 18 and Armor Class 50");
                check(made.base_combat == og::career_base_combat(career, 2, countdown) &&
                          made.base_movement == og::buck_rogers_movement(race),
                      "It has its career's combat value and its race's movement");
                check(made.hit_points == made.hit_point_maximum &&
                          made.hit_point_maximum >= og::buck_rogers_hit_point_minimum(made) &&
                          made.hit_point_maximum <= og::buck_rogers_hit_point_maximum(made) &&
                          made.hit_point_maximum >= 2,
                      "Two levels of Hit Points, within what Modify allows");
                std::array<int, 8> saves{};
                std::copy(made.saves.begin(), made.saves.end(), saves.begin());
                check(saves == og::starting_saving_throws(race), "Levels 1 and 2 leave the saves");
                const bool warrior = career == Profession::warrior;
                const bool runner = race == Race::desert_runner;
                check(made.unarmed_dice_count[0] == 1 &&
                          made.unarmed_dice_sides[0] == (warrior || runner ? 3 : 2) &&
                          made.unarmed_damage_bonus[0] == (runner ? 1 : 0) &&
                          made.unarmed_attacks_doubled == (warrior ? 4 : 2),
                      "A Warrior punches twice for 1d3, a Desert Runner's claws add a point");
                check(score(made, BuckRogersAbility::tech) >= 1 &&
                          score(made, BuckRogersAbility::tech) >=
                              og::career_ability_minimums(career)[6],
                      "The seventh ability, Tech, is rolled too");
                check(og::buck_rogers_modifiable(made, countdown), "Modify takes a new character");
                const auto round_trip = br::decode_creature(br::encode_creature(made));
                check(round_trip && br::encode_creature(*round_trip) == br::encode_creature(made) &&
                          round_trip->career == og::record_career(career),
                      "A new character saves as a 259-byte record and reads back");
            }
        }
    }
    check(opengold::test::throws<std::invalid_argument>(
              [&]
              {
                  static_cast<void>(og::new_buck_rogers_character(
                      Race::tinker, og::Gender::male, Profession::warrior, countdown, random));
              }),
          "Creation refuses a pair the menus do not offer");
}

void training_raises_a_level()
{
    // chargen.pas TrainingMenu, AddLevelHitPoints.
    opengold::RandomState random{9};
    auto character = og::new_buck_rogers_character(Race::terran, og::Gender::female,
                                                   Profession::rogue, countdown, random);
    check(og::training_refusal(character, countdown) == og::TrainingRefusal::not_enough_experience,
          "A new character lacks the experience to train");
    character.experience = 9000;
    const auto before = character;
    og::train_buck_rogers_character(character, countdown, random);
    check(character.level == 3 && character.experience == 4999 &&
              character.hit_point_maximum > before.hit_point_maximum &&
              character.saves[0] == before.saves[0] - 1,
          "Training gives one level, cuts the experience to one short of the next and, at level "
          "3, improves the saves");
    character.status = 5;
    check(og::training_refusal(character, countdown) == og::TrainingRefusal::not_conscious,
          "Only the conscious train");
    character.status = 1;
    character.level = 8;
    character.experience = 500000;
    check(og::training_refusal(character, countdown) == og::TrainingRefusal::at_level_limit,
          "Level 8 is Countdown's last");
    check(og::specializes_at(Profession::warrior, 4) &&
              !og::specializes_at(Profession::warrior, 3) &&
              !og::specializes_at(Profession::rogue, 4) &&
              og::creation_specializations(Profession::warrior, countdown) == 1 &&
              og::creation_specializations(Profession::medic, countdown) == 0,
          "A Warrior specializes once at creation and at every even level");
}

void training_leaves_specialization_and_skills_to_choose()
{
    // chargen.pas TrainingMenu: a Warrior specializes at an even level, then
    // the skill screen gives 40 career and 20 general points, at most 15 a
    // skill and one new general skill.
    opengold::RandomState random{11};
    auto character = og::new_buck_rogers_character(Race::terran, og::Gender::male,
                                                   Profession::warrior, countdown, random);
    constexpr std::uint8_t creation_type = 7;
    check(og::specialize(character, creation_type), "The new Warrior specializes");
    character.experience = 500000;
    og::train_buck_rogers_character(character, countdown, random);
    og::BuckRogersTrainingChoices odd(character, countdown);
    check(odd.character().level == 3 && odd.specializations_owed() == 0 && odd.complete() &&
              odd.spending().career_points() == 40 && odd.spending().general_points() == 20 &&
              odd.spending().max_per_skill() == 15,
          "An odd level owes no specialization and gives the training's points");
    const auto career_skill = og::career_skills(Profession::warrior).front();
    const int before = og::level_of(character.skills, career_skill);
    for (int point = 0; point < 15; ++point)
    {
        check(odd.add_skill(career_skill) == SkillRefusal::none, "A career point is spent");
    }
    check(odd.add_skill(career_skill) == SkillRefusal::at_level_maximum &&
              og::level_of(odd.character().skills, career_skill) == before + 15 &&
              odd.spending().career_points() == 25,
          "At most 15 in one skill, and the character shows them");
    while (odd.subtract_skill(career_skill))
    {
    }
    check(og::level_of(odd.character().skills, career_skill) == before &&
              odd.spending().career_points() == 40,
          "Points come back down to where the training found the skill");
    std::vector<Skill> learnable;
    for (const auto skill : og::general_skills(Profession::warrior))
    {
        if (og::level_of(character.skills, skill) == 0 &&
            og::meets_skill_prerequisite(character.skills, Profession::warrior, skill))
        {
            learnable.push_back(skill);
        }
    }
    check(learnable.size() >= 2 && odd.add_skill(learnable[0]) == SkillRefusal::none &&
              odd.add_skill(learnable[1]) == SkillRefusal::no_new_skills,
          "One new general skill a level");

    character = odd.character();
    character.experience = 500000;
    og::train_buck_rogers_character(character, countdown, random);
    og::BuckRogersTrainingChoices even(character, countdown);
    check(even.character().level == 4 && even.specializations_owed() == 1 && !even.complete(),
          "An even level owes a Warrior's specialization");
    check(!even.unspecialize(creation_type), "An earlier specialization cannot be taken back");
    check(even.specialize(creation_type) && even.complete() &&
              og::specialization_level(even.character(), creation_type) == 2 &&
              !even.specialize(creation_type),
          "The one owed is chosen, and no more");
    check(even.unspecialize(creation_type) && !even.complete() &&
              og::specialization_level(even.character(), creation_type) == 1,
          "This training's choice can be taken back");
}

void skills_have_groups_and_prerequisites()
{
    // gdconsts.pas skillDefinitions, careerSkills; charhlp.pas MeetsSkillPrerequisite;
    // skills.pas StartingSkillLevel.
    check(og::skill_definition(Skill::repair_electrical).name == "Repair Electrical" &&
              og::skill_definition(Skill::planetary_survival).group == og::SkillGroup::wisdom &&
              og::skill_definition(Skill::pilot_rocket).group == og::SkillGroup::dexterity &&
              !og::skill_definition(Skill::hypnosis).offered &&
              og::skill_numbered(84) == Skill::planetary_survival,
          "84 skills in their groups, some never offered");
    const auto offered =
        std::ranges::count_if(std::views::iota(1U, 85U),
                              [](unsigned number)
                              {
                                  return og::skill_definition(og::skill_numbered(number)).offered;
                              });
    check(offered == 54, "54 skills are offered");
    const auto engineer = og::career_skills(Profession::engineer);
    check(engineer.size() == 8 && engineer[0] == Skill::notice && engineer[6] == Skill::jury_rig,
          "Each career has eight career skills");
    const auto general = og::general_skills(Profession::warrior);
    check(std::ranges::find(general, Skill::treat_light_wounds) == general.end() &&
              std::ranges::find(general, Skill::leadership) == general.end() &&
              std::ranges::find(general, Skill::programming) != general.end(),
          "The general lists leave out career, medical and unoffered skills");
    og::SkillLevels levels{};
    check(!og::meets_skill_prerequisite(levels, Profession::medic, Skill::treat_serious_wounds) &&
              og::meets_skill_prerequisite(levels, Profession::medic, Skill::treat_light_wounds) &&
              !og::meets_skill_prerequisite(levels, Profession::warrior, Skill::treat_light_wounds),
          "Medical skills are a Medic's, Serious Wounds after Light ones");
    og::level_of(levels, Skill::repair_electrical) = 30;
    og::level_of(levels, Skill::repair_mechanical) = 24;
    check(!og::meets_skill_prerequisite(levels, Profession::engineer, Skill::repair_life_support),
          "Life Support needs 30 Electrical and 25 Mechanical");
    og::level_of(levels, Skill::repair_mechanical) = 25;
    check(og::meets_skill_prerequisite(levels, Profession::engineer, Skill::repair_life_support),
          "With both it may be learned");
    check(og::starting_skill_level({}, Profession::rocket_jock, Skill::pilot_rocket) == 10 &&
              og::starting_skill_level({}, Profession::rocket_jock, Skill::notice) == 0 &&
              og::starting_skill_level({}, Profession::rogue, Skill::notice) == 10 &&
              og::starting_skill_level({}, Profession::rogue, Skill::animal_training) == 0,
          "A Rocketjock's piloting and a Rogue's favored skills start at 10");
}

void a_skill_value_adds_its_ability()
{
    // charhlp.pas SkillValue, SkillAbilityScore.
    auto character = made_character(Profession::engineer, 2);
    og::level_of(character.skills, Skill::repair_mechanical) = 20;
    check(og::skill_value(character, Skill::repair_mechanical) == 35,
          "A technical skill adds Tech (15) to its level");
    og::level_of(character.skills, Skill::repair_nuclear_engine) = 12;
    og::level_of(character.skills, Skill::repair_mechanical) = 5;
    check(og::skill_value(character, Skill::repair_nuclear_engine) == 12,
          "Without its prerequisite a skill adds no ability");
    check(og::skill_value(character, Skill::notice) == 0, "A skill with no level has no value");
    og::level_of(character.skills, Skill::maneuver_in_zero_g) = 125;
    check(og::skill_value(character, Skill::maneuver_in_zero_g) == 139,
          "A value past 127 stays a value (the original's turned negative)");
    character.enabled = 0;
    check(og::skill_value(character, Skill::maneuver_in_zero_g) == 0,
          "A character who cannot act brings no skill");
}

void skill_checks_have_four_grades()
{
    // charhlp.pas SelectSkillCharacter.
    check(og::scaled_skill_value(30, 0) == 120 && og::scaled_skill_value(30, 1) == 60 &&
              og::scaled_skill_value(30, 2) == 30 && og::scaled_skill_value(30, 3) == 15 &&
              og::scaled_skill_value(30, 4) == 7,
          "Difficulty 0 to 4 scales the value from four times to a quarter");
    using G = og::SkillCheckGrade;
    check(og::skill_check_grade(60, 10) == G::great_success &&
              og::skill_check_grade(60, 31) == G::success &&
              og::skill_check_grade(60, 60) == G::success &&
              og::skill_check_grade(60, 61) == G::failure &&
              og::skill_check_grade(40, 81) == G::bad_failure &&
              og::skill_check_grade(40, 80) == G::failure,
          "Succeeding by half the value is great; missing by more than the value is bad");
    for (std::uint64_t seed = 1; seed < 400; ++seed)
    {
        const std::array values{70, 5, 40};
        opengold::RandomState random{seed};
        auto replay = random;
        const auto result = og::check_skill(values, 2, random);
        std::size_t best = 0;
        int best_margin = 0, best_roll = 0;
        for (std::size_t member = 0; member < values.size(); ++member)
        {
            const int roll = opengold::roll_die(replay, 100);
            if (member == 0 || values[member] - roll > best_margin)
            {
                best = member;
                best_margin = values[member] - roll;
                best_roll = roll;
            }
        }
        check(result.roller == best, "The member who rolls best acts");
        check(result.grade == og::skill_check_grade(values[best], best_roll),
              "The grade is the roller's, not the last member's");
    }
}

void the_hail_checks_the_skills_it_names()
{
    // The hail menu of ECL2 script 34 (the user, 2026-11-20: fix it as a bug).
    check(og::script_check_skill(countdown, "ECL2.DAX", 34, 0x8DE8, 74) == 76 &&
              og::script_check_skill(countdown, "ECL2.DAX", 34, 0x8E67, 70) == 72 &&
              og::script_check_skill(countdown, "ECL2.DAX", 34, 0x8ED1, 69) == 71,
          "Bluff, intimidate and ask for help check Fast Talk, Intimidate and Act");
    check(og::script_check_skill(countdown, "ECL2.DAX", 34, 0x8DE8, 9) == 9 &&
              og::script_check_skill(countdown, "ECL3.DAX", 34, 0x8DE8, 74) == 74 &&
              og::script_check_skill(GoldBoxGame::matrix_cubed, "ECL2.DAX", 34, 0x8DE8, 74) == 74 &&
              og::script_check_skill(countdown, "ECL2.DAX", 34, 0x95FA, 11) == 11,
          "Every other check, and a changed operand, asks what it names");
}

void creation_spends_skill_points()
{
    // skills.pas EditSkills, AdjustPrerequisites; chargen.pas CreateCharacterMenu.
    opengold::RandomState random{44};
    const auto rogue = og::new_buck_rogers_character(Race::martian, og::Gender::male,
                                                     Profession::rogue, countdown, random);
    auto spending = og::SkillSpending::at_creation(rogue, countdown);
    check(spending.career_points() == 80 && spending.general_points() == 40 &&
              spending.max_per_skill() == 30 &&
              og::level_of(spending.levels(), Skill::notice) == 10,
          "Creation gives 80 career and 40 general points, at most 30 a skill");
    for (int point = 0; point < 30; ++point)
    {
        check(spending.add(Skill::climb) == SkillRefusal::none, "Career points buy career skills");
    }
    check(spending.add(Skill::climb) == SkillRefusal::at_level_maximum, "At most 30 a skill");
    check(spending.add(Skill::treat_light_wounds) == SkillRefusal::not_listed,
          "A Rogue has no medical skills");
    check(spending.add(Skill::programming) == SkillRefusal::prerequisites_unmet,
          "Programming needs Mathematics");
    // The original counted a career skill back at its start as a general skill
    // forgotten; here the count of general skills stays true.
    check(spending.add(Skill::open_lock) == SkillRefusal::none &&
              spending.subtract(Skill::open_lock) && spending.known_general_skills() == 0,
          "Lowering a career skill forgets no general skill");
    const std::array learned{Skill::mathematics, Skill::astronomy, Skill::acrobatics,
                             Skill::disguise,    Skill::etiquette, Skill::singing,
                             Skill::tracking};
    for (const auto skill : learned)
    {
        check(spending.add(skill) == SkillRefusal::none, "Seven new general skills at level 2");
    }
    check(spending.add(Skill::shadowing) == SkillRefusal::no_new_skills, "An eighth is refused");
    check(spending.add(Skill::mathematics) == SkillRefusal::none, "A known one may still rise");

    // Lowering a prerequisite refunds what its dependent cost.
    auto general = og::SkillSpending::at_creation(rogue, countdown);
    for (int point = 0; point < 20; ++point)
    {
        check(general.add(Skill::befriend_animal) == SkillRefusal::none, "Befriend Animal rises");
    }
    check(og::level_of(general.levels(), Skill::animal_training) == 10,
          "A Rogue's Animal Training starts at 10 once Befriend Animal reaches 20");
    check(general.subtract(Skill::befriend_animal) && general.general_points() == 21 &&
              og::level_of(general.levels(), Skill::animal_training) == 0,
          "Going back below 20 drops it and refunds only what was spent (the original paid 10)");
}

void dependents_are_refunded()
{
    // skills.pas AdjustPrerequisites.
    opengold::RandomState random{3};
    const auto engineer = og::new_buck_rogers_character(Race::terran, og::Gender::male,
                                                        Profession::engineer, countdown, random);
    auto spending = og::SkillSpending::at_creation(engineer, countdown);
    for (int point = 0; point < 10; ++point)
    {
        check(spending.add(Skill::repair_mechanical) == SkillRefusal::none, "Mechanical rises");
    }
    for (int point = 0; point < 5; ++point)
    {
        check(spending.add(Skill::repair_rocket_hull) == SkillRefusal::none, "Hull is open at 10");
    }
    check(spending.career_points() == 65 && spending.subtract(Skill::repair_mechanical) &&
              og::level_of(spending.levels(), Skill::repair_rocket_hull) == 0 &&
              spending.career_points() == 71,
          "Mechanical back to 9 takes Hull to 0 and refunds its 5 points");

    const auto medic = og::new_buck_rogers_character(Race::venusian, og::Gender::female,
                                                     Profession::medic, countdown, random);
    auto treating = og::SkillSpending::at_creation(medic, countdown);
    for (int point = 0; point < 30; ++point)
    {
        static_cast<void>(treating.add(Skill::treat_light_wounds));
    }
    for (int point = 0; point < 30; ++point)
    {
        static_cast<void>(treating.add(Skill::treat_serious_wounds));
    }
    check(og::level_of(treating.levels(), Skill::treat_serious_wounds) == 30,
          "Serious Wounds opens at 30 Light");
    check(treating.subtract(Skill::treat_light_wounds) &&
              og::level_of(treating.levels(), Skill::treat_serious_wounds) == 0 &&
              treating.career_points() == 80 - 29,
          "Light below 30 takes Serious Wounds back");
}

void training_spends_fewer_points()
{
    // chargen.pas TrainingMenu: EditSkills(40, 20, 15).
    auto character = made_character(Profession::warrior, 3);
    og::level_of(character.skills, Skill::programming) = 80;
    og::level_of(character.skills, Skill::mathematics) = 10;
    auto spending = og::SkillSpending::at_training(character, countdown);
    check(spending.career_points() == 40 && spending.general_points() == 20 &&
              spending.max_per_skill() == 15,
          "Training gives 40 career and 20 general points, at most 15 a skill");
    check(spending.add(Skill::programming) == SkillRefusal::at_general_maximum,
          "A general skill stops at 80");
    check(spending.add(Skill::acrobatics) == SkillRefusal::none &&
              spending.add(Skill::disguise) == SkillRefusal::no_new_skills,
          "One new general skill a level");
    check(!spending.subtract(Skill::programming), "Points spent before stay spent");
    spending.apply_to(character);
    check(og::level_of(character.skills, Skill::acrobatics) == 1, "The character keeps the levels");
}

void warriors_specialize()
{
    // viewchar.pas SpecializationMenu; charhlp.pas SpecializationLevel.
    auto character = made_character(Profession::warrior, 2);
    for (int time = 0; time < 3; ++time)
    {
        check(og::specialize(character, 7), "Up to three specializations in one weapon");
    }
    check(!og::specialize(character, 7) && og::specialization_level(character, 7) == 3,
          "A fourth is refused");
    for (std::uint8_t type = 1; type <= 7; ++type)
    {
        check(og::specialize(character, type == 7 ? 8 : type) || type == 7,
              "Others fill the empty slots");
    }
    check(!og::specialize(character, 9), "Ten slots in all");
    std::vector<br::Item> templates(20);
    for (std::size_t index = 0; index < templates.size(); ++index)
    {
        templates[index].type = static_cast<std::uint8_t>(index + 1);
    }
    templates[3].type = br::Item::no_type;
    const auto offered = og::specializable_weapon_types(templates);
    check(offered.size() == 14 && offered.front() == 15 && offered.back() == 1,
          "The menu offers templates 15 down to 1, the empty ones left out");
}

void modify_keeps_the_limits()
{
    // chargen.pas ModifyCharacterMenu, HpMinimum, HpMaximum.
    opengold::RandomState random{21};
    auto character = og::new_buck_rogers_character(Race::tinker, og::Gender::male,
                                                   Profession::engineer, countdown, random);
    const auto range = og::buck_rogers_modify_range(Race::tinker, Profession::engineer,
                                                    BuckRogersAbility::strength);
    check(range.lowest == 10 && range.highest == 16,
          "A Tinker Engineer's Strength runs from the career's 10 to the race's 16");
    for (int step = 0; step < 30; ++step)
    {
        og::modify_buck_rogers_ability(character, BuckRogersAbility::strength,
                                       opengold::rules::ModifyStep::lower);
    }
    check(score(character, BuckRogersAbility::strength) == 10, "No lower than the minimum");
    for (int step = 0; step < 30; ++step)
    {
        og::modify_buck_rogers_hit_points(character, opengold::rules::ModifyStep::raise);
    }
    check(character.hit_point_maximum == og::buck_rogers_hit_point_maximum(character) &&
              character.hit_points == character.hit_point_maximum,
          "The Hit Points stop at the career's die and the bonus, per level");
    for (int step = 0; step < 30; ++step)
    {
        og::modify_buck_rogers_ability(character, BuckRogersAbility::constitution,
                                       opengold::rules::ModifyStep::lower);
    }
    check(character.hit_point_maximum <= og::buck_rogers_hit_point_maximum(character),
          "A lower Constitution lowers the Hit Points with it");
    og::keep_buck_rogers_modify(character);
    check(character.current_abilities == character.abilities, "Keep sets the current scores");
    character.experience += 1;
    check(!og::buck_rogers_modifiable(character, countdown), "Experience earned ends Modify");
    check(og::modify_allowed(2000, countdown) && !og::modify_allowed(2001, countdown),
          "modify_allowed knows each career's starting experience");
}

void a_new_character_carries_two_items()
{
    // shop.pas BuildAmmoItems; gdconsts.pas freeAmmoTemplates, freeAmmoQuantities.
    std::vector<br::Item> templates(20);
    templates[6].type = 7;
    templates[6].quantity = 10;
    templates[19].type = 19;
    templates[19].quantity = 5;
    const auto items = og::buck_rogers_starting_items(templates);
    check(items.size() == 2 && items[0].type == 19 && items[0].quantity == 0 &&
              items[1].type == 7 && items[1].quantity == 100 &&
              (items[0].flags & br::Item::readied) != 0 &&
              (items[1].flags & br::Item::readied) != 0,
          "Template 20 then template 7 with 100 rounds, both readied");
    opengold::RandomState random{1};
    check(og::default_icon(Race::terran, og::Gender::female, Profession::warrior, random) == 6 &&
              og::default_icon(Race::tinker, og::Gender::male, Profession::medic, random) == 17,
          "The body icon follows career and gender, a Tinker's its own");
}

void records_round_trip()
{
    auto record = made_creature();
    record.resize(br::Creature::size);
    record[180] = 0xAB; // A pointer's leftover byte, which no field names.
    auto creature = br::decode_creature(record);
    check(creature && br::encode_creature(*creature) == record,
          "A creature encodes back to its bytes, leftovers included");
    creature->skills[0] = 33;
    creature->specializations[0] = 7;
    creature->age = 22;
    const auto changed = br::decode_creature(br::encode_creature(*creature));
    check(changed && changed->skills[0] == 33 && changed->specializations[0] == 7 &&
              changed->age == 22,
          "The fields the rules change are written in their places");
    creature->name = "A NAME TOO LONG!";
    check(opengold::test::throws<std::invalid_argument>(
              [&]
              {
                  static_cast<void>(br::encode_creature(*creature));
              }),
          "A name holds 15 letters");
    Bytes items(2 * br::Item::size);
    for (std::size_t at = 0; at < items.size(); ++at)
    {
        items[at] = static_cast<std::uint8_t>(at % 7);
    }
    items[46] = 13;
    items[br::Item::size + 46] = br::Item::no_type;
    const auto decoded = br::decode_items(items);
    check(decoded && br::encode_items(*decoded) == items, "Items encode back to their bytes");
}

// Ground combat (step B2; docs/PROJECT-REFERENCE.md, "Ground combat"): each
// check names the routine of the original it follows.

// ITEMS' rows the checks use, as the game's file has them (checked against
// it in the_area_weapons_are_the_games).
std::vector<br::ItemType> ground_types()
{
    std::vector<br::ItemType> types(39);
    const auto row = [&types](std::size_t type, br::ItemType values)
    {
        types[type] = values;
    };
    // slot, attacks doubled, class or armor, heavy, dice, sides, bonus, range, consumable
    row(2, {0, 4, 0, 0, 1, 6, 0, 0, 0});
    row(7, {0, 8, 1, 0, 1, 4, 0, 16, 0});
    row(9, {0, 6, 3, 0, 1, 8, 0, 32, 0});
    row(10, {0, 8, 2, 0, 1, 10, 0, 16, 0});
    row(12, {0, 8, 4, 0, 1, 10, 0, 16, 0});
    row(15, {0, 4, 6, 0, 0, 0, 0, 4, 0});
    row(16, {6, 0, 0, 1, 0, 0, 0, 0, 0});
    row(17, {0, 2, 9, 1, 4, 10, 0, 20, 0});
    row(18, {0, 2, 7, 1, 5, 10, 0, 40, 0});
    row(22, {1, 0, 58, 0, 0, 0, 0, 0, 0});
    row(24, {1, 0, 62, 0, 0, 0, 0, 0, 0});
    row(26, {7, 0, 0, 0, 0, 0, 0, 0, 0});
    row(27, {3, 0, 0, 0, 0, 0, 0, 0, 0});
    row(28, {4, 0, 0, 0, 0, 0, 0, 0, 0});
    row(30, {2, 0, 0, 0, 0, 0, 0, 0, 0});
    row(33, {0, 2, 8, 0, 4, 10, 0, 3, 1});
    row(34, {0, 2, 8, 0, 0, 0, 0, 3, 1});
    row(35, {0, 2, 8, 0, 1, 4, 2, 3, 1});
    row(36, {0, 2, 8, 0, 1, 3, 0, 3, 1});
    row(37, {0, 2, 8, 0, 0, 0, 0, 3, 1});
    return types;
}

// An item of a type, readied or not, with its rounds and the projectile it
// fires (its special bytes).
br::Item ground_item(std::uint8_t type, int quantity = 0, bool readied = true, int kind = 0)
{
    br::Item item;
    item.type = type;
    item.quantity = static_cast<std::uint8_t>(quantity);
    // Grenades come in bundles; the rest are not joined (C_Item.NOT_JOINABLE).
    const bool grenade = type >= 32 && type <= 38;
    item.flags =
        static_cast<std::uint8_t>((readied ? br::Item::readied : 0) | (grenade ? 0 : 0x20));
    if (kind != 0)
    {
        item.special = {0, static_cast<std::uint8_t>(kind), 128};
    }
    return item;
}

// A made fighter of a career at a level: combat value 40, Armor Class 50,
// 20 Hit Points, its unarmed attack as creation gives it.
br::Creature made_fighter(Profession career, int level = 2)
{
    auto fighter = made_character(career, level);
    fighter.base_combat = 40;
    fighter.base_armor_class = 50;
    fighter.base_movement = 12;
    fighter.hit_points = fighter.hit_point_maximum = 20;
    fighter.unarmed_attacks_doubled = career == Profession::warrior ? 4 : 2;
    fighter.unarmed_dice_count = {1, 0};
    fighter.unarmed_dice_sides = {static_cast<std::uint8_t>(career == Profession::warrior ? 3 : 2),
                                  0};
    fighter.saves = {15, 14, 14, 13, 13, 16, 13, 13};
    return fighter;
}

void the_attack_roll_climbs()
{
    // fxengine.pas AttackRoll: d20 + combat value + the side's modifier must
    // reach the target; a 1 misses, a 20 counts as 100.
    check(og::ground_attack_hits(10, 40, 0, 50) && !og::ground_attack_hits(9, 40, 0, 50),
          "A combat value of 40 hits Armor Class 50 on a 10");
    check(!og::ground_attack_hits(1, 99, 0, 50), "A natural 1 always misses");
    check(og::ground_attack_hits(20, 0, 0, 99), "A natural 20 counts as 100");
    check(og::ground_attack_hits(8, 40, 2, 50) && !og::ground_attack_hits(11, 40, -2, 50),
          "The side's modifier adds to the roll");
}

void range_and_cover_raise_the_target()
{
    // cbtacts.pas ProjectileRangePenalty and ApplyRangePenalty.
    check(og::range_penalty(16, 32) == 0 && og::range_penalty(17, 32) == 2 &&
              og::range_penalty(24, 32) == 2 && og::range_penalty(25, 32) == 5 &&
              og::range_penalty(30, 1) == 0,
          "Past half the range 2, past three quarters 5; a melee weapon never");
    og::GroundNumbers defender;
    defender.armor_class = {55, 51};
    og::AttackSetting front;
    front.weapon_range = 32;
    front.ranged_weapon = true;
    front.line.distance = 20;
    check(og::target_number(defender, front) == 57, "A long-ish laser shot needs 2 more");
    front.line.blocked = true;
    check(og::target_number(defender, front) == 59, "Cover adds 2 more");
    front.guarding = true;
    check(og::target_number(defender, front) == 60,
          "A guard's shot is 5 harder, and neither cover nor range counts then");
    // cbtacts.pas RollAttacks: the rear Armor Class from behind, 2 lower for
    // a Rogue (the original's 2 higher, fixed as a bug; countdown.md, Bugs).
    og::AttackSetting behind;
    behind.from_behind = true;
    check(og::target_number(defender, behind) == 51, "From behind the rear Armor Class counts");
    behind.rogue = true;
    check(og::target_number(defender, behind) == 49, "A Rogue from behind needs 2 less");
    og::AttackSetting rogue_in_front;
    rogue_in_front.rogue = true;
    const int front_target = og::target_number(defender, rogue_in_front);
    const int behind_target = og::target_number(defender, behind);
    check(behind_target < front_target && !og::ground_attack_hits(9, 40, 0, front_target) &&
              og::ground_attack_hits(9, 40, 0, behind_target),
          "A Rogue hits from behind on a roll that misses from the front");
}

void rear_attacks_and_backstabs()
{
    // cbtacts.pas IsRearAttack: along the defender's facing or one either side,
    // once it has drawn two attacks; IsBackstab: straight along it.
    check(og::rear_attack(0, 0, 2, true) && og::rear_attack(0, 1, 2, true) &&
              og::rear_attack(7, 0, 2, true) && og::rear_attack(2, 1, 2, true),
          "The blow along the facing or one direction to a side is from behind");
    check(og::rear_attack(0, 7, 2, true),
          "Facing north, a blow heading north-west is from behind too (the original missed it)");
    check(!og::rear_attack(0, 0, 1, true) && !og::rear_attack(0, 0, 2, false) &&
              !og::rear_attack(0, 2, 2, true) && !og::rear_attack(0, 4, 2, true),
          "Not before two attacks, nor on a large defender, nor from its side or front");
    check(og::backstab_position(3, 3, 1) && !og::backstab_position(3, 2, 1) &&
              !og::backstab_position(3, 3, 32),
          "A backstab needs a melee weapon straight along the facing");
    // CalcWeaponDamage: a Rogue's (level + 7) / 4 times, anyone else's twice.
    auto rogue = made_fighter(Profession::rogue, 4);
    check(og::backstab_damage(5, rogue) == 10, "A level 4 Rogue backstabs for twice");
    rogue.level = 9;
    check(og::backstab_damage(5, rogue) == 20, "A level 9 Rogue backstabs for four times");
    check(og::backstab_damage(5, made_fighter(Profession::warrior, 9)) == 10,
          "Anyone else backstabs for twice");
    opengold::RandomState random{5};
    auto quiet = made_fighter(Profession::rogue);
    og::level_of(quiet.skills, Skill::move_silently) = 80;
    check(og::backstab_check(quiet, random), "Move Silently at 80, doubled for a Rogue, succeeds");
    check(!og::backstab_check(made_fighter(Profession::warrior), random),
          "Without Move Silently or Distract no backstab");
}

void the_gear_sets_the_numbers()
{
    // charhlp.pas RecalcStats, WeaponAdjust and AdjustEquippedItem.
    const auto types = ground_types();
    auto warrior = made_fighter(Profession::warrior);
    warrior.abilities[0] = 18;
    warrior.abilities[1] = 17;
    auto numbers = og::ground_numbers(warrior, {}, types, false);
    check(numbers.attack_bonus == 42 && numbers.damage[0] == og::DamageDice{1, 3, 2},
          "Unarmed, Strength 18 adds 2 to hit and 2 to a Warrior's 1d3 punch");
    check(numbers.armor_class[0] == 53 && numbers.armor_class[1] == 48,
          "Dexterity 17 raises the front Armor Class by 3; the rear is 2 below 50");
    const std::vector<br::Item> laser{ground_item(9, 10)};
    warrior.specializations[0] = 9;
    numbers = og::ground_numbers(warrior, laser, types, false);
    check(numbers.attack_bonus == 43 && numbers.damage[0] == og::DamageDice{1, 8, 1},
          "A laser pistol takes Dexterity's +2 and the specialization's +1 to hit and damage");
    warrior.specializations[0] = 15;
    numbers = og::ground_numbers(warrior, std::vector{ground_item(15, 10)}, types, false);
    check(numbers.attack_bonus == 43 && numbers.damage[0].bonus == 0,
          "A Sonic Stunner's specialization adds to hit only");
    const std::vector<br::Item> armored{ground_item(24), ground_item(26), ground_item(27),
                                        ground_item(28)};
    numbers = og::ground_numbers(warrior, armored, types, false);
    check(numbers.armor_class[0] == 65 && numbers.armor_class[1] == 60,
          "Battle armor with fields adds 12");
    check(numbers.armor_flags ==
              (og::armor_bit::body | og::armor_bit::breathing | og::armor_bit::fields |
               og::armor_bit::ecm | og::armor_bit::goggles),
          "Armor, ECM, goggles and a mask set their bits");
    og::set_command_status(warrior, og::BuckRogersStatus::dodging);
    numbers = og::ground_numbers(warrior, {}, types, false);
    check(numbers.armor_class[0] == 55 && numbers.armor_class[1] == 50,
          "Dodging adds 2 below level 4");
    warrior.level = 8;
    check(og::ground_numbers(warrior, {}, types, false).armor_class[0] == 57,
          "Dodging adds half the level from level 4");
    og::set_command_status(warrior, og::BuckRogersStatus::failed_zero_g);
    check(og::ground_numbers(warrior, {}, types, true).attack_bonus == 41,
          "A failed Zero-G roll takes 2 and the side's tactics add 1");
    auto loaded = warrior;
    loaded.abilities[0] = 10;
    std::vector<br::Item> load{ground_item(22, 0, false)};
    load[0].weight = 46;
    check(og::ground_numbers(loaded, load, types, false).movement == 6,
          "Past half the weight Strength allows, movement halves");
}

void what_stops_a_hit()
{
    // cbtacts.pas CalcWeaponDamage and effhndlr.pas's handlers at
    // WEAPON_DAMAGE_DEFENDER.
    using og::WeaponClass;
    opengold::RandomState random{11};
    const auto damage = [&](WeaponClass weapon, og::GroundLine line, std::uint8_t armor,
                            std::vector<og::GroundEffect> effects = {})
    {
        return og::damage_after_defenses(10, {weapon, line.distance, line, armor, 30}, effects,
                                         random);
    };
    og::GroundLine clear{4, false, false, false};
    og::GroundLine chaff = clear, mist = clear;
    chaff.chaff = true;
    mist.mist = true;
    check(damage(WeaponClass::rocket, chaff, 0) == 0 && damage(WeaponClass::rocket, clear, 0) == 10,
          "Chaff on the line stops a rocket");
    check(damage(WeaponClass::laser, mist, 0) == 0 && damage(WeaponClass::laser, chaff, 0) == 10,
          "Aerosol mist stops a laser, chaff does not");
    check(damage(WeaponClass::microwave, clear, og::armor_bit::body) == 0 &&
              damage(WeaponClass::microwave, clear, og::armor_bit::fields) == 10,
          "Body armor stops a microwave beam");
    int ecm = 0, fields = 0;
    for (int shot = 0; shot < 400; ++shot)
    {
        ecm += damage(WeaponClass::rocket, clear, og::armor_bit::ecm) == 0 ? 1 : 0;
        fields += damage(WeaponClass::rocket, clear, og::armor_bit::fields) == 0 ? 1 : 0;
    }
    check(ecm > 160 && ecm < 240 && fields > 260 && fields < 340,
          "ECM stops rockets half the time, fielded battle armor three times in four");
    check(damage(WeaponClass::laser, clear, 0, {{og::ground_effect::immune_to_laser, 0, 0}}) == 0 &&
              damage(WeaponClass::plasma, clear, 0,
                     {{og::ground_effect::immune_to_heat_and_plasma, 0, 0}}) == 0,
          "A creature's immunities stop their weapons");
    check(og::damage_after_defenses(50, {std::nullopt, 1, clear, og::armor_bit::body, 12},
                                    std::vector{og::GroundEffect{og::ground_effect::unkillable}},
                                    random) == 12,
          "An unkillable one is never taken below 0, even unarmed");
    // RollAttacks: a Sonic Stunner's hit stuns for 1d4 + 4 rounds.
    for (int roll = 0; roll < 20; ++roll)
    {
        const int rounds = og::stun_rounds(random);
        check(rounds >= 5 && rounds <= 8, "A stun lasts 5 to 8 rounds");
    }
    std::vector<og::GroundEffect> effects{{og::ground_effect::block_stun, 0, 0}};
    check(!og::give_ground_effect(effects, {og::ground_effect::stunned, 6, 0}, false, false, true),
          "A creature proof against stun weapons is unaffected");
    effects.clear();
    check(!og::give_ground_effect(effects, {og::ground_effect::stunned, 6, 0}, true, false, true) &&
              og::give_ground_effect(effects, {og::ground_effect::stunned, 6, 0}, false, false,
                                     true) &&
              og::give_ground_effect(effects, {og::ground_effect::stunned, 8, 0}, false, false,
                                     true) &&
              effects.size() == 1 && effects[0].minutes == 8,
          "A save cancels the stun; a second one lengthens the first");
}

void area_weapons_blast()
{
    // gdconsts.pas projectileKinds; cbtacts.pas CombatLaunchProjectile.
    check(og::projectile(5).effect == og::ground_effect::blind && og::projectile(6).radius == 1 &&
              og::projectile(10).radius == 3 && og::projectile(11).radius == 2 &&
              og::projectile(12).effect == og::ground_effect::stunned &&
              og::projectile(7).lingers && og::projectile(8).lingers && og::projectile(9).lingers &&
              !og::projectile(6).lingers,
          "The projectiles' blasts, effects and clouds are the game's");
    check(og::projectile(6).saved == og::SaveEffect::halves && og::projectile(6).save == 2 &&
              og::projectile(7).save == 1 && og::projectile(5).save == 3,
          "Blasts save 2 for half, gas 1 and the dazzle 3 to cancel");
    const auto types = ground_types();
    opengold::RandomState random{3};
    for (int launch = 0; launch < 30; ++launch)
    {
        const auto explosive = og::roll_blast(6, types[33], 0, random);
        check(explosive.damage >= 4 && explosive.damage <= 40, "An explosive grenade does 4d10");
        const auto stun = og::roll_blast(12, types[35], 0, random);
        check(stun.damage == 0 && stun.minutes >= 3 && stun.minutes <= 6,
              "A stun grenade stuns for its 1d4 + 2 and does no damage");
        auto expected = random;
        const auto gas = og::roll_blast(7, types[34], 0, random);
        check(gas.damage == 0 && gas.minutes == 0 && random == expected,
              "Direct 0d0 gas produces an untimed effect and consumes no duration roll");
        std::vector<og::GroundEffect> effects;
        check(og::give_ground_effect(effects, {og::ground_effect::helpless, gas.minutes, 0}, false,
                                     false, false),
              "A failed direct gas save applies helplessness");
        for (int round = 0; round < 8; ++round)
        {
            og::age_ground_effects(effects);
        }
        check(effects.size() == 1 && effects[0].minutes == 0,
              "Direct stock gas remains after eight rounds");
        const auto timed = og::roll_blast(7, types[35], 1, random);
        const auto native_duration = opengold::roll_die(expected, 4) + types[35].damage_bonus + 1;
        check(timed.damage == 0 && timed.minutes == native_duration && random == expected,
              "A gas projectile with dice takes its timer from its own damage roll");
        const auto dazzle = og::roll_blast(5, types[36], 0, random);
        check(dazzle.damage >= 1 && dazzle.damage <= 3 && dazzle.minutes >= 2 &&
                  dazzle.minutes <= 7,
              "A dazzle grenade blinds for 1d6 + 1 and does 1d3");
    }
    check(og::projectile_strays(40, 10, 2, 3) && !og::projectile_strays(40, 13, 2, 3) &&
              og::projectile_strays(40, 15, 3, 3),
          "A throw strays at 50 or less, the range's penalty taken off");
    for (int roll = 0; roll < 30; ++roll)
    {
        const int out = og::scatter_offset(3, random), back = og::scatter_offset(-3, random);
        const int still = og::scatter_offset(0, random);
        check(out >= 3 && out <= 5 && back <= -3 && back >= -5 && (still == 1 || still == -1),
              "A stray shot lands up to 2 farther out, or a step aside on its own line");
    }
    check(og::spared_by_gear(5, og::armor_bit::goggles) &&
              og::spared_by_gear(7, og::armor_bit::breathing) &&
              !og::spared_by_gear(6, og::armor_bit::breathing),
          "Goggles spare a dazzle, a mask or body armor gas");
    check(og::blast_damage(21, og::SaveEffect::halves, true) == 10 &&
              og::blast_damage(21, og::SaveEffect::halves, false) == 21 &&
              og::blast_damage(3, og::SaveEffect::cancels, true) == 0,
          "A made save halves a blast's damage or cancels a dazzle's");
    check(og::within_blast(3, 1) && !og::within_blast(4, 1) && og::within_blast(5, 2) &&
              !og::within_blast(6, 2) && og::within_blast(7, 3),
          "A blast of radius r reaches 2r + 1 doubled steps");
    auto items = std::vector{ground_item(16), ground_item(33, 2, true, 6)};
    check(og::readied_weapon_range(items, types) == 12, "A grenade launcher sends a grenade 12");
    check(og::put_away_launcher(items, types, 1) && !og::readied(items[0]) &&
              og::readied_weapon_range(items, types) == 3,
          "Launching puts the launcher away; a grenade is then thrown 3");
    auto launcher = std::vector{ground_item(18, 3, true, 11)};
    check(!og::put_away_launcher(launcher, types, 0) && !og::readied(launcher[0]) &&
              og::readying_ends_turn(types[18]),
          "A rocket launcher must be readied again, which ends a turn");
}

void clouds_linger()
{
    // types.pas TAreaEffect; cbtacts.pas CombatLaunchProjectile;
    // fxengine.pas CountDownAreaEffects and ConsiderTerrainEffects.
    check(og::cloud_of(7) == og::CloudMatter::gas && og::cloud_of(8) == og::CloudMatter::chaff &&
              og::cloud_of(9) == og::CloudMatter::mist && !og::cloud_of(6),
          "Gas, chaff and mist grenades leave clouds");
    auto cloud = og::lay_ground_cloud({5, 5}, og::CloudMatter::chaff, false,
                                      [](opengold::rules::Cell cell)
                                      {
                                          return cell.x != 6;
                                      });
    check(cloud.squares().size() == 6 && cloud.covers_square({5, 5}) &&
              !cloud.covers_square({6, 5}) && cloud.covers_square({4, 6}),
          "A cloud covers the walkable squares of its block");
    int rounds = 1;
    while (og::cloud_lingers(cloud))
    {
        ++rounds;
    }
    check(rounds == 4, "A cloud lasts four rounds");
    auto weightless = og::lay_ground_cloud({5, 5}, og::CloudMatter::mist, true,
                                           [](opengold::rules::Cell)
                                           {
                                               return true;
                                           });
    check(!og::cloud_lingers(weightless), "In zero gravity a cloud lasts one");
    opengold::RandomState random{19};
    auto breather = made_fighter(Profession::rogue);
    breather.saves[1] = 21;
    int helpless = 0;
    for (int breath = 0; breath < 20; ++breath)
    {
        if (const auto gassed = og::gassed(breather, 0, false, false, random))
        {
            check(*gassed >= 2 && *gassed <= 7, "Gas leaves one helpless 1d6 + 1 rounds");
            ++helpless;
        }
    }
    check(helpless >= 15, "Gas leaves one who fails its save helpless");
    check(!og::gassed(breather, og::armor_bit::breathing, false, false, random) &&
              !og::gassed(breather, 0, true, false, random),
          "A mask spares it, and the helpless are not gassed again");
}

void ammunition_runs_out()
{
    // cbtacts.pas RecalcAttacksLeft, BeginRound and MakeAttack.
    const auto types = ground_types();
    auto fighter = made_fighter(Profession::rocket_jock);
    fighter.attacks_doubled = 3;
    auto items = std::vector{ground_item(9, 10)};
    check(og::ground_attacks(fighter, items, types, 0, false) == std::array{3, 1} &&
              og::ground_attacks(fighter, items, types, 1, false) == std::array{3, 2},
          "A laser pistol shoots 3 a round; a rate of 3 in two rounds gives 1, then 2 (the first "
          "round is 0)");
    items[0].quantity = 1;
    check(og::ground_attacks(fighter, items, types, 1, false)[0] == 1,
          "No more attacks than rounds");
    check(og::ground_attacks(fighter, {}, types, 1, true)[0] == 1 &&
              og::ground_attacks(made_fighter(Profession::warrior), {}, types, 0, false)[0] == 2,
          "Dizziness halves the rate; a Warrior punches twice");
    check(!og::spend_rounds(items[0], types[9], 1) && items[0].quantity == 0,
          "Each shot spends a round");
    auto grenades = ground_item(33, 1, true, 6);
    check(og::spend_rounds(grenades, types[33], 1), "The last grenade of a bundle goes");
}

void injuries_follow_the_damage()
{
    // charhlp.pas InflictDamage and ProcessDyingCharacters.
    using og::BuckRogersStatus;
    check(og::injury_from(10, 4).status == BuckRogersStatus::okay &&
              og::injury_from(10, 10).status == BuckRogersStatus::unconscious &&
              og::injury_from(10, 11).status == BuckRogersStatus::dying &&
              og::injury_from(10, 19).status == BuckRogersStatus::dying &&
              og::injury_from(10, 20).status == BuckRogersStatus::comatose &&
              og::injury_from(10, 39).status == BuckRogersStatus::comatose &&
              og::injury_from(10, 40).status == BuckRogersStatus::dead,
          "0 is unconscious, below 0 bleeding, past 9 below comatose, past 29 dead");
    auto victim = made_fighter(Profession::medic);
    victim.hit_points = 6;
    int count = 0;
    og::inflict_ground_damage(victim, 9, count);
    check(og::status_of(victim) == BuckRogersStatus::dying && count == 3 && victim.enabled == 0 &&
              victim.hit_points == 0,
          "Three below 0, it bleeds from 3");
    int rounds = 0;
    while (!og::bleed(victim, count))
    {
        ++rounds;
    }
    check(rounds == 6 && og::status_of(victim) == BuckRogersStatus::comatose,
          "Past 9 it slips into a coma, not death");
    auto poisoned = made_fighter(Profession::medic);
    og::poison_kills(poisoned);
    check(og::status_of(poisoned) == BuckRogersStatus::poisoned && poisoned.hit_points == 0,
          "A lethal poison leaves it poisoned at 0");
    // fxengine.pas RollSavingThrow.
    check(!og::ground_save_made(1, 30, 2) && og::ground_save_made(20, -30, 19) &&
              og::ground_save_made(13, 0, 13) && !og::ground_save_made(16, -4, 13),
          "1 fails, 20 saves, otherwise the roll must reach the save; blindness takes 4");
}

void the_new_commands_are_offered()
{
    // combat.pas CombatMenu and CombatOptionAllowed.
    const auto types = ground_types();
    auto fighter = made_fighter(Profession::warrior);
    const og::MenuSituation open{true, false, false, false};
    auto menu = og::ground_menu(fighter, {}, types, open);
    check(menu.move && menu.sprint && menu.dodge && menu.guard && !menu.intimidate && !menu.aid &&
              !menu.jetpack,
          "With movement left: Move, Sprint, Dodge and Guard");
    og::level_of(fighter.skills, Skill::intimidate) = 20;
    check(og::ground_menu(fighter, {}, types, {true, true, false, false}).intimidate &&
              !og::ground_menu(fighter, {}, types, open).intimidate,
          "Intimidate needs the skill and an enemy next to it");
    const std::vector<br::Item> pack{ground_item(30)};
    check(og::ground_menu(fighter, pack, types, {true, false, false, true}).jetpack &&
              !og::ground_menu(fighter, pack, types, open).jetpack,
          "Jetpack needs a readied jetpack, out of doors");
    og::set_command_status(fighter, og::BuckRogersStatus::sprinting);
    menu = og::ground_menu(fighter, pack, types, {true, false, true, true});
    check(!menu.sprint && !menu.dodge && !menu.guard && menu.aid && menu.jetpack &&
              !og::may_strike(fighter, {}, types),
          "A sprinter may not sprint again, dodge, guard or strike");
    og::set_command_status(fighter, og::BuckRogersStatus::failed_zero_g);
    menu = og::ground_menu(fighter, {}, types, {true, true, false, false});
    check(!menu.sprint && menu.dodge && !menu.intimidate,
          "After a failed Zero-G roll no Sprint and no Intimidate");
    og::set_status(fighter, og::BuckRogersStatus::okay);
    check(fighter.enabled == 1 && !og::may_strike(fighter, std::vector{ground_item(7, 0)}, types) &&
              og::may_strike(fighter, std::vector{ground_item(9, 0)}, types),
          "An empty slug weapon may not strike");
    check(!og::may_guard_with(std::vector{ground_item(17, 2, true, 10)}, types) &&
              og::may_guard_with(std::vector{ground_item(9, 2)}, types),
          "An area weapon does not guard");
    // cbtacts.pas RollTactics, UseLeadership, IntimidateTarget, RollZeroG;
    // viewchar.pas FindPatients.
    check(og::rolls_tactics(fighter, false) && !og::rolls_tactics(fighter, true),
          "The stunned make no tactics roll");
    auto leader = made_fighter(Profession::rogue);
    og::level_of(leader.skills, Skill::leadership) = 30;
    auto companion = made_fighter(Profession::warrior);
    companion.companion = 1;
    check(og::may_lead(leader) && !og::may_lead(companion) && og::may_follow(companion, false) &&
              !og::may_follow(companion, true),
          "A member with Leadership may lead a companion, never an unkillable one");
    companion.abilities[3] = 3;
    check(!og::may_follow(companion, false), "Not one of Intelligence 3");
    check(og::scared_effect() == og::GroundEffect{og::ground_effect::scared, 10, 12},
          "Intimidation scares for 10 minutes");
    check(og::sprint_movement(24) == 48 && og::zero_g_movement(24) == 6 &&
              og::rolls_zero_g(true, true, 2) && !og::rolls_zero_g(true, true, 1) &&
              !og::rolls_zero_g(false, true, 9) && og::dodge_armor_bonus(3) == 2 &&
              og::dodge_armor_bonus(9) == 4,
          "Sprint doubles, Zero-G quarters; one that waited rolls no Zero-G");
    opengold::RandomState random{23};
    std::set<int> rows, columns;
    for (int step = 0; step < 400; ++step)
    {
        const auto at = og::lurch_step({10, 10}, random);
        check(at != opengold::rules::Cell{10, 10}, "A lurch always moves");
        rows.insert(at.y - 10);
        columns.insert(at.x - 10);
    }
    check(rows == std::set{-2, -1, 0, 1, 2} && columns == std::set{-2, -1, 0, 1, 2},
          "A lurch goes two squares either way (the original's rows ran -1 to 3)");
}

void every_difficulty_level()
{
    // fxengine.pas AttackRoll and eclvm.pas EclLoadMonster;
    // docs/PROJECT-REFERENCE.md, Difficulty.
    using og::BuckRogersDifficulty;
    using opengold::DifficultySetting;
    const std::array<int, 6> to_hit{2, 1, 0, -1, -2, -3};
    const std::array<unsigned, 6> percent{50, 75, 100, 125, 150, 200};
    for (std::size_t level = 0; level < 6; ++level)
    {
        const auto at = static_cast<BuckRogersDifficulty>(level);
        check(og::party_to_hit(at) == to_hit[level] &&
                  og::monster_hit_points_percent(at) == percent[level],
              std::string(og::buck_rogers_difficulty_names[level]) +
                  ": the party's to-hit and the monsters' Hit Points");
    }
    check(og::loaded_hit_points(1, BuckRogersDifficulty::novice) == 1 &&
              og::loaded_hit_points(15, BuckRogersDifficulty::cadet) == 11 &&
              og::loaded_hit_points(15, BuckRogersDifficulty::ace) == 22,
          "LOAD MONSTER gives (level + 2) quarters, at least 1");
    check(opengold::parse_difficulty_setting("novice") == DifficultySetting::novice &&
              opengold::parse_difficulty_setting("infernal") == DifficultySetting::infernal &&
              opengold::parse_difficulty("novice") == opengold::Difficulty::easy &&
              opengold::played_difficulty(DifficultySetting::novice) ==
                  opengold::Difficulty::easy &&
              opengold::difficulty_setting_name(DifficultySetting::novice) == "novice" &&
              opengold::difficulty_setting_name(DifficultySetting::hard) == "hard",
          "Novice is a value of the setting, which any other game plays as Easy");
    check(opengold::offers_novice(countdown) &&
              opengold::offers_novice(GoldBoxGame::matrix_cubed) &&
              !opengold::offers_novice(GoldBoxGame::pool_of_radiance),
          "Only the Buck Rogers games offer Novice");
    const std::array<std::pair<int, int>, 6> table{
        {{-2, -2}, {-2, -2}, {0, 0}, {1, 1}, {2, 2}, {3, 3}}};
    for (std::size_t level = 0; level < 6; ++level)
    {
        opengold::CampaignEncounter encounter;
        encounter.enemies.emplace_back();
        opengold::apply_original_difficulty(encounter, static_cast<DifficultySetting>(level),
                                            countdown);
        const auto &strength = encounter.enemies.front().original_strength;
        check(strength.hit_points_percent == percent[level] &&
                  strength.to_hit == table[level].first &&
                  strength.armor_class_bonus == table[level].second &&
                  encounter.party_to_hit == to_hit[level],
              std::string(og::buck_rogers_difficulty_names[level]) +
                  " plays the monsters' Hit Points, the table's to-hit and AC, and the party's "
                  "to-hit");
    }
    opengold::CampaignEncounter pool;
    pool.enemies.emplace_back();
    opengold::apply_original_difficulty(pool, DifficultySetting::novice,
                                        GoldBoxGame::pool_of_radiance);
    check(pool.enemies.front().original_strength.hit_points_percent == 75 && pool.party_to_hit == 0,
          "Pool of Radiance plays Novice as Easy");
}

// A Buck Rogers fight through the rules module, as the game will run one.
struct GroundFight
{
    std::unique_ptr<opengold::rules::RulesModule> module;
    std::unique_ptr<opengold::rules::CombatSession> session;
};

opengold::rules::Participant ground_participant(opengold::rules::EntityId id,
                                                opengold::rules::Side side,
                                                opengold::rules::Cell cell,
                                                const br::Creature &creature,
                                                std::vector<br::Item> items)
{
    opengold::rules::Participant p;
    p.id = id;
    p.name = id == 1 ? "BUCK" : "RAM TROOPER " + std::to_string(id);
    p.definition = p.name;
    p.side = side;
    p.cell = cell;
    p.character_profile = og::encode_ground_record({creature, std::move(items), ground_types()});
    return p;
}

GroundFight ground_fight(std::vector<opengold::rules::Participant> participants, std::uint64_t seed,
                         bool outdoors = false, bool zero_gravity = false,
                         GoldBoxGame game = countdown,
                         std::vector<opengold::rules::Terrain> ground = {},
                         std::vector<std::uint8_t> move_cost = {},
                         std::vector<std::uint8_t> native_tiles = {}, unsigned morale = 100)
{
    opengold::rules::Encounter encounter;
    encounter.morale = morale;
    encounter.battlefield.width = 12;
    encounter.battlefield.height = 8;
    encounter.battlefield.terrain =
        ground.empty() ? std::vector(96, opengold::rules::Terrain::open) : std::move(ground);
    encounter.battlefield.move_cost = std::move(move_cost);
    if (!native_tiles.empty())
    {
        encounter.battlefield.buck_first_tile = 1;
        encounter.battlefield.buck_terrain = std::move(native_tiles);
        for (std::size_t i = 0; i < encounter.battlefield.buck_terrain.size(); ++i)
        {
            const auto kind = encounter.battlefield.buck_terrain[i];
            encounter.battlefield.terrain[i] = og::combat_ground(kind);
            encounter.battlefield.move_cost.push_back(og::combat_terrain(kind).cost);
        }
    }
    encounter.participants = std::move(participants);
    encounter.outdoors = outdoors;
    encounter.zero_gravity = zero_gravity;
    og::Content content;
    content.game = game;
    GroundFight fight{og::rules_module(std::move(content)), nullptr};
    fight.session = fight.module->create(std::move(encounter), seed);
    return fight;
}

// A script opens the real postcombat and shop menus. The last SHOP proves
// that abandoning a pool resumes the waiting instruction only once.
// Exercise the native player menus through their campaign entry points.
struct BuckGearVisit
{
    std::shared_ptr<const opengold::rules::CharacterRules> creation;
    std::shared_ptr<opengold::CampaignParty> party;
    std::shared_ptr<opengold::por::PhlanResources> town =
        std::make_shared<opengold::por::PhlanResources>();
    std::unique_ptr<opengold::por::RolfTourSession> session;
    opengold::RandomState random{5};
    GoldBoxGame game;

    explicit BuckGearVisit(GoldBoxGame title) : game(title)
    {
        og::Content content;
        content.game = game;
        creation = og::character_rules(og::default_aging, game);
        party = std::make_shared<opengold::CampaignParty>(og::rules_module(content), creation);
        town->buck_rogers_item_types = ground_types();
        town->buck_rogers_item_words = {"", "Rifle", "Grenades", "Scrap"};
        town->buck_rogers_templates = {ground_item(9, 1, false)};
    }

    void add(std::string name, std::uint8_t npc, std::uint8_t enabled, std::vector<br::Item> gear)
    {
        auto made = og::new_buck_rogers_character(Race::terran, og::Gender::male,
                                                  Profession::warrior, game, random);
        made.name = name;
        made.npc = npc;
        made.enabled = enabled;
        made.credits = 7;
        const og::GroundRecord record{made, std::move(gear), town->buck_rogers_item_types};
        const auto id =
            party->add_pc(opengold::Character(*creation, og::buck_rogers_draft(record), {}));
        party->keep_game_record(id, og::encode_ground_record(record));
    }

    void start(const Bytes &body = {0x4B, 0, 1, 0})
    {
        using namespace opengold::por;
        const auto script = std::make_shared<EclProgram>(
            EclProgram::decode(script_with_body(body), "Buck campaign fixture", game));
        town->opening_script = 1;
        town->programs[1] = script;
        town->script_banks[1] = 1;
        session = std::make_unique<RolfTourSession>(
            GeoMap{}, script, std::array<opengold::Image, 3>{}, 0x8014, WallArtSet{}, town);
        session->campaign_party(party);
        session->advance(0);
    }

    void choose(std::string_view label)
    {
        const auto s = session->snapshot();
        const auto found = std::ranges::find(s.choices, label);
        check(found != s.choices.end() &&
                  session->choose(s.continue_ticket,
                                  static_cast<std::size_t>(found - s.choices.begin())),
              "Choose " + std::string(label) + " from " + s.dialogue + " " + s.diagnostic);
    }

    bool open(unsigned slot, bool credits = false)
    {
        return session->open_buck_rogers_gear(party->state().slots[slot], credits);
    }

    void item(std::size_t index)
    {
        const auto s = session->snapshot();
        check(index < s.choices.size() && session->choose(s.continue_ticket, index),
              "Select a native inventory row");
    }

    bool offers(std::string_view label) const
    {
        const auto &choices = session->snapshot().choices;
        return std::ranges::find(choices, label) != choices.end();
    }

    void amount(std::string_view value)
    {
        const auto ticket = session->snapshot().continue_ticket;
        check(session->snapshot().taking_credits && session->input(ticket, value) &&
                  !session->input(ticket, value),
              "A credit trade answers one amount prompt");
    }
    og::GroundRecord record(unsigned slot) const
    {
        return og::buck_rogers_record_of(party->game_record(party->state().slots[slot])).value();
    }
};

void buck_shop_offers(GoldBoxGame game)
{
    BuckGearVisit visit(game);
    auto rifle = ground_item(9, 41);
    rifle.name_parts[0] = 1;
    rifle.value = 200;
    auto grenades = ground_item(35, 3, false);
    grenades.name_parts[0] = 2;
    grenades.value = 101;
    grenades.flags = 0;
    auto scrap = ground_item(9, 1, false);
    scrap.name_parts[0] = 3;
    scrap.value = 0;
    visit.add("Seller", 0, 1, {rifle, grenades, scrap});
    visit.add("Active NPC", 0x80, 1, {grenades});
    visit.add("Disabled NPC", 0x80, 0, {grenades});
    visit.start();
    visit.party->select(opengold::PartySlot{1});
    visit.choose("Sell");
    check(visit.session->snapshot().choices == std::vector<std::string>{"Back"},
          "An active NPC offers no gear for sale");
    visit.choose("Back");
    visit.party->select(opengold::PartySlot{0});
    visit.choose("Sell");
    check(visit.session->snapshot().choices.size() == 3,
          "Only the two unreadied items and Back are offered");
    visit.choose("Grenades: 150 credits");
    check(visit.session->snapshot().choices == std::vector<std::string>{"Yes", "No"} &&
              visit.session->snapshot().dialogue.find("150 credits") != std::string::npos,
          "The full bundle receives the native offer, default Yes");
    const auto before = visit.record(0);
    visit.choose("No");
    check(visit.record(0).items == before.items && visit.record(0).creature.credits == 7,
          "Declining keeps the seller's gear and cash");
    visit.choose("Grenades: 150 credits");
    visit.choose("Yes");
    visit.choose("Scrap: 0 credits");
    check(visit.session->snapshot().dialogue.find("dispose") != std::string::npos,
          "Worthless gear is offered for disposal");
    visit.choose("No");
    visit.choose("Scrap: 0 credits");
    visit.choose("Yes");
    check(visit.record(0).items == std::vector<br::Item>{rifle} &&
              visit.record(0).creature.credits == 157,
          "An accepted sale removes the bundle and a disposal pays zero; the readied weapon stays");
    visit.choose("Back");
    visit.party->select(opengold::PartySlot{2});
    visit.choose("Sell");
    visit.choose("Grenades: 150 credits");
    visit.choose("Yes");
    check(visit.record(2).items.empty() && visit.record(2).creature.credits == 157 &&
              visit.record(1).creature.credits == 7,
          "A disabled NPC sells its own gear");
    visit.choose("Back");
    check(visit.open(0), "The PC opens Gear in this shop");
    visit.item(0);
    check(!visit.offers("Sell"), "Gear requires the rifle to be unreadied before offering it");
    visit.choose("Unready");
    visit.item(0);
    visit.choose("Sell");
    check(visit.session->snapshot().dialogue.find("100 credits") != std::string::npos,
          "Gear offers the same native price as the shop");
    visit.choose("Yes");
    visit.choose("Exit");
    visit.choose("Exit");
    const auto saved = opengold::encode_campaign(*visit.party, nullptr, "shop sales", game);
    const auto loaded =
        opengold::decode_campaign(saved, *visit.creation, visit.party->rule_module(), "shop sales",
                                  static_cast<const opengold::por::RolfTourSession *>(nullptr));
    visit.party->restore(loaded.party);
    check(visit.record(0).items.empty() && visit.record(0).creature.credits == 257,
          "Unreadying and selling the rifle survives save and reload");
}

void buck_personal_gear(GoldBoxGame game)
{
    BuckGearVisit visit(game);
    auto heavy = ground_item(17, 2, false);
    heavy.name_parts[0] = 1;
    heavy.weight = 1100;
    auto grenades = ground_item(35, 7, false);
    grenades.name_parts[0] = 2;
    auto antidote = ground_item(og::antidote_type, 2, false);
    antidote.flags = 0;
    antidote.name_parts[0] = 3;
    auto larger = grenades;
    larger.quantity = 97;
    visit.add("One", 0, 1, {heavy, grenades, antidote});
    visit.add("Two", 0x80, 1, {larger, antidote});
    auto full_pack = std::vector<br::Item>(14, antidote);
    full_pack.push_back(grenades);
    visit.add("Three", 0x80, 0, std::move(full_pack));
    visit.start();

    check(visit.open(0), "Gear opens from a shop");
    visit.item(2);
    visit.choose("Halve");
    visit.item(3);
    visit.choose("Halve");
    check(visit.session->snapshot().dialogue.find("Cannot halve") != std::string::npos,
          "A single poison antidote cannot be halved");
    visit.choose("Back");
    visit.item(2);
    visit.choose("Join");
    visit.item(0);
    visit.choose("Ready");
    visit.item(0);
    check(!visit.offers("Trade") && !visit.offers("Drop") && !visit.offers("Sell"),
          "Readied gear cannot be given up");
    visit.choose("Back");
    visit.item(1);
    visit.choose("Ready");
    check(visit.session->snapshot().dialogue.find("already in use") != std::string::npos &&
              !og::readied(visit.record(0).items[1]),
          "Weapon and grenade share one ready slot");
    visit.choose("Back");
    visit.choose("Exit");
    check(visit.offers("Buy"), "Gear returns to the shop");
    visit.choose("Exit");
    const auto armed = visit.record(0);
    check(visit.session->can_leave() && og::readied_weapon(armed.items, armed.types) == 0 &&
              og::readying_ends_turn(armed.types[heavy.type]),
          "The heavy weapon starts readied for the next fight without spending a combat turn");

    check(visit.open(2), "The disabled NPC can rearrange its gear in exploration");
    visit.item(0);
    visit.choose("Halve");
    check(visit.record(2).items.size() == 16 && visit.record(2).items[0].quantity == 1 &&
              visit.record(2).items[1].quantity == 1,
          "Halve permits the sixteenth slot for the two antidotes");
    visit.item(0);
    check(!visit.offers("Halve") && visit.offers("Trade"),
          "A full pack hides Halve; disabled NPCs can trade");
    visit.choose("Back");
    visit.choose("Exit");
    check(visit.open(0), "Crew Gear opens while exploring");
    visit.item(1);
    visit.choose("Ready");
    visit.choose("Back"); // Occupied by the heavy weapon.
    visit.item(0);
    visit.choose("Unready");
    visit.item(1);
    visit.choose("Ready");
    visit.item(1);
    visit.choose("Halve");
    auto split = visit.record(0);
    check(split.items.size() == 4 && split.items[1].quantity == 4 && og::readied(split.items[1]) &&
              split.items[2].quantity == 3 && !og::readied(split.items[2]),
          "Halve keeps the larger readied half and inserts the unreadied half");
    visit.item(2);
    visit.choose("Trade");
    visit.choose("Three");
    check(visit.session->snapshot().dialogue.find("cannot carry") != std::string::npos &&
              visit.record(0).items == split.items && visit.record(2).items.size() == 16,
          "A full recipient refuses even a compatible stack before joining");
    visit.choose("Two");
    check(std::ranges::any_of(visit.record(1).items,
                              [](const auto &i)
                              {
                                  return i.type == 35 && i.quantity == 100;
                              }) &&
              visit.record(0).items.size() == 3,
          "Trade to an active NPC joins a compatible bundle");
    visit.item(1);
    visit.choose("Unready");
    visit.item(1);
    visit.choose("Trade");
    visit.choose("Two");
    auto target = visit.record(1);
    check(std::ranges::any_of(target.items,
                              [](const auto &i)
                              {
                                  return i.type == 35 && i.quantity == 100;
                              }) &&
              std::ranges::any_of(target.items,
                                  [](const auto &i)
                                  {
                                      return i.type == 35 && i.quantity == 4;
                                  }),
          "A bundle crossing 100 keeps its overflow");
    visit.item(0);
    visit.choose("Halve");
    check(visit.session->snapshot().dialogue.find("Cannot halve") != std::string::npos,
          "An unjoinable heavy weapon refuses Halve");
    visit.choose("Trade");
    visit.choose("Two");
    check(visit.record(1).items.back().type == heavy.type &&
              visit.record(1).creature.encumbrance >= 1100,
          "DOS accepts heavy gear when a slot is free and recalculates encumbrance");
    visit.item(0);
    visit.choose("Drop");
    check(visit.session->snapshot().choices == std::vector<std::string>{"No", "Yes"},
          "Permanent Drop defaults to No");
    visit.choose("No");
    check(visit.record(0).items.size() == 1, "Declining Drop retains the item");
    visit.choose("Drop");
    visit.choose("Yes");
    visit.choose("Exit");
    check(visit.session->can_leave() && visit.record(0).items.empty(),
          "Confirmed Drop leaves a persisted empty inventory");
    check(visit.open(1), "Active NPC gear remains accessible");
    visit.item(0);
    check(!visit.offers("Trade"), "An active NPC cannot give away its items");
    visit.choose("Join");
    visit.choose("Exit");
    check(visit.open(2), "Open disabled NPC's antidote bundles");
    visit.item(0);
    visit.choose("Join");
    check(visit.record(2).items.size() == 2 && visit.record(2).items[0].quantity == 28,
          "Manual Join recombines all compatible antidotes");
    visit.choose("Exit");
    const auto preserved = visit.record(1).items;
    const auto saved = opengold::encode_campaign(*visit.party, nullptr, "gear", game);
    const auto loaded =
        opengold::decode_campaign(saved, *visit.creation, visit.party->rule_module(), "gear",
                                  static_cast<const opengold::por::RolfTourSession *>(nullptr));
    visit.party->restore(loaded.party);
    check(visit.record(0).items.empty() && visit.record(1).items == preserved &&
              visit.record(2).items[0].quantity == 28,
          "All three inventories survive save and reload");
}

void buck_personal_credits(GoldBoxGame game)
{
    BuckGearVisit visit(game);
    visit.add("One", 0, 1, {});
    visit.add("Two", 0, 1, {});
    visit.add("NPC", 0x80, 1, {});
    visit.start();
    const auto balances = [&](unsigned a, unsigned b)
    {
        for (const auto [slot, amount] : {std::pair{0u, a}, std::pair{1u, b}})
        {
            auto person = visit.record(slot);
            person.creature.credits = amount;
            visit.party->keep_game_record(visit.party->state().slots[slot],
                                          og::encode_ground_record(person));
        }
    };
    visit.choose("Pool");
    balances(100, 10);
    check(!visit.open(2, true) && visit.open(0, true),
          "TRADE is available to the PC, unavailable to an active NPC");
    visit.choose("Two");
    visit.amount("30");
    check(visit.record(0).creature.credits == 70 && visit.record(1).creature.credits == 40 &&
              visit.session->snapshot().taking_credits &&
              visit.session->pooled_buck_rogers_credits() == 14,
          "The transfer keeps its recipient and leaves the displayed pool undisturbed");
    visit.amount("");
    visit.choose("One");
    check(visit.session->snapshot().dialogue.find("pool holds 14") != std::string::npos,
          "Self-selection exits and never touches the communal pool");
    for (const auto [entered, moved] :
         {std::pair{"65535", 65535u}, std::pair{"65536", 0u}, std::pair{"70000", 4464u}})
    {
        balances(70000, 10);
        check(visit.open(0, true), "Start another personal transfer");
        visit.choose("Two");
        visit.amount(entered);
        check(visit.record(0).creature.credits == 70000 - moved &&
                  visit.record(1).creature.credits == 10 + moved,
              "TradeMoney receives the DOS Word after the input is capped by the giver's balance");
        visit.amount("0");
        visit.choose("Back");
    }
    balances(30, 40);
    check(visit.open(0, true), "Start a final trade");
    visit.choose("Two");
    visit.amount("9999999999");
    check(visit.offers("Buy") && visit.record(0).creature.credits == 0 &&
              visit.record(1).creature.credits == 70,
          "An over-budget input transfers the available credits and closes Trade");
    visit.party->select(opengold::PartySlot{1});
    visit.choose("Buy");
    visit.item(0);
    visit.choose("Back");
    check(visit.record(1).creature.credits == 69 && visit.record(1).items.size() == 1 &&
              visit.session->snapshot().dialogue.find("pool holds 14") != std::string::npos,
          "The recipient can spend the transferred credits on a shop purchase");
    const auto saved = opengold::encode_campaign(*visit.party, nullptr, "personal trade", game);
    visit.party->restore(opengold::decode_campaign(
                             saved, *visit.creation, visit.party->rule_module(), "personal trade",
                             static_cast<const opengold::por::RolfTourSession *>(nullptr))
                             .party);
    check(visit.record(0).creature.credits == 0 && visit.record(1).creature.credits == 69,
          "Both sides of the transfer survive reload exactly once");
}
void buck_booty_and_shop_transactions(GoldBoxGame game)
{
    using namespace opengold::por;
    og::Content content;
    content.game = game;
    std::shared_ptr<const opengold::rules::CharacterRules> creation =
        og::character_rules(og::default_aging, game);
    auto party = std::make_shared<opengold::CampaignParty>(og::rules_module(content), creation);
    auto town = std::make_shared<PhlanResources>();
    town->buck_rogers_item_types = ground_types();
    auto loot = ground_item(9, 41, false);
    loot.name_parts[0] = 1;
    loot.value = 213;
    town->buck_rogers_item_words = {"", "Rifle"};
    town->buck_rogers_templates = {loot};
    opengold::RandomState random{5};
    for (const auto name : {"One", "Two", "Three"})
    {
        auto made = og::new_buck_rogers_character(Race::terran, og::Gender::male,
                                                  Profession::warrior, game, random);
        made.name = name;
        og::GroundRecord record{made, {}, town->buck_rogers_item_types};
        const auto id =
            party->add_pc(opengold::Character(*creation, og::buck_rogers_draft(record), {}));
        record.creature.credits = 0;
        if (record.creature.name == "Three")
        {
            record.creature.npc = og::party_member_npc;
            record.items.assign(og::max_carried_items, loot);
        }
        party->keep_game_record(id, og::encode_ground_record(record));
    }
    const auto bytes = script_with_body(
        {0x27, 0, 100, 0,    1, 0,    1, 0x24, // TREASURE 100 and a rifle, then COMBAT
         0x4B, 0, 1,   0x4B, 0, 1,             // two shops
         0x27, 0, 100, 0,    0, 0x24,          // 100 credits only
         0x27, 0, 0,   0,    1, 0,    1, 0x24, 0});
    const auto script =
        std::make_shared<EclProgram>(EclProgram::decode(bytes, "treasure test", game));
    town->opening_script = 1;
    town->programs[1] = script;
    town->script_banks[1] = 1;
    RolfTourSession session({}, script, {}, 0x8014, {}, town);
    session.campaign_party(party);
    session.advance(0);
    check(session.pooled_buck_rogers_credits() == 100,
          "The exploration balance reports the script's pooled credits");
    const auto choose = [&](std::string_view label)
    {
        const auto s = session.snapshot();
        const auto found = std::ranges::find(s.choices, label);
        check(found != s.choices.end() &&
                  session.choose(s.continue_ticket,
                                 static_cast<std::size_t>(found - s.choices.begin())),
              "Choose " + std::string(label) + " from " + s.dialogue + " " + s.diagnostic);
    };
    const auto get = [&](unsigned slot)
    {
        return og::buck_rogers_record_of(party->game_record(party->state().slots[slot])).value();
    };
    const auto transfer = [&](unsigned slot, std::string_view value)
    {
        party->select(opengold::PartySlot(slot));
        choose("Take the credits");
        const auto s = session.snapshot();
        check(s.phase == TourPhase::awaiting_input && s.taking_credits &&
                  !session.can_select_member(),
              "The amount prompt retains its recipient");
        check(session.input(s.continue_ticket, value) && !session.input(s.continue_ticket, value),
              "An amount or cancellation returns to the menu once");
    };
    const auto revisit = [&]
    {
        choose("Exit");
        const auto s = session.snapshot();
        check(s.choices == std::vector<std::string>{"Yes", "No"} &&
                  session.choose(s.continue_ticket, 0) && !session.choose(s.continue_ticket, 0),
              "The default returns to the same menu once");
    };
    revisit(); // Items and money remain.
    party->select(opengold::PartySlot{2});
    choose("Take Rifle");
    check(get(2).items.size() == og::max_carried_items &&
              session.snapshot().dialogue.find("cannot carry") != std::string::npos,
          "A full pack leaves the item in the booty");
    party->select(opengold::PartySlot{0});
    choose("Take Rifle");
    const auto taken = get(0);
    check(taken.creature.credits == 0 && taken.items.size() == 1 && taken.items[0].value == 213 &&
              taken.items[0].quantity == 41,
          "A penniless member takes the item intact");
    transfer(0, "");
    transfer(0, "0");
    choose("Take the credits");
    check(!session.input(session.snapshot().continue_ticket, "-1") &&
              session.snapshot().taking_credits,
          "An invalid amount leaves the transaction open");
    check(session.input(session.snapshot().continue_ticket, "30"), "Take thirty credits");
    transfer(1, "20");
    revisit(); // Money only.
    check(get(0).creature.credits == 30 && get(1).creature.credits == 20 &&
              session.pooled_buck_rogers_credits() == 50,
          "Separate recipients take only their chosen amounts and the displayed pool falls");
    choose("Divvy");
    check(get(0).creature.credits == 47 && get(1).creature.credits == 37 &&
              get(2).creature.credits == 0,
          "Two PCs receive 17 each from fifty credits shared with a party NPC");
    choose("Exit"); // Empty booty resumes at the first SHOP.
    choose("Pool");
    revisit();
    transfer(1, "20");
    check(get(1).creature.credits == 20, "Shop TAKE also takes a partial amount");
    choose("Exit");
    choose("No");
    check(session.snapshot().dialogue.find("pool holds 0") != std::string::npos,
          "Abandoning the shop pool resumes at the next shop with an empty pool");
    choose("Pool");
    transfer(0, "9000000000");
    check(get(0).creature.credits == 20 && get(1).creature.credits == 0,
          "Input above the full balance takes exactly the pool");
    choose("Exit");
    auto nonpooler = get(1);
    nonpooler.creature.npc = 0x85;
    party->keep_game_record(party->state().slots[1], og::encode_ground_record(nonpooler));
    choose("Divvy");
    check(get(0).creature.credits == 70 && get(1).creature.credits == 0 &&
              get(2).creature.credits == 0,
          "From 100 credits the PC gets 50, the B3h NPC gets zero, and the other NPC gets zero");
    check(std::ranges::find(session.snapshot().choices, "Divvy") ==
              session.snapshot().choices.end(),
          "An emptied pool offers no second payout");
    choose("Exit");
    revisit(); // Items only.
    choose("Exit");
    choose("No");
    check(session.can_leave(), "Confirmed abandonment resumes the script through its end");
    const auto save = opengold::encode_campaign(*party, nullptr, "treasure-fixture", game);
    const auto loaded =
        opengold::decode_campaign(save, *creation, party->rule_module(), "treasure-fixture",
                                  static_cast<const RolfTourSession *>(nullptr));
    opengold::CampaignParty restored(og::rules_module(content), creation);
    restored.restore(loaded.party);
    check(restored.game_record(restored.state().slots[0]) ==
              party->game_record(party->state().slots[0]),
          "A save and reload retain the actual pickup and final credit balance");
}

// Modify Character on the party menu (chargen.pas ModifyCharacterMenu),
// through the party and its rules as the party screen's dialog uses them.
void the_party_menu_modifies_a_new_character()
{
    using opengold::rules::CharacterDraft;
    using opengold::rules::ModifyRow;
    using opengold::rules::ModifyStep;
    og::Content content;
    content.game = countdown;
    std::shared_ptr<const opengold::rules::CharacterRules> creation =
        og::character_rules(og::default_aging, countdown);
    opengold::CampaignParty party(og::rules_module(content), creation);
    opengold::RandomState random{31};
    auto made = og::new_buck_rogers_character(Race::tinker, og::Gender::male, Profession::engineer,
                                              countdown, random);
    made.name = "Gizmo";
    const og::GroundRecord record{made, {ground_item(7, 37)}, ground_types()};
    const auto id = party.add_pc(opengold::Character(*creation, og::buck_rogers_draft(record), {}));
    // A shop since it was made: Modify keeps what the record has now.
    auto shopped = record;
    shopped.creature.credits = 250;
    party.keep_game_record(id, og::encode_ground_record(shopped));
    const auto kept_before = party.game_record(id);
    check(party.modifiable(id), "A character at its starting experience may be modified");

    const auto creature_of = [](const CharacterDraft &draft)
    {
        return og::buck_rogers_record_of(draft.rules_data).value().creature;
    };
    const auto to_limit = [&](CharacterDraft draft, ModifyRow row, ModifyStep step)
    {
        for (int n = 0; n < 40; ++n)
        {
            draft = creation->modified(draft, row, step);
        }
        return draft;
    };
    auto draft = party.modify_draft(id);
    check(creation->modify_rows(draft) ==
              std::vector<ModifyRow>{ModifyRow::strength, ModifyRow::dexterity,
                                     ModifyRow::constitution, ModifyRow::intelligence,
                                     ModifyRow::wisdom, ModifyRow::charisma, ModifyRow::tech,
                                     ModifyRow::hit_points},
          "Seven abilities, Tech after Charisma, then the Hit Points");
    check(creation->modify_renames(), "Modify changes the name too");
    check(creature_of(draft).credits == 250, "Modify starts from the record as it is now");
    for (std::size_t n = 0; n < og::buck_rogers_ability_count; ++n)
    {
        const auto ability = static_cast<BuckRogersAbility>(n);
        const auto row = static_cast<ModifyRow>(n);
        const auto range =
            og::buck_rogers_modify_range(Race::tinker, Profession::engineer, ability);
        draft = to_limit(draft, row, ModifyStep::raise);
        check(score(creature_of(draft), ability) == range.highest &&
                  creature_of(draft).current_abilities[n] == range.highest,
              "Each score rises to its race's and career's highest, its current score with it");
        check(creation->modified(draft, row, ModifyStep::raise).rules_data == draft.rules_data,
              "A step past the highest changes nothing");
        draft = to_limit(draft, row, ModifyStep::lower);
        check(score(creature_of(draft), ability) == range.lowest,
              "Each score falls to its race's adjustment + 3 or its career's minimum");
    }

    draft = to_limit(draft, ModifyRow::constitution, ModifyStep::raise);
    draft = to_limit(draft, ModifyRow::hit_points, ModifyStep::raise);
    auto creature = creature_of(draft);
    check(creature.hit_point_maximum == og::buck_rogers_hit_point_maximum(creature) &&
              creature.hit_points == creature.hit_point_maximum,
          "The Hit Points rise to HpMaximum, the character at full health");
    draft = to_limit(draft, ModifyRow::constitution, ModifyStep::lower);
    creature = creature_of(draft);
    check(creature.hit_point_maximum == og::buck_rogers_hit_point_maximum(creature) &&
              creature.hit_points == creature.hit_point_maximum,
          "A Constitution step keeps the Hit Points within its new limits");
    draft = to_limit(draft, ModifyRow::hit_points, ModifyStep::lower);
    creature = creature_of(draft);
    check(creature.hit_point_maximum == og::buck_rogers_hit_point_minimum(creature),
          "The Hit Points fall no lower than HpMinimum");
    check(party.game_record(id) == kept_before, "Nothing is kept until Keep");

    draft = creation->modified(draft, ModifyRow::tech, ModifyStep::raise);
    draft.name = "Sprocket";
    party.modify(id, draft);
    const auto kept = og::buck_rogers_record_of(party.game_record(id)).value();
    const auto &member = party.member(id);
    check(kept.creature.name == "Sprocket" && member.character.sheet().name == "Sprocket",
          "Keep renames the character and its record");
    check(kept.creature.abilities == creature_of(draft).abilities &&
              kept.creature.current_abilities == kept.creature.abilities &&
              kept.creature.hit_point_maximum == creature_of(draft).hit_point_maximum,
          "Keep keeps the scores and Hit Points");
    check(kept.creature.credits == 250 && kept.items.size() == 1 && kept.items[0].quantity == 37,
          "Keep leaves the credits and the gear");
    check(member.vitals.hit_points == kept.creature.hit_points &&
              member.character.creation_data().rules_data == party.game_record(id),
          "The member's Hit Points and creation draft follow the record");

    const auto save = opengold::encode_campaign(party, nullptr, "modify-fixture", countdown);
    const auto loaded =
        opengold::decode_campaign(save, *creation, party.rule_module(), "modify-fixture",
                                  static_cast<const opengold::por::RolfTourSession *>(nullptr));
    opengold::CampaignParty restored(og::rules_module(content), creation);
    restored.restore(loaded.party);
    check(restored.game_record(id) == party.game_record(id) &&
              restored.member(id).character.sheet().name == "Sprocket" &&
              restored.member(id).vitals.hit_points == member.vitals.hit_points,
          "The changes survive a save and a load");

    auto trained = kept;
    trained.creature.experience += 1;
    party.keep_game_record(id, og::encode_ground_record(trained));
    check(!party.modifiable(id), "Experience earned ends Modify");
    opengold::test::rejects(
        [&]
        {
            party.modify(id, party.modify_draft(id));
        },
        "A character with earned experience can't be modified");

    auto npc_made = og::new_buck_rogers_character(Race::terran, og::Gender::female,
                                                  Profession::warrior, countdown, random);
    npc_made.name = "Wilma";
    const og::GroundRecord npc_record{npc_made, {}, ground_types()};
    const auto npc = party.recruit(
        "npc:wilma", opengold::Character(*creation, og::buck_rogers_draft(npc_record), {}));
    check(!party.modifiable(npc), "An NPC is never modified");

    const auto pool_rows =
        og::character_rules(og::default_aging, GoldBoxGame::pool_of_radiance)->modify_rows({});
    check(pool_rows.size() == 7 && std::ranges::find(pool_rows, ModifyRow::tech) == pool_rows.end(),
          "A D&D character has no Tech row");
}

void the_campaign_clock_preserves_the_current_native_record()
{
    // An isolated persistence regression, not an earned-campaign fixture.
    // The draft is deliberately older than the mutable record: the latter
    // must keep its ammunition, XP, skills and gear when a minute passes.
    for (const auto game : {countdown, GoldBoxGame::matrix_cubed})
    {
        og::Content content;
        content.game = game;
        auto module = og::rules_module(std::move(content));
        const og::GroundRecord original{
            made_fighter(Profession::warrior), {ground_item(7, 100)}, ground_types()};
        const auto draft = og::buck_rogers_draft(original);
        const auto sheet = og::buck_rogers_sheet(draft, original, module->identity());
        auto current = original;
        current.items.front().quantity = 37;
        current.items.push_back(ground_item(9, 42));
        current.creature.experience += 1234;
        ++og::level_of(current.creature.skills, Skill::first_aid);
        current.alternate_items = {ground_item(11, 12)};
        opengold::rules::VitalState state{current.creature.hit_points, false,
                                          og::encode_ground_record(current)};
        const auto before = state.resources;
        module->pass_time(state, sheet, 10, 11);
        check(state.resources == before && og::buck_rogers_record_of(state.resources).has_value(),
              "The campaign minute preserves the complete mutable Buck Rogers record");
    }
}

void trained_native_hit_points_survive_campaign_validation()
{
    // Separate adapter fixture: award the exact next-level threshold here
    // to exercise both games' real training, never an earned-route party.
    for (const auto game : {countdown, GoldBoxGame::matrix_cubed})
    {
        og::Content content;
        content.game = game;
        auto module = og::rules_module(std::move(content));
        opengold::RandomState random{9};
        const og::GroundRecord original{
            og::new_buck_rogers_character(Race::terran, og::Gender::female, Profession::warrior,
                                          game, random),
            {ground_item(7, 37)},
            ground_types()};
        const auto sheet =
            og::buck_rogers_sheet(og::buck_rogers_draft(original), original, module->identity());
        auto current = original;
        const auto next =
            og::career_experience_for_level(Profession::warrior, current.creature.level + 1, game);
        check(next.has_value(), "The actual native career offers the next training level");
        current.creature.experience = *next;
        og::train_buck_rogers_character(current.creature, game, random);
        check(current.creature.hit_point_maximum > original.creature.hit_point_maximum,
              "Actual training raises the native maximum beyond its creation sheet");
        opengold::rules::VitalState state{current.creature.hit_points, false,
                                          og::encode_ground_record(current)};
        const auto before = state.resources;
        check(module->hit_point_maximum(sheet, state) == current.creature.hit_point_maximum,
              "Campaign views use the trained native maximum");
        module->validate_character_state(sheet, state);
        check(state.resources == before,
              "Validation preserves the complete trained native record byte for byte");
        ++state.hit_points;
        check(opengold::test::throws(
                  [&]
                  {
                      module->validate_character_state(sheet, state);
                  }),
              "Campaign validation still rejects Hit Points beyond the actual native maximum");
    }
}

void campaign_rest_uses_the_native_record_and_status()
{
    // Separate adapter regression; these changed records are not an
    // earned-campaign party or a substitute for playing an adventure.
    using Status = og::BuckRogersStatus;
    for (const auto game : {countdown, GoldBoxGame::matrix_cubed})
    {
        og::Content content;
        content.game = game;
        auto module = og::rules_module(std::move(content));
        const og::GroundRecord original{
            made_fighter(Profession::warrior), {ground_item(7, 100)}, ground_types()};
        const auto sheet =
            og::buck_rogers_sheet(og::buck_rogers_draft(original), original, module->identity());
        for (const auto status : {Status::okay, Status::unconscious, Status::comatose,
                                  Status::poisoned, Status::dying, Status::dead, Status::gone})
        {
            auto current = original;
            current.items.front().quantity = 37;
            current.items.push_back(ground_item(20));
            current.alternate_items = {ground_item(11, 12, false)};
            current.creature.experience += 1234;
            ++og::level_of(current.creature.skills, Skill::first_aid);
            current.creature.hit_point_maximum = 30;
            current.creature.hit_points = status == Status::okay ? 25 : 0;
            og::set_status(current.creature, status);
            opengold::rules::VitalState state{current.creature.hit_points,
                                              status == Status::dead || status == Status::gone,
                                              og::encode_ground_record(current)};
            module->recover_days(state, sheet, 3);
            const auto healed = og::buck_rogers_record_of(state.resources);
            check(healed.has_value(), "Campaign recovery keeps a native Buck Rogers record");
            const int expected = status == Status::okay          ? 28
                                 : status == Status::unconscious ? 3
                                                                 : 0;
            check(
                state.hit_points == expected && healed->creature.hit_points == expected,
                "Native recovery heals the okay, wakes the unconscious, and leaves other statuses");
            check(og::status_of(healed->creature) ==
                      (status == Status::unconscious ? Status::okay : status),
                  "Recovery preserves every status except waking the unconscious");
            check(healed->creature.hit_point_maximum == 30 &&
                      healed->items.front().quantity == 37 &&
                      healed->creature.experience == current.creature.experience &&
                      healed->creature.skills == current.creature.skills &&
                      br::encode_items(healed->items) == br::encode_items(current.items) &&
                      br::encode_items(healed->alternate_items) ==
                          br::encode_items(current.alternate_items),
                  "Recovery uses the current native maximum and preserves rounds, XP and skills");
            const auto recovered = state.resources;
            module->end_rest(state, sheet);
            check(state.resources == recovered,
                  "Ending a Buck Rogers rest never replaces the native record with spell memory");
        }
    }
}

const opengold::rules::CombatantView &view_of(const opengold::rules::Snapshot &snapshot,
                                              opengold::rules::EntityId id)
{
    return *std::ranges::find(snapshot.combatants, id, &opengold::rules::CombatantView::id);
}

std::optional<opengold::rules::Command> offered(const opengold::rules::CombatSession &session,
                                                std::string_view verb,
                                                opengold::rules::EntityId target = 0)
{
    for (const auto &command : session.legal_commands())
    {
        if (command.verb == verb && (target == 0 || command.target == target))
        {
            return command;
        }
    }
    return std::nullopt;
}

// Ends every turn that is not the member's, until it is, or the fight ends; a
// companion the computer plays is left to it (Quick).
bool to_turn_of(opengold::rules::CombatSession &session, opengold::rules::EntityId id)
{
    for (int turns = 0; turns < 40; ++turns)
    {
        const auto snapshot = session.snapshot();
        if (snapshot.outcome != opengold::rules::Outcome::ongoing)
        {
            return false;
        }
        if (snapshot.actor == id)
        {
            return true;
        }
        const auto next = offered(session, "end");
        if (!session.submit(next ? *next : *offered(session, "quick")))
        {
            return false;
        }
    }
    return false;
}

void a_surrendering_escort_returns_from_a_ground_victory()
{
    using namespace opengold::rules;
    for (const auto game : {countdown, GoldBoxGame::matrix_cubed})
    {
        auto crew = made_fighter(Profession::warrior);
        auto escort = crew;
        escort.companion = 1;
        escort.npc = 128;
        escort.base_movement = 2;
        escort.abilities[static_cast<unsigned>(og::BuckRogersAbility::intelligence)] = 10;
        auto fight = ground_fight({ground_participant(1, Side::party, {1, 1}, crew, {}),
                                   ground_participant(2, Side::party, {1, 3}, escort, {}),
                                   ground_participant(3, Side::opposition, {10, 4}, crew, {})},
                                  55, false, false, game);
        auto &session = *fight.session;
        check(to_turn_of(session, 2), "Morale belongs to the companion's Quick action");
        auto replay = fight.module->restore(session.save());
        const auto quick = *offered(session, "quick");
        check(session.submit(quick) && replay->submit(quick) && replay->save() == session.save(),
              "The native surrender and its approach roll replay identically");
        auto result = view_of(session.snapshot(), 2);
        const auto record = og::buck_rogers_record_of(result.persistent.resources);
        check(record && result.fled && !result.conscious &&
                  result.hit_points == escort.hit_points &&
                  record->creature.hit_points == escort.hit_points &&
                  og::status_of(record->creature) == og::BuckRogersStatus::fleeing &&
                  !record->creature.enabled,
              "The losing escort leaves the field with its native health intact");
        std::array team{og::TeamMember{record->creature, record->items}};
        og::recover_after_fight(team, false);
        check(team[0].character.hit_points == escort.hit_points && team[0].character.enabled &&
                  og::status_of(team[0].character) == og::BuckRogersStatus::okay,
              "The winning team brings its surrendered companion back without needing a clinic");
        escort.hit_points = 4;
        auto foe = ground_fight({ground_participant(1, Side::party, {1, 1}, crew, {}),
                                 ground_participant(2, Side::opposition, {10, 6}, escort, {})},
                                55, false, false, game, {}, {}, {}, 0);
        for (int n = 0; n < 12 && foe.session->snapshot().outcome == Outcome::ongoing; ++n)
        {
            const auto cmd =
                offered(*foe.session, foe.session->snapshot().actor == 2 ? "quick" : "end");
            check(cmd && foe.session->submit(*cmd), "Let the time and morale of the hostile run");
        }
        const auto hostile = view_of(foe.session->snapshot(), 2);
        const auto defeated = og::buck_rogers_record_of(hostile.persistent.resources);
        check(hostile.surrendered && defeated && defeated->creature.hit_points == 0 &&
                  og::status_of(defeated->creature) == og::BuckRogersStatus::unconscious,
              "An opposing companion that surrenders falls unconscious at zero Hit Points");
    }
}

void simultaneous_ground_guards_follow_the_movers_target_list()
{
    using namespace opengold::rules;

    struct Case
    {
        Cell near_cell{6, 4}, far_cell{10, 4};
        std::uint16_t hit_points{100};
        bool reverse_roster{}, mover_last{}, first_misses{}, flying{}, short_range{}, wall{};
        Footprint near_size{};
    };

    for (const auto game : {countdown, GoldBoxGame::matrix_cubed})
    {
        const auto run = [&](Case setup, std::vector<std::string> expected)
        {
            auto runner = made_fighter(Profession::rocket_jock);
            runner.hit_points = runner.hit_point_maximum = setup.hit_points;
            runner.base_armor_class = 70;
            og::level_of(runner.skills, Skill::use_jetpack) = 100;
            auto mover = ground_participant(1, Side::party, {4, 5}, runner, {ground_item(30)});
            auto gunner = made_fighter(Profession::rocket_jock);
            gunner.base_combat = 99;
            auto far = ground_participant(3, Side::opposition, setup.far_cell, gunner,
                                          {ground_item(setup.short_range ? 15 : 9, 10)});
            gunner.base_combat = setup.first_misses ? 0 : 99;
            auto near = ground_participant(2, Side::opposition, setup.near_cell, gunner,
                                           {ground_item(9, 10)});
            near.footprint = setup.near_size;
            near.name = "Near";
            far.name = "Far";
            std::vector<Participant> roster{mover, far, near};
            if (setup.reverse_roster)
            {
                std::swap(roster[1], roster[2]);
            }
            if (setup.mover_last)
            {
                std::rotate(roster.begin(), roster.begin() + 1, roster.end());
            }
            std::vector<Terrain> terrain(96, Terrain::open);
            if (setup.wall)
            {
                terrain[4 * 12 + 8] = Terrain::obstacle;
            }
            auto fight = ground_fight(std::move(roster), 21, true, false, game, std::move(terrain));
            auto &session = *fight.session;
            std::set<EntityId> ready;
            for (int turn = 0; turn < 12; ++turn)
            {
                const auto actor = session.snapshot().actor;
                if (actor == 1 && ready.size() == 2)
                {
                    break;
                }
                const auto command = offered(session, actor == 1 ? "end" : "guard");
                check(command && session.submit(*command),
                      "The two gunners take their guard turns");
                if (actor != 1)
                {
                    ready.insert(actor);
                }
            }
            check(session.snapshot().actor == 1 && ready.size() == 2,
                  "Both guards await the mover");
            if (setup.flying)
            {
                const auto pack = offered(session, "jetpack");
                check(pack && session.submit(*pack), "The mover starts its jetpack");
            }
            const auto before = session.save();
            const auto commands = session.legal_commands();
            const auto step =
                std::ranges::find_if(commands,
                                     [&](const Command &command)
                                     {
                                         return command.verb == (setup.flying ? "land" : "move") &&
                                                command.destination == Cell{4, 4};
                                     });
            check(step != commands.end() && session.submit(*step), "The mover triggers the guards");
            const auto after = session.snapshot();
            const auto log = after.log();
            std::vector<std::string> attackers;
            for (const auto &line : log)
            {
                if (line.ends_with(" strikes from guard."))
                {
                    attackers.push_back(line.substr(0, line.find(' ')));
                }
            }
            check(attackers == expected, "The guards fire in DOS target-list order");
            for (const auto &guard : {near, far})
            {
                const bool fired = std::ranges::find(expected, guard.name) != expected.end();
                const auto record =
                    og::decode_ground_record(view_of(after, guard.id).persistent.resources);
                check(record && !record->items.empty() &&
                          (record->items.front().quantity < 10) == fired,
                      "Only a guard that fired spent rounds");
            }
            if (setup.hit_points == 1)
            {
                check(view_of(after, 1).hit_points <= 0, "The hit disables the mover");
            }
            if (setup.first_misses)
            {
                check(std::ranges::find(log, "Near misses BUCK.") != log.end(),
                      "The second guard fires after the first misses");
            }
            auto replay = fight.module->restore(before);
            check(replay->submit(*step) && replay->save() == session.save(),
                  "Restoring before the move reproduces guard state, ammunition and rolls");
            if (setup.short_range && !setup.flying)
            {
                const auto moves = session.legal_commands();
                const auto approach = std::ranges::find_if(
                    moves,
                    [](const Command &command)
                    {
                        return command.verb == "move" && command.destination == Cell{6, 5};
                    });
                check(approach != moves.end() && session.submit(*approach),
                      "The mover approaches the guard that held its fire");
                const auto later = session.snapshot().log();
                check(std::ranges::count(later, "Far strikes from guard.") == 1 &&
                          std::ranges::count(later, "Near strikes from guard.") == 1,
                      "The waiting guard fires on a later step and the spent guard stays quiet");
            }
        };
        run({.hit_points = 1}, {"Near"});
        run({.hit_points = 1, .reverse_roster = true}, {"Near"});
        run({.hit_points = 1, .first_misses = true}, {"Near", "Far"});
        run({.near_cell = {4, 2}, .far_cell = {2, 4}}, {"Near", "Far"});
        run({.near_cell = {6, 2}, .far_cell = {1, 4}}, {"Far", "Near"});
        run({.near_cell = {6, 2}, .far_cell = {1, 4}, .mover_last = true}, {"Near", "Far"});
        run({.near_cell = {1, 4}, .far_cell = {4, 1}, .near_size = {2, 1}}, {"Near", "Far"});
        run({.wall = true}, {"Near"});
        run({.short_range = true}, {"Near"});
        run({.flying = true, .short_range = true}, {"Near", "Far"});
    }
}

void a_fight_runs_by_the_buck_rogers_rules()
{
    using opengold::rules::Cell;
    using opengold::rules::Side;
    auto buck = made_fighter(Profession::warrior);
    og::level_of(buck.skills, Skill::intimidate) = 50;
    auto trooper = made_fighter(Profession::warrior);
    trooper.hit_points = trooper.hit_point_maximum = 8;
    auto fight = ground_fight({ground_participant(1, Side::party, {2, 2}, buck, {ground_item(2)}),
                               ground_participant(2, Side::opposition, {3, 2}, trooper, {})},
                              41);
    auto &session = *fight.session;
    check(to_turn_of(session, 1), "Buck gets a turn");
    std::set<std::string> verbs;
    for (const auto &command : session.legal_commands())
    {
        verbs.insert(command.verb);
    }
    check(verbs.contains("melee") && verbs.contains("intimidate") && verbs.contains("sprint") &&
              verbs.contains("dodge") && verbs.contains("guard") && verbs.contains("delay") &&
              verbs.contains("end") && !verbs.contains("cast") && !verbs.contains("turn") &&
              !verbs.contains("bandage") && !verbs.contains("jetpack"),
          "The combat menu is Buck Rogers': no spells, turning or AD&D bandaging");
    check(view_of(session.snapshot(), 1).armor_class == 50,
          "The fight shows the ascending Armor Class");
    for (int attack = 0;
         attack < 40 && session.snapshot().outcome == opengold::rules::Outcome::ongoing; ++attack)
    {
        if (!to_turn_of(session, 1))
        {
            break;
        }
        // Once the trooper is down, Buck ends the turn with his attacks left.
        const auto blow = offered(session, "melee", 2);
        session.submit(blow ? *blow : *offered(session, "end"));
    }
    const auto after = session.snapshot();
    check(after.outcome == opengold::rules::Outcome::victory, "Buck beats the trooper");
    const auto left = og::decode_ground_record(view_of(after, 2).persistent.resources);
    check(left && og::status_of(left->creature) != og::BuckRogersStatus::okay &&
              left->creature.hit_points == 0,
          "The fight leaves the trooper's record down, with its status as the original sets it");
    const auto restored = fight.module->restore(session.save());
    check(restored->save() == session.save(), "A Buck Rogers fight saves and restores");
}

void acid_spit_uses_one_percentile_and_only_rolls_damage_on_a_hit()
{
    bool tested_30 = false, tested_31 = false;
    for (unsigned seed = 1; seed < 1000 && !(tested_30 && tested_31); ++seed)
    {
        opengold::RandomState rng{seed}, expected{seed};
        const int chance = opengold::roll_die(expected, 100);
        int damage = 0;
        if (chance <= 30)
        {
            damage = opengold::roll_die(expected, 8);
            damage += opengold::roll_die(expected, 8);
        }
        check(og::acid_spit_damage(rng) == damage && rng == expected,
              "Acid spits hit on 1–30 and draw exactly one 2d8 damage roll on a hit");
        tested_30 |= chance == 30;
        tested_31 |= chance == 31;
    }
    check(tested_30 && tested_31, "Both sides of the native acid hit boundary were tested");
}

void area_weapons_and_clouds_in_a_fight()
{
    using opengold::rules::Side;
    auto gunner = made_fighter(Profession::rocket_jock);
    gunner.base_combat = 60;
    auto trooper = made_fighter(Profession::warrior);
    trooper.hit_points = trooper.hit_point_maximum = 60;
    auto fight = ground_fight(
        {ground_participant(1, Side::party, {1, 4}, gunner, {ground_item(17, 2, true, 10)}),
         ground_participant(2, Side::opposition, {8, 4}, trooper, {})},
        77);
    auto &session = *fight.session;
    check(to_turn_of(session, 1), "The gunner gets a turn");
    check(!offered(session, "ranged", 2) && offered(session, "launch"),
          "A plasma thrower aims at a square, not a creature");
    auto launch = *offered(session, "launch");
    launch.destination = {8, 4};
    bool launched = false;
    for (const auto &command : session.legal_commands())
    {
        if (command.verb == "launch" && command.destination == launch.destination)
        {
            launched = session.submit(command);
            break;
        }
    }
    check(launched, "It launches at the trooper's square");
    const auto after = session.snapshot();
    const auto thrower = og::decode_ground_record(view_of(after, 1).persistent.resources);
    check(thrower && thrower->items.size() == 1 && thrower->items[0].quantity == 1 &&
              !og::readied(thrower->items[0]),
          "It spent a round and must be readied again");
    const auto struck = og::decode_ground_record(view_of(after, 2).persistent.resources);
    check(struck && struck->creature.hit_points < 60, "The blast burns the trooper");
    // viewchar.pas ToggleReadyItem: readying the heavy weapon again ends a turn.
    check(to_turn_of(session, 1) && offered(session, "ready") && !offered(session, "launch"),
          "Next turn the plasma thrower must be readied before it fires again");
    session.submit(*offered(session, "ready"));
    const auto reloaded =
        og::decode_ground_record(view_of(session.snapshot(), 1).persistent.resources);
    check(reloaded && og::readied(reloaded->items[0]) && session.snapshot().actor != 1,
          "Readying it ends the gunner's turn");
    // A chaff grenade's cloud stays in the checkpoint as the fight goes on.
    auto thrower_jock = made_fighter(Profession::rocket_jock);
    thrower_jock.base_combat = 60;
    auto chaffed = ground_fight(
        {ground_participant(1, Side::party, {1, 4}, thrower_jock, {ground_item(37, 2, true, 8)}),
         ground_participant(2, Side::opposition, {8, 4}, trooper, {})},
        78);
    check(to_turn_of(*chaffed.session, 1), "The thrower gets a turn");
    const auto before = chaffed.session->save();
    chaffed.session->submit(*offered(*chaffed.session, "launch"));
    const auto restored = chaffed.module->restore(chaffed.session->save());
    check(restored->save() == chaffed.session->save() && restored->save() != before,
          "The cloud saves and restores with the fight");
}

void a_direct_gas_hit_stays_helpless_across_rounds_and_a_checkpoint()
{
    using namespace opengold::rules;
    auto gunner = made_fighter(Profession::rocket_jock);
    gunner.base_combat = 90;
    auto target = made_fighter(Profession::warrior);
    target.saves[og::ground_save::gas] = 20;
    for (const auto game : {countdown, GoldBoxGame::matrix_cubed})
    {
        auto battle = ground_fight(
            {ground_participant(1, Side::party, {1, 3}, gunner, {ground_item(34, 1, true, 7)}),
             ground_participant(2, Side::opposition, {4, 3}, target, {}),
             ground_participant(3, Side::opposition, {10, 6}, target, {})},
            77, false, false, game);
        auto &session = *battle.session;
        check(to_turn_of(session, 1), "The gas grenade thrower gets a turn");
        const auto commands = session.legal_commands();
        const auto launch = std::ranges::find_if(commands,
                                                 [](const Command &command)
                                                 {
                                                     return command.verb == "launch" &&
                                                            command.destination == Cell{4, 3};
                                                 });
        auto replay = battle.module->restore(session.save());
        check(launch != commands.end() && session.submit(*launch) && replay->submit(*launch) &&
                  replay->save() == session.save(),
              "The gas grenade launch replays exactly");
        auto verify = [](const CombatSession &fight)
        {
            const auto record =
                og::decode_ground_record(view_of(fight.snapshot(), 2).persistent.resources);
            check(record.has_value(), "The direct gas victim keeps its native creature record");
            const auto effect = std::ranges::find(record->effects, og::ground_effect::helpless,
                                                  &og::GroundEffect::code);
            check(effect != record->effects.end() && effect->minutes == 0,
                  "The grenade's direct victim keeps the DOS zero-minute helplessness");
        };
        verify(session);
        replay = battle.module->restore(session.save());
        const unsigned last = session.snapshot().round + 8;
        for (int turns = 0; turns < 50 && session.snapshot().round < last; ++turns)
        {
            const auto end = offered(session, "end");
            check(end && session.submit(*end) && replay->submit(*end),
                  "The rest of the team and opposition hold their positions");
        }
        check(session.snapshot().round >= last && session.save() == replay->save(),
              "Both checkpoint paths play past the longest later cloud-entry duration");
        verify(*replay);
    }
}

// What the combat screen shows of a ground fight: the chaff a grenade lays,
// and a companion Leadership takes off the computer's control, which the
// player commands.
void the_view_shows_chaff_and_led_companions()
{
    using opengold::rules::Side;
    auto thrower = made_fighter(Profession::rocket_jock);
    thrower.base_combat = 60;
    auto trooper = made_fighter(Profession::warrior);
    trooper.hit_points = trooper.hit_point_maximum = 60;
    auto chaffed = ground_fight(
        {ground_participant(1, Side::party, {1, 4}, thrower, {ground_item(37, 1, true, 8)}),
         ground_participant(2, Side::opposition, {4, 4}, trooper, {})},
        78);
    auto &session = *chaffed.session;
    check(to_turn_of(session, 1) && session.snapshot().obscured.empty(),
          "No chaff lies on the field before the grenade");
    std::optional<opengold::rules::Command> at_trooper;
    for (const auto &command : session.legal_commands())
    {
        if (command.verb == "launch" && command.destination == opengold::rules::Cell{4, 4})
        {
            at_trooper = command;
        }
    }
    check(at_trooper && session.submit(*at_trooper), "The grenade is thrown at the trooper");
    const auto after = session.snapshot();
    check(!after.obscured.empty() && std::ranges::all_of(after.obscured,
                                                         [](opengold::rules::Cell cell)
                                                         {
                                                             return std::abs(cell.x - 4) <= 1 &&
                                                                    std::abs(cell.y - 4) <= 1;
                                                         }),
          "The snapshot shows the chaff around the square it landed on");
    check(chaffed.module->restore(session.save())->snapshot().obscured == after.obscured,
          "A restored fight shows the same chaff");
    const auto left = og::decode_ground_record(view_of(after, 1).persistent.resources);
    check(left && left->items.empty(), "The thrown grenade is spent");
    // Aerosol mist shows as chaff does; gas does not.
    for (const auto &[kind, shown] : {std::pair{9, true}, std::pair{7, false}})
    {
        auto clouded = ground_fight(
            {ground_participant(1, Side::party, {1, 4}, thrower, {ground_item(37, 1, true, kind)}),
             ground_participant(2, Side::opposition, {4, 4}, trooper, {})},
            78);
        check(to_turn_of(*clouded.session, 1), "The thrower gets a turn");
        for (const auto &command : clouded.session->legal_commands())
        {
            if (command.verb == "launch" && command.destination == opengold::rules::Cell{4, 4})
            {
                clouded.session->submit(command);
                break;
            }
        }
        check(clouded.session->snapshot().obscured.empty() != shown,
              shown ? "The snapshot shows aerosol mist" : "The snapshot does not show gas");
    }

    auto leader = made_fighter(Profession::rogue);
    og::level_of(leader.skills, Skill::leadership) = 100;
    auto follower = made_fighter(Profession::warrior);
    follower.companion = 1;
    follower.abilities[static_cast<std::size_t>(BuckRogersAbility::intelligence)] = 12;
    auto dull = follower;
    dull.abilities[static_cast<std::size_t>(BuckRogersAbility::intelligence)] = 3;
    auto led = ground_fight({ground_participant(1, Side::party, {1, 3}, leader, {}),
                             ground_participant(2000, Side::party, {1, 5}, follower, {}),
                             ground_participant(2001, Side::party, {1, 6}, dull, {}),
                             ground_participant(2, Side::opposition, {10, 4}, trooper, {})},
                            41);
    const auto led_view = led.session->snapshot();
    check(view_of(led_view, 2000).player_controls_ally && !view_of(led_view, 2000).computer_plays,
          "The player commands the companion Leadership leads");
    check(!view_of(led_view, 2001).player_controls_ally && view_of(led_view, 2001).computer_plays,
          "A companion Leadership cannot lead stays under the computer's control");
    check(!view_of(led_view, 1).player_controls_ally, "The leader is no ally");
    const auto restored = led.module->restore(led.session->save())->snapshot();
    check(view_of(restored, 2000).player_controls_ally && view_of(restored, 2001).computer_plays,
          "A restored fight keeps who was led");
    check(to_turn_of(*led.session, 2000) && offered(*led.session, "move") &&
              offered(*led.session, "end"),
          "The led companion has the whole combat menu on its turn");
}

void medics_and_jetpacks_in_a_fight()
{
    using opengold::rules::Side;
    auto medic = made_fighter(Profession::medic);
    og::level_of(medic.skills, Skill::first_aid) = 20;
    og::level_of(medic.skills, Skill::use_jetpack) = 100;
    auto wounded = made_fighter(Profession::warrior);
    og::set_status(wounded, og::BuckRogersStatus::dying);
    wounded.enabled = 0;
    wounded.hit_points = 0;
    auto trooper = made_fighter(Profession::warrior);
    auto fight = ground_fight({ground_participant(1, Side::party, {2, 2}, medic, {ground_item(30)}),
                               ground_participant(3, Side::party, {2, 3}, wounded, {}),
                               ground_participant(2, Side::opposition, {10, 6}, trooper, {})},
                              5, true);
    auto &session = *fight.session;
    check(to_turn_of(session, 1), "The medic gets a turn");
    check(offered(session, "aid") && offered(session, "jetpack"),
          "Aid for the bleeding teammate next to it, and a jetpack out of doors");
    session.submit(*offered(session, "aid"));
    const auto bandaged =
        og::decode_ground_record(view_of(session.snapshot(), 3).persistent.resources);
    check(bandaged && og::status_of(bandaged->creature) == og::BuckRogersStatus::unconscious,
          "First Aid bandages it without a roll: unconscious, no longer bleeding");
    check(to_turn_of(session, 1), "The medic's next turn");
    session.submit(*offered(session, "jetpack"));
    std::set<std::string> verbs;
    for (const auto &command : session.legal_commands())
    {
        verbs.insert(command.verb);
    }
    check(verbs == std::set<std::string>{"land"}, "In flight it can only land");
    auto land = *offered(session, "land");
    for (const auto &command : session.legal_commands())
    {
        if (command.destination == opengold::rules::Cell{9, 6})
        {
            land = command;
        }
    }
    session.submit(land);
    check(view_of(session.snapshot(), 1).cell == opengold::rules::Cell{9, 6},
          "It lands where it chose");
}

void zero_gravity_and_difficulty_in_a_fight()
{
    using opengold::rules::Side;
    auto floater = made_fighter(Profession::engineer);
    auto trooper = made_fighter(Profession::warrior);
    trooper.hit_points = trooper.hit_point_maximum = 30;
    auto monster = ground_participant(2, Side::opposition, {9, 5}, trooper, {});
    monster.original_strength.hit_points_percent = 50;
    auto fight = ground_fight({ground_participant(1, Side::party, {1, 1}, floater, {}), monster}, 9,
                              false, true);
    auto &session = *fight.session;
    check(view_of(session.snapshot(), 2).hit_points == 15 &&
              view_of(session.snapshot(), 2).max_hit_points == 15,
          "Novice's LOAD MONSTER halves a monster's Hit Points, its maximum with them");
    check(to_turn_of(session, 1), "The engineer gets a turn");
    const auto record =
        og::decode_ground_record(view_of(session.snapshot(), 1).persistent.resources);
    check(record && og::status_of(record->creature) == og::BuckRogersStatus::failed_zero_g,
          "Without Maneuver in Zero-G it fails its roll in zero gravity");
    const auto &log = session.snapshot().log_entries;
    check(std::ranges::any_of(log,
                              [](const opengold::rules::LogEntry &entry)
                              {
                                  return entry.message.source == "{name} fails the Zero-G roll.";
                              }),
          "The log says so");
}

// gdconsts.pas combatTerrain and pathing.pas WalkLine: ground no one can
// cross (cost 255) stops a shot only when its line class is 1; class 2 is
// cover to the shot.
void impassable_ground_lets_shots_across()
{
    using opengold::por::combat_ground;
    using opengold::rules::Cell;
    using opengold::rules::Side;
    using opengold::rules::Terrain;
    check(combat_ground(8) == Terrain::obstacle && combat_ground(92) == Terrain::impassable &&
              combat_ground(79) == Terrain::impassable_cover &&
              combat_ground(46) == Terrain::cover && combat_ground(1) == Terrain::open,
          "The terrain kinds become the rules' ground by cost and line class");
    const auto gunner = made_fighter(Profession::rocket_jock);
    const auto trooper = made_fighter(Profession::warrior);
    const Cell between{3, 4};
    const auto fight_across = [&](Terrain ground)
    {
        std::vector<Terrain> field(96, Terrain::open);
        field[static_cast<std::size_t>(between.y * 12 + between.x)] = ground;
        return ground_fight(
            {ground_participant(1, Side::party, {1, 4}, gunner, {ground_item(9, 10)}),
             ground_participant(2, Side::opposition, {6, 4}, trooper, {})},
            12, false, false, countdown, std::move(field));
    };
    const auto steps_onto = [&](const opengold::rules::CombatSession &session)
    {
        return std::ranges::any_of(session.legal_commands(),
                                   [&](const opengold::rules::Command &command)
                                   {
                                       return command.verb == "move" &&
                                              command.destination == between;
                                   });
    };
    auto open = fight_across(Terrain::open);
    check(to_turn_of(*open.session, 1) && offered(*open.session, "ranged", 2) &&
              steps_onto(*open.session),
          "On open ground the gunner may shoot the trooper or step between");
    for (const auto ground : {Terrain::impassable, Terrain::impassable_cover})
    {
        auto fight = fight_across(ground);
        check(to_turn_of(*fight.session, 1), "The gunner gets a turn");
        check(offered(*fight.session, "ranged", 2).has_value(),
              "A shot crosses ground no one can walk on");
        check(!steps_onto(*fight.session), "No one steps onto that ground");
    }
    auto walled = fight_across(Terrain::obstacle);
    check(to_turn_of(*walled.session, 1) && !offered(*walled.session, "ranged", 2) &&
              !steps_onto(*walled.session),
          "A wall (line class 1) stops both the shot and the step");
}

// gdconsts.pas combatTerrain and cbtacts.pas CombatMoveCreature: a step
// costs its ground's own movement cost (2 half-moves straight, 3 diagonally,
// times it), whatever its line class; line class 2 stays cover to a shot
// across it (pathing.pas WalkLine).
void ground_costs_its_own_movement()
{
    using opengold::por::combat_ground;
    using opengold::por::combat_terrain;
    using opengold::rules::Cell;
    using opengold::rules::Side;
    using opengold::rules::Terrain;
    for (unsigned kind = 1; kind <= opengold::por::combat_terrain_kinds; ++kind)
    {
        const auto terrain = combat_terrain(kind);
        const bool cover = terrain.line_class == 2;
        const auto expected = terrain.line_class == 1 ? Terrain::obstacle
                              : terrain.cost == 255
                                  ? (cover ? Terrain::impassable_cover : Terrain::impassable)
                              : cover ? Terrain::cover
                                      : Terrain::open;
        check(combat_ground(kind) == expected, "Kind " + std::to_string(kind) +
                                                   " is walled, impassable, cover or open by its "
                                                   "line class and cost alone");
    }
    const auto arena = opengold::por::buck_rogers_battlefield(
        opengold::por::GeoMap{}, 8, 8, opengold::por::mars_wilderness, 64, 3, 7, 255);
    const auto &costs = arena.field.geometry.move_cost;
    check(costs.size() == arena.field.geometry.buck_terrain.size(),
          "The arena has a cost for every square");
    for (std::size_t n = 0; n < costs.size(); ++n)
    {
        check(costs[n] == combat_terrain(arena.field.geometry.buck_terrain[n]).cost,
              "Each square costs what its kind of terrain costs");
    }
    const auto runner = made_fighter(Profession::warrior);
    auto trooper = made_fighter(Profession::warrior);
    trooper.hit_points = trooper.hit_point_maximum = 200;
    const Cell onto{5, 4};
    for (const auto ground : {Terrain::open, Terrain::cover})
    {
        for (std::uint8_t cost = 1; cost <= 4; ++cost)
        {
            std::vector<Terrain> field(96, Terrain::open);
            std::vector<std::uint8_t> cost_of(96, 1);
            field[static_cast<std::size_t>(onto.y * 12 + onto.x)] = ground;
            cost_of[static_cast<std::size_t>(onto.y * 12 + onto.x)] = cost;
            auto fight =
                ground_fight({ground_participant(1, Side::party, {4, 4}, runner, {}),
                              ground_participant(2, Side::opposition, {11, 7}, trooper, {})},
                             21, false, false, countdown, std::move(field), std::move(cost_of));
            auto &session = *fight.session;
            check(to_turn_of(session, 1), "The runner gets a turn");
            const int before = view_of(session.snapshot(), 1).movement_feet;
            std::optional<opengold::rules::Command> step;
            for (const auto &command : session.legal_commands())
            {
                if (command.verb == "move" && command.destination == onto)
                {
                    step = command;
                }
            }
            check(step && session.submit(*step), "The runner steps onto the square");
            check(before - view_of(session.snapshot(), 1).movement_feet == 5 * cost,
                  "A straight step onto ground costing " + std::to_string(cost) +
                      " spends that many times 2 half-moves");
        }
    }
    // With the game's Original movement option off, it costs a plain step.
    std::vector<std::uint8_t> dear(96, 1);
    dear[static_cast<std::size_t>(onto.y * 12 + onto.x)] = 4;
    auto plain = ground_fight({ground_participant(1, Side::party, {4, 4}, runner, {}),
                               ground_participant(2, Side::opposition, {11, 7}, trooper, {})},
                              21, false, false, countdown, {}, std::move(dear));
    plain.module->move_as_the_original(false);
    plain.session = plain.module->restore(plain.session->save());
    check(to_turn_of(*plain.session, 1), "The runner gets a turn");
    const int before = view_of(plain.session->snapshot(), 1).movement_feet;
    for (const auto &command : plain.session->legal_commands())
    {
        if (command.verb == "move" && command.destination == onto)
        {
            check(plain.session->submit(command), "The runner steps onto ground costing 4");
            break;
        }
    }
    check(before - view_of(plain.session->snapshot(), 1).movement_feet == 5,
          "Original movement off: ground costing 4 spends a plain step");
    const auto gunner = made_fighter(Profession::rocket_jock);
    int open_hits = 0, cover_hits = 0;
    bool only_across_cover = false;
    for (std::uint64_t seed = 1; seed <= 60; ++seed)
    {
        const auto hit_across = [&](Terrain ground)
        {
            std::vector<Terrain> field(96, Terrain::open);
            field[static_cast<std::size_t>(onto.y * 12 + onto.x)] = ground;
            auto fight = ground_fight(
                {ground_participant(1, Side::party, {1, 4}, gunner, {ground_item(9, 10)}),
                 ground_participant(2, Side::opposition, {8, 4}, trooper, {})},
                seed, false, false, countdown, std::move(field), std::vector<std::uint8_t>(96, 1));
            auto &session = *fight.session;
            check(to_turn_of(session, 1), "The gunner gets a turn");
            const auto shot = offered(session, "ranged", 2);
            check(shot && session.submit(*shot), "It shoots across the square");
            return view_of(session.snapshot(), 2).hit_points < 200;
        };
        const bool open = hit_across(Terrain::open), covered = hit_across(Terrain::cover);
        open_hits += open ? 1 : 0;
        cover_hits += covered ? 1 : 0;
        only_across_cover = only_across_cover || (covered && !open);
    }
    check(cover_hits < open_hits && !only_across_cover,
          "Cover costing one step still makes the trooper harder to hit");
}

// The rest of the original's way of moving (cbtmap.pas ProbeDirection,
// combatai.pas AiCanStep, the move menu in combat.pas): a diagonal step may
// pass a wall's corner, the computer steps only while it keeps some
// movement, and a half-move left as a move ends is lost.
void the_original_way_of_moving()
{
    using opengold::rules::Cell;
    using opengold::rules::Side;
    using opengold::rules::Terrain;
    const auto steps_to = [](const opengold::rules::CombatSession &session, Cell cell)
    {
        for (const auto &command : session.legal_commands())
        {
            if (command.verb == "move" && command.destination == cell)
            {
                return std::optional{command};
            }
        }
        return std::optional<opengold::rules::Command>{};
    };
    auto runner = made_fighter(Profession::warrior);
    const auto trooper = made_fighter(Profession::warrior);
    std::vector<Terrain> walls(96, Terrain::open);
    walls[1] = walls[12] = Terrain::obstacle;
    auto walled = ground_fight({ground_participant(1, Side::party, {0, 0}, runner, {}),
                                ground_participant(2, Side::opposition, {11, 7}, trooper, {})},
                               21, false, false, countdown, std::move(walls));
    check(to_turn_of(*walled.session, 1) && steps_to(*walled.session, {1, 1}),
          "Walled in on two sides, the runner steps out between the walls' corners");
    runner.base_movement = 6;
    auto moving = ground_fight({ground_participant(1, Side::party, {0, 0}, runner, {}),
                                ground_participant(2, Side::opposition, {11, 7}, trooper, {})},
                               21);
    auto &session = *moving.session;
    check(to_turn_of(session, 1), "The runner gets a turn");
    const auto move = steps_to(session, {4, 3});
    check(move && session.submit(*move),
          "Three diagonal steps and a straight one: 11 of its 12 half-moves");
    check(view_of(session.snapshot(), 1).movement_feet == 0, "The half-move left is lost");
    auto walker = made_fighter(Profession::warrior);
    walker.base_movement = 3;
    auto chase = ground_fight({ground_participant(1, Side::party, {11, 4}, runner, {}),
                               ground_participant(2, Side::opposition, {0, 4}, walker, {})},
                              21);
    check(to_turn_of(*chase.session, 2), "The walker gets a turn");
    const auto quick = offered(*chase.session, "quick");
    check(quick && chase.session->submit(*quick), "The computer plays it");
    check(view_of(chase.session->snapshot(), 2).cell == Cell{2, 4},
          "Movement 3 walks two squares: the computer keeps its last 2 half-moves");
}

std::optional<std::filesystem::path> files_of(GoldBoxGame game)
{
    const auto folder = opengold::test::installed_game_folder(game);
    if (!std::filesystem::exists(folder / "SHIPS.DAX"))
    {
        std::cout << opengold::game_title(game) << "'s files are not here; they are not read.\n";
        return std::nullopt;
    }
    return folder;
}

Bytes file_bytes(const std::filesystem::path &path)
{
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), {}};
}

Bytes record_of(const std::filesystem::path &path, unsigned id)
{
    const auto archive = opengold::decode_dax_archive(file_bytes(path));
    check(static_cast<bool>(archive), path.filename().string() + " is an archive");
    const auto found = std::find_if(archive.records.begin(), archive.records.end(),
                                    [id](const opengold::DaxRecord &record)
                                    {
                                        return record.id == id;
                                    });
    check(found != archive.records.end(), path.filename().string() + " holds the record");
    return found->bytes;
}

void native_quick_equips_and_aims_for_both_sides(GoldBoxGame game)
{
    using namespace opengold::rules;
    using og::readied;
    enum class Scene
    {
        melee,
        ammunition,
        heavy,
        area,
        no_aim
    };
    for (const auto side : {Side::party, Side::opposition})
    {
        const auto enemy = side == Side::party ? Side::opposition : Side::party;
        for (const auto scene :
             {Scene::melee, Scene::ammunition, Scene::heavy, Scene::area, Scene::no_aim})
        {
            auto gunner = made_fighter(Profession::warrior);
            gunner.base_combat = 100;
            gunner.abilities.fill(12);
            gunner.base_movement = 12;
            gunner.unarmed_dice_count = {1, 0};
            gunner.unarmed_dice_sides = {2, 0};
            gunner.unarmed_damage_bonus = {};
            auto other = made_fighter(Profession::warrior);
            other.hit_points = other.hit_point_maximum = 200;
            std::vector<br::Item> inventory;
            Cell gun{2, 3}, victim{3, 3};
            if (scene == Scene::melee)
                inventory = {ground_item(2, 0, false), ground_item(22, 0, false),
                             ground_item(24, 0, false)};
            if (scene == Scene::ammunition)
                inventory = {ground_item(9, 0, true), ground_item(7, 20, false)};
            if (scene == Scene::heavy)
            {
                inventory = {ground_item(17, 3, false, 10)};
                victim = {7, 3};
            }
            if (scene == Scene::area)
            {
                inventory = {ground_item(33, 2, true, 6)};
                victim = {5, 2};
            }
            if (scene == Scene::no_aim)
            {
                inventory = {ground_item(33, 2, true, 6), ground_item(2, 0, false)};
                gun = {5, 3};
                victim = {6, 3};
            }
            std::vector<Participant> group{ground_participant(1, side, gun, gunner, inventory),
                                           ground_participant(2, enemy, victim, other, {})};
            if (scene == Scene::area)
            {
                group.push_back(ground_participant(3, enemy, {5, 4}, other, {}));
                group.push_back(ground_participant(4, side, {3, 3}, other, {}));
            }
            if (scene == Scene::no_aim)
                group.push_back(ground_participant(3, side, {7, 3}, other, {}));
            auto battle = ground_fight(std::move(group), 77, false, false, game);
            auto &session = *battle.session;
            check(to_turn_of(session, 1), "The native actor gets a turn");
            const auto quick = offered(session, "quick");
            auto replay = battle.module->restore(session.save());
            check(
                quick && session.submit(*quick) && replay->submit(*quick) &&
                    session.save() == replay->save(),
                "Quick and hostile native choices replay with identical random state and equipment");
            const auto state = session.snapshot();
            const auto record =
                og::decode_ground_record(view_of(state, 1).persistent.resources).value();
            const auto &items = record.items;
            if (scene == Scene::melee)
                check(readied(items[0]) && !readied(items[1]) && readied(items[2]) &&
                          view_of(state, 2).hit_points < 200,
                      "An unarmed actor equips its melee weapon and best armor before attacking");
            if (scene == Scene::ammunition)
                check(!readied(items[0]) && readied(items[1]) && items[0].quantity == 0 &&
                          items[1].quantity < 20,
                      "An empty laser is put away and the alternate gun spends its own ammunition");
            if (scene == Scene::heavy)
            {
                check(readied(items[0]) && items[0].quantity == 3 &&
                          view_of(state, 2).hit_points == 200 && state.actor != 1 &&
                          std::ranges::any_of(state.log_entries,
                                              [](const LogEntry &line)
                                              {
                                                  return line.message.source ==
                                                         "{name} readies a heavy weapon.";
                                              }),
                      "Readying a heavy weapon hands over the turn without firing");
                check(to_turn_of(session, 1) && session.submit(*offered(session, "quick")),
                      "The heavy weapon fires on a subsequent turn");
                const auto later = session.snapshot();
                const auto used =
                    og::decode_ground_record(view_of(later, 1).persistent.resources).value();
                check(!readied(used.items[0]) && used.items[0].quantity == 2 &&
                          view_of(later, 2).hit_points < 200,
                      "A fired heavy weapon spends one round and must be readied again");
            }
            if (scene == Scene::area)
                check(view_of(state, 2).hit_points < 200 && view_of(state, 3).hit_points < 200 &&
                          view_of(state, 4).hit_points == 200 && items[0].quantity == 1,
                      "The chosen empty aim hits both separated enemies and spares the ally");
            if (scene == Scene::no_aim)
                check(items[0].quantity == 2 && !readied(items[0]) && readied(items[1]) &&
                          view_of(state, 2).hit_points < 200 && view_of(state, 3).hit_points == 200,
                      "With no useful aim, the actor keeps its grenade and attacks with a blade");
        }
    }
}

void native_blast_changes_terrain_and_the_first_eligible_companion(GoldBoxGame game)
{
    using namespace opengold;
    using namespace opengold::rules;
    using por::buck_rogers_tile_frame;
    const auto folder = files_of(game);
    if (!folder)
    {
        return;
    }
    const auto retail = load_campaign(*folder, game).resources();
    const auto &art = retail->buck_rogers_tile_sets.at("MARSCOM.DAX");
    check(art.size() > 34 && art[25].rgba != art[33].rgba,
          "The installed combat set has distinct pictures for original and blasted cover");
    const auto area = por::buck_rogers_battlefield({}, 8, 8, por::mars_wilderness, 64, 1, 1,
                                                   static_cast<unsigned>(art.size()));
    const auto &arena = area.field.geometry;
    const auto native = std::ranges::find(arena.buck_terrain, 94);
    check(native != arena.buck_terrain.end() &&
              area.field.tiles[static_cast<std::size_t>(native - arena.buck_terrain.begin())] == 25,
          "The original arena builder places native 94 with its installed Mars combat frame");
    const auto slot = [](int x, int y)
    {
        return static_cast<std::size_t>(y * 12 + x);
    };
    constexpr Cell aim{4, 3}, starting{3, 4};
    auto gunner = made_fighter(Profession::rocket_jock);
    gunner.base_combat = 100;
    auto soldier = made_fighter(Profession::warrior);
    soldier.hit_points = soldier.hit_point_maximum = 120;
    enum class Scene
    {
        ordinary,
        no_escape,
        dazzle,
        behind_wall,
        plasma
    };
    bool seen_paired = false, seen_unpaired = false;
    for (const auto scene :
         {Scene::ordinary, Scene::no_escape, Scene::dazzle, Scene::behind_wall, Scene::plasma})
    {
        for (unsigned seed = 1; seed <= (scene == Scene::ordinary ? 40u : 1u); ++seed)
        {
            std::vector<std::uint8_t> tiles(96, 45);
            if (scene == Scene::no_escape)
            {
                for (int y = 0; y < 8; ++y)
                    for (int x = 0; x < 12; ++x)
                        if (std::abs(x - aim.x) > 1 || std::abs(y - aim.y) > 1)
                            tiles[slot(x, y)] = 8;
            }
            tiles[slot(4, 2)] = *native;
            tiles[slot(5, 2)] = 118;
            tiles[slot(8, 1)] = 94;
            if (scene == Scene::behind_wall)
            {
                tiles[slot(5, 2)] = 45; // Do not put a vertical blast transition above this wall.
                tiles[slot(5, 3)] = 8;
                tiles[slot(6, 3)] = 94;
            }
            const bool dazzle = scene == Scene::dazzle;
            const auto weapon = dazzle                        ? ground_item(36, 1, true, 5)
                                : scene == Scene::behind_wall ? ground_item(18, 2, true, 11)
                                : scene == Scene::plasma      ? ground_item(17, 2, true, 10)
                                                              : ground_item(33, 1, true, 6);
            auto ally = ground_participant(2, Side::party, starting, soldier, {});
            auto record = og::decode_ground_record(ally.character_profile).value();
            record.effects.push_back({og::ground_effect::unkillable, 0, 0});
            ally.character_profile = og::encode_ground_record(record);
            std::vector<Participant> participants{
                ground_participant(1, Side::party,
                                   scene == Scene::no_escape ? Cell{3, 3} : Cell{1, 3}, gunner,
                                   {weapon}),
                ally, ground_participant(3, Side::opposition, aim, soldier, {})};
            if (scene == Scene::behind_wall)
                participants.push_back(
                    ground_participant(4, Side::opposition, {6, 3}, soldier, {}));
            auto battle =
                ground_fight(std::move(participants), seed, false, false, game, {}, {}, tiles);
            auto &session = *battle.session;
            check(to_turn_of(session, 1), "The equipped shooter can take the blast test turn");
            const auto commands = session.legal_commands();
            const auto launch =
                std::ranges::find_if(commands,
                                     [&](const Command &c)
                                     {
                                         return c.verb == "launch" && c.destination == aim;
                                     });
            if (scene == Scene::ordinary && seed == 1)
            {
                const auto saved = session.save();
                const auto extension = saved.rfind("12:BUCKTERRAIN1");
                check(extension != std::string::npos &&
                          saved.find("OGORIGINALCOMBAT 34") != std::string::npos,
                      "The native arena has its own internal checkpoint format");
                bool refused = false;
                try
                {
                    auto missing = battle.module->restore(saved.substr(0, extension));
                }
                catch (const std::runtime_error &)
                {
                    refused = true;
                }
                check(refused, "A format 34 checkpoint without terrain is truncated");
                constexpr std::string_view old_checkpoint =
#include "fixtures/buck-ground-checkpoint-32.inc"
                    ;
                const auto legacy = battle.module->restore(old_checkpoint);
                check(
                    legacy->save() == old_checkpoint &&
                        legacy->snapshot().battlefield.buck_terrain.empty() &&
                        legacy->snapshot().battlefield.move_cost ==
                            std::vector<std::uint8_t>(96, 1),
                    "The actual format 32 writer's checkpoint preserves costs and cover byte for byte");
            }
            auto replay = battle.module->restore(session.save());
            check(launch != commands.end() && session.submit(*launch) && replay->submit(*launch) &&
                      replay->save() == session.save(),
                  "Terrain, leap, random state and damage replay identically");
            const auto out = session.snapshot();
            const auto &board = out.battlefield;
            check(battle.module->restore(session.save())->save() == session.save(),
                  "A post-blast checkpoint retains the changed board");
            check(board.buck_terrain[slot(8, 1)] == 94,
                  "Out-of-range native terrain remains intact");
            if (dazzle)
            {
                check(board.buck_terrain == tiles && view_of(out, 2).cell == starting,
                      "Dazzle skips the terrain scan and the companion's leap");
                continue;
            }
            check(
                board.buck_terrain[slot(4, 2)] == 131 && board.move_cost[slot(4, 2)] == 2 &&
                    board.at({4, 2}) == Terrain::open &&
                    buck_rogers_tile_frame(board.buck_terrain[slot(4, 2)], 1,
                                           static_cast<unsigned>(art.size())) == 33 &&
                    view_of(out, 3).hit_points < 120,
                "All three native blast kinds change 94 to 131, removing cover and updating cost and frame");
            if (scene == Scene::ordinary)
            {
                check(
                    view_of(out, 2).cell == Cell{2, 4} && view_of(out, 2).hit_points == 120,
                    "The first eligible companion leaps to the first nearest empty exit before damage");
                if (board.buck_terrain[slot(5, 2)] == 146)
                {
                    seen_paired = true;
                    check(board.buck_terrain[slot(5, 3)] == 147 ||
                              board.buck_terrain[slot(5, 3)] == 153,
                          "The paired conversion also rewrites the native square below");
                }
                else
                {
                    seen_unpaired = true;
                    check(board.buck_terrain[slot(5, 2)] == 152 &&
                              board.buck_terrain[slot(5, 3)] == 45,
                          "The unpaired variant leaves the lower square intact");
                }
                if (seen_paired && seen_unpaired)
                {
                    break;
                }
            }
            if (scene == Scene::no_escape)
                check(view_of(out, 2).cell == starting && view_of(out, 2).hit_points < 120,
                      "A companion with no empty exit is among the ordinary blast targets");
            if (scene == Scene::behind_wall)
                check(
                    board.buck_terrain[slot(6, 3)] == 131 && view_of(out, 4).hit_points == 120,
                    "Native terrain changes across a wall while the wall protects the creature there");
        }
    }
    check(seen_paired && seen_unpaired, "Both native terrain variants were exercised");
}

void buck_aftermath_asks_before_consuming_a_patients_antidote(GoldBoxGame game)
{
    using namespace opengold;
    using namespace opengold::por;
    using Status = og::BuckRogersStatus;
    const auto folder = files_of(game);
    if (!folder)
    {
        return;
    }
    const auto retail = load_campaign(*folder, game).resources();
    enum class Case
    {
        decline_then_accept,
        accept_first,
        no_dose,
        skilled_medic,
        ordinary_wounds,
        healthy,
        skip
    };
    for (const auto setup : {Case::decline_then_accept, Case::accept_first, Case::no_dose,
                             Case::skilled_medic, Case::ordinary_wounds, Case::healthy, Case::skip})
    {
        BuckGearVisit visit(game);
        *visit.town = *retail;
        const bool poison = setup != Case::ordinary_wounds && setup != Case::healthy;
        const bool offers_dose = setup == Case::decline_then_accept || setup == Case::accept_first;
        visit.add("Patient A", 0, 1, {});
        visit.add("Doc", 0, 1,
                  setup == Case::no_dose ? std::vector<br::Item>{}
                                         : std::vector{ground_item(og::antidote_type, 1, false)});
        visit.add("Patient B", 0, 1, {});
        std::vector<og::TeamMember> native;
        for (unsigned n = 0; n < 3; ++n)
        {
            auto record = visit.record(n);
            auto &c = record.creature;
            c.skills.fill(0);
            c.hit_points = c.hit_point_maximum = 40;
            if (n == 1)
            {
                if (setup != Case::no_dose)
                {
                    c.career = og::record_career(Profession::medic);
                }
                if (setup == Case::skilled_medic)
                {
                    c.skills[static_cast<unsigned>(og::Skill::treat_poisoning) - 1] = 100;
                }
                if (setup == Case::ordinary_wounds || setup == Case::skilled_medic)
                {
                    c.skills[static_cast<unsigned>(og::Skill::treat_light_wounds) - 1] = 100;
                }
            }
            else if (poison)
            {
                og::poison_kills(c);
            }
            else if (setup == Case::ordinary_wounds && n == 0)
            {
                c.hit_points = 3;
            }
            visit.party->keep_game_record(visit.party->state().slots[n],
                                          og::encode_ground_record(record));
            native.push_back(og::ground_team_member(record));
        }

        const unsigned icon = retail->buck_rogers_icons.at(1).at(2);
        // LOAD MONSTER and COMBAT are the real campaign entry points. The
        // public resolution receives a finished battle with one downed enemy.
        Bytes body{0x09,
                   0,
                   static_cast<std::uint8_t>(setup == Case::skip),
                   1,
                   0x80,
                   0x4B,
                   0x0B,
                   0,
                   35,
                   0,
                   1,
                   0,
                   static_cast<std::uint8_t>(icon),
                   0x24,
                   0};
        if (game == GoldBoxGame::matrix_cubed)
        {
            body[8] = 42;
        }
        visit.start(body);
        check(visit.session->snapshot().phase == TourPhase::combat,
              "The installed script starts a native battle: " +
                  visit.session->snapshot().diagnostic);
        rules::Snapshot won;
        won.identity = visit.party->identity();
        won.outcome = rules::Outcome::victory;
        rules::CombatantView defeated;
        defeated.id = 1000;
        defeated.side = rules::Side::opposition;
        defeated.dead = true;
        won.combatants.push_back(defeated);
        check(visit.session->resolve_combat(won), "The host resolves the ground battle");
        auto shown = visit.session->snapshot();
        if (setup == Case::skip)
        {
            check(shown.dialogue.find("antidote") == std::string::npos &&
                      og::status_of(visit.record(0).creature) == Status::poisoned &&
                      visit.record(1).items.size() == 1,
                  "The script's skip-treatment bit bypasses both treatment and reporting");
            continue;
        }

        og::ShipCombatEnd end;
        end.crew = native;
        end.treatment_pending = true;
        RandomState ship_dice{55};
        auto ship = follow_ship_fight(game, end, {}, ship_dice);
        if (offers_dose)
        {
            check(shown.choices == std::vector<std::string>{"Yes", "No"} &&
                      shown.dialogue.find("Patient A") != std::string::npos &&
                      shown.dialogue.find("Doc") != std::string::npos && ship.medical_care &&
                      ship.medical_care->offer()->patient == 0 &&
                      ship.medical_care->offer()->carrier == 1,
                  "Ground and ship both offer the first patient's named carrier with Yes first");
            const auto first_ticket = shown.continue_ticket;
            const bool accept = setup == Case::accept_first;
            visit.choose(accept ? "Yes" : "No");
            check(answer_ship_antidote(game, ship, {}, ship_dice, accept),
                  "Ship care accepts one decision");
            check(!visit.session->choose(first_ticket, 0),
                  "A repeated answer to the first patient is stale");
            if (!accept)
            {
                check(visit.session->snapshot().dialogue.find("Patient B") != std::string::npos &&
                          ship.medical_care && ship.medical_care->offer()->patient == 2,
                      "Declining preserves the single dose for the second patient");
                visit.choose("Yes");
                check(answer_ship_antidote(game, ship, {}, ship_dice, true),
                      "The second patient's decision is applied");
            }
            const unsigned treated = accept ? 0 : 2, lost = accept ? 2 : 0;
            check(og::status_of(visit.record(treated).creature) == Status::unconscious &&
                      og::status_of(visit.record(lost).creature) == Status::comatose &&
                      og::status_of(ship.end.crew[treated].character) == Status::unconscious &&
                      og::status_of(ship.end.crew[lost].character) == Status::comatose &&
                      visit.record(1).items.empty() && ship.end.crew[1].items.empty(),
                  "The same single dose cures the chosen patient in ground and ship outcomes");
        }
        shown = visit.session->snapshot();
        check(shown.choices == std::vector<std::string>{"Continue"} && ship.treatment &&
                  !ship.medical_care,
              "The calculated ground report precedes booty and ship treatment is complete");
        if (setup == Case::healthy || setup == Case::no_dose)
        {
            check(shown.dialogue.find(setup == Case::healthy
                                          ? "No injuries were sustained."
                                          : "No medics are available.") != std::string::npos,
                  "The report distinguishes an uninjured team and no available medic");
        }
        if (setup == Case::ordinary_wounds)
        {
            const auto gained = visit.record(0).creature.hit_points - 3;
            check(
                gained > 0 &&
                    shown.dialogue.find("Doc heals Patient A for " + std::to_string(gained) +
                                        ".") != std::string::npos,
                "The ordinary medical report gives the named medic, patient and actual restored HP");
        }
        if (setup == Case::skilled_medic)
        {
            check(visit.record(1).items.size() == 1 && ship.end.crew[1].items.size() == 1 &&
                      shown.dialogue.find("Doc cures Patient A's poison.") != std::string::npos &&
                      shown.dialogue.find("Doc heals Patient A for ") != std::string::npos,
                  "Successful medical checks treat poison and wounds without using a dose");
        }
        const auto previous = ship_dice;
        check(!answer_ship_antidote(game, ship, {}, ship_dice, true) && ship_dice == previous,
              "A completed treatment report neither rerolls nor spends a dose");
        const auto report_ticket = shown.continue_ticket;
        visit.choose("Continue");
        check(!visit.session->choose(report_ticket, 0) &&
                  visit.session->snapshot().choices != shown.choices,
              "Acknowledging the ground report advances once to the postbattle menu or script");
    }
}

// Run the shipped LOAD/SAVE, LOAD/PRINT and SKILL CHECK/LOAD/XP sequences.
// The fixture supplies their already-chosen branch and captures native cells
// between instructions so two incorrect slot translations cannot cancel out.
void buck_scripts_walk_the_occupied_party(GoldBoxGame game)
{
    using namespace opengold;
    using namespace opengold::por;
    const auto folder = files_of(game);
    if (!folder)
    {
        return;
    }
    const bool matrix = game == GoldBoxGame::matrix_cubed;
    const auto scene = record_of(*folder / (matrix ? "ECL1.DAX" : "ECL4.DAX"), matrix ? 32 : 64);
    const auto hail = record_of(*folder / (matrix ? "ECL1.DAX" : "ECL2.DAX"), matrix ? 19 : 34);
    const auto &memory = ecl_memory(game);
    const auto append = [&](Bytes &body, const Bytes &record, unsigned address, std::size_t count)
    {
        const auto first = address - memory.origin + memory.record_header_size;
        check(first + count <= record.size(), "Script fixture slice is in its installed record");
        body.insert(body.end(), record.begin() + first, record.begin() + first + count);
    };
    for (const bool sparse : {false, true})
    {
        BuckGearVisit visit(game);
        visit.add("First", 0, 1, {});
        if (sparse)
        {
            visit.add("Leaves", 0, 1, {});
        }
        visit.add("Second", 0, 1, {});
        const unsigned place = sparse ? 2 : 1;
        if (sparse)
        {
            visit.party->remove(visit.party->state().slots[1]);
        }
        auto expert = visit.record(place);
        auto first_member = visit.record(0);
        // The shipped hail checks skill 74, corrected at the actual hail
        // address to 76. The copied sequence has the same unique expert.
        for (const auto number : {74u, 76u})
        {
            expert.creature.skills[number - 1] = 200;
            first_member.creature.skills[number - 1] = 0;
        }
        visit.party->keep_game_record(visit.party->state().slots[0],
                                      og::encode_ground_record(first_member));
        visit.party->keep_game_record(visit.party->state().slots[place],
                                      og::encode_ground_record(expert));
        const auto initial_xp = expert.creature.experience;
        // 7F79 holds the observer's occupied ordinal. Capture the selected
        // place, first letter of the native name and the failed LOAD's status.
        Bytes body{0x09, 0, 1, 1, 0x79, 0x7F};
        if (matrix)
        {
            append(body, scene, 0x8C1B, 9); // LOAD 1; zero the four-byte wallet
        }
        else
        {
            append(body, scene, 0x9594, 8); // LOAD observer; PRINT current name
        }
        body.insert(body.end(), {0x09, 1,    0xB1, 0x7E, 1,    0x80, 0x7F, 0x09, 1,    0,    0x7C,
                                 1,    0x81, 0x7F, 0x0A, 0,    127,  0x09, 1,    0,    0x7D, 1,
                                 0x82, 0x7F, 0x09, 1,    0,    0x7C, 1,    0x83, 0x7F, 0x0A, 0,
                                 0x81, 0x09, 1,    0,    0x7D, 1,    0x84, 0x7F, 0x09, 0,    1,
                                 1,    0x7A, 0x7F, 0x09, 0,    1,    1,    0x7B, 0x7F});
        const unsigned check_address = matrix ? 0x932E : 0x8DE8;
        append(body, hail, check_address, 9);      // SKILL CHECK
        append(body, hail, check_address + 20, 9); // LOAD selected expert; grant 100 XP
        body.insert(body.end(), {0x39, 0x80, 0, 0x09, 1, 0xB1, 0x7E, 1, 0x85, 0x7F, 0});
        visit.start(body);
        const auto cell = [&](std::uint16_t address)
        {
            return visit.session->script_variable(EclAddress{address});
        };
        check(cell(0x7F80) == 1 && cell(0x7F81) == 'S',
              "The fixed native ordinal selects the second occupied member and its name");
        check(cell(0x7F82) == 0 && cell(0x7F83) == 'S' && cell(0x7F84) == 1,
              "An invalid LOAD masks only status; a high-bit LOAD restores the selected record");
        check(visit.record(0).creature.credits == 7 &&
                  visit.record(place).creature.credits == (matrix ? 0u : 7u),
              "The Matrix robbery empties precisely the second remaining member's wallet");
        check(cell(0x7F7A) == 1 && visit.record(place).creature.experience == initial_xp + 100 &&
                  visit.record(0).creature.experience == first_member.creature.experience,
              "The hail reports and credits the expert: ordinal " + std::to_string(cell(0x7F7A)) +
                  ", XP " + std::to_string(visit.record(place).creature.experience) +
                  ", first XP " + std::to_string(visit.record(0).creature.experience) + ", " +
                  visit.session->snapshot().diagnostic);
        check(visit.session->snapshot().choosing_member, "The fixture reaches WHO");
        visit.choose("Second");
        visit.session->advance(0);
        check(cell(0x7F85) == 1 && visit.party->state().selected_slot.index == place,
              "WHO selected ordinal " + std::to_string(cell(0x7F85)) + ", physical slot " +
                  std::to_string(visit.party->state().selected_slot.index) +
                  ", expected 1/" + std::to_string(place) + ", " + visit.session->snapshot().diagnostic);
        const auto save = encode_campaign(*visit.party, nullptr, "buck-script-order", game);
        const auto decoded =
            decode_campaign(save, *visit.creation, visit.party->rule_module(), "buck-script-order",
                            static_cast<const RolfTourSession *>(nullptr));
        visit.party->restore(decoded.party);
        check(visit.party->state().selected_slot.index == place &&
                  visit.record(place).creature.experience == initial_xp + 100,
              "The selected member and its sparse physical position survive a reload");
    }
}

void the_census_is_complete(const std::filesystem::path &folder)
{
    check(opengold::identify_game(folder) == countdown, "The folder is Countdown to Doomsday's");
    const auto census = opengold::take_census(folder, countdown);
    check(census.complete(), "Every file of Countdown to Doomsday decodes");
    check(std::find(census.program_files.begin(), census.program_files.end(), "SAVGAMA.DAT") !=
              census.program_files.end(),
          "SAVGAMA.DAT is a saved game, which the census leaves alone");
}

void the_records_decode(const std::filesystem::path &folder)
{
    const auto ape = opengold::buck_rogers::decode_creature(record_of(folder / "MON0CHA.DAX", 4));
    check(ape && ape->name == "DESERT APE" && ape->level == 8 && ape->hit_point_maximum == 48 &&
              ape->base_armor_class == 55 && ape->experience_award == 625,
          "Creature 4 is the desert ape: level 8, 48 Hit Points, AC 55, 625 experience");
    const auto warrior =
        opengold::buck_rogers::decode_creature(record_of(folder / "MON0CHA.DAX", 0));
    check(warrior && warrior->name == "D.R. WARRIOR" && warrior->race == 6 && warrior->career == 3,
          "Creature 0 is a Desert Runner warrior");

    const auto templates =
        opengold::buck_rogers::decode_item_templates(record_of(folder / "ITEM0.DAX", 1));
    check(templates && templates->size() == 91, "ITEM0 holds 91 item templates");
    const auto image = opengold::por::unpack_sound_executable(
        file_bytes(opengold::format::find_start_executable(folder).value()));
    const auto words = opengold::por::decode_item_words(image, countdown);
    check(words && words->size() == 45 && words->at(1) == "Knife",
          "START.EXE names items with 44 words, Knife first");
    const auto &bolt_gun = templates->at(6);
    check(bolt_gun.name_parts[1] == 7 && words->at(bolt_gun.name_parts[1]) == "Gun" &&
              words->at(bolt_gun.name_parts[2]) == "Bolt",
          "Template 7, the free weapon, is a Bolt Gun");

    const auto types = opengold::buck_rogers::decode_item_types(file_bytes(folder / "ITEMS"));
    check(types && types->size() == 39, "ITEMS holds 39 of the 129 rows the game asks for");

    const auto party_ship = opengold::buck_rogers::decode_ship(record_of(folder / "SHIPS.DAX", 50));
    check(party_ship && party_ship->name == "Maelstrom Rider" && party_ship->tonnage == 150 &&
              party_ship->system_status[4] == 450 && party_ship->system_maximum[0] == 600,
          "Ship 50 is the party's Maelstrom Rider: 150 tons, 450 fuel, a hull of 600");

    const auto sounds = opengold::por::load_sound_effects(folder, countdown);
    check(sounds.size() == 21 && sounds[9].name == "Footstep" && sounds[9].audible() &&
              sounds[14].unused,
          "START.EXE's driver plays 21 songs; command 10 is the footstep");
}

void the_scripts_are_listed(const std::filesystem::path &folder)
{
    const auto listing = opengold::list_buck_rogers_scripts(folder, countdown);
    check(listing.stalls.empty(), "No script reaches 3Bh or 3Ch");
    check(listing.uneven_skips.empty(), "No IF skips a command the original skips unevenly");
    check(listing.skill_checks.size() == 49, "The scripts check skills 49 times");
    const auto demo_charge =
        std::find_if(listing.skill_checks.begin(), listing.skill_checks.end(),
                     [](const opengold::SkillCheckUse &use)
                     {
                         return use.place.script == 98 && use.place.address == 0x95FA;
                     });
    check(demo_charge != listing.skill_checks.end() && demo_charge->skill.values == std::set{11U} &&
              demo_charge->difficulty.values == std::set{3U} && demo_charge->difficulty.complete,
          "The escape pod's door asks for skill 11 at difficulty 3 (half the skill)");
    check(listing.ship_combats.size() == 3 && listing.shops.size() == 15 &&
              listing.solar_maps.size() == 4,
          "Three ship combats, fifteen shops and four ways onto the solar map");
    const auto spends = std::count_if(listing.fuel_writes.begin(), listing.fuel_writes.end(),
                                      [](const opengold::ScriptCommandUse &use)
                                      {
                                          return use.command == "SUBTRACT";
                                      });
    check(spends == 1 && listing.fuel_writes.size() == 5,
          "One command spends fuel; four others set or add to it");
    // The win: after the escape from the Mariposa, script 98 sends the team
    // home to Salvation, script 17 on disk 1.
    const auto home =
        std::find_if(listing.script_loads.begin(), listing.script_loads.end(),
                     [](const opengold::ScriptLoad &load)
                     {
                         return load.place.script == 98 && load.place.address == 0x9F42;
                     });
    check(home != listing.script_loads.end() && home->script.values == std::set{17U} &&
              home->data_set.values == std::set{1U} && home->data_set.complete,
          "The escape from the Mariposa ends with script 17 on disk 1");
}

void the_records_save_as_they_were(const std::filesystem::path &folder)
{
    const auto characters = opengold::decode_dax_archive(file_bytes(folder / "MON0CHA.DAX"));
    std::size_t creatures = 0;
    for (const auto &record : characters.records)
    {
        const auto creature = br::decode_creature(record.bytes);
        check(creature.has_value(), "Every MON0CHA entry is a creature");
        check(br::encode_creature(*creature) ==
                  Bytes(record.bytes.begin(), record.bytes.begin() + br::Creature::size),
              "Each creature saves byte for byte as the game holds it");
        ++creatures;
    }
    check(creatures == 54, "All 54 creatures round trip");
    const auto item_lists = opengold::decode_dax_archive(file_bytes(folder / "MON0ITM.DAX"));
    for (const auto &record : item_lists.records)
    {
        const auto items = br::decode_items(record.bytes);
        check(items && br::encode_items(*items) == record.bytes,
              "Each item list saves byte for byte");
    }
}

void a_new_character_uses_the_games_items(const std::filesystem::path &folder)
{
    const auto templates = br::decode_item_templates(record_of(folder / "ITEM0.DAX", 1));
    const auto image = opengold::por::unpack_sound_executable(
        file_bytes(opengold::format::find_start_executable(folder).value()));
    const auto words = opengold::por::decode_item_words(image, countdown);
    const auto items = og::buck_rogers_starting_items(*templates);
    const auto named = [&](const br::Item &item)
    {
        std::string name;
        for (const auto part : item.name_parts)
        {
            if (part != 0)
            {
                name = words->at(part) + (name.empty() ? "" : " ") + name;
            }
        }
        return name;
    };
    check(named(items[1]) == "Bolt Gun" && items[1].quantity == 100,
          "The free weapon is a Bolt Gun with 100 rounds");
    check(named(items[0]) == "Spacesuit" && items[0].quantity == 0,
          "The second free item is template 20, a Spacesuit");
    const auto weapons = og::specializable_weapon_types(*templates);
    check(weapons.size() == 15 && weapons.front() == 15 && weapons.back() == 1,
          "Item templates 1 to 15 are the weapons a Warrior may specialize in");
    opengold::RandomState random{77};
    auto warrior = og::new_buck_rogers_character(Race::desert_runner, og::Gender::female,
                                                 Profession::warrior, countdown, random);
    check(og::specialize(warrior, weapons.front()), "A new Warrior specializes in one");
    warrior.name = "SANDY";
    const auto saved = br::encode_creature(warrior);
    check(saved.size() == 259 && br::decode_creature(saved)->name == "SANDY" &&
              br::encode_items(items).size() == 2 * 62,
          "It saves as a .who record of 259 bytes and a .stf of two 62-byte items");
}

void the_hail_is_corrected_where_it_is(const std::filesystem::path &folder)
{
    const auto listing = opengold::list_buck_rogers_scripts(folder, countdown);

    struct Hail
    {
        std::uint16_t address{};
        unsigned shipped{};
    };

    const std::array<Hail, 3> hails{{{0x8DE8, 74}, {0x8E67, 70}, {0x8ED1, 69}}};
    for (const auto &[address, shipped] : hails)
    {
        const auto use = std::ranges::find_if(listing.skill_checks,
                                              [address](const opengold::SkillCheckUse &check_use)
                                              {
                                                  return check_use.place.script == 34 &&
                                                         check_use.place.address == address;
                                              });
        check(use != listing.skill_checks.end() && use->place.archive == "ECL2.DAX" &&
                  use->skill.values == std::set{shipped},
              "The hail checks the shipped skill there");
        const auto meant =
            og::script_check_skill(countdown, use->place.archive, 34, address, shipped);
        check(meant == shipped + 2 && og::skill_definition(og::skill_numbered(meant)).offered,
              "The corrected skill is two higher, and one a character can learn");
    }
}

void the_area_weapons_are_the_games(const std::filesystem::path &folder)
{
    // gdconsts.pas projectileKinds against ITEM0.DAX and ITEMS: the plasma
    // thrower, the rocket launcher and the seven grenades fire the
    // projectiles the fight plays, and the ITEMS rows the ground combat
    // checks use are the game's.
    const auto templates = br::decode_item_templates(record_of(folder / "ITEM0.DAX", 1));
    const auto types = br::decode_item_types(file_bytes(folder / "ITEMS"));
    check(templates && types, "ITEM0 and ITEMS decode");
    const std::array<std::pair<std::size_t, int>, 9> fired{
        {{17, 10}, {18, 11}, {32, 6}, {33, 6}, {34, 7}, {35, 12}, {36, 5}, {37, 8}, {38, 9}}};
    for (const auto &[number, kind] : fired)
    {
        const auto &item = templates->at(number - 1);
        check(og::projectile_kind(item) == kind &&
                  og::hits_an_area(static_cast<og::WeaponClass>(types->at(item.type).weapon_class)),
              "Template " + std::to_string(number) + " fires projectile " + std::to_string(kind));
    }
    check(og::projectile_kind(templates->at(14)) == 0 &&
              templates->at(14).type == og::ground_item::sonic_stunner,
          "The Sonic Stunner (template 15) fires no projectile");
    const auto made = ground_types();
    for (std::size_t type = 0; type < made.size(); ++type)
    {
        const auto &row = made[type];
        const auto &game = types->at(type);
        if (row.slot == 0 && row.attacks_doubled == 0 && row.weapon_class == 0)
        {
            continue;
        }
        check(row.slot == game.slot && row.attacks_doubled == game.attacks_doubled &&
                  row.weapon_class == game.weapon_class && row.heavy == game.heavy &&
                  row.dice_count == game.dice_count && row.dice_sides == game.dice_sides &&
                  row.damage_bonus == game.damage_bonus && row.range == game.range &&
                  row.consumable == game.consumable,
              "ITEMS row " + std::to_string(type) + " is as the checks have it");
    }
}

void the_files_decode()
{
    const auto folder = files_of(countdown);
    if (!folder)
    {
        return;
    }
    the_census_is_complete(*folder);
    the_records_decode(*folder);
    the_scripts_are_listed(*folder);
    the_records_save_as_they_were(*folder);
    a_new_character_uses_the_games_items(*folder);
    the_hail_is_corrected_where_it_is(*folder);
    the_area_weapons_are_the_games(*folder);
}

} // namespace

int main()
{
    try
    {
        the_commands_follow_the_buck_rogers_table();
        four_byte_operands_decode();
        the_empty_commands_never_go_on();
        yes_and_no_replace_the_previous_comparison();
        creatures_are_read_from_their_layout();
        items_ships_and_types_are_read();
        the_menus_pair_races_and_careers();
        abilities_are_rolled_and_raised();
        the_tables_run_to_the_level_limit();
        hit_points_follow_the_career();
        saving_throws_follow_race_and_level();
        creation_makes_every_pair();
        training_raises_a_level();
        training_leaves_specialization_and_skills_to_choose();
        skills_have_groups_and_prerequisites();
        a_skill_value_adds_its_ability();
        skill_checks_have_four_grades();
        the_hail_checks_the_skills_it_names();
        creation_spends_skill_points();
        dependents_are_refunded();
        training_spends_fewer_points();
        warriors_specialize();
        modify_keeps_the_limits();
        a_new_character_carries_two_items();
        records_round_trip();
        the_attack_roll_climbs();
        range_and_cover_raise_the_target();
        rear_attacks_and_backstabs();
        the_gear_sets_the_numbers();
        what_stops_a_hit();
        area_weapons_blast();
        clouds_linger();
        ammunition_runs_out();
        injuries_follow_the_damage();
        the_new_commands_are_offered();
        every_difficulty_level();
        for (const auto game : {countdown, GoldBoxGame::matrix_cubed})
        {
            buck_personal_gear(game);
            buck_personal_credits(game);
        }
        buck_shop_offers(countdown);
        buck_shop_offers(GoldBoxGame::matrix_cubed);
        buck_aftermath_asks_before_consuming_a_patients_antidote(countdown);
        buck_aftermath_asks_before_consuming_a_patients_antidote(GoldBoxGame::matrix_cubed);
        buck_scripts_walk_the_occupied_party(countdown);
        buck_scripts_walk_the_occupied_party(GoldBoxGame::matrix_cubed);
        buck_booty_and_shop_transactions(countdown);
        buck_booty_and_shop_transactions(GoldBoxGame::matrix_cubed);
        the_party_menu_modifies_a_new_character();
        the_campaign_clock_preserves_the_current_native_record();
        trained_native_hit_points_survive_campaign_validation();
        campaign_rest_uses_the_native_record_and_status();
        a_fight_runs_by_the_buck_rogers_rules();
        a_surrendering_escort_returns_from_a_ground_victory();
        simultaneous_ground_guards_follow_the_movers_target_list();
        acid_spit_uses_one_percentile_and_only_rolls_damage_on_a_hit();
        area_weapons_and_clouds_in_a_fight();
        native_quick_equips_and_aims_for_both_sides(countdown);
        native_quick_equips_and_aims_for_both_sides(GoldBoxGame::matrix_cubed);
        native_blast_changes_terrain_and_the_first_eligible_companion(countdown);
        native_blast_changes_terrain_and_the_first_eligible_companion(GoldBoxGame::matrix_cubed);
        a_direct_gas_hit_stays_helpless_across_rounds_and_a_checkpoint();
        the_view_shows_chaff_and_led_companions();
        medics_and_jetpacks_in_a_fight();
        zero_gravity_and_difficulty_in_a_fight();
        impassable_ground_lets_shots_across();
        ground_costs_its_own_movement();
        the_original_way_of_moving();
        the_files_decode();
        std::cout << "Countdown to Doomsday passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
