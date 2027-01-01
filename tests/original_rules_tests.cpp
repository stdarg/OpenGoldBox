// The original rules' tables and creation (docs/CAMPAIGN-GUIDE.md).
#include "opengold/original.h"
#include "opengold/ability_tables.h"
#include "opengold/original_class_facts.h"
#include "opengold/original_spells.h"
#include "opengold/sheet_display.h"
#include "game_rule_sets.h"
#include "forwarding_module.h"
#include "test_support.h"
#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <span>
#include <string>
#include <vector>

using namespace opengold::original;
using opengold::RandomState;
using opengold::rules::Ability;

namespace
{
using opengold::test::check;
using opengold::test::rejects;

constexpr auto pool = opengold::GoldBoxGame::pool_of_radiance;
constexpr auto curse = opengold::GoldBoxGame::curse_of_the_azure_bonds;

// Scores with this Strength and every other ability 12.
opengold::rules::AbilityArray<int> strength(int value)
{
    opengold::rules::AbilityArray<int> scores{12, 12, 12, 12, 12, 12};
    scores[Ability::strength] = value;
    return scores;
}

constexpr std::array<Race, 7> every_race{Race::dwarf,    Race::elf,      Race::gnome,
                                         Race::half_elf, Race::halfling, Race::half_orc,
                                         Race::human};
constexpr std::array<Gender, 2> both_genders{Gender::male, Gender::female};
constexpr std::array<Ability, 6> every_ability{Ability::strength,     Ability::dexterity,
                                               Ability::constitution, Ability::intelligence,
                                               Ability::wisdom,       Ability::charisma};

std::string named(Race race, Gender gender, Profession profession)
{
    return "race " + std::to_string(static_cast<unsigned>(race)) + ", gender " +
           std::to_string(static_cast<unsigned>(gender)) + ", profession " +
           std::to_string(static_cast<unsigned>(profession));
}

void forwarding_preserves_krynn_equipment_rules()
{
    Content content;
    content.game = opengold::GoldBoxGame::dark_queen_of_krynn;
    const auto original = rules_module(content);
    const opengold::test::ForwardingModule wrapped(rules_module(content));
    check(wrapped.plays_original_records() == original->plays_original_records() &&
              wrapped.price_coin() == original->price_coin() &&
              wrapped.coin_worth() == original->coin_worth(),
          "Wrapped Krynn rules preserve records and prices");

    struct AlternatePrice final : opengold::test::ForwardingModule
    {
        using ForwardingModule::ForwardingModule;

        std::size_t price_coin() const override
        {
            return 0;
        }
    };

    const AlternatePrice alternate(rules_module(content));
    check(alternate.price_coin() == 0 && alternate.coin_worth() == original->coin_worth(),
          "A price override preserves the adjacent exchange rates");
}

// Every class a race is offered can be rolled: no class minimum lies above the
// race's maximum, which would leave a score outside its limits.
void every_offered_profession_fits_its_race()
{
    for (const auto race : every_race)
    {
        for (const auto gender : both_genders)
        {
            const auto limits = ability_limits(race, gender);
            for (const auto profession : professions_for(race, pool))
            {
                for (const auto ability : every_ability)
                {
                    check(class_minimums(profession)[ability] <= limits.maximum[ability],
                          "A class minimum is above the race's maximum: " +
                              named(race, gender, profession));
                }
            }
        }
    }
}

int lowest_first_level_hit_points(Profession profession, int constitution)
{
    // Two thirds of each class's die, as the original guarantees at level 1.
    int total = 0;
    for (const auto slot : classes_of(profession))
    {
        total += slot == ClassSlot::magic_user ? 2
                 : slot == ClassSlot::thief    ? 4
                 : slot == ClassSlot::fighter  ? 6
                                               : 5;
    }
    const int bonus = constitution_hit_point_bonus(profession, constitution);
    const int classes = static_cast<int>(classes_of(profession).size());
    return bonus < 0 && total <= -bonus + classes ? 1 : (total + bonus) / classes;
}

int highest_first_level_hit_points(Profession profession, int constitution)
{
    int total = 0;
    for (const auto slot : classes_of(profession))
    {
        total += slot == ClassSlot::magic_user ? 4
                 : slot == ClassSlot::thief    ? 6
                 : slot == ClassSlot::fighter  ? 10
                                               : 8;
    }
    const int bonus = constitution_hit_point_bonus(profession, constitution);
    const int classes = static_cast<int>(classes_of(profession).size());
    return bonus < 0 && total <= -bonus + classes ? 1 : (total + bonus) / classes;
}

constexpr std::array<Aging, 3> every_aging{Aging::off, Aging::original, Aging::add};

void rolled_characters_keep_the_limits()
{
    RandomState random{20261112};
    for (const auto race : every_race)
    {
        for (const auto gender : both_genders)
        {
            const auto limits = ability_limits(race, gender);
            for (const auto profession : professions_for(race, pool))
            {
                for (int n = 0; n < 300; ++n)
                {
                    const auto rolled = roll_character(race, profession, pool, random);
                    const auto who = named(race, gender, profession);
                    check(rolled.gold >= 20 && rolled.gold <= 200,
                          "Starting gold leaves its range: " + who);
                    check(rolled.starting_age > 0, "A character has no age: " + who);
                    for (const auto aging : every_aging)
                    {
                        const auto scores = ability_scores(race, gender, profession, rolled, aging,
                                                           rolled.starting_age);
                        for (const auto ability : every_ability)
                        {
                            check(scores[ability] >= limits.minimum[ability] &&
                                      scores[ability] <= limits.maximum[ability] &&
                                      scores[ability] >= class_minimums(profession)[ability],
                                  "A rolled score leaves its limits: " + who);
                        }
                        const bool fighter =
                            level_in(first_levels(profession), ClassSlot::fighter) > 0;
                        const int strength = scores[Ability::strength];
                        const int exceptional =
                            exceptional_strength(race, gender, profession, rolled, strength);
                        check(exceptional <= limits.exceptional_strength_maximum &&
                                  (exceptional > 0) == (fighter && strength == 18 &&
                                                        limits.exceptional_strength_maximum > 0),
                              "Exceptional Strength is wrong: " + who);
                        const int constitution = scores[Ability::constitution];
                        const int hit_points =
                            first_level_hit_points(profession, rolled, constitution);
                        check(hit_points >=
                                      lowest_first_level_hit_points(profession, constitution) &&
                                  hit_points <=
                                      highest_first_level_hit_points(profession, constitution),
                              "First-level Hit Points leave their range: " + who);
                    }
                }
            }
        }
    }
}

// The original's creation never applied racial adjustments; OpenGoldBox does,
// so a dwarf can roll a Constitution of 19 and an elf a Dexterity of 19, which
// no 3d6 roll reaches alone.
void racial_adjustments_apply()
{
    check(racial_adjustments(Race::dwarf)[Ability::constitution] == 1 &&
              racial_adjustments(Race::dwarf)[Ability::charisma] == -1,
          "A dwarf has +1 Constitution and -1 Charisma");
    check(racial_adjustments(Race::half_orc)[Ability::charisma] == -2,
          "A half-orc has -2 Charisma");
    check(racial_adjustments(Race::human) == opengold::rules::AbilityArray<int>{},
          "A human has no racial adjustment");
    RandomState random{7};
    const auto score = [&random](Race race, Ability ability)
    {
        const auto rolled = roll_character(race, Profession::fighter, pool, random);
        return ability_scores(race, Gender::male, Profession::fighter, rolled, Aging::original,
                              rolled.starting_age)[ability];
    };
    bool dwarf_nineteen = false;
    bool elf_nineteen = false;
    for (int n = 0; n < 2000; ++n)
    {
        dwarf_nineteen |= score(Race::dwarf, Ability::constitution) == 19;
        elf_nineteen |= score(Race::elf, Ability::dexterity) == 19;
    }
    check(dwarf_nineteen && elf_nineteen,
          "Racial adjustments raise a dwarf's Constitution and an elf's Dexterity to 19");
}

void rolls_repeat_from_the_same_state()
{
    RandomState first{99};
    RandomState second{99};
    const auto profession = Profession::cleric_fighter_magic_user;
    const auto a = roll_character(Race::half_elf, profession, pool, first);
    const auto b = roll_character(Race::half_elf, profession, pool, second);
    check(a.rolls == b.rolls && a.first_level_hit_dice == b.first_level_hit_dice &&
              a.gold == b.gold && a.starting_age == b.starting_age && first == second,
          "The same dice state rolls the same character");
    check(ability_scores(Race::half_elf, Gender::female, profession, a, Aging::original,
                         a.starting_age)[Ability::wisdom] >= 13,
          "A cleric multi-class has at least 13 Wisdom");
}

void aging()
{
    check(age_category(Race::human, 18, pool) == AgeCategory::young_adult &&
              age_category(Race::human, 21, pool) == AgeCategory::mature &&
              age_category(Race::human, 95, pool) == AgeCategory::venerable,
          "A human's age groups");
    using opengold::rules::AbilityArray;
    // Strength, Dexterity, Constitution, Intelligence, Wisdom, Charisma.
    check(age_changes(Aging::off, Race::human, 95, pool) == AbilityArray<int>{},
          "Without aging, age changes nothing");
    check(age_changes(Aging::original, Race::human, 18, pool) ==
              AbilityArray<int>{0, 0, 0, 0, -1, 0},
          "The original's young adult loses 1 Wisdom");
    check(age_changes(Aging::add, Race::human, 18, pool) == AbilityArray<int>{0, 0, 1, 0, -1, 0},
          "AD&D's young adult also gains 1 Constitution");
    check(age_changes(Aging::original, Race::human, 30, pool) ==
              AbilityArray<int>{1, 0, 0, 0, 0, 0},
          "A mature character gains 1 Strength and loses the young adult's Wisdom");
    check(age_changes(Aging::original, Race::human, 95, pool) ==
              AbilityArray<int>{-3, -3, -3, 2, 3, 0},
          "A venerable character's changes add up");
    check(age_changes(Aging::add, Race::human, 95, pool) == AbilityArray<int>{-3, -3, -2, 2, 3, 0},
          "AD&D keeps the young adult's Constitution into old age");
    // Dark Queen checks the last four of the Krynn games' five ages (create.c
    // stat_adjust); Champions and Death Knights check the first four.
    const auto dark_queen = opengold::GoldBoxGame::dark_queen_of_krynn;
    const auto champions = opengold::GoldBoxGame::champions_of_krynn;
    check(age_changes(Aging::original, Race::krynn_human, 30, champions)[Ability::strength] == 1 &&
              age_changes(Aging::original, Race::krynn_human, 30, dark_queen)[Ability::strength] ==
                  0 &&
              age_changes(Aging::original, Race::krynn_human, 30, dark_queen)[Ability::wisdom] ==
                  -1 &&
              age_changes(Aging::original, Race::krynn_human, 41, dark_queen)[Ability::strength] ==
                  1,
          "Dark Queen's human matures after 40, not 20");
    check(age_category(Race::krynn_human, 30, champions) == AgeCategory::mature &&
              age_category(Race::krynn_human, 30, dark_queen) == AgeCategory::young_adult,
          "Dark Queen's age groups start one later");

    RolledCharacter rolled;
    rolled.rolls = {12, 12, 12, 12, 12, 12};
    rolled.starting_age = 18;
    const auto scores_at = [&rolled](Aging aging, int age)
    {
        return ability_scores(Race::human, Gender::male, Profession::fighter, rolled, aging, age);
    };
    check(scores_at(Aging::off, 95) == AbilityArray<int>{12, 12, 12, 12, 12, 12},
          "Without aging the rolls are the scores");
    check(scores_at(Aging::original, 18) == AbilityArray<int>{12, 12, 12, 12, 11, 12} &&
              scores_at(Aging::original, 95) == scores_at(Aging::original, 18),
          "The original changes the scores once, by the starting age");
    check(scores_at(Aging::add, 18) == AbilityArray<int>{12, 12, 13, 12, 11, 12},
          "AD&D aging adds the young adult's Constitution at creation");
    check(scores_at(Aging::add, 95) == AbilityArray<int>{9, 9, 10, 14, 15, 12},
          "AD&D aging changes the scores as the character grows older");
    rolled.rolls[Ability::strength] = 4;
    check(scores_at(Aging::add, 18)[Ability::strength] == 9 &&
              scores_at(Aging::add, 95)[Ability::strength] == 6,
          "Age takes a fighter's Strength below the class's minimum, which only creation keeps");
    check(ability_scores(Race::human, Gender::male, Profession::magic_user, rolled, Aging::add,
                         95)[Ability::strength] == 3,
          "Age never takes a score below 3");
}

void a_game_keeps_its_aging()
{
    for (const auto aging : every_aging)
    {
        check(aging_named(aging_name(aging)) == aging &&
                  opengold::original::character_rules(aging)->game_setting() == aging_name(aging),
              "A game's aging rule is saved by its name and read back");
    }
    check(aging_name(Aging::add) == "add" && !aging_named("AD&D").has_value(),
          "Only the saved names stand for an aging rule");
}

void thief_skill_chances()
{
    const auto human = [](int level, int dexterity)
    {
        return thief_skills(Race::human, level, dexterity);
    };
    check(human(1, 13) == std::array<int, 8>{30, 25, 20, 15, 10, 10, 85, 0},
          "A level 1 human thief's chances");
    check(skill_chance(human(1, 10), ThiefSkill::pick_pockets) == 20,
          "Dexterity 10 costs 10 percent of Pick Pockets, not the original's 19");
    check(skill_chance(human(1, 16), ThiefSkill::open_locks) == 30,
          "Dexterity 16 adds 5 percent to Open Locks, not the original's -5");
    check(skill_chance(human(1, 9), ThiefSkill::move_silently) == 0,
          "A chance never falls below 0, where the original wrapped around");
    check(human(4, 5) == human(4, 9) && human(4, 23) == human(4, 19),
          "Dexterity beyond the original's table uses its ends");
    check(human(12, 13) == human(9, 13), "A thief above level 9 keeps level 9's chances");
    check(skill_chance(thief_skills(Race::dwarf, 1, 13), ThiefSkill::climb_walls) == 75,
          "A dwarf climbs 10 percent worse");
    check(skill_chance(thief_skills(Race::half_orc, 1, 13), ThiefSkill::read_languages) == 0,
          "A racial penalty above the chance leaves none");
    check(thief_skills(Race::human, 0, 18) == std::array<int, 8>{},
          "A character without thief levels has no chances");
    // Curse's thieves rise to level 12 and Secret's to 18. Secret's table gives
    // humans the half-orc's adjustments; OpenGoldBox gives them none
    // (docs/CAMPAIGN-GUIDE.md, Bugs).
    const auto secret = opengold::GoldBoxGame::secret_of_the_silver_blades;
    check(thief_skills(Race::human, 12, 13, curse) ==
                  std::array<int, 8>{100, 77, 75, 94, 77, 35, 99, 65} &&
              thief_skills(Race::human, 14, 13, curse) == thief_skills(Race::human, 12, 13, curse),
          "A Curse thief rises to level 12's chances");
    check(thief_skills(Race::human, 12, 13, secret)[7] == 60 &&
              thief_skills(Race::human, 18, 13, secret) ==
                  std::array<int, 8>{130, 99, 99, 99, 99, 55, 100, 85},
          "A Secret thief reads languages 5 worse at 12 and rises to level 18");
}

void thac0_is_the_best_class()
{
    ClassLevels levels{};
    check(thac0(levels, pool) == 20, "No levels hit AC 0 on a 20");
    level_in(levels, ClassSlot::fighter) = 1;
    check(thac0(levels, pool) == 20, "A level 1 fighter has THAC0 20");
    level_in(levels, ClassSlot::fighter) = 2;
    check(thac0(levels, pool) == 19, "A level 2 fighter has THAC0 19");
    level_in(levels, ClassSlot::fighter) = 7;
    check(thac0(levels, pool) == 14, "A level 7 fighter has THAC0 14");
    ClassLevels cleric{};
    level_in(cleric, ClassSlot::cleric) = 4;
    check(thac0(cleric, pool) == 18, "A level 4 cleric has THAC0 18");
    ClassLevels mage{};
    level_in(mage, ClassSlot::magic_user) = 6;
    check(thac0(mage, pool) == 19, "A level 6 magic-user has THAC0 19");
    ClassLevels multi{};
    level_in(multi, ClassSlot::fighter) = 3;
    level_in(multi, ClassSlot::magic_user) = 2;
    check(thac0(multi, pool) == 18, "A fighter/magic-user uses the fighter's THAC0");
}

void saving_throws_are_the_best_class()
{
    const auto fighter = saving_throws(first_levels(Profession::fighter), pool);
    check(fighter == std::array<int, 5>{14, 15, 16, 17, 17}, "A level 1 fighter's saves");
    check(saving_throws(first_levels(Profession::cleric_fighter), pool) ==
              std::array<int, 5>{10, 13, 14, 16, 15},
          "A cleric/fighter saves as a cleric throughout");
    check(saving_throws(first_levels(Profession::magic_user_thief), pool) ==
              std::array<int, 5>{13, 12, 11, 15, 12},
          "A magic-user/thief takes each save from the better class");
    ClassLevels mage{};
    level_in(mage, ClassSlot::magic_user) = 6;
    check(saving_throw(saving_throws(mage, pool), Save::spell) == 10,
          "A level 6 magic-user saves against spells on 10");
    ClassLevels fighter9{};
    level_in(fighter9, ClassSlot::fighter) = 9;
    check(saving_throw(saving_throws(fighter9, pool), Save::breath_weapon) == 9,
          "A level 9 fighter saves against breath on 9");
    check(saving_throws(ClassLevels{}, pool) == std::array<int, 5>{20, 20, 20, 20, 20},
          "No class saves only on a 20");
}

void experience_and_level_limits()
{
    check(experience_for_level(ClassSlot::fighter, 1, pool) == 0, "Level 1 needs no experience");
    check(experience_for_level(ClassSlot::fighter, 2, pool) == 2001,
          "A fighter reaches level 2 at 2001");
    check(experience_for_level(ClassSlot::fighter, 8, pool) == 125001,
          "A fighter reaches level 8 at 125001");
    check(!experience_for_level(ClassSlot::fighter, 9, pool), "A fighter stops at level 8");
    check(experience_for_level(ClassSlot::thief, 9, pool) == 110001, "A thief reaches level 9");
    check(!experience_for_level(ClassSlot::magic_user, 7, pool), "A magic-user stops at level 6");
    check(experience_for_level(ClassSlot::cleric, 6, pool) == 27501,
          "A cleric reaches level 6 at 27501");
    check(racial_level_limit(Race::elf, ClassSlot::fighter, strength(16), pool) == 5 &&
              racial_level_limit(Race::elf, ClassSlot::fighter, strength(17), pool) == 6 &&
              racial_level_limit(Race::elf, ClassSlot::fighter, strength(18), pool) == 7,
          "An elf fighter's limit follows Strength");
    check(!racial_level_limit(Race::dwarf, ClassSlot::fighter, strength(18), pool) &&
              racial_level_limit(Race::dwarf, ClassSlot::fighter, strength(17), pool) == 8,
          "A dwarf fighter of 18 Strength has no racial limit");
    check(racial_level_limit(Race::half_elf, ClassSlot::cleric, strength(10), pool) == 5,
          "A half-elf cleric stops at level 5");
    check(!racial_level_limit(Race::human, ClassSlot::fighter, strength(3), pool),
          "A human has no racial limit");
}

// Training: every class with the experience rises at once, a level at a
// time, with the class dice and the Constitution bonus shared among them.
void training()
{
    ClassLevels levels{};
    level_in(levels, ClassSlot::fighter) = 1;
    level_in(levels, ClassSlot::thief) = 1;
    check(classes_ready_to_train(Race::human, levels, strength(12), 2000, pool) ==
              std::vector<ClassSlot>{ClassSlot::thief},
          "A fighter/thief with 2000 experience trains only as a thief");
    check(classes_ready_to_train(Race::human, levels, strength(12), 2001, pool) ==
              std::vector<ClassSlot>{ClassSlot::fighter, ClassSlot::thief},
          "With 2001 both classes train at once");
    level_in(levels, ClassSlot::fighter) = 5;
    check(classes_ready_to_train(Race::elf, levels, strength(16), 1000000, pool).size() == 1,
          "An elf fighter of 16 Strength stops at level 5");
    check(classes_ready_to_train(Race::human, levels, strength(12), 0, pool).empty(),
          "No experience, no training");

    ClassLevels fighter{};
    level_in(fighter, ClassSlot::fighter) = 1;
    const std::vector<ClassSlot> trained{ClassSlot::fighter};
    check(experience_after_training(fighter, trained, 3000, pool) == 3000,
          "Experience short of the level after next is kept");
    check(experience_after_training(fighter, trained, 50000, pool) == 4000,
          "Experience for two levels is cut to just short of the second");

    // A fighter/thief 8/8 of 200,000 experience: the thief's level 10 needs
    // 160,001 and the fighter's level 9, which it lacks, 250,001. The later
    // engines keep what any class held still needs (chargen.pas, TrainingMenu).
    ClassLevels pair{};
    level_in(pair, ClassSlot::fighter) = 8;
    level_in(pair, ClassSlot::thief) = 8;
    const std::vector<ClassSlot> thief_ready{ClassSlot::thief};
    check(experience_after_training(pair, thief_ready, 200000,
                                    opengold::GoldBoxGame::secret_of_the_silver_blades) == 160000 &&
              experience_after_training(pair, thief_ready, 200000,
                                        opengold::GoldBoxGame::pools_of_darkness) == 200000 &&
              experience_after_training(pair, thief_ready, 200000,
                                        opengold::GoldBoxGame::treasures_of_the_savage_frontier) ==
                  200000,
          "Pools of Darkness and Treasures cut nothing the fighter still needs");
    // At 7/8 with 170,000 both are ready. The kit keeps up to one short of
    // the fighter's level 9, whose next level needs the most (train.c).
    level_in(pair, ClassSlot::fighter) = 7;
    const std::vector<ClassSlot> both_ready{ClassSlot::fighter, ClassSlot::thief};
    check(experience_after_training(pair, both_ready, 170000,
                                    opengold::GoldBoxGame::curse_of_the_azure_bonds) == 160000 &&
              experience_after_training(pair, both_ready, 170000,
                                        opengold::GoldBoxGame::unlimited_adventures) == 170000 &&
              experience_after_training(pair, both_ready, 300000,
                                        opengold::GoldBoxGame::unlimited_adventures) == 250000,
          "The kit cuts to the level after next of the class that needs the most");
    RandomState random{4};
    for (int n = 0; n < 50; ++n)
    {
        const int rolled = roll_training_hit_dice(fighter, trained, pool, random);
        check(rolled >= 1 && rolled <= 10, "A fighter trains with a d10");
    }
    const auto second_level = [](std::initializer_list<ClassSlot> slots)
    {
        ClassLevels raised{};
        for (const auto slot : slots)
        {
            level_in(raised, slot) = 2;
        }
        return raised;
    };
    const std::vector<ClassSlot> fighter_thief{ClassSlot::fighter, ClassSlot::thief};
    const std::vector<ClassSlot> magic_user{ClassSlot::magic_user};
    check(training_hit_points(Profession::fighter, 6, 18, pool, second_level({ClassSlot::fighter}),
                              trained) == 10,
          "A fighter of 18 Constitution adds 4 to the roll");
    const auto both = second_level({ClassSlot::fighter, ClassSlot::thief});
    check(training_hit_points(Profession::fighter_thief, 7, 15, pool, both, fighter_thief) == 4,
          "A fighter/thief shares the roll and its two classes' bonus");
    check(training_hit_points(Profession::magic_user, 1, 3, pool,
                              second_level({ClassSlot::magic_user}), magic_user) == 1,
          "Training adds at least 1");

    // Curse's and Secret's Constitution bonus (ConHpBonus): fighters,
    // paladins and rangers gain more from 17 up; Curse gives it to a single
    // class and doubles a first-level ranger's, Secret counts each class's own
    // bonus once for each of its first level's dice.
    const auto secret = opengold::GoldBoxGame::secret_of_the_silver_blades;
    check(constitution_hit_point_bonus(Profession::paladin, 18, curse) == 4 &&
              constitution_hit_point_bonus(Profession::fighter, 19, curse) == 5,
          "A Curse paladin of 18 Constitution gains 4, a fighter of 19 gains 5");
    check(constitution_hit_point_bonus(Profession::ranger, 18, curse, true) == 8,
          "A Curse ranger's first two dice double its bonus");
    check(constitution_hit_point_bonus(Profession::fighter_thief, 17, curse) == 4 &&
              constitution_hit_point_bonus(Profession::fighter_thief, 17, secret) == 5,
          "Only Secret gives a multi-class fighter the extra point");
    check(constitution_hit_point_bonus(Profession::cleric, 16, secret, true) == 4,
          "Secret's cleric counts its bonus for both first-level dice");
    check(training_hit_points(Profession::fighter_thief, 7, 17, secret, both, fighter_thief) == 5,
          "Secret divides the roll and the bonus apart: 7/2 + 5/2");
    check(training_hit_points(Profession::fighter_thief, 7, 17, secret, both, trained) == 4,
          "Secret adds the bonus of the classes that trained: 7/2 + 3/2");
    // AdjustLevelHitPoints (Pools of Darkness, Treasures): past a class's Hit
    // Dice the level adds its fixed amount and no Constitution bonus.
    ClassLevels fourteenth{};
    level_in(fourteenth, ClassSlot::fighter) = 14;
    const auto darkness_game = opengold::GoldBoxGame::pools_of_darkness;
    check(training_hit_points(Profession::fighter, 3, 18, darkness_game, fourteenth, trained) == 3,
          "A Pools of Darkness fighter's level 14 adds 3 and no bonus");

    const auto kit = opengold::GoldBoxGame::unlimited_adventures;

    struct KitHitDice
    {
        ClassSlot slot;
        int first_fixed_level, fixed_gain, constitution_bonus_at_18;
    };

    for (const auto row :
         {KitHitDice{ClassSlot::cleric, 10, 2, 2}, KitHitDice{ClassSlot::fighter, 10, 3, 4},
          KitHitDice{ClassSlot::paladin, 10, 3, 4}, KitHitDice{ClassSlot::ranger, 11, 2, 4},
          KitHitDice{ClassSlot::magic_user, 12, 1, 2}, KitHitDice{ClassSlot::thief, 11, 2, 2}})
    {
        const auto profession = static_cast<Profession>(row.slot);
        const std::array rising{row.slot};
        ClassLevels row_levels{};
        level_in(row_levels, row.slot) = row.first_fixed_level - 1;
        check(training_hit_points(profession, 4, 18, kit, row_levels, rising) ==
                  4 + row.constitution_bonus_at_18,
              "The kit counts Constitution for the final rolled Hit Die");
        for (const int level : {row.first_fixed_level, row.first_fixed_level + 1})
        {
            level_in(row_levels, row.slot) = level;
            for (const int constitution : {10, 15, 18})
            {
                const auto seed = random.value;
                const int fixed = roll_training_hit_dice(row_levels, rising, kit, random);
                check(random.value == seed && fixed == row.fixed_gain &&
                          training_hit_points(profession, fixed, constitution, kit, row_levels,
                                              rising) == fixed,
                      "The kit grants a fixed level without rolling or adding Constitution");
            }
        }
    }

    // DOS processes fighter before thief. A fixed fighter gain may be
    // increased by a thief roll; a fixed thief gain replaces the fighter roll.
    ClassLevels mixed{};
    level_in(mixed, ClassSlot::fighter) = 10;
    level_in(mixed, ClassSlot::thief) = 10;
    RandomState expected_dice{47}, mixed_dice = expected_dice;
    const auto thief_roll =
        roll_training_hit_dice(mixed, std::array{ClassSlot::thief}, kit, expected_dice);
    const auto fixed_then_roll = roll_training_hit_dice(mixed, fighter_thief, kit, mixed_dice);
    check(fixed_then_roll == 3 + thief_roll &&
              training_hit_points(Profession::fighter_thief, fixed_then_roll, 18, kit, mixed,
                                  fighter_thief) == fixed_then_roll / 2 + 1,
          "A fixed fighter and rolled thief share the sum and only the thief's Constitution bonus");
    level_in(mixed, ClassSlot::fighter) = 9;
    level_in(mixed, ClassSlot::thief) = 11;
    const auto roll_then_fixed = roll_training_hit_dice(mixed, fighter_thief, kit, mixed_dice);
    check(
        roll_then_fixed == 2 && training_hit_points(Profession::fighter_thief, roll_then_fixed, 18,
                                                    kit, mixed, fighter_thief) == 3,
        "A later fixed thief replaces the fighter die but retains the fighter's Constitution bonus");
    level_in(mixed, ClassSlot::fighter) = 10;
    check(roll_training_hit_dice(mixed, fighter_thief, kit, mixed_dice) == 2 &&
              training_hit_points(Profession::fighter_thief, 2, 18, kit, mixed, fighter_thief) == 1,
          "Two fixed classes use the last fixed gain divided by both classes");

    opengold::rules::AbilityArray<int> scores{16, 10, 10, 10, 10, 10};
    check(experience_share(Profession::fighter, scores, 100) == 110,
          "A fighter of 16 Strength earns a tenth more");
    check(experience_share(Profession::thief, scores, 100) == 100,
          "A thief of 10 Dexterity earns the award");
    check(experience_share(Profession::fighter_thief, scores, 100) == 50 &&
              experience_share(Profession::fighter_magic_user_thief, scores, 100) == 33,
          "A multi-class character shares the award among its classes");
}

void spell_slots_and_wisdom()
{
    check(spell_slots(ClassSlot::cleric, 1, 12) == SpellSlots{1, 0, 0, 0, 0, 0, 0},
          "A level 1 cleric has one slot");
    check(spell_slots(ClassSlot::cleric, 1, 14) == SpellSlots{3, 0, 0, 0, 0, 0, 0},
          "Wisdom 14 adds two first-level slots");
    check(spell_slots(ClassSlot::cleric, 3, 15) == SpellSlots{4, 2, 0, 0, 0, 0, 0},
          "Wisdom 15 adds a second-level slot at level 3");
    check(spell_slots(ClassSlot::cleric, 5, 17) == SpellSlots{5, 5, 2, 0, 0, 0, 0},
          "Wisdom 17 adds slots at each level a level 5 cleric casts");
    check(spell_slots(ClassSlot::magic_user, 4, 18) == SpellSlots{3, 2, 0, 0, 0, 0, 0},
          "Wisdom does nothing for a magic-user");
    check(spell_slots(ClassSlot::fighter, 5, 18) == SpellSlots{}, "A fighter has no spell slots");
    // Secret's casters go on to level 15 and seventh-level spells, the sixth
    // and seventh only with Wisdom 17 and 18 (clerics), Intelligence 12 and
    // 14 (magic-users).
    const auto secret = opengold::GoldBoxGame::secret_of_the_silver_blades;
    check(spell_slots(ClassSlot::cleric, 15, 18, 9, secret) == SpellSlots{9, 9, 8, 6, 4, 2, 0} &&
              spell_slots(ClassSlot::cleric, 15, 16, 9, secret)[5] == 0,
          "A level 15 cleric of Wisdom 18 casts sixth-level spells");
    check(spell_slots(ClassSlot::magic_user, 15, 9, 14, secret) ==
                  SpellSlots{5, 5, 5, 5, 5, 2, 1} &&
              spell_slots(ClassSlot::magic_user, 15, 9, 13, secret)[6] == 0,
          "A level 15 magic-user of Intelligence 14 casts a seventh-level spell");
    check(spell_slots(ClassSlot::cleric, 12, 18, 9, curse)[5] == 0 &&
              spell_slots(ClassSlot::magic_user, 14, 9, 18, curse) ==
                  SpellSlots{4, 4, 4, 4, 4, 0, 0},
          "Curse's casters stop at level 12 and fifth-level spells");
}

// Paladins and rangers cast (classcal.pas, RecalcSpellSlots): a paladin's
// cleric slots from level 9, a ranger's druid and magic-user slots from 8,
// on to Secret's level 15; Gateway stops them short of any.
void paladins_and_rangers_cast()
{
    const auto secret = opengold::GoldBoxGame::secret_of_the_silver_blades;
    const auto only = [](ClassSlot slot, int level)
    {
        ClassLevels levels{};
        levels[static_cast<std::size_t>(slot)] = level;
        return levels;
    };
    check(caster_slots(only(ClassSlot::paladin, 8), 18, 9, curse).cleric == SpellSlots{} &&
              caster_slots(only(ClassSlot::paladin, 9), 18, 9, curse).cleric ==
                  SpellSlots{1, 0, 0, 0, 0, 0, 0} &&
              caster_slots(only(ClassSlot::paladin, 12), 18, 9, curse).cleric ==
                  SpellSlots{2, 2, 0, 0, 0, 0, 0} &&
              caster_slots(only(ClassSlot::paladin, 15), 18, 9, secret).cleric ==
                  SpellSlots{3, 2, 1, 1, 0, 0, 0},
          "A paladin casts cleric spells from level 9");
    const auto ranger = caster_slots(only(ClassSlot::ranger, 12), 18, 9, curse);
    check(caster_slots(only(ClassSlot::ranger, 7), 18, 9, curse).druid == SpellSlots{} &&
              ranger.druid == SpellSlots{2, 1, 0, 0, 0, 0, 0} &&
              ranger.magic_user == SpellSlots{2, 0, 0, 0, 0, 0, 0} &&
              caster_slots(only(ClassSlot::ranger, 15), 18, 9, secret).magic_user ==
                  SpellSlots{2, 2, 0, 0, 0, 0, 0},
          "A ranger casts druid spells from level 8 and magic-user spells from 9");

    const auto knows = [](const std::vector<int> &known, int number)
    {
        return std::ranges::find(known, number) != known.end();
    };
    const auto paladin = known_spells(only(ClassSlot::paladin, 9), 18, {}, curse);
    check(knows(paladin, 1) && knows(paladin, 3) && !knows(paladin, 23),
          "A paladin of level 9 knows the first-level cleric spells");
    const auto curse_ranger = known_spells(only(ClassSlot::ranger, 9), 18, {}, curse);
    check(knows(curse_ranger, 178) && knows(curse_ranger, 180) && !knows(curse_ranger, 15),
          "Curse's ranger knows the druid's spells, and no magic-user spell unscribed");
    const std::array<int, 1> scribed{15};
    check(knows(known_spells(only(ClassSlot::ranger, 9), 18, scribed, curse), 15),
          "Curse's ranger knows a magic-user spell it scribed");
    const auto secret_ranger = known_spells(only(ClassSlot::ranger, 9), 18, {}, secret);
    check(knows(secret_ranger, 178) && !knows(secret_ranger, 296) && knows(secret_ranger, 15) &&
              !knows(secret_ranger, 29),
          "Secret's ranger knows every spell of the levels it has slots for");
    const auto gateway = opengold::GoldBoxGame::gateway_to_the_savage_frontier;
    ClassLevels capped{};
    capped[static_cast<std::size_t>(ClassSlot::paladin)] = 8;
    capped[static_cast<std::size_t>(ClassSlot::ranger)] = 7;
    const auto none = caster_slots(capped, 18, 18, gateway);
    check(none.cleric == SpellSlots{} && none.druid == SpellSlots{} &&
              none.magic_user == SpellSlots{},
          "Gateway's paladins and rangers stop before their spells");
}

// Pools of Darkness's spells of levels 8 and 9 and its other new ones
// (docs/CAMPAIGN-GUIDE.md, Pools of Darkness): a magic-user's slots of
// them from level 16 with Intelligence 16 and 18, a paladin's and a ranger's
// slots past Secret's 15, and who knows the new spells.
void darkness_high_level_spells()
{
    const auto darkness = opengold::GoldBoxGame::pools_of_darkness;
    const auto secret = opengold::GoldBoxGame::secret_of_the_silver_blades;
    check(spell_slots(ClassSlot::magic_user, 16, 9, 18, darkness) ==
                  SpellSlots{5, 5, 5, 5, 5, 3, 2, 1, 0} &&
              spell_slots(ClassSlot::magic_user, 29, 9, 18, darkness) ==
                  SpellSlots{7, 7, 7, 7, 6, 6, 6, 6, 6},
          "A Darkness magic-user gains eighth-level slots at 16, ninth at 18");
    check(spell_slots(ClassSlot::magic_user, 20, 9, 17, darkness)[7] == 3 &&
              spell_slots(ClassSlot::magic_user, 20, 9, 17, darkness)[8] == 0 &&
              spell_slots(ClassSlot::magic_user, 20, 9, 15, darkness)[7] == 0,
          "Eighth-level slots need Intelligence 16, ninth-level 18");
    check(spell_slots(ClassSlot::cleric, 29, 18, 18, darkness)[7] == 0 &&
              spell_slots(ClassSlot::magic_user, 15, 9, 18, secret)[7] == 0,
          "Clerics and Secret's magic-users have none");

    const auto only = [](ClassSlot slot, int level)
    {
        ClassLevels levels{};
        levels[static_cast<std::size_t>(slot)] = level;
        return levels;
    };
    check(caster_slots(only(ClassSlot::paladin, 20), 18, 9, darkness).cleric ==
                  SpellSlots{3, 3, 3, 3} &&
              caster_slots(only(ClassSlot::paladin, 29), 18, 9, darkness).cleric ==
                  SpellSlots{3, 3, 3, 3} &&
              caster_slots(only(ClassSlot::paladin, 20), 18, 9, secret).cleric ==
                  SpellSlots{3, 2, 1, 1},
          "A Darkness paladin's slots grow to level 20, Secret's to 15");
    const auto ranger = caster_slots(only(ClassSlot::ranger, 17), 18, 9, darkness);
    check(caster_slots(only(ClassSlot::ranger, 15), 18, 9, darkness).druid == SpellSlots{2, 2} &&
              caster_slots(only(ClassSlot::ranger, 16), 18, 9, darkness).druid ==
                  SpellSlots{2, 2, 1} &&
              ranger.druid == SpellSlots{2, 2, 2} && ranger.magic_user == SpellSlots{2, 2},
          "A Darkness ranger gains third-level druid slots at 16 and 17");

    const auto knows = [](const std::vector<int> &known, int number)
    {
        return std::ranges::find(known, number) != known.end();
    };
    const auto ranger_spells = known_spells(only(ClassSlot::ranger, 16), 18, {}, darkness);
    check(knows(ranger_spells, 306) && knows(ranger_spells, 309) && knows(ranger_spells, 15) &&
              !knows(known_spells(only(ClassSlot::ranger, 15), 18, {}, darkness), 308),
          "A Darkness ranger knows the third-level druid spells and its magic-user ones");
    const auto cleric = known_spells(only(ClassSlot::cleric, 16), 18, {}, darkness);
    check(knows(cleric, 301) && knows(cleric, 302) && knows(cleric, 305) &&
              !knows(known_spells(only(ClassSlot::cleric, 16), 17, {}, darkness), 303),
          "A cleric knows Blade Barrier, and the seventh-level spells with Wisdom 18");

    const auto castable = castable_spells(darkness);
    const auto secret_castable = castable_spells(secret);
    check(knows(castable, 301) && knows(castable, 309) && knows(castable, 318) &&
              knows(castable, 326) && !knows(secret_castable, 318) && !knows(secret_castable, 301),
          "Darkness's characters may know its new spells, Secret's not");
    check(spell(324)->level == 9 && spell(320)->level == 8 &&
              spell(308)->caster_class == SpellClass::druid,
          "Meteor Swarm is of the ninth level, Mass Charm of the eighth");
    check(spell_number("cleric:restoration", darkness) == 302 &&
              spell_number("cleric:restoration") == 56 &&
              spell_number("magic_user:meteor_swarm", darkness) == 324,
          "Darkness's Restoration is its own spell");

    // Creation's spells (InitKnownSpells): with ninth-level slots, every
    // magic-user spell; with eighth-level slots only, the sets to the seventh.
    RandomState random{3};
    constexpr int experience = 3'800'000;
    const auto rolled =
        roll_character(Race::human, Profession::magic_user, darkness, experience, random);
    auto scores = rolled.rolls;
    scores[Ability::intelligence] = 18;
    const auto wise = starting_training(Race::human, Profession::magic_user, scores, rolled,
                                        darkness, experience);
    scores[Ability::intelligence] = 16;
    const auto bright = starting_training(Race::human, Profession::magic_user, scores, rolled,
                                          darkness, experience);
    check(level_in(wise.levels, ClassSlot::magic_user) == 20 && knows(wise.learned_spells, 324) &&
              knows(wise.learned_spells, 320) && knows(wise.learned_spells, 182) &&
              !knows(bright.learned_spells, 320) && knows(bright.learned_spells, 315),
          "A magic-user with ninth-level slots knows every spell at creation");
}

// Freeze the pre-index generic search order independently of the new indexes.
// Secret's 310..317 precede Darkness's 301..309, so a numeric sort is not this order.
std::optional<int> original_spell_lookup(std::string_view id,
                                         std::optional<opengold::GoldBoxGame> game = {})
{
    id = id.substr(0, id.find('#'));
    if (game)
    {
        for (const int number : castable_spells(*game))
        {
            if (spell_id(number) == id)
            {
                return number;
            }
        }
    }
    if (id.empty())
    {
        return std::nullopt;
    }
    static const auto order = []
    {
        std::vector<int> numbers;
        for (int number = 1; number <= 67; ++number)
        {
            numbers.push_back(number);
        }
        numbers.push_back(158);
        for (int number = 166; number <= 200; ++number)
        {
            numbers.push_back(number);
        }
        for (const int number :
             {236, 256, 263, 290, 296, 298, 310, 311, 312, 313, 314, 315, 316, 317, 301, 302,
              303, 304, 305, 306, 307, 308, 309, 318, 319, 320, 321, 322, 323, 324, 325, 326})
        {
            numbers.push_back(number);
        }
        for (int number = 501; number <= 507; ++number)
        {
            numbers.push_back(number);
        }
        return numbers;
    }();
    for (const int number : order)
    {
        if (spell_id(number) == id)
        {
            return number;
        }
    }
    return std::nullopt;
}

void spell_lookup_preserves_original_order()
{
    std::vector<std::string> ids{"",
                                 "#2",
                                 "unknown",
                                 "CLERIC:BLESS",
                                 " cleric:bless",
                                 "cleric:bless ",
                                 "item:potion_of_speed",
                                 "magic_user:potion_of_speed",
                                 "cleric:nonexistent"};
    // Cover every canonical number, holes and item powers (whose IDs stay empty),
    // not just the spells a particular game lets a character memorize.
    for (int number = -1; number <= 508; ++number)
    {
        ids.push_back(spell_id(number));
    }
    std::vector<opengold::GoldBoxGame> games(opengold::gold_box_games.begin(),
                                             opengold::gold_box_games.end());
    games.push_back(static_cast<opengold::GoldBoxGame>(12));
    games.push_back(static_cast<opengold::GoldBoxGame>(255));
    for (const auto &base : ids)
    {
        for (const std::string_view suffix : {"", "#2", "#copy", "#2#3"})
        {
            const auto id = base + std::string(suffix);
            check(spell_number(id) == original_spell_lookup(id),
                  "Generic spell lookup preserves its first match: " + id);
            for (const auto game : games)
            {
                check(spell_number(id, game) == original_spell_lookup(id, game),
                      "Spell lookup preserves game " + std::to_string(static_cast<int>(game)) +
                          " first match: " + id);
            }
        }
    }
    check(
        spell_number("cleric:restoration") == 56 &&
            spell_number("cleric:restoration#2", pool) == 56 &&
            spell_number("cleric:restoration", opengold::GoldBoxGame::pools_of_darkness) == 302 &&
            spell_number("cleric:restoration", opengold::GoldBoxGame::dark_queen_of_krynn) == 302 &&
            spell_number("cleric:dispel_magic") == 41 &&
            spell_number("magic_user:dispel_magic") == 46 &&
            spell_number("deity:burning_hands#2") == 507 &&
            spell_number("deity:burning_hands", opengold::GoldBoxGame::champions_of_krynn) == 507 &&
            spell_number("magic_user:meteor_swarm", pool) == 324,
        "Game aliases, separate caster classes, deity gifts and noncastable fallback stay distinct");
}

void dexterity_bonuses()
{
    struct Expected
    {
        int dexterity, armor_class, missiles;
    };

    // The original's values up to 18.
    static constexpr std::array<Expected, 12> original{{{3, -4, -3},
                                                        {4, -3, -2},
                                                        {5, -2, -1},
                                                        {6, -1, 0},
                                                        {7, 0, 0},
                                                        {14, 0, 0},
                                                        {15, 1, 0},
                                                        {16, 2, 1},
                                                        {17, 3, 2},
                                                        {18, 4, 3},
                                                        {2, -4, -4},
                                                        {1, -4, -4}}};
    for (const auto &expected : original)
    {
        check(dexterity_armor_class_bonus(expected.dexterity) == expected.armor_class &&
                  dexterity_missile_bonus(expected.dexterity) == expected.missiles,
              "Dexterity " + std::to_string(expected.dexterity) + " has the original's bonuses");
    }
    check(dexterity_armor_class_bonus(19) > dexterity_armor_class_bonus(18) &&
              dexterity_missile_bonus(19) > dexterity_missile_bonus(18),
          "A natural 19 is worth more than 18 in a fight");
    check(dexterity_armor_class_bonus(21) == 5 && dexterity_armor_class_bonus(22) == 6 &&
              dexterity_missile_bonus(21) == 4 && dexterity_missile_bonus(25) == 5,
          "Each step above 18 comes two points sooner than in the original");
}

void constitution_and_age()
{
    check(constitution_hit_point_bonus(Profession::fighter, 18) == 4,
          "A fighter of 18 Constitution gains 4 a level");
    check(constitution_hit_point_bonus(Profession::fighter_magic_user, 16) == 4,
          "A fighter/magic-user's bonus counts each class before the division");
    check(constitution_hit_point_bonus(Profession::cleric, 3) == -2,
          "Constitution 3 costs 2 a level");
    RandomState random{3};
    for (int n = 0; n < 200; ++n)
    {
        const int human_fighter = starting_age(Race::human, Profession::fighter, random);
        check(human_fighter >= 16 && human_fighter <= 19, "A human fighter starts at 16 to 19");
    }
    check(starting_age(Race::elf, Profession::fighter_magic_user, random) == 180,
          "A fighter/magic-user elf takes the magic-user's oldest starting age");
    for (int n = 0; n < 200; ++n)
    {
        const int gateway = starting_age(Race::half_elf, Profession::ranger, random,
                                         opengold::GoldBoxGame::gateway_to_the_savage_frontier);
        const int curse_age = starting_age(Race::half_elf, Profession::ranger, random,
                                           opengold::GoldBoxGame::curse_of_the_azure_bonds);
        check(gateway >= 29 && gateway <= 50 && curse_age >= 25 && curse_age <= 34,
              "A half-elf ranger starts at 26+3d8 in Gateway, as a half-elf fighter in Curse");
    }
    rejects(
        [&]
        {
            (void)starting_age(Race::human, Profession::monk, random);
        });
}

// Each class's Constitution adjustment adds up to the bonus the game gives a
// level, in every game, for every profession and Constitution.
void constitution_adjustments_by_class()
{
    for (const auto game : opengold::gold_box_games)
    {
        for (unsigned number = 0; number <= static_cast<unsigned>(Profession::knight); ++number)
        {
            const auto profession = static_cast<Profession>(number);
            for (int constitution = 3; constitution <= 25; ++constitution)
            {
                const auto shares =
                    constitution_hit_point_adjustments(profession, constitution, game);
                int total = 0;
                for (const int share : shares)
                {
                    total += share;
                }
                check(shares.size() == classes_of(profession).size() &&
                          total == constitution_hit_point_bonus(profession, constitution, game),
                      std::string(opengold::game_title(game)) + ": profession " +
                          std::to_string(number) + " at Constitution " +
                          std::to_string(constitution) + " shares its bonus by class");
            }
        }
    }
    check(constitution_hit_point_adjustments(Profession::fighter, 17) == std::vector<int>{3} &&
              constitution_hit_point_adjustments(Profession::fighter, 18) == std::vector<int>{4} &&
              constitution_hit_point_adjustments(Profession::thief, 18) == std::vector<int>{2} &&
              constitution_hit_point_adjustments(Profession::cleric, 3) == std::vector<int>{-2},
          "A fighter's adjustment is the Players Handbook's: +3 at 17 and +4 at 18");
    check(constitution_hit_point_adjustments(Profession::fighter_thief, 18, curse) ==
                  std::vector<int>{2, 2} &&
              constitution_hit_point_adjustments(
                  Profession::fighter_thief, 18,
                  opengold::GoldBoxGame::secret_of_the_silver_blades) == std::vector<int>{4, 2},
          "Curse keeps the fighter's extra for a fighter alone; Secret gives it to a "
          "fighter/thief's fighter class");
}

// The Players Handbook's columns the games never read, row by row as OSRIC
// 2.2 restates them (chapter I).
void classic_ability_tables()
{
    const std::array<std::array<int, 4>, 15> strength{{{3, 0, 1, 0},
                                                       {5, 0, 1, 0},
                                                       {7, 0, 1, 0},
                                                       {8, 0, 2, 1},
                                                       {11, 0, 2, 2},
                                                       {12, 0, 2, 4},
                                                       {15, 0, 2, 7},
                                                       {16, 0, 3, 10},
                                                       {17, 0, 3, 13},
                                                       {18, 0, 3, 16},
                                                       {18, 50, 3, 20},
                                                       {18, 51, 4, 25},
                                                       {18, 90, 4, 30},
                                                       {18, 99, 4, 35},
                                                       {18, 100, 5, 40}}};
    for (const auto &[score, exceptional, doors, bars] : strength)
    {
        check(strength_feats(score, exceptional) == StrengthFeats{doors, bars},
              "Strength " + std::to_string(score) + "/" + std::to_string(exceptional) +
                  " opens doors and bends bars as the Players Handbook says");
    }
    check(!strength_feats(19, 0) && !strength_feats(2, 0),
          "The Players Handbook's Strength table runs from 3 to 18/00");
    const std::array<int, 17> languages{0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 6, 7, 8};
    const std::array<int, 17> magic_defense{-3, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5};
    const std::array<Survival, 17> survival{{{35, 40},
                                             {40, 45},
                                             {45, 50},
                                             {50, 55},
                                             {55, 60},
                                             {60, 65},
                                             {65, 70},
                                             {70, 75},
                                             {75, 80},
                                             {80, 85},
                                             {85, 90},
                                             {88, 92},
                                             {91, 94},
                                             {95, 96},
                                             {97, 98},
                                             {99, 100},
                                             {99, 100}}};
    const std::array<Following, 17> following{{{1, -30},
                                               {1, -25},
                                               {2, -20},
                                               {2, -15},
                                               {3, -10},
                                               {3, -5},
                                               {4, 0},
                                               {4, 0},
                                               {4, 0},
                                               {5, 0},
                                               {5, 0},
                                               {6, 5},
                                               {7, 15},
                                               {8, 20},
                                               {10, 30},
                                               {15, 40},
                                               {20, 50}}};
    for (int score = 3; score <= 19; ++score)
    {
        const auto row = static_cast<std::size_t>(score - 3);
        check(additional_languages(score) == languages[row] &&
                  magic_defense_adjustment(score) == magic_defense[row] &&
                  constitution_survival(score) == survival[row] &&
                  charisma_following(score) == following[row],
              "Score " + std::to_string(score) +
                  " has the Players Handbook's languages, magic "
                  "defense, survival and following");
    }
    check(!additional_languages(2) && !additional_languages(20) && !constitution_survival(20) &&
              !charisma_following(20),
          "The tables end at 19");
    check(!spell_learning(8) && spell_learning(9) == SpellLearning{35, 4, 6} &&
              spell_learning(12) == SpellLearning{45, 5, 7} &&
              spell_learning(14) == SpellLearning{55, 6, 9} &&
              spell_learning(16) == SpellLearning{65, 7, 11} &&
              spell_learning(17) == SpellLearning{75, 8, 14} &&
              spell_learning(18) == SpellLearning{85, 9, 18} && !spell_learning(19),
          "A magic-user's Intelligence sets the chance to know a spell and how many it knows");
    check(!spell_failure_percent(12) && spell_failure_percent(13) == 0 &&
              spell_failure_percent(18) == 0,
          "A cleric's spells never fail from Wisdom 13");
    check(wisdom_bonus_spells(12) == std::array<int, 4>{} &&
              wisdom_bonus_spells(13) == std::array<int, 4>{1, 0, 0, 0} &&
              wisdom_bonus_spells(15) == std::array<int, 4>{2, 1, 0, 0} &&
              wisdom_bonus_spells(18) == std::array<int, 4>{2, 2, 1, 1},
          "Wisdom's bonus spells add up as the Players Handbook's table does");
    // A twelfth-level cleric casts spells of levels 1 to 4 in the Realms
    // games, so its slots show the whole of Wisdom's bonus.
    const auto plain = spell_slots(ClassSlot::cleric, 12, 12, 9, pool);
    for (int wisdom = 3; wisdom <= 18; ++wisdom)
    {
        const auto slots = spell_slots(ClassSlot::cleric, 12, wisdom, 9, pool);
        const auto bonus = wisdom_bonus_spells(wisdom);
        for (std::size_t level = 0; level < bonus.size(); ++level)
        {
            check(slots[level] - plain[level] == bonus[level],
                  "The game's slots for Wisdom " + std::to_string(wisdom) +
                      " match the bonus spells at level " + std::to_string(level + 1));
        }
    }
}

opengold::rules::CharacterDraft draft(std::string race, std::string profession,
                                      std::string alignment)
{
    opengold::rules::CharacterDraft result;
    result.name = "Tester";
    result.race = std::move(race);
    result.gender = "male";
    result.character_class = std::move(profession);
    result.alignment = std::move(alignment);
    return result;
}

// Curse of the Azure Bonds's own tables and creation (ovr018, Limits.cs in the
// reconstruction): paladins and rangers, higher levels, a start at 25,000
// experience trained up at once.
void curse_tables_and_creation()
{
    using opengold::rules::CreationField;
    const auto offered = [](Race race, Profession profession, opengold::GoldBoxGame game)
    {
        const auto list = professions_for(race, game);
        return std::ranges::find(list, profession) != list.end();
    };
    check(offered(Race::human, Profession::paladin, curse) &&
              offered(Race::human, Profession::ranger, curse) &&
              offered(Race::half_elf, Profession::cleric_ranger, curse) &&
              !offered(Race::human, Profession::paladin, pool) &&
              !offered(Race::half_elf, Profession::ranger, pool),
          "Curse opens the paladin and ranger; Pool of Radiance does not");
    check(alignments_for(Profession::ranger).size() == 3, "A ranger is good");

    ClassLevels fighter2{};
    level_in(fighter2, ClassSlot::fighter) = 2;
    ClassLevels mage5{};
    level_in(mage5, ClassSlot::magic_user) = 5;
    check(thac0(fighter2, curse) == 20 && thac0(fighter2, pool) == 19 &&
              thac0(mage5, curse) == 20 && thac0(mage5, pool) == 20,
          "Curse's THAC0 table: a level-2 fighter 20, and a level-5 magic-user 20, not its row's "
          "21: the classes it does not have count 20 (classcal.pas, RecalcClassStats)");
    ClassLevels paladin1{};
    level_in(paladin1, ClassSlot::paladin) = 1;
    ClassLevels fighter11{};
    level_in(fighter11, ClassSlot::fighter) = 11;
    check(saving_throws(paladin1, curse) == std::array<int, 5>{12, 13, 14, 15, 15} &&
              saving_throws(fighter11, curse) == std::array<int, 5>{7, 8, 9, 8, 10},
          "Curse's paladin saves 2 better than a fighter; its saves reach level 12");
    check(experience_for_level(ClassSlot::fighter, 12, curse) == 1000001 &&
              experience_for_level(ClassSlot::paladin, 2, curse) == 2751 &&
              !experience_for_level(ClassSlot::fighter, 9, pool),
          "Curse's experience table goes on to level 12");

    auto scores = strength(18);
    check(racial_level_limit(Race::dwarf, ClassSlot::fighter, scores, curse) == 9 &&
              !racial_level_limit(Race::dwarf, ClassSlot::fighter, scores, pool),
          "Curse stops a dwarf fighter of 18 Strength at level 9");
    scores[Ability::intelligence] = 17;
    check(racial_level_limit(Race::elf, ClassSlot::magic_user, scores, curse) == 10 &&
              racial_level_limit(Race::half_elf, ClassSlot::magic_user, scores, curse) == 7,
          "Curse limits elf and half-elf magic-users by Intelligence");

    check(starting_experience(Profession::fighter, curse) == 25000 &&
              starting_experience(Profession::fighter_thief, curse) == 12500 &&
              starting_experience(Profession::fighter_magic_user_thief, curse) == 8333 &&
              starting_experience(Profession::fighter, pool) == 0,
          "Curse's characters start with 25,000 experience, shared among their classes");

    const auto rules = character_rules(default_aging, curse);
    check(rules->identity() == identity(curse) && game_of(rules->identity()) == curse &&
              game_of(identity()) == pool,
          "Curse's rules carry their game in their identity");
    RandomState random{21};
    auto fighter = draft("human", "fighter", "lawful_good");
    check(rules->allows(fighter, CreationField::character_class, "paladin"),
          "Curse's creation offers a human the paladin");
    rules->roll_in_place(fighter, random);
    const auto sheet = rules->evaluate(fighter, opengold::rules::NameRequirement::required);
    check(sheet.original && level_in(sheet.original->class_levels, ClassSlot::fighter) == 5 &&
              sheet.level == 5 && sheet.original->experience == 25000 &&
              sheet.original->platinum == 300 && sheet.original->gold == 0 &&
              sheet.original->thac0 == 16,
          "A Curse fighter starts at level 5 with 25,000 experience and 300 platinum");
    check(sheet.hit_points >= 5, "Each level's training adds Hit Points");
    check(rules->evaluate(fighter, opengold::rules::NameRequirement::required).hit_points ==
              sheet.hit_points,
          "The training's rolls are kept with the draft");

    auto mage = draft("human", "magic_user", "neutral");
    rules->roll_in_place(mage, random);
    const auto wizard = rules->evaluate(mage, opengold::rules::NameRequirement::required);
    std::vector<std::string_view> known;
    for (const int number : wizard.original->known_spells)
    {
        known.push_back(spell(number)->name);
    }
    for (const std::string_view name :
         {"Detect Magic", "Enlarge", "Read Magic", "Sleep", "Magic Missile", "Stinking Cloud",
          "Protection from Evil", "Knock", "Fireball"})
    {
        check(std::ranges::find(known, name) != known.end(),
              "A Curse magic-user starts knowing " + std::string(name));
    }
    check(std::ranges::find(known, std::string_view("Shield")) == known.end(),
          "A Curse magic-user starts with Enlarge, not Shield");

    // Curse's spells beyond Pool of Radiance's, numbered 100 higher.
    check(canonical_spell(58, curse) == 158 && canonical_spell(58, pool) == 58 &&
              canonical_spell(57, curse) == 57 && canonical_spell(92, curse) == 192 &&
              spell(158)->name == "Cure Serious Wounds" && spell(192)->name == "Cone of Cold" &&
              spell(192)->level == 5 && spell_id(177) == "druid:detect_magic" &&
              spell_number("magic_user:cone_of_cold") == 192,
          "Curse's spells beyond Pool of Radiance's have numbers of their own");
    const auto curse_spells = castable_spells(curse);
    check(castable_spells(pool).size() == 56 &&
              std::ranges::find(curse_spells, 174) != curse_spells.end(),
          "Curse's characters may know its spells too");
    check(spell_slots(ClassSlot::magic_user, 9, 10) == SpellSlots{4, 3, 3, 2, 1, 0, 0} &&
              spell_slots(ClassSlot::cleric, 9, 18) == SpellSlots{6, 6, 4, 3, 1, 0, 0},
          "Slots go on to fifth-level spells, a cleric of 18 Wisdom with one more at fourth");
    ClassLevels cleric9{};
    level_in(cleric9, ClassSlot::cleric) = 9;
    // Every class Curse offers, of every race that may take it, rolls and is
    // made (the Character Pool rolls each).
    for (const auto &klass : rules->choices(CreationField::character_class))
    {
        for (const auto &race : rules->choices(CreationField::race))
        {
            auto every = draft(race.id, klass.id, "lawful_good");
            if (!rules->allows(every, CreationField::character_class, klass.id))
            {
                continue;
            }
            for (const auto &alignment : rules->choices(CreationField::alignment))
            {
                if (rules->allows(every, CreationField::alignment, alignment.id))
                {
                    every.alignment = alignment.id;
                    break;
                }
            }
            rules->roll_in_place(every, random);
            check(rules->evaluate(every, opengold::rules::NameRequirement::required).hit_points >=
                      1,
                  "A Curse " + race.id + " " + klass.id + " is made");
        }
    }
    const auto prayers = known_spells(cleric9, 12, {}, curse);
    const auto pool_prayers = known_spells(cleric9, 12, {}, pool);
    check(std::ranges::find(prayers, 174) != prayers.end() &&
              std::ranges::find(pool_prayers, 174) == pool_prayers.end(),
          "A Curse cleric of level 9 knows Flame Strike");
}

void creation_behind_the_rules_interface()
{
    using opengold::rules::CreationField;
    const auto rules = character_rules();
    check(rules->identity() == identity() && identity().module == "opengold.original",
          "The original rules name themselves");
    check(rules->ability_generation() == opengold::rules::AbilityGeneration::rolled_in_place,
          "The original rolls each ability in place");
    const auto races = rules->choices(CreationField::race);
    check(races.size() == 6 && std::ranges::none_of(races,
                                                    [](const auto &race)
                                                    {
                                                        return race.id == "half_orc";
                                                    }),
          "Creation offers the original's six races");
    check(rules->choices(CreationField::background).empty(), "The original has no backgrounds");
    auto dwarf = draft("dwarf", "fighter", "lawful_good");
    check(!rules->allows(dwarf, CreationField::character_class, "magic_user") &&
              rules->allows(dwarf, CreationField::character_class, "fighter_thief"),
          "A dwarf may not be a magic-user, but may be a fighter/thief");
    auto thief = draft("human", "thief", "lawful_good");
    check(!rules->allows(thief, CreationField::alignment, "lawful_good") &&
              rules->allows(thief, CreationField::alignment, "neutral"),
          "A thief is never lawful good");

    RandomState random{11};
    auto mage = draft("elf", "fighter_magic_user", "chaotic_good");
    check(!rules->ability_score(mage, Ability::strength), "No score before the roll");
    rules->roll_in_place(mage, random);
    const auto sheet = rules->evaluate(mage, opengold::rules::NameRequirement::required);
    check(sheet.character_class == "Fighter/Magic-User" && sheet.level == 1 &&
              sheet.level_classes == std::vector<std::string>{"fighter", "magic_user"},
          "A fighter/magic-user starts at level 1 in both classes");
    check(sheet.original && sheet.original->thac0 == 20 && sheet.hit_points >= 1 &&
              sheet.original->magic_user_slots == std::array<int, 9>{1},
          "The sheet carries the original's THAC0, Hit Points and spell slots");
    for (const auto ability : every_ability)
    {
        check(rules->ability_score(mage, ability) == sheet.scores[ability],
              "The draft's scores are the sheet's");
    }
    const auto rolled_again = mage.rules_data;
    rules->roll_in_place(mage, random);
    check(mage.rules_data != rolled_again, "Rolling again replaces the roll");

    // The game's aging rule changes the same rolls' scores.
    const auto youth = draft("human", "fighter", "neutral");
    auto rolled = youth;
    RandomState same{5};
    rules->roll_in_place(rolled, same);
    const auto original_con = rules->evaluate(rolled, opengold::rules::NameRequirement::required)
                                  .scores[Ability::constitution];
    const auto add_con = character_rules(Aging::add)
                             ->evaluate(rolled, opengold::rules::NameRequirement::required)
                             .scores[Ability::constitution];
    check(add_con == std::min(original_con + 1, 18),
          "AD&D aging gives a young adult 1 more Constitution");

    auto unnamed = rolled;
    unnamed.name.clear();
    rejects(
        [&]
        {
            (void)rules->evaluate(unnamed, opengold::rules::NameRequirement::required);
        });
    auto tampered = rolled;
    tampered.rules_data = "1 99 12";
    rejects(
        [&]
        {
            (void)rules->evaluate(tampered, opengold::rules::NameRequirement::required);
        });
    auto forbidden = draft("dwarf", "magic_user", "neutral");
    rejects(
        [&]
        {
            rules->roll_in_place(forbidden, random);
        });
}

// The originals gave a female a lower Strength limit than a male (a human's
// 18/50 against 18/00). OpenGoldBox gives every gender the male limits, in
// every D&D game.
void every_gender_has_the_same_limits()
{
    using opengold::GoldBoxGame;
    static constexpr std::array<Race, 7> krynn_races{
        Race::silvanesti_elf, Race::qualinesti_elf, Race::krynn_half_elf, Race::mountain_dwarf,
        Race::hill_dwarf,     Race::kender,         Race::krynn_human};
    for (const auto game :
         {GoldBoxGame::pool_of_radiance, GoldBoxGame::curse_of_the_azure_bonds,
          GoldBoxGame::secret_of_the_silver_blades, GoldBoxGame::gateway_to_the_savage_frontier,
          GoldBoxGame::pools_of_darkness, GoldBoxGame::treasures_of_the_savage_frontier,
          GoldBoxGame::unlimited_adventures, GoldBoxGame::champions_of_krynn,
          GoldBoxGame::death_knights_of_krynn, GoldBoxGame::dark_queen_of_krynn})
    {
        const auto game_name = " in game " + std::to_string(static_cast<unsigned>(game));
        const std::span<const Race> races =
            opengold::krynn_game(game) ? std::span<const Race>(krynn_races) : every_race;
        for (const auto race : races)
        {
            const auto male = ability_limits(race, Gender::male, game);
            for (const auto gender : {Gender::female, Gender::nonbinary})
            {
                const auto limits = ability_limits(race, gender, game);
                check(limits.minimum == male.minimum && limits.maximum == male.maximum &&
                          limits.exceptional_strength_maximum == male.exceptional_strength_maximum,
                      "Every gender has a male's ability limits" + game_name);
            }
        }
    }
    const auto human = ability_limits(Race::human, Gender::female, GoldBoxGame::pool_of_radiance);
    const auto krynn_human =
        ability_limits(Race::krynn_human, Gender::female, GoldBoxGame::champions_of_krynn);
    check(human.exceptional_strength_maximum == 100 &&
              krynn_human.exceptional_strength_maximum == 100,
          "A female human may reach 18/00, in the Realms and on Krynn");
    const auto base = ability_limits(Race::half_orc, Gender::female);
    check(base.maximum[Ability::strength] == 18 && base.exceptional_strength_maximum == 100,
          "Without a game, a female half-orc may reach 18/00");

    RolledCharacter rolled;
    rolled.strength_percentile = 90;
    for (const auto gender : {Gender::male, Gender::female, Gender::nonbinary})
    {
        check(exceptional_strength(Race::half_orc, gender, Profession::fighter, rolled, 18) == 90,
              "A half-orc fighter of any gender keeps a rolled 18/90");
    }
}

// AD&D's rule, which OpenGoldBox follows in place of the originals' limits by
// race: every race's fighters reach Strength 18/00 but a halfling's and, on
// Krynn, a kender's.
void every_fighter_but_a_halfling_reaches_full_exceptional_strength()
{
    using opengold::GoldBoxGame;
    constexpr int full = 100;
    RolledCharacter rolled;
    rolled.strength_percentile = full;
    for (const auto game :
         {GoldBoxGame::pool_of_radiance, GoldBoxGame::curse_of_the_azure_bonds,
          GoldBoxGame::secret_of_the_silver_blades, GoldBoxGame::gateway_to_the_savage_frontier,
          GoldBoxGame::pools_of_darkness, GoldBoxGame::treasures_of_the_savage_frontier,
          GoldBoxGame::unlimited_adventures})
    {
        const auto game_name = " in game " + std::to_string(static_cast<unsigned>(game));
        for (const auto race :
             {Race::dwarf, Race::elf, Race::gnome, Race::half_elf, Race::half_orc, Race::human})
        {
            const auto limits = ability_limits(race, Gender::male, game);
            check(limits.maximum[Ability::strength] == 18 &&
                      limits.exceptional_strength_maximum == full,
                  "Every race but the halfling may reach 18/00" + game_name);
            check(exceptional_strength(race, Gender::female, Profession::fighter, rolled, 18,
                                       game) == full,
                  "Its fighter keeps a rolled 18/00" + game_name);
        }
        const auto halfling = ability_limits(Race::halfling, Gender::male, game);
        check(halfling.maximum[Ability::strength] == 17 &&
                  halfling.exceptional_strength_maximum == 0,
              "A halfling stops at Strength 17" + game_name);
        check(exceptional_strength(Race::halfling, Gender::male, Profession::fighter, rolled, 17,
                                   game) == 0 &&
                  exceptional_strength(Race::halfling, Gender::male, Profession::fighter, rolled,
                                       18, game) == 0,
              "A halfling fighter has no exceptional Strength" + game_name);
        for (const auto &[race, profession] :
             {std::pair{Race::dwarf, Profession::fighter_thief},
              std::pair{Race::elf, Profession::fighter_magic_user},
              std::pair{Race::half_elf, Profession::cleric_fighter_magic_user},
              std::pair{Race::gnome, Profession::fighter_thief},
              std::pair{Race::half_orc, Profession::cleric_fighter}})
        {
            check(exceptional_strength(race, Gender::male, profession, rolled, 18, game) == full,
                  "A multi-class fighter keeps a rolled 18/00" + game_name);
        }
        check(exceptional_strength(Race::dwarf, Gender::male, Profession::thief, rolled, 18,
                                   game) == 0,
              "A class without a fighter's training still rolls none" + game_name);
    }
    for (const auto game : {GoldBoxGame::champions_of_krynn, GoldBoxGame::death_knights_of_krynn,
                            GoldBoxGame::dark_queen_of_krynn})
    {
        const auto game_name = " in game " + std::to_string(static_cast<unsigned>(game));
        for (const auto race : {Race::silvanesti_elf, Race::qualinesti_elf, Race::krynn_half_elf,
                                Race::mountain_dwarf, Race::hill_dwarf, Race::krynn_human})
        {
            const auto limits = ability_limits(race, Gender::male, game);
            check(limits.maximum[Ability::strength] == 18 &&
                      limits.exceptional_strength_maximum == full,
                  "Every Krynn race but the kender may reach 18/00" + game_name);
            check(exceptional_strength(race, Gender::male, Profession::fighter, rolled, 18, game) ==
                      full,
                  "Its fighter keeps a rolled 18/00" + game_name);
        }
        const auto kender = ability_limits(Race::kender, Gender::male, game);
        check(kender.maximum[Ability::strength] == 16 && kender.exceptional_strength_maximum == 0,
              "A kender stops at Strength 16" + game_name);
        check(exceptional_strength(Race::kender, Gender::male, Profession::fighter, rolled, 18,
                                   game) == 0,
              "A kender fighter has no exceptional Strength" + game_name);
        check(exceptional_strength(Race::qualinesti_elf, Gender::male,
                                   Profession::fighter_magic_user, rolled, 18, game) == full,
              "A Krynn multi-class fighter keeps a rolled 18/00" + game_name);
    }
}

// Creation offers a third gender under the original D&D rules, whose
// character shows as Nonbinary, but not in the Buck Rogers games.
void nonbinary_creation()
{
    using opengold::GoldBoxGame;
    using opengold::rules::CreationField;
    for (const auto game : {GoldBoxGame::pool_of_radiance, GoldBoxGame::champions_of_krynn,
                            GoldBoxGame::dark_queen_of_krynn, GoldBoxGame::unlimited_adventures})
    {
        const auto genders = character_rules(default_aging, game)->choices(CreationField::gender);
        check(genders.size() == 3 && genders[2].id == "nonbinary" &&
                  genders[2].label == "Nonbinary" &&
                  std::ranges::all_of(genders,
                                      [](const auto &gender)
                                      {
                                          return gender.description ==
                                                 "Gender has no effect on ability scores.";
                                      }),
              "The original D&D rules offer a non-binary gender in game " +
                  std::to_string(static_cast<unsigned>(game)));
    }
    for (const auto game : {GoldBoxGame::countdown_to_doomsday, GoldBoxGame::matrix_cubed})
    {
        const auto rules = character_rules(default_aging, game);
        const auto genders = rules->choices(CreationField::gender);
        check(genders.size() == 2 && std::ranges::none_of(genders,
                                                          [](const auto &gender)
                                                          {
                                                              return gender.id == "nonbinary";
                                                          }),
              "The Buck Rogers games keep their two genders");
        check(!rules->allows({}, CreationField::gender, "nonbinary"),
              "The Buck Rogers games refuse a non-binary character");
    }

    const auto rules = character_rules();
    auto fighter = draft("human", "fighter", "neutral");
    check(rules->allows(fighter, CreationField::gender, "nonbinary"),
          "The original rules accept a non-binary character");
    fighter.gender = "nonbinary";
    RandomState random{3};
    rules->roll_in_place(fighter, random);
    check(rules->evaluate(fighter, opengold::rules::NameRequirement::required).gender ==
              "Nonbinary",
          "A non-binary character's sheet shows Nonbinary");
}

// The gender byte OpenGoldBox writes into the original's records for its
// scripts, and the possessive its texts print.
void gender_in_the_original_records()
{
    check(static_cast<unsigned>(gender_from_id("male")) == 0 &&
              static_cast<unsigned>(gender_from_id("female")) == 1 &&
              static_cast<unsigned>(gender_from_id("nonbinary")) == 2,
          "The records hold 0 for male, 1 for female and 2 for non-binary");
    check(gender_from_label("Male") == Gender::male &&
              gender_from_label("Female") == Gender::female &&
              gender_from_label("Nonbinary") == Gender::nonbinary,
          "A sheet's gender names its gender");
    check(possessive_pronoun(Gender::male) == "HIS" &&
              possessive_pronoun(Gender::female) == "HER" &&
              possessive_pronoun(Gender::nonbinary) == "THEIR",
          "The original's texts say THEIR for a non-binary character");
}
} // namespace

// Combat's tables (docs/CAMPAIGN-GUIDE.md, plan step 4), from the original's.
void combat_tables()
{
    check(strength_scale(17, 0) == 17 && strength_scale(18, 0) == 18 &&
              strength_scale(18, 50) == 19 && strength_scale(18, 51) == 20 &&
              strength_scale(18, 90) == 21 && strength_scale(18, 99) == 22 &&
              strength_scale(18, 100) == 23 && strength_scale(19, 0) == 24 &&
              strength_scale(25, 0) == 30,
          "Strength's scale");
    check(strength_to_hit_bonus(3, 0) == -3 && strength_to_hit_bonus(7, 0) == -1 &&
              strength_to_hit_bonus(16, 0) == 0 && strength_to_hit_bonus(17, 0) == 1 &&
              strength_to_hit_bonus(18, 50) == 1 && strength_to_hit_bonus(18, 51) == 2 &&
              strength_to_hit_bonus(18, 100) == 3 && strength_to_hit_bonus(21, 0) == 4 &&
              strength_to_hit_bonus(25, 0) == 7,
          "Strength's to-hit bonus");
    check(strength_damage_bonus(2, 0) == -2 && strength_damage_bonus(5, 0) == -1 &&
              strength_damage_bonus(15, 0) == 0 && strength_damage_bonus(16, 0) == 1 &&
              strength_damage_bonus(17, 0) == 1 && strength_damage_bonus(18, 0) == 2 &&
              strength_damage_bonus(18, 50) == 3 && strength_damage_bonus(18, 75) == 3 &&
              strength_damage_bonus(18, 90) == 4 && strength_damage_bonus(18, 100) == 6 &&
              strength_damage_bonus(19, 0) == 7 && strength_damage_bonus(25, 0) == 14,
          "Strength's damage bonus");
    check(weight_allowance(3, 0) == -350 && weight_allowance(10, 0) == 0 &&
              weight_allowance(16, 0) == 350 && weight_allowance(17, 0) == 500 &&
              weight_allowance(18, 0) == 750 && weight_allowance(18, 100) == 3000 &&
              weight_allowance(25, 0) == 15000,
          "Strength's weight allowance");
    // charhlp.pas, ArmorMoveAdjust: the same in every AD&D Gold Box game.
    check(armored_movement(12, 150, false) == 12 && armored_movement(12, 151, false) == 9 &&
              armored_movement(12, 399, false) == 9 && armored_movement(12, 400, false) == 6,
          "Armor of 151 to 399 coins sets movement 9, heavier armor 6");
    check(armored_movement(12, 300, true) == 12 && armored_movement(12, 400, true) == 9 &&
              armored_movement(12, 100, true) == 12,
          "Magic armor adds 3 to a movement of 9 or less");
    check(armored_movement(6, 150, false) == 6 && armored_movement(6, 150, true) == 6 &&
              armored_movement(6, 300, false) == 6 && armored_movement(3, 400, false) == 3 &&
              armored_movement(9, 400, true) == 9,
          "Armor never makes a creature faster than its own movement, unlike the originals");
    // AD&D's loyalty base taken from 100 (the owner, 2026-12-20).
    check(npc_share_percent(3) == 130 && npc_share_percent(8) == 105 &&
              npc_share_percent(9) == 100 && npc_share_percent(13) == 100 &&
              npc_share_percent(14) == 95 && npc_share_percent(15) == 85 &&
              npc_share_percent(18) == 60 && npc_share_percent(19) == 50 &&
              npc_share_percent(25) == 50 && npc_share_percent(1) == 130,
          "The leader's Charisma scales an NPC's share of the treasure");
    check(encumbered_movement(12, 1012, 500) == 12 && encumbered_movement(12, 1013, 500) == 9 &&
              encumbered_movement(12, 1524, 500) == 6 && encumbered_movement(12, 1525, 500) == 3,
          "A load slows in steps past 512, 768 and 1,024 coins over the allowance");
    check(encumbered_movement(6, 1013, 500) == 6, "A load never speeds a slow creature up");
    check(attacks_this_round(3, 1) == 2 && attacks_this_round(3, 2) == 1 &&
              attacks_this_round(2, 1) == 1 && attacks_this_round(2, 2) == 1,
          "Three attacks in two rounds: two, then one");
    check(minimum_attack_roll(20, 7, 0) == 13 && minimum_attack_roll(20, 7, 1) == 12 &&
              minimum_attack_roll(2, 10, 20) == 2 && minimum_attack_roll(30, -10, -20) == 20,
          "Original attack thresholds use descending AC and natural-roll limits");
    check(!attack_hits(1, 2, 10, 20) && attack_hits(20, 30, -10, -20),
          "A natural 1 misses and a natural 20 hits");
    check(attack_hits(15, 20, 5, 0) && !attack_hits(14, 20, 5, 0) && attack_hits(14, 20, 5, 1),
          "THAC0 20 against Armor Class 5 needs 15, or 14 with a +1");
    check(hit_damage(1, -2) == 0 && hit_damage(4, -2) == 2,
          "Damage below zero is none (the original wrapped it past 250)");
}

// Every game has a rule-set row, and every function of it is filled in.
void every_game_has_a_rule_set()
{
    for (const auto game : opengold::gold_box_games)
    {
        const auto &rules = rule_set(game);
        check(rules.professions_for && rules.ability_limits && rules.class_minimums &&
                  rules.starting_items && rules.starting_age_dice && rules.thac0 &&
                  rules.saving_throws && rules.experience_for_level && rules.known_spells &&
                  rules.racial_level_limit && rules.spell_slots && rules.caster_slots,
              std::string(opengold::game_title(game)) + " has a whole rule set");
    }
    check(rule_set(pool).thac0 == rule_set(curse).thac0 &&
              rule_set(curse).thac0 != rule_set(opengold::GoldBoxGame::champions_of_krynn).thac0,
          "The Realms games share one row and the Krynn games have their own");
}

// A readied item of this special byte and effect byte.
CarriedItem readied_item(int special, int effect = 0, bool readied = true)
{
    CarriedItem carried;
    carried.item.effect_codes = {0, static_cast<std::uint8_t>(effect),
                                 static_cast<std::uint8_t>(special)};
    carried.item.readied_raw = readied ? 1 : 0;
    return carried;
}

// Readied items change scores, thief skills and magic-user slots by their
// special byte from 81h (fxengine.pas, RecalcAbility; classcal.pas,
// RecalcThiefSkills and RecalcSpellSlots; viewchar.pas, ToggleItemEffect).
void readied_items_change_scores()
{
    const auto secret = opengold::GoldBoxGame::secret_of_the_silver_blades;
    const auto death_knights = opengold::GoldBoxGame::death_knights_of_krynn;
    opengold::por::CharacterRecord record;
    record.game = curse;
    record.abilities = record.current_abilities = {12, 12, 12, 10, 12, 12, 0};
    const auto with =
        [&record](std::initializer_list<CarriedItem> items, opengold::GoldBoxGame game = curse)
    {
        auto in = record;
        in.game = game;
        const std::vector<CarriedItem> carried(items);
        return abilities_with_items(in, carried);
    };
    const auto giant = with({readied_item(0x85, 6)});
    check(giant.strength == 24 && giant.exceptional_strength == 0,
          "A Girdle of Storm Giant Strength gives Strength 24");
    check(with({readied_item(0x85, 0)}).exceptional_strength == 100,
          "A girdle of effect 0 gives 18/00");
    check(with({readied_item(0x85, 6, false)}).strength == 12, "A girdle put away gives nothing");
    check(with({readied_item(0x83)}).strength == 12 &&
              with({readied_item(0x83)}, secret).strength == 18 &&
              with({readied_item(0x83)}, secret).exceptional_strength == 100,
          "Gauntlets of ogre power give 18/00 in Secret, nothing in Curse");
    check(with({readied_item(0x82)}).dexterity == 12 &&
              with({readied_item(0x82)}, secret).dexterity == 10,
          "Curse's Gauntlets of Dexterity give 2 to Dexterity 10; Secret's nothing");
    check(with({readied_item(0x88, 3)}).dexterity == 11 &&
              with({readied_item(0x88, 1)}).intelligence == 13,
          "An ioun stone raises the score it names by 1");
    record.abilities.dexterity = record.current_abilities.dexterity = 18;
    check(with({readied_item(0x88, 3)}).dexterity == 18, "An ioun stone raises no score from 18");
    check(with({readied_item(0x8A)}).dexterity == 16, "Gauntlets of Fumbling take 2 Dexterity");
    record.abilities.dexterity = record.current_abilities.dexterity = 10;
    const auto dwarves = with({readied_item(0x86)});
    check(dwarves.constitution == 13 && dwarves.charisma == 11,
          "A Girdle of the Dwarves trades a Charisma for a Constitution");
    check(with({readied_item(0x8C)}).intelligence == 7, "A Hat of Stupidity leaves Intelligence 7");
    const auto robe = with({readied_item(0x8D), readied_item(0x85, 6)});
    check(robe.strength == 3 && robe.intelligence == 3,
          "A Robe of Powerlessness leaves Strength and Intelligence 3, a girdle or not");
    check(with({readied_item(0x85, 6)}, opengold::GoldBoxGame::pool_of_radiance).strength == 12,
          "Pool of Radiance's special bytes name handlers, not these powers");
    record.current_abilities.strength = 15;
    check(with({readied_item(0x82)}).strength == 15, "A score no item touches stays as it is now");

    const std::vector<CarriedItem> gloves{readied_item(0x8B)}, gauntlets{readied_item(0x82)};
    const auto plain = thief_skills(Race::human, 3, 13, curse);
    check(thief_skills(Race::human, 3, 13, curse, thief_skill_item(gloves, curse)) ==
              std::array<int, 8>{thief_skills(Race::human, 5, 13, curse)[0],
                                 thief_skills(Race::human, 7, 13, curse)[1], plain[2], plain[3],
                                 plain[4], plain[5], plain[6], plain[7]},
          "Gloves of Thievery pick pockets at level 5 and open locks at level 7");
    const auto eighth = thief_skills(Race::human, 8, 13, curse);
    const auto gloved = thief_skills(Race::human, 8, 13, curse, ThiefSkillItem::gloves_of_thievery);
    check(gloved[0] == eighth[0] + 5 && gloved[1] == eighth[1] + 5 && gloved[6] == eighth[6] + 5,
          "From level 7 the gloves give every skill 5 more");
    check(thief_skills(Race::human, 2, 13, curse, thief_skill_item(gauntlets, curse)) ==
                  thief_skills(Race::human, 4, 13, curse) &&
              thief_skills(Race::human, 6, 13, curse, ThiefSkillItem::gauntlets_of_dexterity)[3] ==
                  thief_skills(Race::human, 6, 13, curse)[3] + 10,
          "Gauntlets of Dexterity make a low thief one of level 4, a higher one 10 better");
    check(thief_skill_item(gloves, secret) == ThiefSkillItem::none,
          "Secret's thief skills take no items");

    const std::vector<CarriedItem> ring{readied_item(0x81)},
        two_rings{readied_item(0x81), readied_item(0x81)};
    const std::array<int, 9> slots{4, 4, 4, 3, 1, 0, 0, 0, 0};
    check(magic_user_slots_with_items(slots, ring, curse) ==
                  std::array<int, 9>{8, 8, 8, 3, 1, 0, 0, 0, 0} &&
              magic_user_slots_with_items(slots, two_rings, curse)[0] == 16,
          "Each Ring of Wizardry doubles Curse's first- to third-level slots");
    check(magic_user_slots_with_items(slots, ring, secret) ==
                  std::array<int, 9>{4, 4, 4, 3, 2, 0, 0, 0, 0} &&
              magic_user_slots_with_items(slots, ring, death_knights) == slots,
          "Secret's ring doubles fifth-level slots, Death Knights' none");
}

// What a sheet shows of the module's numbers (rules::SheetDisplayRules), for
// issue 862's illustrated elf fighter / magic-user / thief of levels 4 / 4 / 5
// in Pool of Radiance, with nothing readied.
void the_sheet_display_reads_the_engines_numbers()
{
    using opengold::rules::AdvancementState;
    using opengold::rules::SavingThrow;
    const auto module = rules_module();
    const auto *display = module->sheet_display();
    check(display != nullptr, "The original rules explain a sheet's numbers");
    const opengold::test::ForwardingModule wrapped(rules_module());
    check(wrapped.sheet_display() != nullptr, "A wrapped module still explains them");

    opengold::rules::CharacterSheet sheet;
    sheet.identity = identity(pool);
    sheet.name = "Mira";
    sheet.gender = "Female";
    sheet.hit_points = 24;
    sheet.base = sheet.scores = {16, 18, 14, 17, 12, 16};
    sheet.original = opengold::rules::CharacterSheet::Original{};
    auto &numbers = *sheet.original;
    numbers.race = static_cast<int>(Race::elf);
    numbers.profession = static_cast<int>(Profession::fighter_magic_user_thief);
    numbers.class_levels = {0, 0, 4, 0, 0, 4, 5, 0};
    numbers.thac0 = thac0(numbers.class_levels, pool);
    numbers.saving_throws = saving_throws(numbers.class_levels, pool);
    numbers.thief_skills = thief_skills(Race::elf, 5, 18, pool);
    numbers.magic_user_slots = spell_slots(ClassSlot::magic_user, 4, 12, 17, pool);
    numbers.age = 180;

    const auto rows = display->advancement(sheet, 11'250);
    check(rows.size() == 3 && rows[0].class_id == "fighter" && rows[0].level == 4 &&
              rows[0].next_level_experience == 18'001U && rows[0].experience_needed == 6'751U &&
              rows[1].class_id == "magic_user" && rows[1].level == 4 &&
              rows[1].next_level_experience == 22'501U && rows[1].experience_needed == 11'251U &&
              rows[2].class_id == "thief" && rows[2].level == 5 &&
              rows[2].next_level_experience == 20'001U && rows[2].experience_needed == 8'751U,
          "At 11,250 the fighter, magic-user and thief need 6,751, 11,251 and 8,751");
    for (const auto &row : rows)
    {
        check(row.state == AdvancementState::needs_experience, "None of the three is ready");
    }
    check(display->advancement(sheet, 18'001)[0].state == AdvancementState::ready &&
              display->advancement(sheet, 18'001)[0].experience_needed == 0U &&
              module->classes_to_train(sheet, 18'001) == std::vector<std::string>{"fighter"},
          "At 18,001 the fighter is ready, as a hall finds it");
    // An elf fighter of Strength 16 stops at level 5 (racial_level_limit).
    numbers.class_levels[2] = 5;
    check(display->advancement(sheet, 1'000'000)[0].state == AdvancementState::race_limit &&
              !display->advancement(sheet, 1'000'000)[0].next_level_experience,
          "At its race's limit the fighter gains no more");
    numbers.class_levels[2] = 4;
    check(class_level_cap(ClassSlot::fighter,
                          opengold::GoldBoxGame::gateway_to_the_savage_frontier) == 8 &&
              !class_level_cap(ClassSlot::fighter, pool),
          "Gateway caps a fighter at 8; Pool of Radiance has no cap of its own");

    // The stored order is paralysis, petrification, wand, breath, spell; the
    // sheet lists the wand before petrification.
    numbers.saving_throws = {11, 12, 13, 14, 15};
    const auto saves = display->saving_throws(sheet, {}, {});
    const std::array expected{std::pair{SavingThrow::paralysis_poison_death, 11},
                              std::pair{SavingThrow::rod_staff_wand, 13},
                              std::pair{SavingThrow::petrification_polymorph, 12},
                              std::pair{SavingThrow::breath_weapon, 14},
                              std::pair{SavingThrow::spell, 15}};
    for (std::size_t at = 0; at < saves.size(); ++at)
    {
        check(saves[at].kind == expected[at].first && saves[at].base == expected[at].second &&
                  saves[at].roll_bonus == 0 && saves[at].target == expected[at].second,
              "Each save is matched by its meaning");
    }
    auto wise = sheet;
    wise.base[Ability::wisdom] = wise.scores[Ability::wisdom] = 18;
    const auto wise_saves = display->saving_throws(wise, {}, {});
    for (std::size_t at = 0; at < saves.size(); ++at)
    {
        check(wise_saves[at].target == saves[at].target &&
                  wise_saves[at].roll_bonus == saves[at].roll_bonus,
              "Wisdom alone changes no saving throw");
    }

    const auto parts = display->armor_class_parts(sheet, {});
    check(parts.armor == 10 && parts.dexterity == -4 && parts.armor_class == 6 &&
              !parts.armor_item && !parts.shield_item &&
              parts.armor_class == module->character_profile(sheet, {}).armor_class,
          "Unarmored, Dexterity 18 makes Armor Class 6, the profile's");
    const auto attack = display->attack_display(sheet, {});
    check(attack.base_thac0 == 17 && attack.thac0 == 17 && attack.hit_bonuses.empty() &&
              !attack.weapon && attack.attacks_per_two_rounds == 2 &&
              attack.small_medium.count == 1 && attack.small_medium.sides == 2 &&
              attack.small_medium.modifier == 1 && attack.damage_bonus == 1 && !attack.range,
          "Bare-handed it strikes once a round at THAC0 17 for 1d2 + 1");
    // With two +1 bonuses the THAC0 is 15: 5 against AC 10, 15 against AC 0,
    // and 20 from AC -5 down, since a natural 20 always hits.
    check(minimum_attack_roll(15, 10, 0) == 5 && minimum_attack_roll(15, 0, 0) == 15 &&
              minimum_attack_roll(15, -5, 0) == 20 && minimum_attack_roll(15, -10, 0) == 20 &&
              attack_hits(20, 15, -10, 0) && !attack_hits(19, 15, -10, 0),
          "THAC0 15 needs 5, 15 and 20 against AC 10, 0 and -10");
    check(display->movement(sheet, {}, {}) == 12, "Unburdened it moves 12");
    const auto skills = display->thief_skills(sheet, {});
    check(skills && *skills == numbers.thief_skills && (*skills)[0] == 65 && (*skills)[7] == 25,
          "A thief's chances are the sheet's as worn");
    const std::vector<std::string> memorized{"magic_user:magic_missile", "magic_user:sleep",
                                             "magic_user:magic_missile#2"};
    const auto lists = display->spell_lists(sheet, {}, memorized);
    check(lists.size() == 1 && lists[0].class_id == "magic_user" && lists[0].levels.size() == 2 &&
              lists[0].levels[0].used == 3 && lists[0].levels[0].capacity == 3 &&
              lists[0].levels[0].spells.size() == 2 && lists[0].levels[0].spells[0].copies == 2 &&
              lists[0].levels[1].level == 2 && lists[0].levels[1].used == 0 &&
              lists[0].levels[1].capacity == 2 && lists[0].levels[1].spells.empty(),
          "Memorized spells group by level with copies; an empty level keeps its slots, and the "
          "third level, which it cannot cast, is left out");
    numbers.class_levels = {0, 0, 4, 0, 0, 0, 0, 0};
    numbers.magic_user_slots = {};
    numbers.thief_skills = {};
    check(display->spell_lists(sheet, {}, {}).empty() && !display->thief_skills(sheet, {}),
          "A fighter has no spell list and no thief skills");
}

// The owner's rule (CAMPAIGN-GUIDE, the Strength spell): every fighter type,
// a fighter, paladin, ranger or Krynn knight, alone or in a multi-class,
// rolls the Strength spell's d8 and goes on into exceptional Strength, in
// every game.
void the_strength_spell_favours_every_fighter_type()
{
    const auto die_and_reach = [](ClassSlot slot, opengold::GoldBoxGame game)
    {
        ClassLevels levels{};
        level_in(levels, slot) = 3;
        return std::pair{strength_spell_die(levels, game),
                         strengthened(17, 0, levels, game, 3).second};
    };
    for (const auto game :
         {opengold::GoldBoxGame::pool_of_radiance, opengold::GoldBoxGame::curse_of_the_azure_bonds,
          opengold::GoldBoxGame::secret_of_the_silver_blades,
          opengold::GoldBoxGame::champions_of_krynn})
    {
        for (const auto slot : {ClassSlot::fighter, ClassSlot::paladin, ClassSlot::ranger})
        {
            check(die_and_reach(slot, game) == std::pair{8, 20},
                  "Every fighter type rolls the Strength spell's d8 into exceptional Strength");
        }
    }
    for (const auto game :
         {opengold::GoldBoxGame::champions_of_krynn, opengold::GoldBoxGame::death_knights_of_krynn,
          opengold::GoldBoxGame::dark_queen_of_krynn})
    {
        check(die_and_reach(ClassSlot::monk, game) == std::pair{8, 20},
              "A Krynn knight rolls the Strength spell's d8 into exceptional Strength");
    }
    ClassLevels fighter_mage{};
    level_in(fighter_mage, ClassSlot::fighter) = 2;
    level_in(fighter_mage, ClassSlot::magic_user) = 2;
    check(strength_spell_die(fighter_mage, opengold::GoldBoxGame::pool_of_radiance) == 8,
          "A multi-class fighter rolls the d8");
    check(die_and_reach(ClassSlot::magic_user, opengold::GoldBoxGame::dark_queen_of_krynn) ==
              std::pair{4, 0},
          "A magic-user rolls a d4 and stops at 18");
    check(die_and_reach(ClassSlot::thief, opengold::GoldBoxGame::pool_of_radiance) ==
              std::pair{6, 0},
          "A thief rolls a d6 and stops at 18");
}

int main()
{
    try
    {
        the_sheet_display_reads_the_engines_numbers();
        the_strength_spell_favours_every_fighter_type();
        readied_items_change_scores();
        forwarding_preserves_krynn_equipment_rules();
        every_offered_profession_fits_its_race();
        rolled_characters_keep_the_limits();
        racial_adjustments_apply();
        rolls_repeat_from_the_same_state();
        aging();
        a_game_keeps_its_aging();
        thief_skill_chances();
        thac0_is_the_best_class();
        saving_throws_are_the_best_class();
        experience_and_level_limits();
        training();
        spell_slots_and_wisdom();
        paladins_and_rangers_cast();
        darkness_high_level_spells();
        spell_lookup_preserves_original_order();
        dexterity_bonuses();
        constitution_and_age();
        constitution_adjustments_by_class();
        classic_ability_tables();
        creation_behind_the_rules_interface();
        every_gender_has_the_same_limits();
        every_fighter_but_a_halfling_reaches_full_exceptional_strength();
        nonbinary_creation();
        gender_in_the_original_records();
        curse_tables_and_creation();
        combat_tables();
        every_game_has_a_rule_set();
        std::cout << "Original rules passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
