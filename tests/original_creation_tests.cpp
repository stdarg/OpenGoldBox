#include "opengold/dice.h"
#include "opengold/campaign_save.h"
#include "opengold/campaign_session.h"
#include "opengold/combat_demo.h"
#include "tour_access.h"
#include "opengold/character_creator.h"
#include "opengold/character_pool.h"
#include "opengold/buck_rogers_creation.h"
#include "opengold/shop_service.h"
#include <vector>
#include <array>
#include <cstdint>
#include <memory>
#include <set>
#include "opengold/creature_catalog.h"
#include "opengold/coin_purse.h"
#include "opengold/temple_catalog.h"
#include "opengold/training_hall.h"
#include "opengold/original_combat.h"
#include "opengold/original.h"
#include "opengold/original_ammunition.h"
#include "opengold/original_content.h"
#include "opengold/ua_session.h"
#include "opengold/original_saved_characters.h"
#include "opengold/original_spells.h"
#include "opengold/ecl_party_host.h"
#include "installed_games.h"
#include "original_creation_support.h"
#include "test_support.h"
#include "temporary_directory.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <utility>

using namespace opengold;
using opengold::test::check;
using opengold::test::throws;
using rules::CreationField;

namespace
{
void creation_points()
{
    using rules::Ability;
    using rules::ModifyStep;
    const auto raise = ModifyStep::raise, lower = ModifyStep::lower;
    const auto str = Ability::strength, con = Ability::constitution;
    for (const auto difficulty : {Difficulty::easy, Difficulty::normal, Difficulty::hard,
                                  Difficulty::nightmare, Difficulty::infernal})
    {
        CharacterCreator creator(original::character_rules(), 72);
        creator.enable_attribute_points(difficulty);
        creator.name("Rowan");
        creator.select(CreationField::race, "human");
        creator.select(CreationField::gender, "male");
        creator.select(CreationField::character_class, "fighter");
        for (int i = 0; i < 3; ++i)
        {
            creator.next();
        }
        creator.roll();
        const int budget = 6 - 3 * static_cast<int>(difficulty);
        check(creator.points_left() == budget, "The difficulty sets the total pool");
        check(creator.allocation_complete() == (budget >= 0), "Only deductions are required");
        if (budget < 0)
        {
            check(throws(
                      [&]
                      {
                          creator.next();
                      }),
                  "A legal adjustment remains");
        }
        if (budget < 0)
        {
            check(!creator.preview_point(str, raise), "Penalties can only lower scores");
            for (int i = 0; i < -budget; ++i)
            {
                for (auto a : rules::all_abilities)
                {
                    if (creator.preview_point(a, lower))
                    {
                        creator.adjust_point(a, lower);
                        break;
                    }
                }
            }
            check(creator.points_left() == 0 && !creator.preview_point(con, lower),
                  "The deduction stops at three or six total");
            const auto deducted = std::ranges::find_if(rules::all_abilities,
                                                       [&](auto a)
                                                       {
                                                           return creator.points_on(a) < 0;
                                                       });
            const auto untouched = std::ranges::find_if(rules::all_abilities,
                                                        [&](auto a)
                                                        {
                                                            return creator.points_on(a) == 0;
                                                        });
            check(!creator.preview_point(*untouched, raise), "No score rises above its roll");
            creator.adjust_point(*deducted, raise);
            check(creator.points_left() == -1 && !creator.allocation_complete(),
                  "Raising undoes a deduction, which is owed again");
            creator.adjust_point(*deducted, lower);
            creator.next();
            continue;
        }
        if (budget == 0)
        {
            check(creator.allocation_complete() && !creator.preview_point(con, raise),
                  "Hard starts at zero");
            const auto before = creator.sheet();
            creator.adjust_point(con, lower);
            check(creator.points_left() == 1, "Lowering releases a point on Hard");
            creator.adjust_point(con, raise);
            check(creator.sheet().scores == before.scores &&
                      creator.sheet().hit_points == before.hit_points,
                  "Undo restores Constitution and HP");
            continue;
        }
        for (int i = 0; i < 10000 && creator.sheet().original->exceptional_strength != 76; ++i)
        {
            creator.roll();
        }
        check(creator.sheet().original->exceptional_strength == 76,
              "Seeded human Fighter reaches 18/76");
        creator.adjust_point(str, raise);
        check(creator.sheet().original->exceptional_strength == 96,
              "A step buys twenty percentile ranks");
        if (budget >= 4)
        {
            creator.adjust_point(str, raise);
            check(creator.sheet().original->exceptional_strength == 100 &&
                      !creator.preview_point(str, raise),
                  "00 is the cap");
            creator.adjust_point(str, lower);
            check(creator.sheet().original->exceptional_strength == 96 &&
                      creator.points_left() == budget - 2,
                  "Undo exactly refunds a capped step");
        }
        creator.roll();
        check(creator.points_left() == budget && creator.points_on(str) == 0,
              "A reroll resets all allocations");
    }
}

// A human fighter on the Attributes page, rolled until its Strength is 18/76.
CharacterCreator fighter_with_18_76(Difficulty difficulty)
{
    CharacterCreator creator(original::character_rules(), 72);
    creator.enable_attribute_points(difficulty);
    creator.name("Rowan");
    creator.select(CreationField::race, "human");
    creator.select(CreationField::gender, "male");
    creator.select(CreationField::character_class, "fighter");
    for (int i = 0; i < 3; ++i)
    {
        creator.next();
    }
    creator.roll();
    for (int i = 0; i < 10000 && creator.sheet().original->exceptional_strength != 76; ++i)
    {
        creator.roll();
    }
    check(creator.sheet().original->exceptional_strength == 76,
          "Seeded human Fighter reaches 18/76");
    return creator;
}

// A fighter of the race and class on the Attributes page, on Easy, rolled up
// to `rolls` times until `wanted` holds.
template <class Wanted>
CharacterCreator rolled_fighter(GoldBoxGame game, const std::string &race,
                                const std::string &character_class, int rolls, Wanted wanted)
{
    CharacterCreator creator(original::character_rules(original::default_aging, game), 72);
    creator.enable_attribute_points(Difficulty::easy);
    creator.name("Rowan");
    creator.select(CreationField::race, race);
    creator.select(CreationField::gender, "female");
    creator.select(CreationField::character_class, character_class);
    for (int i = 0; i < 3; ++i)
    {
        creator.next();
    }
    creator.roll();
    for (int i = 0; i < rolls && !wanted(creator); ++i)
    {
        creator.roll();
    }
    return creator;
}

// AD&D's rule in place of the originals' limits by race: every race's
// fighter, multi-class or not, can be brought to 18/00 at creation, but a
// halfling's and a kender's. Creation offers no half-orc; its limit is
// tested with the rules (original_rules_tests.cpp).
void every_fighter_but_a_halfling_can_reach_18_00()
{
    const auto str = rules::Ability::strength;
    const auto raise = rules::ModifyStep::raise;
    // From 18/41 three steps reach 18/00 for the five points Easy leaves.
    const auto strong_enough = [](const CharacterCreator &creator)
    {
        return creator.sheet().original->exceptional_strength >= 41;
    };

    struct Case
    {
        GoldBoxGame game;
        std::string race, character_class;
    };

    for (const auto &[game, race, character_class] :
         {Case{GoldBoxGame::pool_of_radiance, "dwarf", "fighter"},
          Case{GoldBoxGame::pool_of_radiance, "elf", "fighter"},
          Case{GoldBoxGame::pool_of_radiance, "gnome", "fighter"},
          Case{GoldBoxGame::pool_of_radiance, "half_elf", "fighter"},
          Case{GoldBoxGame::pool_of_radiance, "dwarf", "fighter_thief"},
          Case{GoldBoxGame::curse_of_the_azure_bonds, "elf", "fighter_magic_user"},
          Case{GoldBoxGame::champions_of_krynn, "qualinesti_elf", "fighter"},
          Case{GoldBoxGame::dark_queen_of_krynn, "mountain_dwarf", "fighter"}})
    {
        const auto who = race + " " + character_class;
        auto creator = rolled_fighter(game, race, character_class, 20000, strong_enough);
        check(strong_enough(creator), "A seeded roll gives exceptional Strength: " + who);
        while (creator.preview_point(str, raise))
        {
            creator.adjust_point(str, raise);
        }
        check(creator.sheet().scores[str] == 18 &&
                  creator.sheet().original->exceptional_strength == 100,
              "Points bring the fighter to 18/00: " + who);
    }
    for (const auto &[game, race, character_class] :
         {Case{GoldBoxGame::pool_of_radiance, "halfling", "fighter"},
          Case{GoldBoxGame::champions_of_krynn, "kender", "fighter"}})
    {
        const auto who = race + " " + character_class;
        const int top = race == "kender" ? 16 : 17;
        const auto at_top = [top](const CharacterCreator &creator)
        {
            return creator.sheet().scores[rules::Ability::strength] == top;
        };
        auto creator = rolled_fighter(game, race, character_class, 20000, at_top);
        check(at_top(creator), "A seeded roll gives the race's highest Strength: " + who);
        check(!creator.preview_point(str, raise) &&
                  creator.sheet().original->exceptional_strength == 0,
              "No point raises it further, and it has no exceptional Strength: " + who);
    }
}

// A Strength step costs two points when its higher end is above 18/70, and
// gives two back when lowered; every other step is one point.
void strength_above_18_70_costs_two_points()
{
    using rules::Ability;
    using rules::ModifyStep;
    const auto raise = ModifyStep::raise, lower = ModifyStep::lower;
    const auto str = Ability::strength, con = Ability::constitution, dex = Ability::dexterity;
    const auto percentile = [](const CharacterCreator &creator)
    {
        return creator.sheet().original->exceptional_strength;
    };
    {
        auto creator = fighter_with_18_76(Difficulty::easy);
        check(creator.step_cost(str, raise) == 2 && creator.step_cost(con, raise) == 1,
              "The step from 18/76 to 18/96 costs two points, a Constitution step one");
        creator.adjust_point(str, raise);
        check(percentile(creator) == 96 && creator.points_on(str) == 2 &&
                  creator.points_left() == 4,
              "18/76 to 18/96 spends two points");
        creator.adjust_point(str, raise);
        check(percentile(creator) == 100 && creator.points_on(str) == 4 &&
                  creator.points_left() == 2 && creator.step_cost(str, raise) == 0,
              "18/96 to 18/00 spends two more, and 18/00 is the top");
        creator.adjust_point(str, lower);
        creator.adjust_point(str, lower);
        check(percentile(creator) == 76 && creator.points_on(str) == 0 &&
                  creator.points_left() == 6,
              "Lowering both steps gives all four points back");
        check(creator.step_cost(str, lower) == 2, "Lowering 18/76 gives two points back");
        creator.adjust_point(str, lower);
        check(percentile(creator) == 56 && creator.points_on(str) == -2 &&
                  creator.points_left() == 8 && creator.step_cost(str, lower) == 1 &&
                  creator.step_cost(str, raise) == 2,
              "18/76 to 18/56 frees two points; 18/56 to 18/36 would free one");
        creator.adjust_point(str, lower);
        check(percentile(creator) == 36 && creator.points_on(str) == -3 &&
                  creator.step_cost(str, raise) == 1,
              "Steps at or below 18/70 are one point each way");
    }
    {
        // Hard: no points until a score is lowered.
        auto creator = fighter_with_18_76(Difficulty::hard);
        creator.adjust_point(con, lower);
        check(creator.points_left() == 1 && !creator.preview_point(str, raise) &&
                  creator.step_cost(str, raise) == 2 &&
                  throws(
                      [&]
                      {
                          creator.adjust_point(str, raise);
                      }),
              "A two-point step is unavailable with one point left");
        creator.adjust_point(dex, lower);
        check(creator.preview_point(str, raise).has_value(), "Two points left buy the step");
        creator.adjust_point(str, raise);
        check(percentile(creator) == 96 && creator.points_left() == 0, "The step takes both");
    }
    {
        // Nightmare deducts three: a step down from above 18/70 counts as two.
        auto creator = fighter_with_18_76(Difficulty::nightmare);
        check(creator.points_left() == -3 && !creator.preview_point(str, raise),
              "Nightmare owes three points and raises nothing");
        creator.adjust_point(str, lower);
        check(percentile(creator) == 56 && creator.points_on(str) == -2 &&
                  creator.points_left() == -1 && !creator.allocation_complete(),
              "18/76 to 18/56 counts as two points deducted");
        creator.adjust_point(str, lower);
        check(percentile(creator) == 36 && creator.points_left() == 0 &&
                  creator.allocation_complete(),
              "18/56 to 18/36 counts as one");
        creator.adjust_point(str, raise);
        creator.adjust_point(str, raise);
        check(percentile(creator) == 76 && creator.points_left() == -3,
              "Restoring both steps owes all three again");
        creator.adjust_point(con, lower);
        creator.adjust_point(con, lower);
        check(creator.points_left() == -1 && !creator.preview_point(str, lower) &&
                  creator.preview_point(dex, lower).has_value(),
              "With one point owed, a two-point deduction is unavailable");
    }
}

// Store keeps the whole roll with the points spent on it; Restore brings it
// back after another roll. A change of race, gender or class, and starting
// over, drop the stored roll.
void a_stored_roll_is_restored_whole()
{
    using rules::Ability;
    using rules::ModifyStep;
    auto creator = fighter_with_18_76(Difficulty::easy);
    check(!creator.has_stored_roll() && throws(
                                            [&]
                                            {
                                                creator.restore_roll();
                                            }),
          "Nothing is stored before Store");
    creator.adjust_point(Ability::strength, ModifyStep::raise);
    creator.adjust_point(Ability::constitution, ModifyStep::lower);
    creator.store_roll();
    const auto stored = creator.sheet();
    const auto stored_gold = creator.starting_gold();
    const auto stored_platinum = creator.starting_platinum();
    const auto same_as_stored = [&]
    {
        const auto sheet = creator.sheet();
        return sheet.scores == stored.scores &&
               sheet.original->exceptional_strength == stored.original->exceptional_strength &&
               sheet.hit_points == stored.hit_points &&
               sheet.original->age == stored.original->age &&
               sheet.original->gold == stored.original->gold &&
               sheet.original->platinum == stored.original->platinum &&
               creator.starting_gold() == stored_gold &&
               creator.starting_platinum() == stored_platinum &&
               creator.points_on(Ability::strength) == 2 &&
               creator.points_on(Ability::constitution) == -1 && creator.points_left() == 5;
    };
    check(creator.has_stored_roll() && same_as_stored(), "Storing changes nothing");
    for (int i = 0; i < 100 && creator.sheet().scores == stored.scores; ++i)
    {
        creator.roll();
    }
    check(!same_as_stored() && creator.has_stored_roll(),
          "Another roll replaces the scores and keeps the stored roll");
    creator.restore_roll();
    check(same_as_stored(), "Restore brings back the scores, Hit Points, age, money and points");
    creator.adjust_point(Ability::constitution, ModifyStep::raise);
    check(creator.sheet().scores[Ability::constitution] ==
                  stored.scores[Ability::constitution] + 1 &&
              creator.points_left() == 4,
          "The restored points can be changed");
    creator.restore_roll();
    check(same_as_stored() && creator.has_stored_roll(), "The stored roll can be restored again");

    for (const auto &[field, other] :
         {std::pair{CreationField::race, "dwarf"}, std::pair{CreationField::gender, "female"},
          std::pair{CreationField::character_class, "cleric"}})
    {
        auto changed = fighter_with_18_76(Difficulty::easy);
        changed.store_roll();
        changed.select(field, other);
        check(!changed.has_stored_roll() && throws(
                                                [&]
                                                {
                                                    changed.restore_roll();
                                                }),
              "A change of race, gender or class drops the stored roll");
    }
    creator.restart();
    check(!creator.has_stored_roll(), "Starting over drops the stored roll");

    CharacterCreator unrolled(original::character_rules(), 72);
    check(throws(
              [&]
              {
                  unrolled.store_roll();
              }),
          "Only a rolled character can be stored");
}

// The original's creation, as its pages ask it: race and gender with the
// name, class, alignment, the roll kept or rolled again, the icon, the
// portrait and the sheet.
void the_original_pages_in_their_order()
{
    CharacterCreator creator(original::character_rules(), 9);
    check(creator.draft().race == "dwarf" &&
              creator.rules().allows(creator.draft(), CreationField::character_class,
                                     creator.draft().character_class) &&
              creator.rules().allows(creator.draft(), CreationField::alignment,
                                     creator.draft().alignment),
          "A new character starts on choices its race and class allow");
    check(throws(
              [&]
              {
                  creator.select(CreationField::character_class, "magic_user");
              }),
          "A dwarf cannot be a magic-user");
    creator.select(CreationField::race, "elf");
    creator.select(CreationField::character_class, "fighter_magic_user");
    creator.select(CreationField::race, "dwarf");
    check(creator.draft().character_class != "fighter_magic_user" &&
              creator.rules().allows(creator.draft(), CreationField::character_class,
                                     creator.draft().character_class),
          "A race that does not allow the class takes the first class it does");
    creator.select(CreationField::race, "human");
    creator.select(CreationField::character_class, "thief");
    check(creator.rules().allows(creator.draft(), CreationField::alignment,
                                 creator.draft().alignment) &&
              creator.draft().alignment != "lawful_good",
          "A class that does not allow the alignment takes the first it does");
    check(throws(
              [&]
              {
                  creator.next();
              }),
          "The name comes first");
    creator.name("Tessa");
    creator.next();
    check(creator.step() == CreationStep::character_class, "The class follows the race");
    creator.next();
    check(creator.step() == CreationStep::alignment, "The alignment follows the class");
    creator.next();
    check(creator.step() == CreationStep::attributes, "The roll follows the alignment");
    check(!creator.scores_assigned() && throws(
                                            [&]
                                            {
                                                creator.next();
                                            }),
          "The character must be rolled before going on");
    creator.roll();
    const auto first = creator.draft().rules_data;
    check(creator.scores_assigned() && creator.starting_gold() > 0 &&
              creator.starting_gold() == creator.sheet().original->gold,
          "The roll gives the scores and the gold the class rolled");
    creator.roll();
    check(creator.draft().rules_data != first, "Rolling again replaces the character");
    creator.back();
    creator.back();
    creator.select(CreationField::character_class, "fighter");
    check(!creator.scores_assigned() && creator.starting_gold() == 0,
          "Another class is rolled again");
    creator.next();
    creator.next();
    creator.roll();
    creator.next();
    check(creator.step() == CreationStep::portrait, "The portrait follows the roll");
    creator.next();
    check(creator.step() == CreationStep::combat_icon, "The icon follows the portrait");
    creator.next();
    check(creator.step() == CreationStep::sheet, "The sheet ends creation");
    const auto character = creator.create_character();
    check(character.sheet().identity == original::identity() &&
              character.sheet().character_class == "Fighter" && character.sheet().original,
          "The character is made under the original rules");
    creator.back();
    check(creator.step() == CreationStep::combat_icon, "Back returns to the icon");
    creator.back();
    check(creator.step() == CreationStep::portrait, "Back returns to the portrait");
}

// A human fighter made on the original's pages.
Character made_fighter(std::shared_ptr<const rules::CharacterRules> rules)
{
    CharacterCreator creator(std::move(rules), 21);
    creator.select(CreationField::race, "human");
    creator.select(CreationField::character_class, "fighter");
    creator.name("Gareth");
    for (int page = 0; page < 3; ++page)
    {
        creator.next();
    }
    creator.roll();
    for (int page = 0; page < 3; ++page)
    {
        creator.next();
    }
    return creator.create_character();
}

#ifndef PRODUCTION_BUILD
void admin_experience_enables_original_training()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto id = party.add_pc(made_fighter(creation));
    party.add_coins(Coin::gold, 1000);
    party.give_experience_for_testing(id, 2000);
    check(!party.ready_to_advance(id) && party.member(id).experience == 2000,
          "An exact Original XP grant stays below the fighter's training threshold");
    party.give_experience_for_testing(id, 1);
    const auto hall = party.hall_training(id, TrainingHall::fighters);
    check(hall.denial == TrainingDenial::none &&
              hall.classes == std::vector<std::string>{"fighter"} &&
              party.member(id).character.sheet().level == 1,
          "Admin XP unlocks the fighter's normal training without applying it");
}
#endif

// Training under the original rules: the experience share, readiness by the
// class's table, the level and its Hit Points rolled once and kept, and the
// level made again the same from a save.
void a_fighter_trains_and_keeps_the_level()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto id = party.add_pc(made_fighter(creation));
    const auto &sheet = party.member(id).character.sheet();
    check(party.member(id).character.appearance().icon_size == por::IconSize::regular,
          "A human keeps the tall drawing even though the fighter occupies one square");
    const bool strong = sheet.scores[rules::Ability::strength] > 15;
    party.award_experience(1000, "test:first");
    check(party.member(id).experience == (strong ? 1100U : 1000U),
          "A fighter's share of experience follows its Strength");
    check(!party.ready_to_advance(id) && !party.level_due(party.member(id)),
          "A fighter is not ready below 2001 experience");
    party.award_experience(1001, "test:second");
    check(party.ready_to_advance(id) && !party.can_advance(id),
          "A fighter is ready at 2001 experience, and trains only at a hall");
    party.begin_combat();
    check(!party.ready_to_advance(id) && party.level_due(party.member(id)),
          "A fight keeps the fighter's level waiting");
    party.end_combat();
    party.add_coins(Coin::gold, 3000);
    check(party.hall_training(id, TrainingHall::clerics).denial == TrainingDenial::other_hall,
          "The clerics' hall does not train a fighter");
    const auto hall = party.hall_training(id, TrainingHall::fighters);
    check(hall.denial == TrainingDenial::none &&
              hall.classes == std::vector<std::string>{"fighter"},
          "The fighters' hall trains it as a fighter");
    // The later games' halls by their scripts' class masks (TRAIN_MASK).
    check(party.hall_training(id, 0x01U).denial == TrainingDenial::other_hall &&
              party.hall_training(id, 0x08U).classes == std::vector<std::string>{"fighter"} &&
              party.hall_training(id, 127U).denial == TrainingDenial::none,
          "A hall of a class mask trains the classes its bits name");
    check(original_mask_classes(0x22) ==
                  std::vector<std::string_view>{"cleric", "druid", "ranger"} &&
              original_mask_classes(0x04) == std::vector<std::string_view>{"thief", "monk"} &&
              original_mask_classes(original_class_mask(TrainingHall::fighters)) ==
                  original_hall_classes(TrainingHall::fighters),
          "A mask's bits: clerics and druids 2, thieves and monks 4, rangers 20h");
    const int before = party.member(id).character.sheet().hit_points;
    const auto gold = gold_value(party.state().wealth);
    party.train_at_hall_level(id, TrainingHall::fighters, {});
    check(gold_value(party.state().wealth) == gold - 1000, "Training costs 1000 gp");
    const auto &trained = party.member(id).character.sheet();
    check(trained.original->class_levels[2] == 2 && trained.level == 2 &&
              trained.hit_points > before &&
              party.member(id).vitals.hit_points == trained.hit_points,
          "Training raises the fighter to level 2 with more Hit Points");
    check(!party.member(id).character.advancements().front().rules_data.empty(),
          "The level keeps what it rolled");
    const auto saved = encode_campaign(party, nullptr, "training-check");
    const auto module = original::rules_module();
    const auto loaded = decode_campaign(saved, *creation, *module, "training-check", nullptr);
    check(loaded.party.roster.front().character.sheet().hit_points == trained.hit_points &&
              loaded.party.roster.front().character.sheet().original->class_levels ==
                  trained.original->class_levels,
          "A saved level is made again the same");

    // Experience for two levels trains one, and is cut short of the second.
    party.award_experience(60000, "test:lots");
    party.train_at_hall_level(id, TrainingHall::fighters, {});
    check(party.member(id).character.sheet().original->class_levels[2] == 3 &&
              party.member(id).experience == 8000,
          "Training takes one level and keeps just short of the next but one");
    check(!party.level_due(party.member(id)), "No level is due once the hall has trained it");
}

// A design may start its party above the last Hit Die. The save keeps its
// creation dice and awarded levels, including those an earlier build awarded.
void ua_fixed_hit_points_survive_replay()
{
    const auto ua = GoldBoxGame::unlimited_adventures;
    original::Content content;
    content.game = ua;
    std::shared_ptr<const rules::CharacterRules> creation =
        original::design_character_rules(original::Aging::off, {500001, 1000});
    CampaignParty party(original::rules_module(content), creation);
    auto draft = made_fighter(creation).creation_data();
    rules::AbilityArray<int> abilities{15, 15, 15, 15, 15, 15};
    abilities[rules::Ability::constitution] = 18;
    creation->set_rolled_scores(draft, abilities);
    check(draft.rules_data.ends_with(" 0"), "UA creation generates no die for fighter level ten");
    const auto current = party.add_pc(Character(*creation, draft, {}));
    // Old UA files stored an unused d10 for this fixed level and awarded +4 Constitution.
    draft.name = "Veteran";
    check(draft.rules_data.starts_with("2 "), "New UA rolls carry their own format");
    draft.rules_data.front() = '1';
    draft.rules_data.back() = '6';
    const auto prior = party.add_pc(Character(*creation, draft, {}));
    const auto hp = party.member(current).character.sheet().hit_points;
    check(party.member(current).character.sheet().level == 10 &&
              party.member(prior).character.sheet().hit_points == hp + 4,
          "Fixed HP at creation distinguishes new characters and historical creations");
    const DesignSave design{"HP.DSN", {}};
    const auto reload = [&]
    {
        const auto saved = encode_campaign(party, nullptr, "ua-hp", ua, &design);
        auto loaded = decode_campaign(saved, *creation, party.rule_module(), "ua-hp", nullptr);
        party.restore(std::move(loaded.party));
    };
    // Rebuild a saved training awarded under the former rule to this veteran.
    auto state = party.checkpoint();
    state.roster.front().vitals.hit_points -= 5;
    auto &veteran = state.roster.back();
    rules::AdvancementChoice historical;
    historical.rules_data = "1 4 3";
    check(veteran.character.advance(party.rule_module(), veteran.vitals, historical),
          "An original UA training history replays");
    party.restore(std::move(state));
    reload();
    check(party.hit_point_maximum(prior) == hp + 4 + 7 &&
              party.member(prior).vitals.hit_points == hp + 4 + 7,
          "Old creation and hall gains still load at their original full health");
    party.award_experience(2000000, "ua:fixed-hp");
    party.add_coins(Coin::platinum, 1000);
    party.train_at_hall_level(current, TrainingHall::fighters, {});
    reload();
    check(party.member(current).character.sheet().level == 11 &&
              party.hit_point_maximum(current) == hp + 3 &&
              party.member(current).vitals.hit_points == hp + 3 - 5,
          "Training after loading grants three HP once and preserves the fighter's five wounds");
    party.award_experience(2000000, "ua:veteran-fixed-hp");
    party.train_at_hall_level(prior, TrainingHall::fighters, {});
    reload();
    check(party.member(prior).character.sheet().level == 12 &&
              party.hit_point_maximum(prior) == hp + 4 + 7 + 3,
          "An old veteran's first new training grants the DOS fixed amount");
}

// The same party after a save and a load.
void save_and_load(CampaignParty &party, const rules::CharacterRules &creation, GoldBoxGame game)
{
    const DesignSave design{"HP.DSN", {}};
    const auto *kept = game == GoldBoxGame::unlimited_adventures ? &design : nullptr;
    const auto saved = encode_campaign(party, nullptr, "awards", game, kept);
    auto loaded = decode_campaign(saved, creation, party.rule_module(), "awards", nullptr);
    party.restore(std::move(loaded.party));
}

// Curse's and Gateway's fighter gains 3 Hit Points at level 10 and no
// Constitution bonus (chargen.pas, ConHpBonus). A save made when it still
// gained 4 more keeps them, and its next training is the original's.
void fixed_levels_add_no_constitution_in_curse_and_gateway()
{
    for (const auto game :
         {GoldBoxGame::curse_of_the_azure_bonds, GoldBoxGame::gateway_to_the_savage_frontier})
    {
        original::Content content;
        content.game = game;
        const auto creation = std::shared_ptr<const rules::CharacterRules>(
            original::character_rules(original::Aging::off, game));
        CampaignParty party(original::rules_module(content), creation);
        auto draft = made_fighter(creation).creation_data();
        rules::AbilityArray<int> abilities{15, 15, 15, 15, 15, 15};
        abilities[rules::Ability::constitution] = 18;
        creation->set_rolled_scores(draft, abilities);
        const auto id = party.add_pc(Character(*creation, draft, {}));

        // A saved training holds the classes and the dice (a fighter's is 1 <<
        // 2) and, since the correction, the award's mark.
        const auto train = [&](const std::string &dice, bool marked)
        {
            auto state = party.checkpoint();
            auto &member = state.roster.front();
            rules::AdvancementChoice choice;
            choice.rules_data = "1 4 " + dice;
            if (marked)
            {
                choice.training["constitution_award"] = {"original"};
            }
            const int before = member.character.sheet().hit_points;
            check(member.character.advance(party.rule_module(), member.vitals, choice),
                  "A saved training replays");
            const int gain = member.character.sheet().hit_points - before;
            party.restore(std::move(state));
            return gain;
        };
        while (party.member(id).character.sheet().level < 9)
        {
            check(train("5", false) == 9, "A rolled level adds 4 for Constitution 18");
        }
        check(train("3", false) == 7, "A level 10 saved under the earlier rule keeps its 7");
        check(train("3", true) == 3, "A level past the Hit Dice adds 3");
        const int whole = party.hit_point_maximum(id);
        save_and_load(party, *creation, game);
        check(party.hit_point_maximum(id) == whole && party.member(id).vitals.hit_points == whole &&
                  party.member(id).character.sheet().level == 11,
              "Both trainings load with the Hit Points they gave");
        if (game == GoldBoxGame::curse_of_the_azure_bonds)
        {
            party.award_experience(3000000, "awards:next");
            party.add_coins(Coin::platinum, 1000);
            party.train_at_hall_level(id, TrainingHall::fighters, {});
            save_and_load(party, *creation, game);
            check(party.hit_point_maximum(id) == whole + 3,
                  "The hall's next training after loading is the original's");
        }
    }
}

// The kit's hp_adjust counts the Constitution of the classes trained, apart
// from the dice (charview.c). Characters saved while it counted every class
// held keep their Hit Points, from creation and from a hall.
void the_kit_counts_the_trained_classes_constitution()
{
    const auto ua = GoldBoxGame::unlimited_adventures;
    original::Content content;
    content.game = ua;
    // Experience at which the thief is a level above the fighter.
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::design_character_rules(original::Aging::off, {44002, 1000});
    CampaignParty party(original::rules_module(content), creation);
    auto draft = made_fighter(creation).creation_data();
    draft.race = "dwarf";
    draft.character_class = "fighter_thief";
    draft.alignment = "chaotic_neutral";
    RandomState random{2026};
    creation->roll_in_place(draft, random);
    rules::AbilityArray<int> abilities{15, 15, 15, 15, 15, 15};
    abilities[rules::Ability::constitution] = 16;
    creation->set_rolled_scores(draft, abilities);
    const auto current = party.add_pc(Character(*creation, draft, {}));
    draft.name = "Veteran";
    draft.rules_data.front() = '1';
    const auto prior = party.add_pc(Character(*creation, draft, {}));
    const int hp = party.hit_point_maximum(current), prior_hp = party.hit_point_maximum(prior);
    check(prior_hp > hp, "An earlier roll keeps the bonus of the class that did not train");

    // The thief alone (1 << 6) rolls 4: 4 / 2 + 2 / 2 by the original, and
    // (4 + 2 + 2) / 2 with both classes' bonus.
    auto state = party.checkpoint();
    rules::AdvancementChoice choice;
    choice.rules_data = "1 64 4";
    auto historical = choice, between = choice;
    between.training["ua_hit_dice"] = {"dos"};
    choice.training["constitution_award"] = {"original"};
    const auto train = [&](std::size_t at, const rules::AdvancementChoice &training)
    {
        auto &member = state.roster.at(at);
        check(member.character.advance(party.rule_module(), member.vitals, training),
              "A kit training replays");
    };
    train(0, choice);
    train(1, historical);
    train(1, between);
    party.restore(std::move(state));
    save_and_load(party, *creation, ua);
    check(party.hit_point_maximum(current) == hp + 3, "Only the thief's Constitution counts");
    check(party.hit_point_maximum(prior) == prior_hp + 8,
          "Both earlier awards load with the Hit Points they gave");
}

// Add Character checks the active level in the ranger slot. Load Game and
// scripted recruitment use different DOS paths.
void three_rangers_can_join()
{
    using enum GoldBoxGame;
    const auto create = [](const std::shared_ptr<const rules::CharacterRules> &rules,
                           std::string_view race, std::string_view profession,
                           std::string_view name)
    {
        CharacterCreator creator(rules, 71);
        creator.select(CreationField::race, std::string(race));
        creator.select(CreationField::character_class, std::string(profession));
        creator.select(CreationField::alignment, "lawful_good");
        creator.name(std::string(name));
        test::walk_original_creation(creator);
        return creator.create_character();
    };
    for (const auto game :
         {curse_of_the_azure_bonds, secret_of_the_silver_blades, gateway_to_the_savage_frontier,
          pools_of_darkness, treasures_of_the_savage_frontier, champions_of_krynn,
          death_knights_of_krynn, dark_queen_of_krynn, unlimited_adventures})
    {
        std::shared_ptr<const rules::CharacterRules> rules =
            original::character_rules(original::default_aging, game);
        original::Content content;
        content.game = game;
        CampaignParty party(original::rules_module(content), rules);
        const auto race = krynn_game(game) ? "krynn_human" : "human";
        const auto first = party.add_pc(create(rules, race, "ranger", "First"));
        const bool multiclass = game == curse_of_the_azure_bonds;
        const auto companion = create(rules, multiclass ? "half_elf" : race,
                                      multiclass ? "cleric_ranger" : "ranger", "Companion");
        const auto npc = party.recruit("original:companion", companion, 75);
        (void)party.add_pc(create(rules, race, "ranger", "Third"));
        auto candidate = create(rules, race, "ranger", "Fourth");
        const DesignSave design{"ranger-test.dsn", {}};
        const auto save = [&]
        {
            return encode_campaign(party, nullptr, "rangers", game,
                                   game == unlimited_adventures ? &design : nullptr);
        };
        const auto saved = save();
        auto decoded = decode_campaign(saved, *rules, party.rule_module(), "rangers", nullptr);
        party.restore(std::move(decoded.party));
        test::rejects_mentioning(
            [&]
            {
                (void)party.add_pc(candidate);
            },
            "Too many rangers");
        check(save() == saved, "A fourth ranger consumes no roster entry, slot or member ID");
        (void)party.add_pc(create(rules, race, "fighter", "Guard"));
        party.remove(npc);
        const auto fourth = party.add_pc(candidate);
        test::rejects_mentioning(
            [&]
            {
                party.rejoin(npc);
            },
            "Too many rangers");
        check(party.recruit("original:companion", companion, 75) == npc &&
                  party.state().slots[6] == npc,
              "Scripted NPC recruitment bypasses the Add Character cap");
        party.remove(first);
        test::rejects_mentioning(
            [&]
            {
                party.rejoin(first);
            },
            "Too many rangers");
        party.remove(fourth);
        party.rejoin(first);
        check(party.state().slots[0] == first,
              "Removing an active ranger frees a place for a reserved ranger");
    }

    std::shared_ptr<const rules::CharacterRules> pool =
        original::character_rules(original::default_aging, pool_of_radiance);
    auto pool_record = create(pool, "human", "fighter", "Pool").sheet();
    pool_record.original->class_levels[static_cast<std::size_t>(original::ClassSlot::ranger)] = 1;
    std::array occupied{&std::as_const(pool_record), &std::as_const(pool_record),
                        &std::as_const(pool_record)};
    check(!original::ranger_party_full(pool_record, occupied),
          "Pool has no ranger admission check, even on a record with ranger levels");

    // A saved group can already contain four rangers, e.g. a character changed
    // class after joining. Pools' Load Game appends its members directly.
    std::shared_ptr<const rules::CharacterRules> secret =
        original::character_rules(original::default_aging, secret_of_the_silver_blades);
    original::Content before;
    before.game = secret_of_the_silver_blades;
    CampaignParty earlier(original::rules_module(before), secret);
    const auto id = earlier.add_pc(create(secret, "human", "ranger", "Veteran"));
    original::Content after;
    after.game = pools_of_darkness;
    CampaignParty sequel(original::rules_module(after),
                         original::character_rules(original::default_aging, after.game));
    for (int i = 0; i < 3; ++i)
    {
        (void)sequel.bring_across(earlier.member(id));
    }
    test::rejects_mentioning(
        [&]
        {
            (void)sequel.bring_across(earlier.member(id));
        },
        "Too many rangers");
    (void)sequel.bring_across(earlier.member(id), {}, std::nullopt,
                              CampaignParty::ConvertedItems::unreadied,
                              CampaignParty::TransferRoster::saved_party);
    check(sequel.state().roster.size() == 4,
          "Loading an existing DOS group preserves its four rangers");
}

// Curse's change of class for a human (classcal.pas, ChangeClass and
// EarlierClassActive): a fighter of 18 in every score may become a cleric,
// not a fighter again; it is then a level 1 cleric with no experience, its
// fighter's levels kept apart. Its fighter's THAC0, attacks and saves stop
// counting, and it gains no Hit Points by training, until its cleric level
// passes its fighter level; then they count again. It never changes again,
// and a save makes it again the same.
void curse_humans_change_class()
{
    using original::ClassSlot;
    constexpr auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, curse);
    original::Content content;
    content.game = curse;
    CampaignParty party(original::rules_module(content), creation);
    const auto id = test::add_original_character(party, creation, {31, "human", "fighter", "Dual"});
    test::modify_to_the_highest(party, id);
    const auto before = party.member(id).character.sheet();
    const int fighter = before.original->class_levels[static_cast<std::size_t>(ClassSlot::fighter)];
    const auto options = original::class_change_options(before);
    check(original::changes_class(before) &&
              std::ranges::find(options, ClassSlot::cleric) != options.end() &&
              std::ranges::find(options, ClassSlot::fighter) == options.end(),
          "A human fighter of 18s may become a cleric, not a fighter again");
    party.keep_class_change(id, original::class_change(ClassSlot::cleric));
    const auto changed = party.member(id).character.sheet();
    const auto &numbers = *changed.original;
    check(numbers.class_levels[static_cast<std::size_t>(ClassSlot::cleric)] == 1 &&
              numbers.class_levels[static_cast<std::size_t>(ClassSlot::fighter)] == 0 &&
              numbers.earlier_class_levels[static_cast<std::size_t>(ClassSlot::fighter)] ==
                  fighter &&
              numbers.level_at_class_change == fighter && changed.character_class == "Cleric" &&
              party.member(id).experience == 0,
          "It is a level 1 cleric with no experience, its fighter levels kept apart");
    check(numbers.thac0 > before.original->thac0, "Its fighter's THAC0 stops counting");
    check(!original::changes_class(changed) && original::class_change_options(changed).empty(),
          "It never changes class again");
    check(numbers.cleric_slots[0] > 0, "It has a cleric's first-level slots");
    party.add_coins(Coin::gold, 100000);
    int level = 1;
    while (level <= fighter)
    {
        const int hit_points = party.member(id).character.sheet().hit_points;
        party.award_experience(2'000'000, "test:dual-" + std::to_string(level), id);
        party.train_at_hall_level(id, 127U, {});
        const auto &trained = *party.member(id).character.sheet().original;
        level = trained.class_levels[static_cast<std::size_t>(ClassSlot::cleric)];
        const int gained = party.member(id).character.sheet().hit_points - hit_points;
        check(level <= fighter ? gained == 0 : gained > 0,
              "Training gains Hit Points only past the fighter's level: cleric " +
                  std::to_string(level));
    }
    const auto &passed = *party.member(id).character.sheet().original;
    check(passed.thac0 <= before.original->thac0,
          "Past its fighter level, its fighter's THAC0 counts again");
    const auto saved = encode_campaign(party, nullptr, "dual-check", curse);
    const auto loaded =
        decode_campaign(saved, *creation, party.rule_module(), "dual-check", nullptr);
    const auto &reloaded = *loaded.party.roster.front().character.sheet().original;
    check(reloaded.class_levels == passed.class_levels &&
              reloaded.earlier_class_levels == passed.earlier_class_levels &&
              reloaded.level_at_class_change == passed.level_at_class_change,
          "A save makes the change of class again the same");
}

// Run the installed area's PROGRAM 0 and click through the normal hall menu.
void change_at_realms_hall(const std::shared_ptr<CampaignParty> &party, GoldBoxGame game)
{
    const auto folder = test::installed_game_folder(game);
    if (folder.empty())
    {
        party->keep_class_change(party->state().slots[0],
                                 original::class_change(original::ClassSlot::cleric));
        return;
    }
    auto hall = load_campaign(folder, game);
    hall.campaign_party(party);
    for (unsigned step = 0; step < 200 && !hall.can_leave(); ++step)
    {
        const auto &view = hall.snapshot();
        if (view.phase == por::TourPhase::awaiting_continue)
        {
            check(hall.choose(view.continue_ticket, 0), "Continue the campaign opening");
        }
        else if (view.phase == por::TourPhase::treasure)
        {
            check(hall.leave_treasure(view.continue_ticket), "Leave the opening treasure");
        }
        else
        {
            hall.advance(1.0);
        }
    }
    // New Verdigris, Zhentil Keep and Neverwinter.
    const unsigned script = game == GoldBoxGame::secret_of_the_silver_blades ? 16
                            : game == GoldBoxGame::pools_of_darkness         ? 19
                                                                             : 28;
    const auto walk = por::walk_reachable(*test::TourAccess::program(hall, script));
    const auto instruction = std::ranges::find_if(
        walk.instructions,
        [game](const auto &op)
        {
            return por::ecl_opcode(op.opcode, game).name == "PROGRAM" && op.operands[0].value == 0;
        });
    check(instruction != walk.instructions.end(),
          std::string(game_title(game)) + " hall contains PROGRAM 0");
    test::TourAccess::set_variable(hall, por::game_address(por::ecl_training_class_mask, game),
                                   127);
    test::TourAccess::run_from(hall, script, instruction->address);
    for (unsigned step = 0; step < 50 && hall.snapshot().phase == por::TourPhase::running; ++step)
    {
        hall.advance(1.0);
    }
    const auto pick = [&hall](const std::string &label)
    {
        const auto &view = hall.snapshot();
        const auto item = std::ranges::find(view.choices, label);
        check(item != view.choices.end() &&
                  hall.choose(view.continue_ticket, item - view.choices.begin()),
              "The original hall offers " + label + ": " + view.dialogue);
    };
    pick("Dual: change class");
    pick("Back");
    pick("Dual: change class");
    pick("Cleric");
    check(std::ranges::find(hall.snapshot().choices, "Dual: change class") ==
              hall.snapshot().choices.end(),
          "The hall removes the command after changing class");
}

void sequel_humans_change_class()
{
    using original::ClassSlot;
    constexpr auto fighter = static_cast<std::size_t>(ClassSlot::fighter);
    constexpr auto cleric = static_cast<std::size_t>(ClassSlot::cleric);
    for (const auto game :
         {GoldBoxGame::secret_of_the_silver_blades, GoldBoxGame::pools_of_darkness,
          GoldBoxGame::treasures_of_the_savage_frontier, GoldBoxGame::unlimited_adventures,
          GoldBoxGame::gateway_to_the_savage_frontier})
    {
        const bool kit = game == GoldBoxGame::unlimited_adventures;
        original::Content content;
        content.game = game;
        std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, game);
        auto party = std::make_shared<CampaignParty>(original::rules_module(content), creation);
        const auto id =
            test::add_original_character(*party, creation, {31, "human", "fighter", "Dual"});
        test::modify_to_the_highest(*party, id);
        const auto before = party->member(id).character.sheet();
        const auto old_level = before.original->class_levels[fighter];
        const auto qualifies = [](const auto &sheet, ClassSlot slot)
        {
            const auto choices = original::class_change_options(sheet);
            return std::ranges::find(choices, slot) != choices.end();
        };
        auto candidate = before;
        candidate.base[rules::Ability::strength] = 14;
        check(!qualifies(candidate, ClassSlot::cleric), "Old prime 14 fails");
        candidate.base[rules::Ability::strength] = 15;
        candidate.base[rules::Ability::wisdom] = 16;
        check(!qualifies(candidate, ClassSlot::cleric), "New prime 16 fails");
        candidate.scores[rules::Ability::wisdom] = 12;
        candidate.base[rules::Ability::wisdom] = 17;
        check(qualifies(candidate, ClassSlot::cleric), "Prime scores 15 and 17 qualify");
        candidate.original->alignment = static_cast<int>(original::Alignment::chaotic_evil);
        check(!qualifies(candidate, ClassSlot::paladin), "The new class must allow the alignment");
        candidate.original->race = static_cast<int>(original::Race::half_elf);
        check(original::class_change_options(candidate).empty(), "A half-elf cannot change class");
        auto checkpoint = party->checkpoint();
        auto fallen = checkpoint;
        fallen.roster.front().vitals.hit_points = 0;
        party->restore(std::move(fallen));
        const bool needs_conscious = kit || game == GoldBoxGame::pools_of_darkness ||
                                     game == GoldBoxGame::treasures_of_the_savage_frontier;
        check(throws(
                  [&]
                  {
                      party->keep_class_change(id, original::class_change(ClassSlot::cleric));
                  }) == needs_conscious,
              std::string(game_title(game)) + " checks the original status condition");
        party->restore(checkpoint);
        auto profile =
            original::Combatant::decode(party->rule_module().character_profile(before, {}).data)
                .value();
        profile.spells = {11, 11};
        profile.effects.push_back({8, 20, 3, false});
        profile.effects.push_back({334, 0, 255, false});
        profile.effects.push_back({119, 0, 0, false});
        checkpoint.roster.front().vitals.resources = profile.encode();
        party->restore(checkpoint);
        party->keep_class_change(id, original::class_change(ClassSlot::magic_user));
        const auto &mage = party->member(id).character.sheet();
        for (const auto spell : {11, 12, 18, 21})
        {
            check(std::ranges::find(mage.original->known_spells, spell) !=
                      mage.original->known_spells.end(),
                  "A new mage receives its four starting spells");
        }
        const auto carried = original::carried_state(party->member(id).vitals.resources, game);
        check(
            carried.last_fight && carried.last_fight->spells.empty() &&
                std::ranges::none_of(carried.last_fight->effects,
                                     [](const auto &e)
                                     {
                                         return e.code == 8 || e.code == 334;
                                     }) &&
                std::ranges::any_of(carried.last_fight->effects,
                                    [](const auto &e)
                                    {
                                        return e.code == 119;
                                    }),
            "Class change clears memorized copies and the outgoing class effects, preserving unrelated effects");
        party->restore(checkpoint);
        if (kit || game == GoldBoxGame::gateway_to_the_savage_frontier)
        {
            party->keep_class_change(id, original::class_change(ClassSlot::cleric));
        }
        else
        {
            change_at_realms_hall(party, game);
        }
        const auto &changed = party->member(id);
        const auto &sheet = changed.character.sheet();
        check(
            sheet.original->class_levels[cleric] == 1 &&
                sheet.original->class_levels[fighter] == 0 &&
                sheet.original->earlier_class_levels[fighter] == old_level &&
                sheet.original->level_at_class_change == old_level && changed.experience == 0 &&
                changed.vitals.hit_points == checkpoint.roster.front().vitals.hit_points &&
                sheet.hit_points == before.hit_points && sheet.original->cleric_slots[0] > 0 &&
                !original::changes_class(sheet),
            "Class change preserves HP and records the earlier level, new class, XP, and spell slots");
        party->add_coins(Coin::gold, 100000);
        while (party->member(id).character.sheet().level <= old_level)
        {
            const auto &previous = party->member(id).character.sheet();
            const int level = previous.level;
            const int hp = previous.hit_points;
            party->award_experience(4'000'000, "test:dual-" + std::to_string(level), id);
            party->train_at_hall_level(id, 127U, {});
            const auto &trained = party->member(id).character.sheet();
            check(trained.level == level + 1 &&
                      (trained.level <= old_level ? trained.hit_points == hp
                                                  : trained.hit_points > hp),
                  "Old class reactivates strictly above its former level");
        }
        const auto &trained = party->member(id).character.sheet();
        check(trained.original->thac0 <= before.original->thac0,
              "Active old fighter contributes to THAC0");
        const DesignSave design{"TRAINING.DSN", {}};
        const auto saved =
            encode_campaign(*party, nullptr, "class-change", game, kit ? &design : nullptr);
        const auto loaded =
            decode_campaign(saved, *creation, party->rule_module(), "class-change", nullptr);
        const auto &reloaded = loaded.party.roster.front().character.sheet();
        check(reloaded.original->class_levels == trained.original->class_levels &&
                  reloaded.original->earlier_class_levels ==
                      trained.original->earlier_class_levels &&
                  reloaded.original->thac0 == trained.original->thac0 &&
                  reloaded.hit_points == trained.hit_points && !original::changes_class(reloaded),
              "A save round trip keeps both classes and the reactivated abilities");
    }
}

// An item of a type, as a shop sells it: no name of its own, with its weight.
por::Equipment original_item(const std::vector<por::ItemTemplate> &types, std::uint8_t type,
                             std::uint16_t weight)
{
    std::array<std::uint8_t, 63> raw{};
    raw[46] = type;
    raw[55] = static_cast<std::uint8_t>(weight & 0xFF);
    raw[56] = static_cast<std::uint8_t>(weight >> 8);
    por::Equipment item;
    item.stored = por::decode_items(raw)->front();
    item.base = types.at(type);
    return item;
}

MemberId member_with(CampaignParty &party,
                     const std::shared_ptr<const rules::CharacterRules> &rules,
                     std::string profession, std::string name, std::string race = "human")
{
    CharacterCreator creator(rules, 30);
    creator.select(CreationField::race, std::move(race));
    creator.select(CreationField::character_class, profession);
    creator.name(name);
    for (int page = 0; page < 3; ++page)
    {
        creator.next();
    }
    creator.roll();
    for (int page = 0; page < 3; ++page)
    {
        creator.next();
    }
    return party.add_pc(creator.create_character());
}

std::uint64_t carried(CampaignParty &party, MemberId id, const por::Equipment &item)
{
    party.take_item(id, item);
    return party.member(id).character.inventory().items().back().id;
}

// The Class page's item kinds come from the game's own item data: its
// definitions' names, or the game's word for a plain item of the type.
void item_kinds_name_the_games_own_items()
{
    using original::ItemPlace;
    const auto named = [](const std::vector<original::ItemKind> &kinds, std::uint8_t type)
    {
        const auto found = std::ranges::find(kinds, type, &original::ItemKind::type);
        return found == kinds.end() ? std::string("(none)") : found->name;
    };
    // Champions of Krynn's numbers, which Secret keeps.
    std::vector<por::ItemTemplate> types(72);
    std::vector<std::string> words(124);
    const auto add_type =
        [&](std::uint8_t type, std::uint8_t place, std::uint8_t classes, std::string word)
    {
        types[type].worn_location = place;
        types[type].class_restrictions = classes;
        words[type] = std::move(word);
    };
    add_type(1, 0, 0xFF, "Battle Axe");
    add_type(2, 0, 0xF8, "Hand Axe");
    add_type(29, 0, 0xFA, "Staff");
    add_type(31, 2, 0xFE, "Leather");
    add_type(37, 1, 0xDA, "Shield");
    add_type(39, 10, 0x05, "Mage Scroll");
    add_type(40, 10, 0x02, "Cler Scroll");
    add_type(41, 4, 0xFE, "Helm");
    add_type(65, 9, 0x01, "Wizardry");
    add_type(71, 0, 0xF8, "Halberd");
    words[28] = "Sling";
    words[46] = "Ring";
    words[47] = "Mail";
    words[48] = "Armor";
    const auto secret = item_kinds(types, {}, words, GoldBoxGame::secret_of_the_silver_blades);
    check(named(secret, 1) == "Battle Axe" && named(secret, 31) == "Leather Armor" &&
              named(secret, 29) == "Staff Sling" && named(secret, 71) == "Halberd",
          "Secret names a plain kind as its random treasure does");
    check(named(secret, 2) == "(none)" && named(secret, 41) == "(none)" &&
              named(secret, 39) != "(none)",
          "A kind the game never hands out is left out, but not its scrolls");
    const auto champions = item_kinds(types, {}, words, GoldBoxGame::champions_of_krynn);
    check(named(champions, 29) == "Staff" && named(champions, 71) == "Halberd",
          "Champions names a random staff sling by its own word alone");
    const auto item_of =
        [](std::uint8_t type, std::array<std::uint8_t, 3> name_words, std::uint8_t hidden)
    {
        por::Equipment item;
        item.stored.type = type;
        item.stored.name_components = name_words;
        item.stored.hidden_name_words = hidden;
        return item;
    };
    // A fixed list's staff sling, and a helm and a ring of wizardry from
    // monsters' gear.
    std::vector<por::Equipment> shown{item_of(29, {0, 28, 29}, 0), item_of(41, {0, 0, 41}, 0)};
    words[90] = "of";
    shown.push_back(item_of(65, {65, 90, 46}, 6));
    shown.back().stored.effect_codes[0] = 1;
    const auto listed = item_kinds(types, shown, words, GoldBoxGame::champions_of_krynn);
    const auto wizardry = std::ranges::find(listed, 65, &original::ItemKind::type);
    check(named(listed, 29) == "Staff Sling" && named(listed, 41) == "Helm" &&
              wizardry != listed.end() && wizardry->name == "Ring" &&
              wizardry->known_name == "Ring of Wizardry" && wizardry->place == ItemPlace::ring,
          "A kind the game hands out is named as its items are, before and once identified");
    std::vector<por::ItemTemplate> pool_types(63);
    std::vector<std::string> pool_words(256);
    pool_types[50].worn_location = pool_types[52].worn_location = 2;
    pool_types[50].class_restrictions = pool_types[52].class_restrictions = 0xDE;
    pool_types[61].worn_location = 11;
    pool_types[61].class_restrictions = 0x01;
    pool_words[49] = "Armor";
    pool_words[50] = "Leather";
    pool_words[52] = "Studded";
    const auto pool = item_kinds(pool_types, {}, pool_words, GoldBoxGame::pool_of_radiance);
    check(pool.size() == 3 && named(pool, 50) == "Leather Armor" &&
              named(pool, 52) == "Studded Leather" && pool[2].place == ItemPlace::scroll,
          "Pool names its plain armor by its words, and its scrolls by their place");
    por::Equipment leather;
    leather.stored.type = 31;
    leather.decoded_name = "Leather Armor +2";
    leather.unidentified_name = "Leather Armor";
    const std::vector<por::Equipment> catalogue{leather};
    check(named(item_kinds(types, catalogue, words, GoldBoxGame::pools_of_darkness), 31) ==
              "Leather Armor",
          "A kind is named as its definitions are, without their bonus");
    for (const auto game : {GoldBoxGame::pool_of_radiance, GoldBoxGame::curse_of_the_azure_bonds})
    {
        const auto folder = test::installed_game_folder(game);
        if (folder.empty())
        {
            continue;
        }
        const auto catalog = por::CreatureCatalog::load(folder, game);
        bool found = false;
        for (const auto &[id, creature] : catalog.all())
        {
            for (const auto &item : creature.equipment)
            {
                if (item.stored.type == 50 && item.stored.magic_bonus == 0 &&
                    item.stored.stored_name.empty() && item.stored.name_components[2] == 50)
                {
                    check(item.label() == "Leather Armor",
                          "Plain leather uses the two original words in " +
                              std::string(game_title(game)));
                    found = true;
                }
            }
        }
        check(found, "The installed game supplies plain leather armor");
    }
    for (const auto game : {GoldBoxGame::pools_of_darkness, GoldBoxGame::dark_queen_of_krynn})
    {
        const auto folder = test::installed_game_folder(game);
        if (folder.empty())
        {
            continue;
        }
        const auto kinds = load_item_kinds(folder, game);
        const auto halberd = std::ranges::find(kinds, 71, &original::ItemKind::type);
        check(halberd != kinds.end() && halberd->name == "Halberd" &&
                  halberd->place == ItemPlace::gauntlets,
              "The Halberd keeps the original gauntlets slot in " + std::string(game_title(game)));
        if (game == GoldBoxGame::pools_of_darkness)
        {
            check(named(kinds, 31) == "Leather Armor" && named(kinds, 36) == "Plate Mail" &&
                      named(kinds, 39) == "Mage Scroll" && named(kinds, 41) == "Helm",
                  "Pools of Darkness names its kinds by its definitions");
        }
    }
    const auto krynn = test::installed_game_folder(GoldBoxGame::champions_of_krynn);
    if (!krynn.empty())
    {
        const auto kinds = load_item_kinds(krynn, GoldBoxGame::champions_of_krynn);
        check(named(kinds, 67) == "Hoopak" && named(kinds, 68) == "Solamnic Plate" &&
                  named(kinds, 69) == "Footman's Dragonlance" && named(kinds, 70) == "Flail" &&
                  named(kinds, 71) == "Halberd" && named(kinds, 2) == "(none)",
              "Champions lists its own later kinds, and none it never hands out");
    }
}

// A dual-class human brought to the next game keeps its earlier class's
// levels and the level it changed class at, so the earlier class still counts.
void a_dual_class_keeps_its_earlier_levels()
{
    rules::CharacterSheet source;
    source.identity = original::identity(GoldBoxGame::curse_of_the_azure_bonds);
    source.name = "Dual";
    source.gender = "Male";
    source.level = 8;
    source.hit_points = 40;
    source.level_classes.assign(8, "magic_user");
    for (const auto ability : rules::all_abilities)
    {
        source.base[ability] = source.scores[ability] = 15;
    }
    source.original = rules::CharacterSheet::Original{};
    source.original->race = static_cast<int>(original::Race::human);
    source.original->profession = static_cast<int>(original::Profession::magic_user);
    source.original->alignment = static_cast<int>(original::Alignment::true_neutral);
    source.original->class_levels[5] = 8;
    source.original->earlier_class_levels[2] = 5;
    source.original->level_at_class_change = 5;
    source.original->age = 30;
    const auto creation = original::character_rules(original::default_aging,
                                                    GoldBoxGame::secret_of_the_silver_blades);
    const auto draft = creation->imported_draft(source, 200'000);
    check(draft.has_value(), "A dual-class character comes across");
    const Character arrived(*creation, *draft, {});
    const auto &numbers = *arrived.sheet().original;
    const auto active = original::active_class_levels(numbers);
    check(numbers.earlier_class_levels[2] == 5 && numbers.level_at_class_change == 5 &&
              active[2] == 5 && active[5] == 8,
          "A fighter turned magic-user is still a fighter in the next game");
}

// Readying the original's items as the original allows, and fighting with
// them: their dice, armor and the class that may use them.
void characters_ready_original_gear()
{
    const auto game =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    if (game.empty())
    {
        std::cout << "Pool of Radiance's files are not here; its items are not checked.\n";
        return;
    }
    std::ifstream file(std::filesystem::path(game) / "ITEMS", std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), {}};
    const auto types = *por::decode_item_templates(bytes);
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module({{}, types}), creation);
    party.add_coins(Coin::gold, 1000);
    constexpr std::uint8_t long_sword = 36, two_handed_sword = 38, leather = 50, shield = 59;
    const auto fighter = member_with(party, creation, "fighter", "Gareth");
    const auto unarmed = party.profile(fighter);
    const auto sword = carried(party, fighter, original_item(types, long_sword, 60));
    const auto armor = carried(party, fighter, original_item(types, leather, 150));
    check(party.member(fighter).character.inventory().items().front().definition_id.starts_with(
              "original:"),
          "An item under the original rules is keyed by its original record");
    party.equip(fighter, sword, rules::EquipmentOperation::equip);
    party.equip(fighter, armor, rules::EquipmentOperation::equip);
    const auto armed = party.profile(fighter);
    const auto numbers = *original::Combatant::decode(armed.data);
    check(numbers.attacks[0].dice == 1 && numbers.attacks[0].sides == 8,
          "A long sword strikes for 1d8");
    check(armed.armor_class == unarmed.armor_class - 2, "Leather armor is 2 better than none");
    const auto big = carried(party, fighter, original_item(types, two_handed_sword, 150));
    const auto held = carried(party, fighter, original_item(types, shield, 100));
    check(throws(
              [&]
              {
                  party.equip(fighter, big, rules::EquipmentOperation::equip);
              }),
          "Only one weapon is readied at a time");
    party.unequip(fighter, sword);
    party.equip(fighter, big, rules::EquipmentOperation::equip);
    check(throws(
              [&]
              {
                  party.equip(fighter, held, rules::EquipmentOperation::equip);
              }),
          "A two-handed sword leaves no hand for a shield");

    // The character sheet's click swaps a weapon for the one readied in its
    // place (#884); asked first, the party names nothing to refuse.
    const auto refusal = [&](MemberId id, std::uint64_t item)
    {
        return party.equipment_refusal(id, item, rules::EquipmentOperation::equip, TakenPlace::swap)
            .value_or("");
    };
    const auto readied = [&](MemberId id)
    {
        auto equipped = party.member(id).equipped;
        std::ranges::sort(equipped);
        return equipped;
    };
    check(refusal(fighter, sword).empty(), "The long sword may take the two-handed sword's place");
    party.equip(fighter, sword, rules::EquipmentOperation::equip, TakenPlace::swap);
    check(readied(fighter) == std::vector{sword, armor},
          "The long sword is readied in the two-handed sword's place; the armor stays");
    party.equip(fighter, held, rules::EquipmentOperation::equip, TakenPlace::swap);
    check(readied(fighter) == std::vector{sword, armor, held},
          "A shield in a free hand is readied beside the sword");
    // A two-handed sword needs both hands: the sword and the shield go.
    check(refusal(fighter, big).empty(),
          "The two-handed sword may take both hands: " + refusal(fighter, big));
    party.equip(fighter, big, rules::EquipmentOperation::equip, TakenPlace::swap);
    check(readied(fighter) == std::vector{armor, big},
          "The two-handed sword is readied; the sword and the shield go to the pack");
    // A shield takes a hand from the two-handed sword, which goes.
    check(refusal(fighter, held).empty(),
          "The shield may take the two-handed sword's hand: " + refusal(fighter, held));
    party.equip(fighter, held, rules::EquipmentOperation::equip, TakenPlace::swap);
    check(readied(fighter) == std::vector{armor, held},
          "The shield is readied; the two-handed sword goes to the pack");

    const auto mage = member_with(party, creation, "magic_user", "Mira");
    const auto blade = carried(party, mage, original_item(types, long_sword, 60));
    check(!party.can_use(mage, original_item(types, long_sword, 60)) &&
              throws(
                  [&]
                  {
                      party.equip(mage, blade, rules::EquipmentOperation::equip);
                  }),
          "A magic-user cannot ready a long sword");
    constexpr std::uint8_t dagger_type = 8;
    const auto mage_knife = carried(party, mage, original_item(types, dagger_type, 10));
    party.equip(mage, mage_knife, rules::EquipmentOperation::equip);
    check(refusal(mage, blade) == "Wrong Class" &&
              throws(
                  [&]
                  {
                      party.equip(mage, blade, rules::EquipmentOperation::equip, TakenPlace::swap);
                  }) &&
              party.member(mage).equipped == std::vector{mage_knife},
          "A swap does not ready what the class may not use; the dagger stays: " +
              refusal(mage, blade));

    // A multi-class character may ready what any of its classes may
    // (chargen.pas, itemLimits): a cleric/fighter/magic-user a dagger through
    // its fighter and magic-user, and chain mail; a cleric alone no dagger.
    constexpr std::uint8_t dagger = 8, chain_mail = 52;
    const auto triple =
        member_with(party, creation, "cleric_fighter_magic_user", "Tanis", "half_elf");
    const auto knife = carried(party, triple, original_item(types, dagger, 10));
    const auto chain = carried(party, triple, original_item(types, chain_mail, 300));
    party.equip(triple, knife, rules::EquipmentOperation::equip);
    party.equip(triple, chain, rules::EquipmentOperation::equip);
    const auto cleric = member_with(party, creation, "cleric", "Elena");
    check(!party.can_use(cleric, original_item(types, dagger, 10)) &&
              party.can_use(cleric, original_item(types, chain_mail, 300)),
          "A cleric may wear chain mail but not ready a dagger");

    // A cursed item, once readied, stays on until Remove Curse lifts its
    // curse, so its wearer may put it down (magic.pas, SpellRemoveCurse).
    auto cursed_sword = original_item(types, long_sword, 60);
    std::array<std::uint8_t, 63> raw{};
    raw[46] = long_sword;
    raw[54] = 1;
    cursed_sword.stored = por::decode_items(raw)->front();
    const auto warrior = member_with(party, creation, "fighter", "Brand");
    const auto stuck = carried(party, warrior, cursed_sword);
    party.equip(warrior, stuck, rules::EquipmentOperation::equip);
    check(throws(
              [&]
              {
                  party.unequip(warrior, stuck);
              }),
          "A cursed sword cannot be put away");
    // Swapping to a new weapon gives the reason the existing one stays readied.
    const auto plain = carried(party, warrior, original_item(types, long_sword, 60));
    check(refusal(warrior, plain) == "It's cursed" &&
              throws(
                  [&]
                  {
                      party.equip(warrior, plain, rules::EquipmentOperation::equip,
                                  TakenPlace::swap);
                  }) &&
              party.member(warrior).equipped == std::vector{stuck},
          "A cursed sword readied is not swapped for another: " + refusal(warrior, plain));
    party.temple_service(warrior, rules::TempleService::remove_curse, 0);
    party.unequip(warrior, stuck);
    check(party.member(warrior).equipped.empty(), "Remove Curse lets its wearer put it down");

    // Nothing cursed is put away for a two-handed weapon or a shield: where
    // one of the items in the way is cursed, all stay and the click is
    // refused as the original refuses it.
    const auto cursed = [&](std::uint8_t type, std::uint16_t weight)
    {
        auto item = original_item(types, type, weight);
        std::array<std::uint8_t, 63> item_bytes{};
        item_bytes[46] = type;
        item_bytes[54] = 1;
        item.stored = por::decode_items(item_bytes)->front();
        return item;
    };
    const auto refused_swap = [&](MemberId id, std::uint64_t item, std::string_view reason)
    {
        const auto before = party.member(id).equipped;
        return refusal(id, item) == reason &&
               throws(
                   [&]
                   {
                       party.equip(id, item, rules::EquipmentOperation::equip, TakenPlace::swap);
                   }) &&
               party.member(id).equipped == before;
    };
    // A cursed sword in hand stays beside a plain shield.
    const auto kept_sword = carried(party, warrior, cursed(long_sword, 60));
    const auto warrior_shield = carried(party, warrior, original_item(types, shield, 100));
    party.equip(warrior, kept_sword, rules::EquipmentOperation::equip);
    party.equip(warrior, warrior_shield, rules::EquipmentOperation::equip);
    const auto warrior_big = carried(party, warrior, original_item(types, two_handed_sword, 150));
    check(refused_swap(warrior, warrior_big, "It's cursed"),
          "A cursed sword is not put away for a two-handed one: " + refusal(warrior, warrior_big));
    // A cursed shield stays beside a plain sword.
    party.unequip(fighter, held);
    const auto kept_shield = carried(party, fighter, cursed(shield, 100));
    party.equip(fighter, kept_shield, rules::EquipmentOperation::equip);
    party.equip(fighter, sword, rules::EquipmentOperation::equip);
    check(refused_swap(fighter, big, "It's cursed"),
          "A cursed shield is not put away for a two-handed sword: " + refusal(fighter, big));
    // A cursed two-handed sword stays when a shield is clicked.
    const auto wielder = member_with(party, creation, "fighter", "Wielder");
    const auto kept_big = carried(party, wielder, cursed(two_handed_sword, 150));
    party.equip(wielder, kept_big, rules::EquipmentOperation::equip);
    const auto wielder_shield = carried(party, wielder, original_item(types, shield, 100));
    check(refused_swap(wielder, wielder_shield, "It's cursed"),
          "A cursed two-handed sword is not put away for a shield: " +
              refusal(wielder, wielder_shield));
}

void pool_and_shops_by_game()
{
    por::CharacterArt art;
    Image head, body;
    head.width = body.width = 88;
    head.height = 40;
    body.height = 48;
    head.rgba = std::vector<std::uint8_t>(88 * 40 * 4, 128);
    body.rgba = std::vector<std::uint8_t>(88 * 48 * 4, 128);
    art.set_original_head(1, por::PortraitPart{"fixture", head});
    art.set_original_body(1, por::PortraitPart{"fixture", body});
    for (const auto game : gold_box_games)
    {
        using enum GoldBoxGame;
        const std::string title(game_title(game));
        std::shared_ptr<const rules::CharacterRules> rules =
            game == unlimited_adventures
                ? original::design_character_rules(original::default_aging, {0, 713})
                : original::character_rules(original::default_aging, game);
        const auto pool = character_pool(*rules, art);
        const auto again = character_pool(*rules, art);
        std::set<std::string> names;
        std::map<std::string, unsigned> counts;
        check(!pool.empty() && pool.size() == again.size(), title + " has a repeatable pool");
        for (std::size_t n = 0; n < pool.size(); ++n)
        {
            const auto &draft = pool[n].creation_data();
            ++counts[draft.character_class];
            check(names.insert(draft.name).second &&
                      again[n].creation_data().rules_data == draft.rules_data &&
                      rules->allows(draft, CreationField::character_class, draft.character_class),
                  title + " has unique, stable, eligible recruits");
            if (is_buck_rogers(game))
            {
                const auto crew = original::buck_rogers_record_of(draft.rules_data);
                const auto pages = original::buck_rogers_creation_pages(draft, game);
                check(crew && crew->creature.name == draft.name && draft.name.size() <= 15 &&
                          crew->creature.credits == 1000 && draft.alignment.empty() &&
                          pages.specializations == pages.chosen_specializations,
                      title + " uses native crew records");
            }
            else
            {
                check(rules->allows(draft, CreationField::alignment, draft.alignment) &&
                          (!krynn_game(game) ||
                           draft.character_class.find("cleric") == std::string::npos ||
                           rules->allows(draft, CreationField::background, draft.background)),
                      title + " honors alignment and deity restrictions");
            }
        }
        for (const auto &klass : rules->choices(CreationField::character_class))
        {
            const bool eligible = std::ranges::any_of(
                rules->choices(CreationField::race),
                [&](const auto &race)
                {
                    rules::CharacterDraft draft;
                    draft.race = race.id;
                    return rules->allows(draft, CreationField::character_class, klass.id);
                });
            check(counts[klass.id] == (eligible ? 4U : 0U), title + " covers every eligible class");
        }
        original::Content content;
        content.game = game;
        content.item_types.resize(128);
        CampaignParty party(original::rules_module(content), rules);
        const auto last = static_cast<unsigned>(pool.size() - 1);
        check(throws(
                  [&]
                  {
                      (void)add_pool_member(party, pool.back(), last,
                                            [](MemberId)
                                            {
                                                throw std::runtime_error("Missing stock");
                                            });
                  }) &&
                  party.state().roster.empty() && party.state().wealth == Purse{},
              title + " rolls back a failed outfit");
        const auto id = add_pool_member(party, pool.back(), last);
        const auto &start = *pool.back().sheet().original;
        check(party.state().wealth[3] == static_cast<unsigned>(start.gold) &&
                  party.state().wealth[4] == static_cast<unsigned>(start.platinum) &&
                  (game != unlimited_adventures || start.platinum == 713),
              title + " grants the sheet's funds");
        const DesignSave design{"pool-test.dsn", {}};
        const auto saved = encode_campaign(party, nullptr, "pool", game,
                                           game == unlimited_adventures ? &design : nullptr);
        auto decoded = decode_campaign(saved, *rules, party.rule_module(), "pool", nullptr);
        check(decoded.party.roster.back().creation_source == "pool:v1:" + std::to_string(last) &&
                  decoded.party.wealth == party.state().wealth,
              title + " saves even the last recruit and its funds");
        if (is_buck_rogers(game))
        {
            continue;
        }
        const bool platinum = game == pools_of_darkness ||
                              game == treasures_of_the_savage_frontier ||
                              game == unlimited_adventures;
        const unsigned fee = platinum || game == dark_queen_of_krynn                   ? 20U
                             : krynn_game(game) || game == secret_of_the_silver_blades ? 100U
                                                                                       : 200U;
        const auto coin = platinum || krynn_game(game) ? Coin::platinum : Coin::gold;
        const auto rates = party.coin_rates();
        const auto purse_coin = static_cast<Coin>(rates.price_coin);
        const auto fee_in_gold =
            fee * rates.worth[static_cast<std::size_t>(coin)] / rates.worth[rates.price_coin];
        check(party.identification_fee() == fee_in_gold &&
                  party.shop_currency() == (platinum           ? ShopCurrency::platinum
                                            : krynn_game(game) ? ShopCurrency::steel
                                                               : ShopCurrency::gold),
              title + " shop quotes the original fee and unit");
        auto blade = original_item(content.item_types, 36, 1);
        blade.stored.value = 70;
        blade.stored.stack_size = 1;
        blade.stored.name_components = {0, 163, 36};
        blade.stored.hidden_name_words = 2;
        blade.stored.write_item_fields();
        const auto item = carried(party, id, blade);
        Purse short_by_one{};
        coins(short_by_one, coin) = fee - 1;
        party.set_wealth(short_by_one);
        check(throws(
                  [&]
                  {
                      (void)party.identify_at_shop(id, item);
                  }) &&
                  throws(
                      [&]
                      {
                          party.purchase(id, blade, static_cast<unsigned>(fee_in_gold));
                      }) &&
                  party.state().wealth == short_by_one &&
                  party.member(id).character.inventory().items().size() == 1 &&
                  !party.member(id).item_sources.at(item).identified(),
              title + " refuses without changes");
        party.add_coins(coin, 1);
        check(party.identify_at_shop(id, item) && party.state().wealth == Purse{},
              title + " accepts exact payment");
        const auto offer = party.sale_offer(id, item, {});
        check(offer && party.sell(id, item, {}) == offer && party.shop_balance() == offer &&
                  coins(party.state().wealth, purse_coin) == offer &&
                  party.member(id).character.inventory().empty(),
              title + " pays the full offer in the listed coin");
        const auto sold = encode_campaign(party, nullptr, "pool", game,
                                          game == unlimited_adventures ? &design : nullptr);
        auto after_sale = decode_campaign(sold, *rules, party.rule_module(), "pool", nullptr);
        party.restore(std::move(after_sale.party));
        check(coins(party.state().wealth, purse_coin) == offer &&
                  party.member(id).character.inventory().empty(),
              title + " keeps the sale and its payment after reloading");
        party.purchase(id, blade, offer);
        check(party.state().wealth == Purse{}, title + " spends that same offer exactly once");
        if (platinum)
        {
            blade.stored.stack_size = 3;
            blade.stored.value = 15;
            const auto platinum_worth = rates.worth[static_cast<std::size_t>(Coin::platinum)] /
                                        rates.worth[rates.price_coin];
            check(por::ShopService::platinum_price(blade, 8, rates) == 45 * platinum_worth / 2 &&
                      por::ShopService::platinum_price(blade, 16, rates) == 45 * platinum_worth &&
                      por::ShopService::platinum_price(blade, 32, rates) == 90 * platinum_worth &&
                      por::ShopService::platinum_price(blade, 1, rates) == 45 * platinum_worth / 16,
                  title + " converts the discounted stack's price before rounding once");
        }
    }
}

// The Character Pool under the original rules: four of each class a race may
// be, each a
// race and alignment the class allows, rolled the same each time.
void the_pool_offers_original_characters()
{
    const auto game =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    if (game.empty())
    {
        return;
    }
    const auto art = por::CharacterArt::load(game);
    const auto rules = original::character_rules();
    const auto pool = character_pool(*rules, art);
    const auto again = character_pool(*rules, art);
    check(pool.size() == 44,
          "The pool has four characters of each class a race may be (not the cleric/thief)");
    for (std::size_t n = 0; n < pool.size(); ++n)
    {
        const auto &draft = pool[n].creation_data();
        check(pool[n].sheet().original && pool[n].sheet().identity == original::identity() &&
                  rules->allows(draft, CreationField::character_class, draft.character_class) &&
                  rules->allows(draft, CreationField::alignment, draft.alignment),
              "A pool character is made under the original rules, its choices allowed");
        check(again[n].creation_data().rules_data == draft.rules_data &&
                  again[n].creation_data().race == draft.race,
              "The pool is the same each time");
    }
}

void pool_archers_omit_legacy_arrows()
{
    const auto game =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    if (game.empty())
    {
        return;
    }
    std::ifstream file(std::filesystem::path(game) / "ITEMS", std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), {}};
    const auto types = *por::decode_item_templates(bytes);
    por::CharacterRecord kobold;
    kobold.name = "KOBOLD";
    kobold.base_thac0 = 20;
    kobold.base_armor_class = 7;
    kobold.max_hit_points = 40;
    kobold.base_movement = 1;
    kobold.base_attacks[0] = {2, {1, 4, 0}};
    original::Content content{{}, types};
    content.bestiary.emplace("MON2CHA.DAX:0", original::combatant_from_record(kobold));
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(content), creation);
    const auto archer = member_with(party, creation, "fighter", "Robin");
    constexpr std::uint8_t long_bow = 41, arrows = 73;
    const auto bow = carried(party, archer, original_item(types, long_bow, 30));
    auto quiver = original_item(types, arrows, 1);
    quiver.stored.stack_size = 5;
    quiver.stored.raw[57] = 5;
    party.take_item(archer, quiver, ItemAcquisition::native_import);
    check(party.member(archer).character.inventory().items().size() == 1,
          "A native import skips the quiver");
    party.equip(archer, bow, rules::EquipmentOperation::equip);

    const auto module = original::rules_module(content);
    rules::Encounter encounter;
    encounter.battlefield = {12, 6, std::vector<rules::Terrain>(72, rules::Terrain::open)};
    encounter.participants = party.participants();
    rules::Participant target;
    target.id = 1000;
    target.definition = "MON2CHA.DAX:0";
    target.name = "Kobold";
    target.side = rules::Side::opposition;
    target.cell = {10, 1};
    encounter.participants.push_back(target);
    party.begin_combat();
    auto session = module->create(encounter, 5);
    int shots = 0;
    for (int step = 0;
         step < 200 && session->snapshot().outcome == rules::Outcome::ongoing && shots < 1; ++step)
    {
        const auto commands = session->legal_commands();
        const auto shoot = std::ranges::find_if(commands,
                                                [&](const rules::Command &command)
                                                {
                                                    return command.actor == archer &&
                                                           command.target == 1000 &&
                                                           command.verb != "cast";
                                                });
        const auto end = std::ranges::find(commands, std::string("end"), &rules::Command::verb);
        if (shoot != commands.end())
        {
            ++shots;
        }
        check(session->submit(shoot != commands.end() ? *shoot : *end), "The fight goes on");
    }
    const auto snapshot = session->snapshot();
    const auto &view = *std::ranges::find(snapshot.combatants, archer, &rules::CombatantView::id);
    check(shots > 0 && view.item_uses_left.empty(), "The bow shoots without spending an item");
    party.apply_combat(snapshot);
    party.end_combat();
    check(party.member(archer).equipped == std::vector{bow} &&
              party.member(archer).character.inventory().items().size() == 1,
          "Combat keeps the readied bow as the only item");
}

// A magic-user's magic under the original rules: it knows Detect Magic, Read
// Magic, Shield and Sleep; after a day's rest it memorizes as many as its
// slots hold, fights with them, keeps those it cast spent until the next
// day's rest, and learns a spell at its next training.
void a_magic_user_memorizes_and_learns()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto mage = member_with(party, creation, "magic_user", "Mira");
    const auto &known = party.member(mage).character.sheet().original->known_spells;
    check(known == std::vector<int>{11, 18, 19, 21},
          "A new magic-user knows Detect Magic, Read Magic, Shield and Sleep");
    check(party.rest(), "The party rests a day");
    const auto options = party.spell_choice_options(mage);
    check(options.may_prepare && options.prepared_count == 1 && options.preparation.size() == 4,
          "A level-1 magic-user memorizes one of its four spells");
    check(throws(
              [&]
              {
                  party.choose_spells(
                      mage,
                      {{}, std::vector<std::string>{"magic_user:sleep", "magic_user:shield"}});
              }),
          "No more spells than its slots");
    party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:sleep"}});
    // The same spells chosen again the next day keep one entry, moved to the
    // later rest, so the nightly choices do not grow the save.
    check(party.rest(), "The party rests another day");
    party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:sleep"}});
    check(party.member(mage).character.spell_edits().size() == 1,
          "The same choice again at the same level keeps one entry");
    const auto fighting = party.participants();
    const auto numbers = original::Combatant::decode(fighting.front().character_profile);
    check(numbers && numbers->spells == std::vector<int>{21}, "It fights with Sleep memorized");

    // A fight's state that left no spell: the next fight starts without one,
    // and a day's rest gives it back.
    auto cast = *numbers;
    cast.spells.clear();
    auto state = party.member(mage).vitals;
    state.resources = cast.encode();
    rules::Encounter encounter;
    encounter.battlefield = {6, 4, std::vector<rules::Terrain>(24, rules::Terrain::open)};
    encounter.participants = fighting;
    encounter.participants.front().state = state;
    original::Content content;
    por::CharacterRecord kobold;
    kobold.name = "KOBOLD";
    kobold.max_hit_points = 4;
    kobold.base_thac0 = 20;
    kobold.base_armor_class = 7;
    content.bestiary.emplace("MON2CHA.DAX:0", original::combatant_from_record(kobold));
    rules::Participant foe;
    foe.id = 1000;
    foe.definition = "MON2CHA.DAX:0";
    foe.name = "Kobold";
    foe.side = rules::Side::opposition;
    foe.cell = {5, 3};
    encounter.participants.push_back(foe);
    const auto session = original::rules_module(content)->create(encounter, 3);
    const auto started = session->snapshot();
    const auto &view = *std::ranges::find(started.combatants, mage, &rules::CombatantView::id);
    check(original::Combatant::decode(view.persistent.resources)->spells.empty(),
          "A spell cast in an earlier fight is still spent");
    auto rested = state;
    original::rules_module()->recover(rested, party.member(mage).character.sheet());
    check(rested.resources.empty(), "A day's rest memorizes the spent spells again");

    party.award_experience(2501, "test:mage-level");
    check(party.ready_to_advance(mage), "A magic-user is ready at 2501 experience");
    const auto learning = party.advancement_options(mage, party.default_advancement(mage));
    check(std::ranges::any_of(learning.spells,
                              [](const rules::AdvancementOption &option)
                              {
                                  return option.id == "magic_user:magic_missile";
                              }),
          "Training offers the magic-user a spell it does not know");
    party.add_coins(Coin::gold, 1000);
    party.train_at_hall_level(mage, TrainingHall::magic_users, {"magic_user:magic_missile"});
    const auto &after = party.member(mage).character.sheet().original->known_spells;
    check(std::ranges::find(after, 15) != after.end(), "It learns Magic Missile");
}

// The original's rest (gametime.pas, CampRest, CheckRestingHeal,
// AdvanceSpellPrep; camp.pas, CampSpellPrepTime, RestForSpellPrep): the camp
// rests any time from five minutes to 99 days, each whole day of it healing
// 1 Hit Point. A spell memorized into an empty slot takes the preparation
// time, four hours (six above the second level) shared and a quarter hour a
// level, within the rest: OpenGoldBox asks for the spells as the rest ends
// and rests on while they need more. Spells kept memorized and not cast take
// none, and a member who memorizes nothing gets none back.
void a_rest_lasts_any_length_and_memorizing_takes_time()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    const auto module = original::rules_module();
    CampaignParty party(original::rules_module(), creation);
    const auto mage = member_with(party, creation, "magic_user", "Mira");
    check(module->rests_any_length(), "The original rules rest any length");
    check(party.proposed_rest() == std::chrono::minutes{24 * 60},
          "With nothing to prepare the camp proposes a day");
    check(throws(
              [&]
              {
                  (void)party.rest(std::chrono::minutes{0});
              }) &&
              throws(
                  [&]
                  {
                      (void)party.rest(std::chrono::minutes{100 * 24 * 60});
                  }),
          "A rest lasts five minutes to 99 days, 23 hours and 55 minutes");

    const auto start = party.state().time_minutes;
    const auto hour = party.rest(std::chrono::minutes{60});
    check(hour && hour->duration_minutes == 60 && party.state().time_minutes == start + 60 &&
              party.state().spell_rest && party.state().spell_rest->rested_minutes == 60,
          "The party rests an hour, and its magic-user may memorize");
    party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:sleep"}});
    check(party.state().time_minutes == start + 4 * 60 + 15 && !party.state().spell_rest,
          "Memorizing Sleep takes four hours and a quarter: the rest goes on");
    const auto fighting = party.participants();
    const auto numbers = original::Combatant::decode(fighting.front().character_profile);
    check(numbers && numbers->spells == std::vector<int>{21}, "It fights with Sleep memorized");

    const auto memorized = party.state().time_minutes;
    check(party.rest(std::chrono::minutes{5}).has_value(), "The party rests five minutes");
    party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:sleep"}});
    check(party.state().time_minutes == memorized + 5,
          "Sleep still memorized and not cast needs no time");

    // Sleep cast: memorizing it again takes the time; memorizing nothing
    // leaves the slot empty.
    const auto &sheet = party.member(mage).character.sheet();
    auto cast = *numbers;
    cast.spells.clear();
    auto spent = party.member(mage).vitals;
    spent.resources = cast.encode();
    const rules::SpellChoices sleep{{}, std::vector<std::string>{"magic_user:sleep"}},
        shield{{}, std::vector<std::string>{"magic_user:shield"}};
    check(module->memorizing_levels(sheet, spent, sleep) == std::vector<unsigned>{1} &&
              module->memorizing_levels(sheet, party.member(mage).vitals, sleep).empty() &&
              module->memorizing_levels(sheet, party.member(mage).vitals, shield) ==
                  std::vector<unsigned>{1},
          "Only a spell not already memorized and uncast is memorized anew");

    // Each whole day heals 1 Hit Point, but not the dead.
    auto wounded = party.member(mage).vitals;
    wounded.hit_points = 1;
    auto dead = wounded;
    dead.dead = true;
    module->recover_days(wounded, sheet, 2);
    module->recover_days(dead, sheet, 2);
    check(wounded.hit_points == std::min(3, sheet.hit_points) && dead.hit_points == 1,
          "Two days heal 2 Hit Points, the dead none");
    const auto before_days = party.state().time_minutes;
    const auto days = party.rest(std::chrono::minutes{2 * 24 * 60 + 35});
    check(days && days->duration_minutes == 2 * 24 * 60 + 35 &&
              party.state().time_minutes == before_days + 2 * 24 * 60 + 35,
          "A rest of two days and 35 minutes passes them");
    party.keep_rest_spells(mage);
    check(party.state().time_minutes == before_days + 2 * 24 * 60 + 35 &&
              original::Combatant::decode(party.participants().front().character_profile)->spells ==
                  std::vector<int>{21},
          "Memorizing nothing takes no time and keeps the spell not cast");
}

void planned_rest_heals_every_eligible_member()
{
    using namespace std::chrono_literals;
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto front = member_with(party, creation, "fighter", "Robin");
    const auto rear = member_with(party, creation, "fighter", "Marian");
    check(party.proposed_healing_rest() == 0min, "A healthy party has no healing rest to make");

    auto wounded = party.checkpoint();
    const int front_max = party.hit_point_maximum(front);
    const int rear_max = party.hit_point_maximum(rear);
    wounded.roster[0].vitals.hit_points = front_max - 2;
    wounded.roster[1].vitals.hit_points = rear_max - 1;
    party.restore(std::move(wounded));

    const auto duration = party.proposed_healing_rest();
    const auto before = party.state().time_minutes;
    check(duration == 48h && party.member(front).vitals.hit_points == front_max - 2 &&
              party.state().time_minutes == before,
          "The longest wound takes two days and planning advances no time");
    const auto rest = party.rest(duration, true);
    check(rest && rest->duration_minutes == 48 * 60 &&
              party.member(front).vitals.hit_points == front_max &&
              party.member(rear).vitals.hit_points == rear_max &&
              party.proposed_healing_rest() == 0min,
          "The planned rest heals both members and stops at full health");
}

// A magic-user's scroll of three spells, its name words hidden or known.
por::Equipment magic_user_scroll(const std::vector<por::ItemTemplate> &types,
                                 std::array<std::uint8_t, 3> spells, bool identified)
{
    constexpr std::uint8_t scroll_type = 61;
    auto scroll = original_item(types, scroll_type, 5);
    scroll.stored.raw[0] = 1;
    scroll.stored.raw[53] = identified ? 0 : 4;
    for (std::size_t at = 0; at < spells.size(); ++at)
    {
        scroll.stored.raw[60 + at] = spells[at];
    }
    scroll.stored = por::decode_items(scroll.stored.raw)->front();
    return scroll;
}

// Scribing (camp.pas, CampScribeMenu; gametime.pas, CheckScribeDone): a
// magic-user marks a spell it can read on a scroll, of a level it has slots
// for and not in its book, taking no ink, and scribes it at its next day's
// rest, which lasts the longest preparation (CampSpellPrepTime: four hours,
// six with a spell above the second level, shared, and a quarter hour a spell
// level); the spell leaves the scroll, which is gone with its last. A spell
// marked is not marked twice. Read Magic cast in camp reads an unknown
// scroll. A fight's reading leaves the scroll's other spells.
void a_magic_user_scribes_a_scroll()
{
    std::vector<por::ItemTemplate> types(256);
    types[61].worn_location = 11;
    types[61].class_restrictions = 0xFF;
    const original::Content content{{}, types};
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(content), creation);
    const auto mage = member_with(party, creation, "magic_user", "Mira");
    constexpr std::uint8_t magic_missile = 15, sleep = 21, fireball = 47;
    const auto known_scroll =
        carried(party, mage, magic_user_scroll(types, {magic_missile, sleep, fireball}, true));
    const auto copies = party.copyable_spells(mage, known_scroll);
    check(copies.size() == 1 && copies.front().entry == 0 &&
              copies.front().spell == "magic_user:magic_missile" && copies.front().level == 1,
          "Only Magic Missile is scribed: Sleep is known and Fireball beyond the slots");

    const auto minutes = party.state().time_minutes;
    party.copy_scroll_spell(mage, known_scroll, 0);
    const auto knows = [&](int number)
    {
        const auto &book = party.member(mage).character.sheet().original->known_spells;
        return std::ranges::find(book, number) != book.end();
    };
    const auto spells_on = [&](std::uint64_t item)
    {
        return por::item_of_original_key(
                   party.member(mage).character.inventory().find(item)->get().definition_id)
            ->effect_codes;
    };
    constexpr std::uint8_t marked = 0x80;
    check(!knows(magic_missile) && party.state().time_minutes == minutes &&
              spells_on(known_scroll) ==
                  std::array<std::uint8_t, 3>{magic_missile | marked, sleep, fireball},
          "Magic Missile is marked to be scribed at the next rest");
    const auto second = carried(party, mage, magic_user_scroll(types, {magic_missile, 0, 0}, true));
    check(party.copyable_spells(mage, known_scroll).empty() &&
              party.copyable_spells(mage, second).empty(),
          "A spell marked is not marked again");
    const auto saved = encode_campaign(party, nullptr, "scribe-check");
    const auto module = original::rules_module(content);
    const auto loaded = decode_campaign(saved, *creation, *module, "scribe-check", nullptr);
    const auto key_of = [](const PartyMember &member, std::uint64_t item)
    {
        return member.character.inventory().find(item)->get().definition_id;
    };
    check(key_of(loaded.party.roster.front(), known_scroll) ==
              key_of(party.member(mage), known_scroll),
          "A save keeps the mark");

    const auto rested = party.rest(RestKind::long_rest);
    check(rested && rested->duration_minutes == 24 * 60 && !knows(magic_missile),
          "The day's rest scribes as its magic-user chooses its spells");
    party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:read_magic"}});
    check(knows(magic_missile) &&
              spells_on(known_scroll) == std::array<std::uint8_t, 3>{0, sleep, fireball} &&
              party.copyable_spells(mage, second).empty(),
          "The rest scribes Magic Missile, which leaves the scroll");
    const std::array<unsigned, 2> first_levels{1, 1}, higher{1, 3};
    check(module->preparation_time(first_levels) == std::chrono::minutes{4 * 60 + 30} &&
              module->preparation_time(higher) == std::chrono::minutes{6 * 60 + 60} &&
              module->preparation_time({}) == std::chrono::minutes{0},
          "Preparation shares four hours, six above the second level, and a quarter hour a level");

    // An unknown scroll is read once Read Magic is cast in camp.
    const auto hidden = carried(party, mage, magic_user_scroll(types, {12, 0, 0}, false));
    check(party.copyable_spells(mage, hidden).empty(), "An unknown scroll cannot be scribed");
    party.use_camp_action(mage, mage, "cast:magic_user:read_magic");
    const auto read = party.copyable_spells(mage, hidden);
    check(read.size() == 1 && read.front().spell == "magic_user:enlarge",
          "Read Magic reads the scroll's Enlarge");
    party.copy_scroll_spell(mage, hidden, 0);
    check(party.rest(), "The party rests again");
    party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:sleep"}});
    check(!party.member(mage).character.inventory().find(hidden) && knows(12),
          "A scroll whose last spell is scribed is gone");

    check(party.rest(), "The magic-user rests to prepare the spell learned from the scroll");
    party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:magic_missile"}});
    const auto scribed_save = encode_campaign(party, nullptr, "scribe-check");
    const auto scribed_loaded =
        decode_campaign(scribed_save, *creation, *module, "scribe-check", nullptr);
    CampaignParty scribed_party(original::rules_module(content), creation);
    scribed_party.restore(scribed_loaded.party);
    check(encode_campaign(scribed_party, nullptr, "scribe-check") == scribed_save,
          "A spell scribed and then memorized at the same level replays byte for byte");

    // A fight reads Sleep from the scroll; Fireball stays on it.
    party.equip(mage, known_scroll, rules::EquipmentOperation::equip);
    por::CharacterRecord kobold;
    kobold.name = "KOBOLD";
    kobold.max_hit_points = 4;
    kobold.base_thac0 = 20;
    kobold.base_armor_class = 7;
    original::Content fight_content = content;
    fight_content.bestiary.emplace("MON2CHA.DAX:0", original::combatant_from_record(kobold));
    rules::Encounter encounter;
    encounter.battlefield = {8, 4, std::vector<rules::Terrain>(32, rules::Terrain::open)};
    encounter.participants = party.participants();
    rules::Participant foe;
    foe.id = 1000;
    foe.definition = "MON2CHA.DAX:0";
    foe.name = "Kobold";
    foe.side = rules::Side::opposition;
    foe.cell = {6, 2};
    encounter.participants.push_back(foe);
    party.begin_combat();
    auto session = original::rules_module(fight_content)->create(encounter, 7);
    bool used = false;
    for (int step = 0;
         step < 100 && !used && session->snapshot().outcome == rules::Outcome::ongoing; ++step)
    {
        const auto commands = session->legal_commands();
        const auto use = std::ranges::find_if(commands,
                                              [&](const rules::Command &command)
                                              {
                                                  return command.actor == mage &&
                                                         command.verb == "use" &&
                                                         command.label == "Sleep";
                                              });
        const auto end = std::ranges::find(commands, std::string("end"), &rules::Command::verb);
        used = use != commands.end();
        check(session->submit(used ? *use : *end), "The fight goes on");
    }
    check(used, "The magic-user reads Sleep from the scroll");
    const auto commands = session->legal_commands();
    const auto aim = std::ranges::find_if(commands,
                                          [](const rules::Command &command)
                                          {
                                              return command.verb == "aim" &&
                                                     command.destination == rules::Cell{6, 2};
                                          });
    check(aim != commands.end() && session->submit(*aim), "Sleep is aimed at the kobold");
    party.apply_combat(session->snapshot());
    party.end_combat();
    const auto after_fight = por::item_of_original_key(
        party.member(mage).character.inventory().find(known_scroll)->get().definition_id);
    check(after_fight && after_fight->effect_codes == std::array<std::uint8_t, 3>{0, 0, fireball},
          "A spell read in a fight leaves the scroll, and Fireball stays");
}

// A magic-user with Magic Missile marked on a scroll, to scribe at its next
// rest, under the original rules.
struct ScribingMage
{
    std::shared_ptr<CampaignParty> party;
    MemberId mage{};

    [[nodiscard]] bool knows(int number) const
    {
        const auto &book = party->member(mage).character.sheet().original->known_spells;
        return std::ranges::find(book, number) != book.end();
    }

    [[nodiscard]] std::vector<int> memorized() const
    {
        return original::Combatant::decode(party->participants().front().character_profile)->spells;
    }
};

ScribingMage scribing_mage()
{
    std::vector<por::ItemTemplate> types(256);
    types[61].worn_location = 11;
    types[61].class_restrictions = 0xFF;
    const original::Content content{{}, types};
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    ScribingMage mage{std::make_shared<CampaignParty>(original::rules_module(content), creation)};
    mage.mage = member_with(*mage.party, creation, "magic_user", "Mira");
    constexpr std::uint8_t magic_missile = 15;
    const auto scroll =
        carried(*mage.party, mage.mage, magic_user_scroll(types, {magic_missile, 0, 0}, true));
    mage.party->copy_scroll_spell(mage.mage, scroll, 0);
    return mage;
}

constexpr int magic_missile_number = 15, sleep_number = 21;

const rules::SpellChoices sleep_choice{{}, std::vector<std::string>{"magic_user:sleep"}};

// The original's preparation (gametime.pas, CampRest, AdvanceSpellPrepBase,
// AdvanceSpellPrep; camp.pas, CampSpellPrepTime): a member's scribing and
// memorizing share one preparation, its base hours counted once, and finish
// one spell at a time, the scribing first. An interruption ends the rest:
// its whole days heal and the spells whose time came are had, the others
// not (CampMainMenu's ResetPartySpellActivities).
void an_interrupted_rest_keeps_what_its_time_gave()
{
    {
        // Scribing Magic Missile and memorizing Sleep: four hours, then a
        // quarter hour each.
        auto mage = scribing_mage();
        const auto start = mage.party->state().time_minutes;
        check(mage.party->rest(std::chrono::minutes{5}) &&
                  mage.party->longest_rest_to_memorize() == std::chrono::minutes{4 * 60 + 30},
              "A level 1 magic-user scribing a spell may need four and a half hours");
        mage.party->choose_spells(mage.mage, sleep_choice);
        check(mage.party->state().time_minutes == start + 4 * 60 + 30 &&
                  mage.knows(magic_missile_number) &&
                  mage.memorized() == std::vector<int>{sleep_number},
              "Scribing and memorizing add their spells' quarter hours to one four hours");
    }
    {
        auto mage = scribing_mage();
        auto state = mage.party->checkpoint();
        state.roster.front().vitals.hit_points = 1;
        mage.party->restore(state);
        const auto start = mage.party->state().time_minutes;
        const std::chrono::minutes rested{2 * 24 * 60 + 4 * 60 + 20};
        (void)mage.party->rest(rested);
        mage.party->interrupt_rest_at(rested);
        check(mage.party->state().spell_rest &&
                  mage.party->member(mage.mage).vitals.hit_points ==
                      std::min(3, mage.party->member(mage.mage).character.sheet().hit_points),
              "Interrupted after two days, the rest heals 2 Hit Points");
        mage.party->choose_spells(mage.mage, sleep_choice);
        check(mage.party->state().time_minutes == start + 2 * 24 * 60 + 4 * 60 + 20 &&
                  mage.knows(magic_missile_number) &&
                  mage.memorized() == std::vector<int>{sleep_number},
              "Its spells, done in four and a half hours, are had; the rest goes on no more");
    }
    {
        auto mage = scribing_mage();
        const auto start = mage.party->state().time_minutes;
        (void)mage.party->rest(std::chrono::minutes{4 * 60 + 20});
        mage.party->interrupt_rest_at(std::chrono::minutes{4 * 60 + 20});
        mage.party->choose_spells(mage.mage, sleep_choice);
        check(mage.party->state().time_minutes == start + 4 * 60 + 20 &&
                  mage.knows(magic_missile_number) && mage.memorized().empty(),
              "Interrupted after four hours and twenty minutes, the rest has scribed Magic "
              "Missile at four and a quarter, but not memorized Sleep");
    }
    {
        auto mage = scribing_mage();
        (void)mage.party->rest(std::chrono::minutes{60});
        mage.party->interrupt_rest_at(std::chrono::minutes{60});
        check(!mage.party->state().spell_rest && !mage.knows(magic_missile_number),
              "Interrupted after an hour, the rest finishes no spell and asks for none");
    }
    {
        // The interruption foreseen after the rest's own hour: the rest goes
        // on for the spells until it comes.
        auto mage = scribing_mage();
        const auto start = mage.party->state().time_minutes;
        (void)mage.party->rest(std::chrono::minutes{60});
        mage.party->interrupt_rest_at(std::chrono::minutes{4 * 60 + 20});
        check(mage.party->state().spell_rest.has_value(), "It still asks for the spells");
        mage.party->choose_spells(mage.mage, sleep_choice);
        check(mage.party->state().time_minutes == start + 4 * 60 + 20 &&
                  mage.knows(magic_missile_number) && mage.memorized().empty(),
              "The rest goes on to the interruption, which comes before Sleep is memorized");
    }
}

// Entries 1, 2, 4 and 5 set the camp's rest check (0x6DD2) and its chance
// (0x6DD3), as the original's pre-camp entry does; entry 3, the camp's
// interruption, does nothing.
std::shared_ptr<const por::EclProgram> camp_script(std::uint8_t interval, std::uint8_t chance)
{
    const std::vector<std::uint8_t> pre{9, 0,      interval, 1,    0xd2, 0x6d, 9,
                                        0, chance, 1,        0xd3, 0x6d, 0};
    std::vector<std::uint8_t> bytes{0, 0};
    for (unsigned n = 0; n < 5; ++n)
    {
        bytes.insert(bytes.end(), {1, 1, 0x15, 0x99});
    }
    bytes.push_back(0);
    const unsigned arrival = 0x9915 + static_cast<unsigned>(pre.size());
    bytes[16] = arrival & 255;
    bytes[17] = static_cast<std::uint8_t>(arrival >> 8);
    bytes.insert(bytes.end(), pre.begin(), pre.end());
    bytes.push_back(0);
    return std::make_shared<const por::EclProgram>(por::EclProgram::decode(bytes, "camp profile"));
}

void settle(por::RolfTourSession &town)
{
    for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
    {
        town.advance(.5);
    }
    check(town.snapshot().phase != por::TourPhase::faulted, "The camp's script does not fault");
}

std::unique_ptr<por::RolfTourSession> camp_of(const ScribingMage &mage, std::uint8_t interval,
                                              std::uint8_t chance)
{
    auto script = camp_script(interval, chance);
    auto resources = std::make_shared<por::PhlanResources>();
    resources->programs[0] = script;
    auto town = std::make_unique<por::RolfTourSession>(por::GeoMap{}, std::move(script),
                                                       std::array<Image, 3>{}, 0x9914,
                                                       por::WallArtSet{}, resources);
    town->campaign_party(mage.party);
    settle(*town);
    return town;
}

[[nodiscard]] bool says_interrupted(const por::RolfTourSession &town)
{
    return town.snapshot().dialogue.ends_with("The rest was interrupted. Rest again to recover.");
}

// The camp rolls a rest encounter every check's steps (gametime.pas, CampRest)
// over the rest's own time and over the time it goes on for its spells: the
// camp waits for the spells, and the encounter comes after them.
void a_camp_is_interrupted_while_it_rests_and_memorizes()
{
    constexpr std::uint8_t always = 100, four_hours_twenty = 52, five_hours = 60;
    {
        auto mage = scribing_mage();
        auto town = camp_of(mage, four_hours_twenty, always);
        const auto start = mage.party->state().time_minutes;
        check(town->camp(std::chrono::minutes{24 * 60}), "The party camps for a day");
        settle(*town);
        check(mage.party->state().spell_rest && !town->can_leave() &&
                  mage.party->state().time_minutes == start + 4 * 60 + 20,
              "Interrupted after four hours and twenty minutes, the camp waits for the spells");
        mage.party->choose_spells(mage.mage, sleep_choice);
        settle(*town);
        check(town->can_leave() && says_interrupted(*town) && mage.knows(magic_missile_number) &&
                  mage.memorized().empty() &&
                  mage.party->state().time_minutes == start + 4 * 60 + 20,
              "Then the creatures come: Magic Missile was scribed, Sleep not memorized");
    }
    {
        auto mage = scribing_mage();
        auto town = camp_of(mage, four_hours_twenty, always);
        const auto start = mage.party->state().time_minutes;
        check(town->camp(std::chrono::minutes{60}), "The party camps for an hour");
        settle(*town);
        check(mage.party->state().spell_rest && !town->can_leave() &&
                  mage.party->state().time_minutes == start + 60,
              "The hour passes uninterrupted, and the camp waits for the spells");
        mage.party->choose_spells(mage.mage, sleep_choice);
        settle(*town);
        check(town->can_leave() && says_interrupted(*town) && mage.knows(magic_missile_number) &&
                  mage.memorized().empty() &&
                  mage.party->state().time_minutes == start + 4 * 60 + 20,
              "The rest going on for the spells is interrupted at four hours and twenty minutes");
    }
    {
        auto mage = scribing_mage();
        auto town = camp_of(mage, five_hours, always);
        const auto start = mage.party->state().time_minutes;
        check(town->camp(std::chrono::minutes{60}), "The party camps for an hour");
        settle(*town);
        mage.party->choose_spells(mage.mage, sleep_choice);
        settle(*town);
        check(town->can_leave() && !says_interrupted(*town) &&
                  mage.memorized() == std::vector<int>{sleep_number} &&
                  mage.party->state().time_minutes == start + 4 * 60 + 30,
              "Done in four and a half hours, the rest ends before the check at five");
        check(town->camp(std::chrono::minutes{60}), "The party camps again");
        settle(*town);
        check(says_interrupted(*town) && mage.party->state().time_minutes == start + 5 * 60,
              "The steps rested count on toward the next check: it comes half an hour in");
    }
    {
        auto mage = scribing_mage();
        auto town = camp_of(mage, 12, always);
        check(town->camp(std::chrono::minutes{24 * 60}), "The party camps for a day");
        settle(*town);
        check(town->can_leave() && says_interrupted(*town) && !mage.party->state().spell_rest,
              "Interrupted after an hour, the camp asks for no spells");
    }
}

// A cleric's Cure Light Wounds in camp heals a member 1d8, up to its Hit
// Points, and spends the memorized copy.
void a_cleric_cures_in_camp()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto cleric = member_with(party, creation, "cleric", "Tobin");
    const auto fighter = member_with(party, creation, "fighter", "Gareth");
    check(party.rest(), "The party rests a day");
    party.choose_spells(cleric, {{}, std::vector<std::string>{"cleric:cure_light_wounds"}});
    check(party.camp_actions(cleric).size() == 1, "The cleric can cast Cure Light Wounds");
    auto state = party.checkpoint();
    for (auto &member : state.roster)
    {
        if (member.id == fighter)
        {
            member.vitals.hit_points = 1;
        }
    }
    party.restore(state);
    party.use_camp_action(cleric, fighter, party.camp_actions(cleric).front().id);
    const int healed = party.member(fighter).vitals.hit_points;
    check(healed > 1 && healed <= std::min(9, party.member(fighter).character.sheet().hit_points),
          "Cure Light Wounds heals 1d8");
    check(party.camp_actions(cleric).empty(), "The spell is spent");
}

// Curse's camp spells (its reconstruction's ovr023): Cure Serious Wounds
// heals 2d8+1, and Raise Dead brings back a dead member with 1 Hit Point.
void curse_clerics_heal_and_raise_in_camp()
{
    const auto module = original::rules_module();
    const auto creation =
        original::character_rules(original::default_aging, GoldBoxGame::curse_of_the_azure_bonds);
    RandomState random{19};
    auto draft = rules::CharacterDraft{};
    draft.race = "human";
    draft.gender = "male";
    draft.character_class = "cleric";
    draft.alignment = "lawful_good";
    draft.name = "Kirin";
    creation->roll_in_place(draft, random);
    auto priest = creation->evaluate(draft, rules::NameRequirement::required);
    priest.prepared_spells = {"cleric:cure_serious_wounds", "cleric:raise_dead"};
    rules::VitalState own{priest.hit_points, false, {}, {}};
    const auto actions = module->camp_actions(priest, own);
    check(actions.size() == 2, "The priest can cast both in camp");
    rules::VitalState hurt{1, false, {}, {}};
    module->use_camp_action(priest, own, priest, hurt, "cast:cleric:cure_serious_wounds", random);
    check(hurt.hit_points >= std::min(4, priest.hit_points) &&
              hurt.hit_points <= std::min(18, priest.hit_points),
          "Cure Serious Wounds heals 2d8+1");
    rules::VitalState dead{0, true, {}, {}};
    module->use_camp_action(priest, own, priest, dead, "cast:cleric:raise_dead", random);
    check(!dead.dead && dead.hit_points == 1, "Raise Dead brings the dead back with 1 Hit Point");
    const auto cost = module->revival_changes(priest, rules::Revival::spell);
    auto raised = priest;
    check(cost.size() == 1 && module->advance_character(raised, dead, cost.front()) &&
              raised.scores[rules::Ability::constitution] ==
                  priest.scores[rules::Ability::constitution] - 1 &&
              raised.hit_points == priest.hit_points,
          "The spell costs a point of Constitution and no Hit Points");
    check(module->camp_actions(priest, own).empty(), "Both spells are spent");
}

// Secret's Heal in camp (its reconstruction's SpellHeal): every Hit Point but
// 1d4, and nothing for one already that close.
void secret_clerics_heal_in_camp()
{
    const auto module = original::rules_module();
    const auto creation = original::character_rules(original::default_aging,
                                                    GoldBoxGame::secret_of_the_silver_blades);
    RandomState random{23};
    auto draft = rules::CharacterDraft{};
    draft.race = "human";
    draft.gender = "female";
    draft.character_class = "cleric";
    draft.alignment = "lawful_good";
    draft.name = "Mira";
    creation->roll_in_place(draft, random);
    auto priest = creation->evaluate(draft, rules::NameRequirement::required);
    priest.prepared_spells = {"cleric:heal", "cleric:heal#2"};
    rules::VitalState own{priest.hit_points, false, {}, {}};
    check(module->camp_actions(priest, own).size() == 1, "The priest can cast Heal in camp");
    rules::VitalState hurt{1, false, {}, {}};
    module->use_camp_action(priest, own, priest, hurt, "cast:cleric:heal", random);
    check(hurt.hit_points >= priest.hit_points - 4 && hurt.hit_points <= priest.hit_points - 1,
          "Heal leaves 1d4 short of the most");
    rules::VitalState scratched{priest.hit_points, false, {}, {}};
    module->use_camp_action(priest, own, priest, scratched, "cast:cleric:heal", random);
    check(scratched.hit_points == priest.hit_points, "One already that close gains nothing");
    check(module->camp_actions(priest, own).empty(), "Both are spent");
}

// Pools of Darkness's new spells in camp (its reconstruction's magic.pas):
// Resurrection raises a dead member to its full Hit Points at no cost, a
// ranger's Cure Disease and Neutralize Poison work as a cleric's, Protection
// from Fire gives a ranger the druid's protection and anyone else Resist Fire
// with no end, and Mind Blank lasts a day.
void darkness_spells_in_camp()
{
    const auto darkness = GoldBoxGame::pools_of_darkness;
    const auto module = original::rules_module();
    const auto creation = original::character_rules(original::default_aging, darkness);
    const auto made = [&](std::string profession)
    {
        RandomState random{29};
        auto draft = rules::CharacterDraft{};
        draft.race = "human";
        draft.gender = "female";
        draft.alignment = "neutral_good";
        draft.character_class = std::move(profession);
        draft.name = "Ilsa";
        creation->roll_in_place(draft, random);
        return creation->evaluate(draft, rules::NameRequirement::required);
    };
    const auto conditions = [](const rules::VitalState &state)
    {
        return original::carried_state(state.resources, darkness).conditions;
    };
    RandomState random{37};

    auto priest = made("cleric");
    priest.prepared_spells = {"cleric:resurrection", "cleric:restoration"};
    rules::VitalState own{priest.hit_points, false, {}, {}};
    check(module->camp_actions(priest, own).size() == 2,
          "Resurrection and Restoration are cast in camp");
    rules::VitalState dead{0, true, {}, {}};
    module->use_camp_action(priest, own, priest, dead, "cast:cleric:resurrection", random);
    auto raised = priest;
    const auto cost = module->revival_changes(priest, rules::Revival::spell);
    check(!dead.dead && dead.hit_points == priest.hit_points && cost.size() == 1 &&
              module->advance_character(raised, dead, cost.front()) &&
              raised.scores[rules::Ability::constitution] ==
                  priest.scores[rules::Ability::constitution],
          "Resurrection raises to every Hit Point and costs no Constitution");

    // Stone to Flesh, which the table lets be cast out of a fight, brings a
    // statue back at 1 Hit Point (magic.pas, SpellStoneToFlesh).
    auto sculptor = made("magic_user");
    sculptor.prepared_spells = {"magic_user:stone_to_flesh"};
    rules::VitalState sculptor_state{sculptor.hit_points, false, {}, {}};
    rules::VitalState statue{0, false, {}, std::string(original::stoned_description)};
    module->use_camp_action(sculptor, sculptor_state, priest, statue,
                            "cast:magic_user:stone_to_flesh", random);
    check(statue.description.empty() && statue.hit_points == 1 &&
              module->camp_actions(sculptor, sculptor_state).empty(),
          "Stone to Flesh is cast in camp on a statue");

    // A ranger casts its druid spells from level 16 (its third-level slots).
    auto ranger = made("ranger");
    ranger.original->class_levels[4] = 16;
    ranger.prepared_spells = {"druid:protection_from_fire", "druid:protection_from_fire#2",
                              "druid:neutralize_poison"};
    rules::VitalState woods{ranger.hit_points, false, {}, {}};
    check(module->camp_actions(ranger, woods).size() == 2,
          "A ranger casts Protection from Fire and Neutralize Poison in camp");
    module->use_camp_action(ranger, woods, ranger, woods, "cast:druid:protection_from_fire",
                            random);
    auto fighter = made("fighter");
    rules::VitalState guarded{fighter.hit_points, false, {}, {}};
    module->use_camp_action(ranger, woods, fighter, guarded, "cast:druid:protection_from_fire",
                            random);
    const auto mine = conditions(woods), theirs = conditions(guarded);
    check(mine.size() == 1 && mine.front().code == 519 && mine.front().strength == 9 &&
              theirs.size() == 1 && theirs.front().code == 20 && theirs.front().minutes == 0,
          "Protection from Fire: the druid's on a ranger, Resist Fire with no end on others");

    auto mage = made("magic_user");
    mage.prepared_spells = {"magic_user:mind_blank", "magic_user:iron_skin"};
    rules::VitalState study{mage.hit_points, false, {}, {}};
    module->use_camp_action(mage, study, fighter, guarded, "cast:magic_user:mind_blank", random);
    module->use_camp_action(mage, study, fighter, guarded, "cast:magic_user:iron_skin", random);
    const auto blank = conditions(guarded);
    const auto skin = conditions(study);
    check(blank.size() == 2 && blank.back().code == 523 && blank.back().minutes == 1440 &&
              skin.size() == 1 && skin.front().code == 522 && skin.front().minutes == 14,
          "Mind Blank lasts a day; Iron Skin goes on its caster for a round a level");
}

CampaignParty pool_party_with_veteran(const std::vector<por::ItemTemplate> &types)
{
    std::shared_ptr<const rules::CharacterRules> pool = original::character_rules();
    CampaignParty first(original::rules_module({{}, types}), pool);
    const auto id = first.add_pc(made_fighter(pool));
    first.add_coins(Coin::gold, 3000);
    first.award_experience(2001, "test:carried");
    first.train_at_hall_level(id, TrainingHall::fighters, {});
    const auto sword = carried(first, id, original_item(types, 36, 60));
    first.equip(id, sword, rules::EquipmentOperation::equip);
    return first;
}

// A Pool of Radiance character brought into Curse (its ConvertPoolRadPlayer):
// its levels, Hit Points, experience and items come along, with 300
// platinum; its money stays behind.
void a_pool_character_comes_to_curse()
{
    const auto game =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    if (game.empty())
    {
        std::cout
            << "Pool of Radiance's files are not here; bringing a character across is not checked.\n";
        return;
    }
    std::ifstream file(std::filesystem::path(game) / "ITEMS", std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), {}};
    const auto types = *por::decode_item_templates(bytes);
    const auto first = pool_party_with_veteran(types);
    const auto &veteran = first.member(first.selected());

    const auto curse_game = GoldBoxGame::curse_of_the_azure_bonds;
    original::Content content;
    content.game = curse_game;
    content.item_types = types;
    std::shared_ptr<const rules::CharacterRules> curse =
        original::character_rules(original::default_aging, curse_game);
    CampaignParty second(original::rules_module(content), curse);
    const auto arrived = second.bring_across(veteran);
    const auto &member = second.member(arrived);
    const auto &sheet = member.character.sheet();
    check(sheet.original->class_levels == veteran.character.sheet().original->class_levels &&
              sheet.hit_points == veteran.character.sheet().hit_points &&
              member.experience == veteran.experience &&
              original::game_of(sheet.identity) == curse_game,
          "Its levels, Hit Points and experience come along, under Curse's rules");
    check(member.character.inventory().items().size() ==
                  veteran.character.inventory().items().size() &&
              member.equipped.size() == veteran.equipped.size(),
          "Its items come along, readied as they were");
    check(second.state().wealth[4] == 300 && second.state().wealth[3] == 0,
          "It brings 300 platinum and none of its gold");
    check(second.purse_gold() == 1500 && gold_value(second.state().wealth, srd_coin_rates) == 3000,
          "Under the original rules a platinum piece is worth 5 gold, under the SRD 10");
}

void write_save_bytes(const std::filesystem::path &path, std::span<const std::uint8_t> bytes)
{
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char *>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
    file.close();
    check(bool(file), "Write the DOS save fixture " + path.string());
}

// A folder of saves for one check, removed after it.
class SaveFolder
{
  public:
    [[nodiscard]] const std::filesystem::path &path() const noexcept
    {
        return directory_.path();
    }

    void write(const std::string &name, std::span<const std::uint8_t> bytes) const
    {
        write_save_bytes(path() / name, bytes);
    }

  private:
    opengold::test::TemporaryDirectory directory_{"opengold-original-saves"};
};

std::vector<std::uint8_t> file_bytes(const std::filesystem::path &path)
{
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

// A Pool of Radiance character's 285-byte record as its SaveChar writes it
// (types.pas, TCharRecord): a human of one class and level, with its
// portrait, combat icon and the icon's colors.
std::vector<std::uint8_t> pool_record(std::string_view name, std::size_t class_slot,
                                      std::uint8_t level, std::uint32_t experience,
                                      std::uint8_t hit_points, std::uint8_t npc = 0)
{
    std::vector<std::uint8_t> record(285);
    record[0] = static_cast<std::uint8_t>(name.size());
    std::ranges::copy(name, record.begin() + 1);
    static constexpr std::array<std::uint8_t, 6> scores{17, 10, 13, 14, 15, 11};
    std::ranges::copy(scores, record.begin() + 16);
    record[45] = 60 - 19; // THAC0 19
    record[46] = 7;       // human
    record[48] = 25;      // age
    record[50] = hit_points;
    record[132] = npc;
    record[150 + class_slot] = level;
    for (std::size_t at = 0; at < 4; ++at)
    {
        record[172 + at] = static_cast<std::uint8_t>(experience >> (8 * at));
    }
    record[177] = hit_points;
    record[283] = hit_points;
    // Portrait head and body, icon head and body, order, icon size, colors.
    static constexpr std::array<std::uint8_t, 12> look{3,    2,    4,    5,    0,    2,
                                                       0x91, 0xA2, 0xB3, 0xC4, 0xE6, 0xF7};
    std::ranges::copy(look, record.begin() + 187);
    return record;
}

// An item record, readied, of a type and weight (no name: Curse's are
// named by their words).
std::array<std::uint8_t, 63> readied_item(std::uint8_t type, std::uint16_t weight)
{
    std::array<std::uint8_t, 63> raw{};
    raw[46] = type;
    raw[52] = 1;
    raw[55] = static_cast<std::uint8_t>(weight & 0xFF);
    raw[56] = static_cast<std::uint8_t>(weight >> 8);
    return raw;
}

std::vector<por::ItemTemplate> item_types_of(const std::filesystem::path &folder, GoldBoxGame game)
{
    return *por::decode_item_templates(file_bytes(folder / "ITEMS"), game);
}

// Curse's 422-byte DOS character layout (Types.TCreature and SaveChar),
// with matching permanent and current ability scores.
std::array<std::uint8_t, 422> curse_paladin_save(std::string_view name, std::uint8_t level,
                                                 std::uint32_t experience, std::uint8_t hit_points)
{
    std::array<std::uint8_t, 422> record{};
    record[0] = static_cast<std::uint8_t>(name.size());
    std::ranges::copy(name, record.begin() + 1);
    static constexpr std::array<std::uint8_t, 12> scores{17, 17, 10, 10, 13, 13,
                                                         14, 14, 15, 15, 17, 17};
    std::ranges::copy(scores, record.begin() + 16);
    record[115] = 60 - 19; // THAC0 19.
    record[116] = 7;       // Human.
    record[117] = 3;       // Paladin.
    record[118] = 25;      // Age.
    record[120] = hit_points;
    record[228] = 12; // Movement.
    record[229] = level;
    record[265 + 3] = level;
    record[292] = 60 - 10; // AC 10.
    for (std::size_t at = 0; at < 4; ++at)
    {
        record[295 + at] = static_cast<std::uint8_t>(experience >> (8 * at));
    }
    record[300] = hit_points;
    record[406] = 1; // Enabled.
    // The current combat values at the end of the record.
    record[409] = record[115];
    record[410] = record[292];
    record[411] = record[292];
    record[420] = hit_points;
    record[421] = record[228];
    return record;
}

void write_curse_import_fixtures(const std::filesystem::path &work)
{
    const auto pool_game = work / "games" / "POOLRAD";
    const auto pool_saves = pool_game / "SAVE";
    const auto curse_saves = work / "games" / "CURSE" / "SAVE";
    std::filesystem::create_directories(pool_saves);
    std::filesystem::create_directories(curse_saves);
    constexpr std::size_t fighter = 2;
    constexpr std::uint8_t long_sword = 36;

    // A character saved alone, a veteran in save A, and an NPC that must
    // stay out of the import list.
    write_save_bytes(pool_saves / "DANE.CHA", pool_record("DANE BACKROCK", fighter, 1, 0, 10));
    auto dramene = pool_record("DRAMENE", fighter, 6, 38512, 36);
    dramene[283] = 13;
    write_save_bytes(pool_saves / "CHRDATA1.SAV", dramene);
    write_save_bytes(pool_saves / "CHRDATA1.ITM", readied_item(long_sword, 60));
    write_save_bytes(pool_saves / "CHRDATA2.SAV", pool_record("SKUNK", fighter, 1, 0, 8, 0x80));
    auto mathew = curse_paladin_save("MATHEW", 5, 25000, 49);
    mathew[420] = 17;
    write_save_bytes(curse_saves / "CHRDATA1.SAV", mathew);
    write_save_bytes(curse_saves / "CHRDATA1.SWG", readied_item(long_sword, 60));
    write_save_bytes(curse_saves / "CHRDATB1.SAV", curse_paladin_save("LIVIA", 1, 0, 10));

    // The OpenGoldBox save exercises imports in the same dialog and supplies
    // the extra members for the six-player-character limit check.
    auto party = pool_party_with_veteran(item_types_of(pool_game, GoldBoxGame::pool_of_radiance));
    std::shared_ptr<const rules::CharacterRules> pool = original::character_rules();
    (void)member_with(party, pool, "cleric", "Elmira");
    for (const auto *name : {"Brom", "Cassia", "Dain"})
    {
        (void)member_with(party, pool, "fighter", name);
    }
    party.remove(member_with(party, pool, "fighter", "Ferris"));
    (void)member_with(party, pool, "fighter", "Hilda");
    write_campaign_file(work / "pool-veterans.ogs",
                        encode_campaign(party, nullptr, campaign_asset_identity(pool_game)));
}

// The characters the original games saved, as Curse's Add Character takes
// them (its LoadCharlist and LoadChar): Pool of Radiance's, saved alone or
// in a saved game, come across as a Pool save's characters do; Curse's own
// join as they were saved.
void original_saved_characters_come_to_curse()
{
    const auto pool_folder = opengold::test::installed_game_folder(GoldBoxGame::pool_of_radiance);
    const auto curse_folder =
        opengold::test::installed_game_folder(GoldBoxGame::curse_of_the_azure_bonds);
    if (pool_folder.empty() || curse_folder.empty())
    {
        std::cout << "Pool of Radiance's or Curse's files are not here; the original games' "
                     "saved characters are not checked.\n";
        return;
    }
    constexpr std::size_t cleric = 0, fighter = 2, paladin = 3;
    constexpr std::uint8_t long_sword = 36, protection_from_evil = 8;

    // Pool of Radiance's SAVE folder: Gareth saved alone with his items and
    // an effect, saved game A's Elmira, and its NPC, whom the list leaves out.
    const SaveFolder pool_saves;
    auto wounded = pool_record("GARETH", fighter, 2, 2001, 14);
    wounded[283] = 4; // Wounded in the DOS character file, before Add from Pool.
    pool_saves.write("GARETH.CHA", wounded);
    pool_saves.write("gareth.itm", readied_item(long_sword, 60));
    pool_saves.write("GARETH.SPC", std::array<std::uint8_t, 9>{protection_from_evil, 0, 0, 0xFF});
    pool_saves.write("CHRDATA1.SAV", pool_record("ELMIRA", cleric, 1, 0, 6));
    pool_saves.write("CHRDATA2.SAV", pool_record("SKUNK", fighter, 1, 0, 8, 0x80));
    pool_saves.write("SAVGAMA.DAT", std::vector<std::uint8_t>(400));
    const auto pool_saved = read_original_saved_characters(pool_saves.path(), pool_folder,
                                                           GoldBoxGame::pool_of_radiance);
    check(pool_saved.size() == 2 && pool_saved[0].creature.stored.name == "GARETH" &&
              !pool_saved[0].saved_game && pool_saved[1].creature.stored.name == "ELMIRA" &&
              pool_saved[1].saved_game == 'A',
          "Pool of Radiance's saved character and saved game member are listed, its NPC not");
    const auto &gareth = pool_saved[0];
    check(gareth.creature.equipment.size() == 1 && gareth.creature.equipment[0].stored.readied() &&
              gareth.creature.effects.size() == 1 &&
              gareth.creature.effects[0].stored.code == protection_from_evil,
          "A saved character's items and effects are read beside it");
    check(gareth.appearance.portrait_head == 3 && gareth.appearance.combat_body == 5 &&
              gareth.appearance.icon_size == por::IconSize::regular &&
              gareth.appearance.colors[0][1] == 1 && gareth.appearance.colors[1][0] == 15,
          "Its portrait, combat icon and colors are its record's");

    std::shared_ptr<const rules::CharacterRules> pool_rules = original::character_rules();
    original::Content pool_content;
    pool_content.item_types = item_types_of(pool_folder, GoldBoxGame::pool_of_radiance);
    CampaignParty pool_party(original::rules_module(pool_content), pool_rules);
    const auto veteran = add_original_saved_character(pool_party, gareth);
    const auto &veteran_member = pool_party.member(veteran);
    check(veteran_member.experience == 2001 &&
              veteran_member.character.sheet().original->class_levels[fighter] == 2 &&
              veteran_member.character.sheet().hit_points == 14 &&
              veteran_member.vitals.hit_points == 4 && veteran_member.equipped.size() == 1,
          "Pool of Radiance's rules take the record whole, its sword readied");

    const auto curse_game = GoldBoxGame::curse_of_the_azure_bonds;
    std::shared_ptr<const rules::CharacterRules> curse_rules =
        original::character_rules(original::default_aging, curse_game);
    original::Content curse_content;
    curse_content.game = curse_game;
    curse_content.item_types = item_types_of(curse_folder, curse_game);
    CampaignParty brought(original::rules_module(curse_content), curse_rules);
    const auto arrived = brought.member(brought.bring_across(veteran_member));
    check(arrived.character.sheet().original->class_levels[fighter] == 2 &&
              arrived.experience == 2001 && arrived.vitals.hit_points == 4 &&
              arrived.equipped.size() == 1 &&
              brought.state().wealth[static_cast<std::size_t>(Coin::platinum)] == 300,
          "Curse takes the Pool of Radiance character in as ConvertPoolRadPlayer does");

    // The player's own Pool of Radiance SAVE folder: six saved alone, saved
    // games A, B and J, and saved game A's NPC Skullcrusher, left out.
    const auto real_pool = read_original_saved_characters(
        original_save_folder(pool_folder), pool_folder, GoldBoxGame::pool_of_radiance);
    const auto named = [&](std::string_view name)
    {
        return std::ranges::find(real_pool, name,
                                 [](const auto &saved)
                                 {
                                     return saved.creature.stored.name;
                                 });
    };
    if (real_pool.size() == 24 && named("DRAMENE") != real_pool.end())
    {
        const auto &dramene = *named("DRAMENE");
        check(real_pool[0].creature.stored.name == "DANE BACKROCK" && !real_pool[0].saved_game &&
                  dramene.saved_game == 'A' && dramene.creature.equipment.size() == 10 &&
                  named("SKULLCRUSHER") == real_pool.end(),
              "The player's Pool of Radiance saves are listed with their items, the NPC left out");
        CampaignParty from_save(original::rules_module(pool_content), pool_rules);
        const auto &saved_dramene =
            from_save.member(add_original_saved_character(from_save, dramene));
        const auto &came = brought.member(brought.bring_across(saved_dramene));
        check(came.character.sheet().original->class_levels[fighter] == 6 &&
                  came.experience == 38512 && !came.character.inventory().items().empty(),
              "and a saved game's fighter comes to Curse with its levels, experience and items");
    }
    else
    {
        std::cout << "The player's Pool of Radiance saves are not the ones checked; only the "
                     "made ones are.\n";
    }

    // Curse's own SAVE folder: saved games A and B, six each.
    const auto curse_saved = read_original_saved_characters(original_save_folder(curse_folder),
                                                            curse_folder, curse_game);
    check(curse_saved.size() == 12 && curse_saved[0].creature.stored.name == "MATHEW" &&
              curse_saved[0].saved_game == 'A' && curse_saved[6].saved_game == 'B' &&
              curse_saved[2].creature.effects.size() == 3,
          "Curse's saved games' twelve characters are listed, with their effects");
    CampaignParty curse_party(original::rules_module(curse_content), curse_rules);
    const auto mathew =
        curse_party.member(add_original_saved_character(curse_party, curse_saved[0]));
    check(mathew.character.sheet().name == "Mathew" &&
              mathew.character.sheet().original->class_levels[paladin] == 5 &&
              mathew.experience == 25000 && mathew.character.sheet().hit_points == 49 &&
              curse_party.state().wealth[static_cast<std::size_t>(Coin::platinum)] == 300,
          "A Curse character joins as it was saved, its platinum into the purse");
    curse_party.award_experience(20000, "test:saved-paladin");
    curse_party.train_at_hall_level(mathew.id, TrainingHall::fighters, {});
    check(curse_party.member(mathew.id).character.sheet().original->class_levels[paladin] == 6,
          "and trains on from its saved levels");

    // A Curse character saved alone, its items in its .SWG.
    const SaveFolder curse_saves;
    curse_saves.write("MATHEW.GUY", file_bytes(curse_saved[0].record_file));
    curse_saves.write("MATHEW.SWG", readied_item(long_sword, 60));
    const auto alone = read_original_saved_characters(curse_saves.path(), curse_folder, curse_game);
    check(alone.size() == 1 && !alone[0].saved_game && alone[0].creature.equipment.size() == 1,
          "Curse's saved character is read with its items");
    CampaignParty armed(original::rules_module(curse_content), curse_rules);
    const auto knight = armed.member(add_original_saved_character(armed, alone[0]));
    check(knight.equipped.size() == 1, "and joins with its sword readied");

    // LoadChar reads Pool's status/hpCur at 268/283 and Curse's at 405/420.
    // Check both the direct import and the Pool-to-Curse conversion.
    struct Case
    {
        std::uint8_t status, current;
        int expected;
        bool dead;
        std::string_view description;
    };

    static constexpr Case cases[]{{0, 14, 14, false, {}},
                                  {0, 4, 4, false, {}},
                                  {0, 19, 14, false, {}},
                                  {4, 0, 0, false, {}},
                                  {5, 0, 0, false, "Dying"},
                                  {6, 0, 0, true, {}},
                                  {7, 0, 0, false, "Turned to stone."}};
    for (const auto &test : cases)
    {
        const SaveFolder saves;
        auto pool_bytes = pool_record("ROWAN", fighter, 2, 2001, 14);
        pool_bytes[268] = test.status;
        pool_bytes[283] = test.current;
        saves.write("ROWAN.CHA", pool_bytes);
        auto curse_bytes = curse_paladin_save("ALDEN", 5, 25000, 14);
        curse_bytes[405] = test.status;
        curse_bytes[420] = test.current;
        saves.write("ALDEN.GUY", curse_bytes);
        const auto pool_chars = read_original_saved_characters(saves.path(), pool_folder,
                                                               GoldBoxGame::pool_of_radiance);
        const auto curse_chars =
            read_original_saved_characters(saves.path(), curse_folder, curse_game);
        CampaignParty first(original::rules_module(pool_content), pool_rules);
        CampaignParty second(original::rules_module(curse_content), curse_rules);
        const auto &rowan = first.member(add_original_saved_character(first, pool_chars.at(0)));
        const auto matches = [&](const PartyMember &member)
        {
            const auto &v = member.vitals;
            return v.hit_points == test.expected && v.dead == test.dead &&
                   v.description == test.description;
        };
        const auto transferred = second.bring_across(rowan);
        const auto added = add_original_saved_character(second, curse_chars.at(0));
        check(matches(rowan) && matches(second.member(transferred)) &&
                  matches(second.member(added)),
              "Pool and Curse keep HP and status " + std::to_string(test.status));
        const auto saved = encode_campaign(second, nullptr, "wounds", curse_game);
        second.restore(
            decode_campaign(saved, *curse_rules, second.rule_module(), "wounds", nullptr).party);
        check(matches(second.member(transferred)) && matches(second.member(added)),
              "Saving and loading preserves both imported conditions");
        if (test.status == 5)
        {
            check(second.restore_hit_points(added, 1) == 1 &&
                      second.member(added).vitals.hit_points == 1 &&
                      second.member(added).vitals.description.empty(),
                  "Healing a dying import removes its condition");
        }
    }
}

// Secret of the Silver Blades makes its characters with 200,000 experience
// a single class, trained up at once, and reads THAC0, saving throws and
// experience from its own longer tables (docs/CAMPAIGN-GUIDE.md).
void secret_characters_start_trained()
{
    const auto creation = original::character_rules(original::default_aging,
                                                    GoldBoxGame::secret_of_the_silver_blades);
    RandomState random{31};
    const auto made = [&](std::string profession)
    {
        rules::CharacterDraft draft;
        draft.race = "human";
        draft.gender = "male";
        draft.character_class = std::move(profession);
        draft.alignment = "neutral_good";
        draft.name = "Tarn";
        creation->roll_in_place(draft, random);
        return creation->evaluate(draft, rules::NameRequirement::required);
    };
    const auto fighter = made("fighter");
    const auto &warrior = *fighter.original;
    check(warrior.experience == 200000 && warrior.class_levels[2] == 8 && warrior.gold == 0,
          "A fighter starts with 200,000 experience at level 8 and no gold");
    check(warrior.thac0 == 13, "A level 8 fighter's THAC0 is 13");
    check(warrior.saving_throws == std::array<int, 5>{10, 11, 12, 12, 13},
          "A level 8 fighter saves as Secret's table has it");
    const auto magic_user = made("magic_user");
    const auto &mage = *magic_user.original;
    check(mage.class_levels[5] == 9 && mage.thac0 == 19 &&
              mage.saving_throws == std::array<int, 5>{13, 11, 9, 13, 10},
          "A magic-user reaches level 9, with THAC0 19 and a level 9 magic-user's saves");
    const auto knows = [&mage](int number)
    {
        return std::ranges::find(mage.known_spells, number) != mage.known_spells.end();
    };
    // Training to level 9 teaches its four sets: Fireball at 6, Charm
    // Monsters at 7, Fire Shield at 8, Hold Monster at 9; and Shield from the
    // start. Its level 6 set's Cure Light Wounds is left out.
    check(knows(19) && knows(47) && knows(181) && knows(185) && knows(194) && !knows(3),
          "A magic-user learns Secret's creation spells");
    check(original::experience_for_level(original::ClassSlot::thief, 18,
                                         GoldBoxGame::secret_of_the_silver_blades) == 1760001 &&
              !original::experience_for_level(original::ClassSlot::fighter, 16,
                                              GoldBoxGame::secret_of_the_silver_blades),
          "Thieves rise to level 18, fighters to 15");

    // Secret's training takes no money (its TrainingMenu charges nothing).
    std::shared_ptr<const rules::CharacterRules> secret_creation = original::character_rules(
        original::default_aging, GoldBoxGame::secret_of_the_silver_blades);
    original::Content secret_content;
    secret_content.game = GoldBoxGame::secret_of_the_silver_blades;
    CampaignParty party(original::rules_module(secret_content), secret_creation);
    const auto id = party.add_pc(made_fighter(secret_creation));
    party.award_experience(50000, "test:secret");
    const auto hall = party.hall_training(id, TrainingHall::fighters);
    check(hall.denial == TrainingDenial::none, "A Secret hall trains a party with no gold");
    party.train_at_hall_level(id, TrainingHall::fighters, {});
    check(party.member(id).character.sheet().original->class_levels[2] == 9 &&
              gold_value(party.state().wealth) == 0,
          "and the training costs nothing");

    // Secret's fighters and paladins strike four times in two rounds above
    // level 12 (its RecalcClassStats).
    // Training keeps the experience short of the level after next, so each
    // level needs its own award.
    for (int level = 9; level < 13; ++level)
    {
        party.award_experience(500'000, "test:secret-veteran-" + std::to_string(level));
        party.train_at_hall_level(id, TrainingHall::fighters, {});
    }
    const auto &veteran = party.member(id).character.sheet();
    const auto numbers = *original::Combatant::decode(
        original::rules_module(secret_content)->character_profile(veteran, {}).data);
    check(veteran.original->class_levels[2] == 13 && numbers.attacks[0].rate_per_two_rounds == 4,
          "A level 13 fighter attacks four times in two rounds");
}

// Gateway to the Savage Frontier plays Curse's tables, but a new character
// starts with 3,000 experience and 35 platinum, and every class stops at its
// own level whatever the race (its levelCaps).
void gateway_characters_start_low_and_stop_at_caps()
{
    const auto gateway = GoldBoxGame::gateway_to_the_savage_frontier;
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, gateway);
    const auto made = [&](std::string profession)
    {
        rules::CharacterDraft draft;
        draft.race = "human";
        draft.gender = "male";
        draft.character_class = std::move(profession);
        draft.alignment = "neutral_good";
        draft.name = "Ivo";
        RandomState random{12};
        creation->roll_in_place(draft, random);
        return creation->evaluate(draft, rules::NameRequirement::required);
    };
    const auto fighter = made("fighter");
    check(fighter.original->experience == 3000 && fighter.original->class_levels[2] == 2 &&
              fighter.original->platinum == 35 && fighter.original->gold == 0,
          "A Gateway fighter starts at level 2 with 3,000 experience and 35 platinum");
    check(made("thief").original->class_levels[6] == 3, "A thief reaches level 3");
    check(std::ranges::find(made("magic_user").original->known_spells, 12) !=
              made("magic_user").original->known_spells.end(),
          "A magic-user knows Enlarge, as in Curse");
    original::Content content;
    content.game = gateway;
    CampaignParty party(original::rules_module(content), creation);
    const auto id = party.add_pc(made_fighter(creation));
    party.add_coins(Coin::gold, 20000);
    for (int round = 0; round < 12; ++round)
    {
        party.award_experience(400'000, "test:gateway-" + std::to_string(round));
        if (party.hall_training(id, TrainingHall::fighters).denial == TrainingDenial::none)
        {
            party.train_at_hall_level(id, TrainingHall::fighters, {});
        }
    }
    check(party.member(id).character.sheet().original->class_levels[2] == 8,
          "A Gateway fighter stops at level 8");

    // Curse and Gateway train one class a visit: the one whose next level
    // needs the most experience (here the thief's level 3, 2,501, before the
    // fighter's level 2, 2,001).
    const auto pair = [&]
    {
        rules::CharacterDraft draft;
        draft.race = "halfling";
        draft.gender = "male";
        draft.character_class = "fighter_thief";
        draft.alignment = "neutral_good";
        draft.name = "Pip";
        RandomState random{5};
        creation->roll_in_place(draft, random);
        return Character(*creation, draft, {});
    }();
    const auto both = party.add_pc(pair);
    party.award_experience(30000, "test:gateway-pair");
    const auto before = party.member(both).character.sheet().original->class_levels;
    party.train_at_hall_level(both, TrainingHall::every_class, {});
    const auto after = party.member(both).character.sheet().original->class_levels;
    check(after[6] == before[6] + 1 && after[2] == before[2],
          "A fighter/thief trains only one class on one visit");
}

// Pools of Darkness starts a single class at 1,500,001 experience, trained
// up at once, with 200 platinum, and reads its own tables to level 40
// (docs/CAMPAIGN-GUIDE.md, Pools of Darkness).
void darkness_characters_start_high()
{
    const auto darkness = GoldBoxGame::pools_of_darkness;
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, darkness);
    const auto made = [&](std::string profession)
    {
        rules::CharacterDraft draft;
        draft.race = "human";
        draft.gender = "male";
        draft.alignment = profession == "paladin" ? "lawful_good" : "neutral_good";
        draft.character_class = std::move(profession);
        draft.name = "Vala";
        RandomState random{23};
        creation->roll_in_place(draft, random);
        return creation->evaluate(draft, rules::NameRequirement::required);
    };
    const auto fighter = made("fighter");
    const auto &warrior = *fighter.original;
    check(warrior.experience == 1500001 && warrior.class_levels[2] == 14 &&
              warrior.platinum == 200 && warrior.gold == 0,
          "A fighter starts with 1,500,001 experience at level 14 and 200 platinum");
    check(warrior.thac0 == 8, "A level 14 fighter's THAC0 is 8, from Darkness's table");
    check(warrior.saving_throws == std::array<int, 5>{5, 6, 7, 5, 8},
          "and it saves as a level 14 fighter");
    const auto magic_user = made("magic_user");
    const auto &mage = *magic_user.original;
    check(mage.class_levels[5] == 14 && mage.thac0 == 16,
          "A magic-user reaches level 14, with THAC0 16");
    const auto knows = [&mage](int number)
    {
        return std::ranges::find(mage.known_spells, number) != mage.known_spells.end();
    };
    // Every spell of levels 1 to 3 (Fireball, 47), the fourth level's set
    // (Charm Monsters, its 81) and the fifth's (Cloudkill, its 91).
    check(knows(19) && knows(47) && knows(181) && knows(191),
          "A magic-user learns Darkness's creation spells: " +
              std::to_string(mage.known_spells.size()));
    check(made("thief").original->class_levels[6] == 16 &&
              made("paladin").original->class_levels[3] == 12,
          "A thief reaches level 16, a paladin 12");
    check(original::experience_for_level(original::ClassSlot::paladin, 12, darkness) == 1400000 &&
              original::experience_for_level(original::ClassSlot::fighter, 40, darkness) ==
                  8000001 &&
              !original::experience_for_level(original::ClassSlot::fighter, 41, darkness),
          "Levels rise to 40, a paladin's twelfth at 1,400,000");
    // Every class needs a Charisma of 6 at least; a paladin keeps its 17.
    using original::Profession;
    check(original::class_minimums(Profession::fighter, darkness)[rules::Ability::charisma] == 6 &&
              original::class_minimums(Profession::paladin, darkness)[rules::Ability::charisma] ==
                  17 &&
              original::class_minimums(Profession::fighter)[rules::Ability::charisma] == 0,
          "Darkness asks a Charisma of 6 of every class");
    // A paladin or a ranger of Strength 18 rolls Exceptional Strength, in
    // every game (docs/PROJECT-REFERENCE.md).
    original::RolledCharacter strong;
    strong.strength_percentile = 50;
    for (const auto game :
         {darkness, GoldBoxGame::curse_of_the_azure_bonds, GoldBoxGame::secret_of_the_silver_blades,
          GoldBoxGame::champions_of_krynn})
    {
        for (const auto profession : {Profession::paladin, Profession::ranger})
        {
            check(original::exceptional_strength(original::Race::human, original::Gender::male,
                                                 profession, strong, 18, game) == 50 &&
                      original::exceptional_strength(original::Race::human, original::Gender::male,
                                                     profession, strong, 17, game) == 0,
                  "A paladin or ranger rolls Exceptional Strength at 18");
        }
    }
    check(original::exceptional_strength(original::Race::human, original::Gender::male,
                                         Profession::cleric, strong, 18,
                                         GoldBoxGame::curse_of_the_azure_bonds) == 0,
          "A cleric rolls no Exceptional Strength");

    // Its training takes no money.
    original::Content content;
    content.game = darkness;
    CampaignParty party(original::rules_module(content), creation);
    const auto id = party.add_pc(made_fighter(creation));
    party.award_experience(300'000, "test:darkness");
    check(party.hall_training(id, TrainingHall::fighters).denial == TrainingDenial::none,
          "A Darkness hall trains a party with no gold");
}

// Pools of Darkness gives a new character up to six of its ITEM0 definitions
// by class family (its CreateStartingItems): each readied but the fourth, a
// fighter's arrows and the rest's darts 50 to the bundle, and the character
// counts what it carries, not the original's three.
void darkness_characters_start_equipped()
{
    const auto darkness = GoldBoxGame::pools_of_darkness;
    using original::StartingItem;
    original::ClassLevels levels{};
    level_in(levels, original::ClassSlot::fighter) = 14;
    check(original::starting_items(levels, darkness) ==
              std::vector<StartingItem>{{126, std::nullopt, true},
                                        {135, std::nullopt, true},
                                        {108, std::nullopt, true},
                                        {83, std::nullopt, false},
                                        {80, 50, true}},
          "A fighter's kit: ITEM0's 126, 135, 108, the bow 83 carried, 50 of the arrows 80");
    check(original::starting_items(levels, GoldBoxGame::secret_of_the_silver_blades).empty(),
          "Secret gives no equipment at creation");
    original::ClassLevels mage{};
    level_in(mage, original::ClassSlot::magic_user) = 14;
    check(original::starting_items(mage, darkness) ==
              std::vector<StartingItem>{{211, std::nullopt, true},
                                        {226, std::nullopt, true},
                                        {124, std::nullopt, true},
                                        {86, 50, false}},
          "The rest's kit: ITEM0's 211, 226, 124 and 50 of the darts 86, carried");
    original::ClassLevels cleric_thief{};
    level_in(cleric_thief, original::ClassSlot::cleric) = 9;
    level_in(cleric_thief, original::ClassSlot::thief) = 9;
    check(original::starting_items(cleric_thief, darkness).front().definition == 211,
          "A cleric/thief takes a thief's kit, the family named first");

    const auto folder = opengold::test::installed_game_folder(darkness);
    if (!std::filesystem::exists(folder / "ITEM0.DAX"))
    {
        std::cout << "Pools of Darkness's files are not here; its starting equipment is not "
                     "checked.\n";
        return;
    }
    const auto definitions = load_item_definitions(folder, darkness);
    // Its item types are numbered as Treasures' are, a long sword 18 (the
    // earlier games' halberd), so every item, plain or magic, takes its name
    // from its own words.
    const bool long_swords_named = std::ranges::all_of(
        definitions,
        [](const auto &entry)
        {
            const auto &item = entry.second;
            return item.stored.type != 18 || item.label().starts_with("Long Sword");
        });
    const bool plain_long_sword =
        std::ranges::any_of(definitions,
                            [](const auto &entry)
                            {
                                return entry.second.stored.type == 18 &&
                                       entry.second.stored.magic_bonus == 0 &&
                                       entry.second.label() == "Long Sword";
                            });
    check(long_swords_named && plain_long_sword,
          "ITEM0's long swords, a plain one among them, are named as Pools of Darkness names them");
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, darkness);
    CampaignParty party(original::rules_module(load_original_content(folder, darkness)), creation);
    const auto fighter = member_with(party, creation, "fighter", "Vala");
    const auto unarmed = party.profile(fighter);
    outfit_original_character(party, fighter, definitions);
    const auto &warrior = party.member(fighter);
    const auto &carried = warrior.character.inventory().items();
    check(carried.size() == 5 && carried.front().name == "Long Sword +3",
          "A fighter carries its five starting items");
    const auto arrows = por::item_of_original_key(carried.back().definition_id);
    check(arrows && original_item::is_ammunition(darkness, *arrows) &&
              original_item::has_ammunition_enchantment(darkness, *arrows) &&
              carried.back().quantity == 50,
          "The fighter carries 50 enchanted arrows");
    check(warrior.equipped.size() == 4 &&
              std::ranges::find(warrior.equipped, carried[3].id) == warrior.equipped.end() &&
              std::ranges::find(warrior.equipped, carried.back().id) != warrior.equipped.end(),
          "It readies all but the bow, including the enchanted arrows");
    check(party.profile(fighter).armor_class < unarmed.armor_class - 8,
          "Plate mail +3 and a shield +2 make its Armor Class far better");

    const auto cleric = member_with(party, creation, "cleric", "Ilsa");
    outfit_original_character(party, cleric, definitions);
    check(party.member(cleric).character.inventory().items().size() == 6 &&
              party.member(cleric).equipped.size() == 5,
          "A cleric carries six items and readies all but the staff sling");

    const auto magic_user = member_with(party, creation, "magic_user", "Mira");
    outfit_original_character(party, magic_user, definitions);
    const auto &mage_items = party.member(magic_user).character.inventory().items();
    check(mage_items.size() == 4 && mage_items.back().quantity == 50 &&
              party.member(magic_user).equipped.size() == 3,
          "A magic-user readies its bracers, ring and quarterstaff and carries 50 darts");
}

// Treasures gives a new character up to five of its ITEM0 definitions by
// class family (its CreateStartingItems, gdconsts startingItems), none of
// them readied, a fighter's fifth 50 to the bundle.
void treasures_characters_start_equipped()
{
    const auto treasures = GoldBoxGame::treasures_of_the_savage_frontier;
    using original::StartingItem;
    original::ClassLevels levels{};
    level_in(levels, original::ClassSlot::paladin) = 5;
    check(original::starting_items(levels, treasures) ==
              std::vector<StartingItem>{{66, std::nullopt, false},
                                        {40, std::nullopt, false},
                                        {78, std::nullopt, false},
                                        {5, std::nullopt, false},
                                        {1, 50, false}},
          "A paladin takes a fighter's kit: ITEM0's 66, 40, 78, 5 and 50 of 1, carried");
    original::ClassLevels mage{};
    level_in(mage, original::ClassSlot::magic_user) = 5;
    check(original::starting_items(mage, treasures) ==
              std::vector<StartingItem>{
                  {64, std::nullopt, false}, {11, std::nullopt, false}, {210, std::nullopt, false}},
          "The rest's kit: ITEM0's 64, 11 and 210");

    const auto folder = opengold::test::installed_game_folder(treasures);
    if (!std::filesystem::exists(folder / "ITEM0.DAX"))
    {
        std::cout << "Treasures' files are not here; its starting equipment is not checked.\n";
        return;
    }
    const auto definitions = load_item_definitions(folder, treasures);
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, treasures);
    CampaignParty party(original::rules_module(load_original_content(folder, treasures)), creation);
    const auto fighter = member_with(party, creation, "fighter", "Brok");
    outfit_original_character(party, fighter, definitions);
    const auto &warrior = party.member(fighter);
    const auto &carried = warrior.character.inventory().items();
    check(carried.size() == 4 && carried.front().name == "Long Sword +1" &&
              warrior.equipped.empty(),
          "A fighter carries four identified items, none readied: " + carried.front().name);
    const auto cleric = member_with(party, creation, "cleric", "Ilsa");
    outfit_original_character(party, cleric, definitions);
    check(party.member(cleric).character.inventory().items().size() == 4,
          "A cleric carries four items");
}

// Treasures of the Savage Frontier: a new character starts with 22,600
// experience (11,300 for each class of two, 7,533 of three), trained at once,
// and 200 platinum, on the tables of Pools of Darkness, its engine's.
void treasures_characters_start_with_their_experience()
{
    const auto treasures = GoldBoxGame::treasures_of_the_savage_frontier;
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, treasures);
    const auto made = [&](std::string race, std::string profession)
    {
        rules::CharacterDraft draft;
        draft.race = std::move(race);
        draft.gender = "male";
        draft.character_class = std::move(profession);
        draft.alignment = "neutral_good";
        draft.name = "Brok";
        RandomState random{31};
        creation->roll_in_place(draft, random);
        return creation->evaluate(draft, rules::NameRequirement::required);
    };
    const auto fighter = made("human", "fighter");
    check(original::game_of(fighter.identity) == treasures, "The sheet names Treasures' edition");
    check(fighter.original->experience == 22600 && fighter.original->class_levels[2] == 5 &&
              fighter.original->platinum == 200,
          "A Treasures fighter starts at level 5 with 22,600 experience and 200 platinum");
    check(made("human", "thief").original->class_levels[6] == 6, "A thief reaches level 6");
    const auto pair = made("halfling", "fighter_thief");
    check(pair.original->experience == 11300 && pair.original->class_levels[2] == 4 &&
              pair.original->class_levels[6] == 5,
          "A fighter/thief has 11,300 for each class: fighter 4, thief 5");

    // A fighter stops at level 11 (its trainingLimits), and each visit costs
    // 200 platinum (1,000 gold's worth).
    original::Content content;
    content.game = treasures;
    CampaignParty party(original::rules_module(content), creation);
    const auto id = party.add_pc(made_fighter(creation));
    party.add_coins(Coin::platinum, 20000);
    const auto platinum_before = party.state().wealth[4];
    party.award_experience(30'000, "test:treasures-first");
    party.train_at_hall_level(id, TrainingHall::fighters, {});
    check(party.state().wealth[4] == platinum_before - 200,
          "Training costs 200 platinum: " + std::to_string(party.state().wealth[4]));
    for (int round = 0; round < 20; ++round)
    {
        party.award_experience(400'000, "test:treasures-" + std::to_string(round));
        if (party.hall_training(id, TrainingHall::fighters).denial == TrainingDenial::none)
        {
            party.train_at_hall_level(id, TrainingHall::fighters, {});
        }
    }
    check(party.member(id).character.sheet().original->class_levels[2] == 11,
          "A Treasures fighter stops at level 11");

    // Every class that is ready trains at one visit, 200 platinum for each
    // (chargen.pas, TrainingMenu: trainingCost). Without the money for both
    // the hall trains neither.
    rules::CharacterDraft two_classes;
    two_classes.race = "half_elf";
    two_classes.gender = "male";
    two_classes.character_class = "fighter_thief";
    two_classes.alignment = "neutral_good";
    two_classes.name = "Pip";
    RandomState random{5};
    creation->roll_in_place(two_classes, random);
    CampaignParty small(original::rules_module(content), creation);
    const auto both = small.add_pc(Character(*creation, two_classes, {}));
    small.award_experience(40'000, "test:treasures-pair");
    const auto levels_before = small.member(both).character.sheet().original->class_levels;
    small.add_coins(Coin::platinum, 200);
    check(small.hall_training(both, TrainingHall::every_class).denial == TrainingDenial::gold,
          "200 platinum does not train a fighter/thief ready in both classes");
    small.add_coins(Coin::platinum, 200);
    check(small.hall_training(both, TrainingHall::every_class).fee == 2'000,
          "Two classes cost 400 platinum, 2,000 gold's worth");
    small.train_at_hall_level(both, TrainingHall::every_class, {});
    const auto levels_after = small.member(both).character.sheet().original->class_levels;
    check(levels_after[2] == levels_before[2] + 1 && levels_after[6] == levels_before[6] + 1 &&
              small.state().wealth[4] == 0,
          "A Treasures fighter/thief trains both classes at one visit");
}

// Treasures' magic-user chooses its spells of levels 1 to 3 at creation, a
// third more of each level than its slots (slots x 4 / 3), and knows Read
// Magic besides; the higher levels keep its engine's sets. The choice is a
// page of its own after the roll.
void treasures_magic_users_choose_their_spells()
{
    const auto treasures = GoldBoxGame::treasures_of_the_savage_frontier;
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, treasures);
    CharacterCreator creator(creation, 57);
    creator.select(rules::CreationField::race, "human");
    creator.select(rules::CreationField::character_class, "magic_user");
    creator.name("Ilsa");
    check(creator.training_options().empty(), "Nothing is offered before the roll");
    while (creator.step() != CreationStep::attributes)
    {
        creator.next();
    }
    creator.roll();
    const auto groups = creator.training_options();
    const auto preview = creator.sheet();
    const auto &numbers = *preview.original;
    check(!groups.empty() && groups.size() <= 3, "The roll offers the first levels' spells");
    for (const auto &group : groups)
    {
        const auto level = static_cast<std::size_t>(group.id.back() - '1');
        check(group.count == static_cast<unsigned>(numbers.magic_user_slots[level] * 4 / 3),
              group.id + " offers slots x 4 / 3 spells");
        check(std::ranges::none_of(group.options,
                                   [](const rules::CreationChoice &option)
                                   {
                                       return option.id == "magic_user:read_magic";
                                   }),
              "Read Magic is known, not chosen");
    }
    creator.next();
    check(creator.step() == CreationStep::training, "The spells' page follows the roll");
    opengold::test::rejects(
        [&]
        {
            creator.next();
        },
        "The page wants every choice");
    std::vector<int> chosen;
    for (const auto &group : groups)
    {
        for (std::size_t n = 0; n < group.count; ++n)
        {
            creator.training_choice({group.id, group.options[n].id, true});
            chosen.push_back(*original::spell_number(group.options[n].id));
        }
    }
    while (creator.step() != CreationStep::sheet)
    {
        creator.next();
    }
    const auto sheet = creator.create_character().sheet();
    const auto &known = sheet.original->known_spells;
    const auto knows = [&](int number)
    {
        return std::ranges::find(known, number) != known.end();
    };
    check(knows(*original::spell_number("magic_user:read_magic")), "Read Magic is known");
    check(std::ranges::all_of(chosen, knows), "Every chosen spell is known");
    const auto low_magic_user =
        std::ranges::count_if(known,
                              [](int number)
                              {
                                  const auto *spell = original::spell(number);
                                  return spell &&
                                         spell->caster_class == original::SpellClass::magic_user &&
                                         spell->level <= 3;
                              });
    check(low_magic_user == static_cast<long>(chosen.size()) + 1,
          "No other spell of levels 1 to 3: " + std::to_string(low_magic_user));
}

// Curse's paladin is protected from evil and lays on hands once a day for 2
// Hit Points a level; its ranger strikes giants harder (createPlayer,
// PaladinHeal, AffectRangerVsGiant in its reconstruction).
void curse_paladins_and_rangers()
{
    const auto module = original::rules_module();
    const auto creation =
        original::character_rules(original::default_aging, GoldBoxGame::curse_of_the_azure_bonds);
    RandomState random{23};
    const auto made = [&](std::string profession, std::string alignment)
    {
        rules::CharacterDraft draft;
        draft.race = "human";
        draft.gender = "male";
        draft.character_class = std::move(profession);
        draft.alignment = std::move(alignment);
        draft.name = "Valen";
        creation->roll_in_place(draft, random);
        return creation->evaluate(draft, rules::NameRequirement::required);
    };
    const auto paladin = made("paladin", "lawful_good");
    const auto ranger = made("ranger", "neutral_good");
    const auto has = [&](const rules::CharacterSheet &sheet, int code)
    {
        const auto numbers =
            *original::Combatant::decode(module->character_profile(sheet, {}).data);
        return std::ranges::any_of(numbers.effects,
                                   [code](const original::Effect &e)
                                   {
                                       return e.code == code;
                                   });
    };
    check(has(paladin, 8) && has(ranger, 334),
          "A paladin is protected from evil; a ranger strikes giants harder");
    rules::VitalState own{paladin.hit_points, false, {}, {}};
    rules::VitalState hurt{1, false, {}, {}};
    const int level = paladin.original->class_levels[3];
    module->use_camp_action(paladin, own, paladin, hurt, "paladin:lay_on_hands", random);
    check(hurt.hit_points == std::min(1 + 2 * level, paladin.hit_points),
          "Laying on hands heals 2 Hit Points a paladin level");
    check(std::ranges::none_of(module->camp_actions(paladin, own),
                               [](const rules::CampAction &a)
                               {
                                   return a.id == "paladin:lay_on_hands";
                               }),
          "Once a day");
}

// Secret's rangers start trained to level 8, so they memorize druid spells
// in the slots their level gives (classcal.pas,
// RecalcSpellLists).
void secret_rangers_memorize_their_spells()
{
    const auto module = original::rules_module();
    const auto creation = original::character_rules(original::default_aging,
                                                    GoldBoxGame::secret_of_the_silver_blades);
    RandomState random{29};
    rules::CharacterDraft draft;
    draft.race = "human";
    draft.gender = "female";
    draft.character_class = "ranger";
    draft.alignment = "neutral_good";
    draft.name = "Tamsin";
    creation->roll_in_place(draft, random);
    const auto ranger = creation->evaluate(draft, rules::NameRequirement::required);
    const auto &numbers = *ranger.original;
    check(numbers.class_levels[4] == 8 && numbers.druid_slots[0] > 0 &&
              numbers.magic_user_slots[0] == 0,
          "A Secret ranger starts at level 8, with a druid slot and no magic-user one yet");
    const auto options =
        module->spell_choice_options(ranger, rules::SpellChoiceContext::long_rest).preparation;
    const auto offered = [&options](std::string_view id)
    {
        return std::ranges::any_of(options,
                                   [id](const rules::CreationChoice &c)
                                   {
                                       return c.id == id;
                                   });
    };
    check(offered("druid:entangle") && !offered("magic_user:magic_missile"),
          "It may memorize the druid's spells");
}

// The original's temple: Cure Light Wounds heals 1d8 a wounded member, and
// Raise Dead brings the dead back with 1 Hit Point.
void the_temple_heals_and_raises()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto id = member_with(party, creation, "fighter", "Gareth");
    const auto &sheet = party.member(id).character.sheet();
    const auto module = original::rules_module();
    RandomState random{8};
    rules::VitalState wounded{1, false, {}, {}};
    check(module->temple_service_helps(sheet, wounded, rules::TempleService::cure_light_wounds) &&
              !module->temple_service_helps(sheet, wounded, rules::TempleService::raise_dead),
          "A wounded member can be cured, not raised");
    module->temple_service(wounded, sheet, rules::TempleService::cure_light_wounds, random);
    check(wounded.hit_points > 1 && wounded.hit_points <= std::min(9, sheet.hit_points),
          "Cure Light Wounds heals 1d8");
    rules::VitalState dead{0, true, {}, {}};
    module->temple_service(dead, sheet, rules::TempleService::raise_dead, random);
    check(!dead.dead && dead.hit_points == 1, "Raise Dead brings the dead back with 1 Hit Point");
    check(!module->temple_service_helps(sheet, dead, rules::TempleService::resurrection) &&
              !module->offers_temple_service(rules::TempleService::resurrection) &&
              module->offers_temple_service(rules::TempleService::raise_dead),
          "The original's temple has no Resurrection");
    rules::VitalState hurt{1, false, {}, {}};
    module->temple_service(hurt, sheet, rules::TempleService::heal, random);
    check(hurt.hit_points >= std::max(1, sheet.hit_points - 4),
          "Curse's Heal restores all but 1d4 Hit Points");
    // A member turned to stone stays a statue outside fights: no rest heals
    // it, no cure of wounds or camp spell helps it, and Stone to Flesh brings
    // it back okay at 1 Hit Point (temple.pas, StoneToFlesh).
    rules::VitalState statue{0, false, {}, std::string(original::stoned_description)};
    module->recover(statue, sheet);
    check(statue.hit_points == 0, "A statue heals nothing as the party rests");
    check(!module->temple_service_helps(sheet, statue, rules::TempleService::heal) &&
              !module->temple_service_helps(sheet, statue, rules::TempleService::raise_dead) &&
              module->temple_service_helps(sheet, statue, rules::TempleService::stone_to_flesh) &&
              module->camp_actions(sheet, statue).empty(),
          "Only Stone to Flesh helps a statue");
    check(!module->temple_service_helps(sheet, hurt, rules::TempleService::stone_to_flesh),
          "Stone to Flesh helps no one else");
    module->temple_service(statue, sheet, rules::TempleService::stone_to_flesh, random);
    check(statue.hit_points == 1 && statue.description.empty(),
          "Stone to Flesh brings a statue back with 1 Hit Point");
}

// A day's rest as the campaign gives it: the day's time passes, then the
// rest's own benefits.
void rest_a_day(const rules::RulesModule &module, rules::VitalState &state,
                const rules::CharacterSheet &sheet)
{
    module.pass_time(state, sheet, 0, 24 * 60);
    module.recover(state, sheet);
}

// A character of a game's original rules, by its class and alignment.
rules::CharacterSheet original_character(GoldBoxGame game, std::string profession,
                                         std::string alignment, std::uint64_t seed)
{
    const auto creation = original::character_rules(original::default_aging, game);
    RandomState random{seed};
    rules::CharacterDraft draft;
    draft.race = krynn_game(game) ? "krynn_human" : "human";
    if (krynn_game(game) && profession == "cleric")
    {
        draft.background = "paladine";
    }
    draft.gender = "male";
    draft.character_class = std::move(profession);
    draft.alignment = std::move(alignment);
    draft.name = "Aldo";
    creation->roll_in_place(draft, random);
    return creation->evaluate(draft, rules::NameRequirement::required);
}

// Curse camp.pas and UA camp.c charge a single four/six-hour base.
void high_level_preparation_finishes_on_the_dos_clock()
{
    using namespace std::chrono;
    for (const auto game :
         {GoldBoxGame::curse_of_the_azure_bonds, GoldBoxGame::unlimited_adventures})
    {
        std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, game);
        const original::Content content{{}, {}, game};
        const auto module = original::rules_module(content);
        auto source = original_character(game, "magic_user", "neutral_good", 27);
        source.original->class_levels[static_cast<unsigned>(original::ClassSlot::magic_user)] = 18;
        source.base[rules::Ability::intelligence] = source.scores[rules::Ability::intelligence] =
            18;
        source.original->known_spells.clear();
        for (const auto number : original::castable_spells(game))
        {
            if (original::spell(number, game)->caster_class == original::SpellClass::magic_user)
            {
                source.original->known_spells.push_back(number);
            }
        }
        const auto draft = creation->imported_draft(source, 4000000);
        check(draft.has_value(), "A veteran mage can prepare the timing fixture");
        for (const unsigned level : {2U, 3U, 5U, 9U})
        {
            if (level == 9 && game != GoldBoxGame::unlimited_adventures)
            {
                continue;
            }
            const auto finish = minutes{(level > 2 ? 360 : 240) + 15 * level};
            for (const auto waited : {finish - minutes{5}, finish})
            {
                CampaignParty party(original::rules_module(content), creation);
                const auto mage = party.add_pc(Character(*creation, *draft, {}));
                const auto start = party.state().time_minutes;
                check(party.rest(waited).has_value(), "The mage starts a timed rest");
                party.interrupt_rest_at(waited);
                auto saved = encode_campaign(party, nullptr, "prep-clock");
                party.restore(
                    decode_campaign(saved, *creation, *module, "prep-clock", nullptr).party);
                const auto offered = party.spell_choice_options(mage).preparation;
                const auto chosen = std::ranges::find_if(
                    offered,
                    [&](const rules::CreationChoice &option)
                    {
                        const auto n = original::spell_number(option.id, game);
                        return n && original::spell(*n, game)->level == static_cast<int>(level);
                    });
                check(chosen != offered.end(), "Mage has a level " + std::to_string(level) +
                                                   " spell to prepare in game " +
                                                   std::to_string(static_cast<int>(game)));
                const auto id = chosen->id;
                party.choose_spells(mage, {{}, std::vector<std::string>{id}});
                const auto prepared = party.memorized_spells(mage);
                check(party.state().time_minutes == start + waited.count() &&
                          (waited == finish ? prepared == std::vector<std::string>{id}
                                            : prepared.empty()),
                      "Only the chosen spell becomes usable on its exact DOS completion minute");
            }
        }
        if (game == GoldBoxGame::unlimited_adventures)
        {
            using original::ClassSlot;
            check(original::spell_slots(ClassSlot::magic_user, 17, 10, 18, game)[8] == 0 &&
                      original::spell_slots(ClassSlot::magic_user, 18, 10, 17, game)[8] == 0 &&
                      original::spell_slots(ClassSlot::magic_user, 18, 10, 18, game)[8] == 1 &&
                      original::spell_slots(ClassSlot::cleric, 16, 18, 10, game)[6] == 1,
                  "UA chartab.c high-level slots retain their class level and ability gates");
        }
        const std::array<unsigned, 2> scribe_and_memorize{1, 5};
        check(module->preparation_finishes(scribe_and_memorize) ==
                  std::vector<minutes>{minutes{375}, minutes{450}},
              "One scribed and one memorized spell share the six-hour base");
    }
}

void spiritual_hammer_is_prepared_in_each_original_camp()
{
    for (const auto game : gold_box_games)
    {
        if (is_buck_rogers(game))
        {
            continue;
        }
        std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, game);
        const auto making = original::hammer_making(game);
        std::vector<por::ItemTemplate> types(256);
        auto &type = types[making.type];
        type.class_restrictions = 255;
        type.worn_location = 0;
        type.hands = 1;
        const original::Content content{{}, types, game};
        CampaignParty party(original::rules_module(content), creation);
        auto source = original_character(game, "cleric", "lawful_good", 131);
        source.original->class_levels[0] = 8;
        const auto cleric =
            party.add_pc(Character(*creation, *creation->imported_draft(source, 100000), {}));
        source.name = "Companion";
        const auto ally =
            party.add_pc(Character(*creation, *creation->imported_draft(source, 100000), {}));
        const std::string spell = "cleric:spiritual_hammer";
        check(party.rest(), "Clerics can prepare Spiritual Hammer");
        party.choose_spells(
            cleric, {{}, std::vector<std::string>{spell, spell + "#2", "cleric:dispel_magic"}});
        party.keep_rest_spells(ally);
        const auto prepared = party.camp_actions(cleric);
        check(std::ranges::count(prepared, "cast:" + spell, &rules::CampAction::id) == 1,
              "Each camp offers a single Spiritual Hammer action");
        party.use_camp_action(cleric, ally, "cast:" + spell);
        const auto &inventory = party.member(cleric).character.inventory().items();
        check(inventory.size() == 1 && party.member(ally).character.inventory().items().empty(),
              "The selected ally never receives the caster's hammer");
        const auto first_item = inventory.front().id;
        const auto key = inventory.front().definition_id;
        const auto record = por::item_of_original_key(key);
        check(record && original::is_spiritual_hammer(*record, game) &&
                  (game != GoldBoxGame::unlimited_adventures ||
                   (record->type == 6 && record->effect_codes[2] == 0x89)) &&
                  party.member(cleric).equipped.empty() == (game == GoldBoxGame::pool_of_radiance),
              "The title grants and readies its own native hammer");
        const auto remaining = party.memorized_spells(cleric);
        check(remaining.size() == 2, "One of two prepared hammers was spent");
        party.use_camp_action(cleric, cleric, "cast:" + spell);
        check(party.member(cleric).character.inventory().items().size() == 1,
              "A second cast leaves one hammer");
        const auto item = party.member(cleric).character.inventory().items().front().id;
        check((item != first_item) == (game == GoldBoxGame::treasures_of_the_savage_frontier),
              "Treasures replaces the original item on recast");
        const auto both = party.checkpoint();
        const auto &caster = party.member(cleric);
        check(party.rule_module().item_lasts(caster.vitals, caster.character.sheet(), key) &&
                  !party.participants().empty(),
              "The camp hammer is available for battle");
        bool dispelled = false;
        for (unsigned seed = 1; seed <= 64 && !dispelled; ++seed)
        {
            auto state = both;
            state.random_state.value = seed;
            party.restore(std::move(state));
            party.use_camp_action(cleric, cleric, "cast:cleric:dispel_magic");
            dispelled = !party.member(cleric).character.inventory().find(item);
        }
        check(dispelled && party.member(cleric).equipped.empty(),
              "Dispel removes the temporary item and its equipped entry immediately");
        party.restore(both);
        const auto effects = original::carried_state(party.member(cleric).vitals.resources, game);
        const auto hammer = std::ranges::find(effects.conditions, 23, &original::Effect::code);
        check(hammer != effects.conditions.end() && hammer->minutes > 0,
              "The persisted camp effect has a positive native duration");
        party.advance_time(std::chrono::minutes{hammer->minutes - 1});
        check(party.member(cleric).character.inventory().find(item).has_value(),
              "The hammer remains through its last minute");
        party.advance_time(std::chrono::minutes{1});
        check(!party.member(cleric).character.inventory().find(item) &&
                  party.member(cleric).equipped.empty(),
              "The hammer expires with its effect");
    }
}

// The permanent stats and rolled hit dice in each native sequel's LoadChar.
void realms_sequels_keep_permanent_scores_and_rolled_hit_points()
{
    using enum GoldBoxGame;
    using rules::Ability;
    for (const auto &[earlier, sequel] :
         {std::pair{pool_of_radiance, curse_of_the_azure_bonds},
          std::pair{curse_of_the_azure_bonds, secret_of_the_silver_blades},
          std::pair{secret_of_the_silver_blades, pools_of_darkness},
          std::pair{gateway_to_the_savage_frontier, treasures_of_the_savage_frontier}})
    {
        auto source = original_character(earlier, "fighter", "neutral_good", 317);
        source.original->class_levels = {};
        source.original->class_levels[2] = source.level = 5;
        source.original->race = static_cast<int>(original::Race::dwarf);
        source.original->rolled_hit_points = 30;
        source.hit_points = 40;
        std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, sequel);
        original::Content content;
        content.game = sequel;
        const auto module = original::rules_module(content);
        const auto reloaded = [&]()
        {
            const auto draft = creation->imported_draft(source, 20000);
            CampaignParty party(original::rules_module(content), creation);
            const auto id = party.add_pc(Character(*creation, draft.value(), {}));
            const auto bytes = encode_campaign(party, nullptr, "transfer", sequel);
            const auto bank = decode_campaign(bytes, *creation, *module, "transfer", nullptr);
            return std::ranges::find(bank.party.roster, id, &PartyMember::id)->character.sheet();
        };

        source.base[Ability::constitution] = source.scores[Ability::constitution] = 16;
        auto fighter = reloaded();
        check(
            fighter.original->rolled_hit_points == 30 && fighter.hit_points == 40,
            "Every Realms sequel copies the level-five fighter's rolled HP apart from maximum HP");
        if (sequel == curse_of_the_azure_bonds || sequel == secret_of_the_silver_blades)
        {
            RandomState random{330};
            rules::VitalState dead{0, true, {}, {}};
            module->temple_service(dead, fighter, rules::TempleService::raise_dead, random);
            const auto changes = module->revival_changes(fighter, rules::Revival::temple);
            check(module->advance_character(fighter, dead, changes.at(0)) && !dead.dead &&
                      fighter.scores[Ability::constitution] == 15 && fighter.hit_points == 38,
                  "The destination temple bases Raise Dead on the fighter's actual rolled HP");
        }

        source.base[Ability::constitution] = source.scores[Ability::constitution] = 12;
        rules::VitalState alive{1, false, {}, {}};
        const auto change = module->revival_changes(source, rules::Revival::spell);
        check(module->advance_character(source, alive, change.at(0)) &&
                  source.base[Ability::constitution] == 11,
              "Raising the source dwarf reduced Constitution below the creation minimum");
        if (earlier != pool_of_radiance)
        {
            source.scores[Ability::constitution] = 13;
        } // A temporary bonus does not change the base.
        source.base[Ability::strength] = source.scores[Ability::strength] = 19;
        const auto imported = reloaded();
        const bool pool = earlier == pool_of_radiance;
        check(
            imported.base[Ability::constitution] == (pool ? 12 : 11) &&
                imported.scores[Ability::constitution] == imported.base[Ability::constitution] &&
                imported.base[Ability::strength] ==
                    (pool || sequel == secret_of_the_silver_blades ? 18 : 19) &&
                source.base[Ability::strength] == 19 && source.base[Ability::constitution] == 11,
            "Secret caps only Strength, Pools and Treasures retain the bases, and Pool uses Curse's checks");
    }
}

void secret_filters_the_curse_spellbook()
{
    using enum GoldBoxGame;
    auto source = original_character(curse_of_the_azure_bonds, "magic_user", "neutral_good", 419);
    source.original->class_levels[5] = source.level = 8;
    source.original->known_spells = {47, 189, 200};
    source.prepared_spells = {"magic_user:bestow_curse"};
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, secret_of_the_silver_blades);
    const auto draft = creation->imported_draft(source, 95000);
    original::Content content;
    content.game = secret_of_the_silver_blades;
    const auto module = original::rules_module(content);
    CampaignParty party(original::rules_module(content), creation);
    const auto id = party.add_pc(Character(*creation, draft.value(), {}));
    const auto bytes = encode_campaign(party, nullptr, "spellbook", secret_of_the_silver_blades);
    const auto restored = decode_campaign(bytes, *creation, *module, "spellbook", nullptr);
    const auto &sheet = restored.party.roster.at(0).character.sheet();
    check(
        sheet.original->known_spells == std::vector<int>{47, 189} &&
            sheet.prepared_spells.empty() &&
            source.original->known_spells == std::vector<int>{47, 189, 200},
        "Secret keeps Fireball and Remove Curse, dropping only the mage's Bestow Curse from the source book");
    party.award_experience(1000000, "spellbook-test");
    party.add_coins(Coin::platinum, 1000);
    party.train_at_hall_level(id, TrainingHall::magic_users, {"magic_user:bestow_curse"});
    const auto &book = party.member(id).character.sheet().original->known_spells;
    check(std::ranges::find(book, 200) != book.end(),
          "The mage can learn Bestow Curse anew in Secret");
    source = original_character(curse_of_the_azure_bonds, "cleric", "lawful_good", 419);
    source.original->class_levels[0] = source.level = 9;
    source.original->known_spells = {44};
    const Character priest(*creation, creation->imported_draft(source, 250000).value(), {});
    const auto &prayers = priest.sheet().original->known_spells;
    check(std::ranges::find(prayers, 44) != prayers.end(),
          "The cleric still has the separate Bestow Curse prayer");
}

// A member's state as a fight left it, with these effects.
rules::VitalState left_with(const rules::CharacterSheet &sheet,
                            std::vector<original::Effect> effects, bool dead = false)
{
    original::Combatant numbers;
    numbers.effects = std::move(effects);
    return {dead ? 0 : sheet.hit_points, dead, numbers.encode(), {}};
}

bool carries(const rules::CharacterSheet &sheet, const rules::VitalState &state, int code)
{
    const auto carried =
        original::carried_state(state.resources, original::game_of(sheet.identity));
    return std::ranges::any_of(carried.conditions,
                               [code](const original::Effect &e)
                               {
                                   return e.code == code;
                               });
}

// The conditions that outlast a fight (effhndlr.pas; temple.pas): blindness,
// disease, poison and a curse stay through a day's rest, a disease taking
// hold as its time comes, while a fight's other effects end; the temple and
// the camp's spells cure them.
void conditions_outlast_fights()
{
    const auto module = original::rules_module();
    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    const auto sheet = original_character(curse, "cleric", "lawful_good", 31);
    RandomState random{37};
    auto blinded = left_with(sheet, {{33, 0, 4, false}, {1, 6, 4, false}, {34, 30, 4, false}});
    rest_a_day(*module, blinded, sheet);
    check(carries(sheet, blinded, 33) && !carries(sheet, blinded, 1) &&
              !carries(sheet, blinded, 34) && carries(sheet, blinded, 43) &&
              carries(sheet, blinded, 44),
          "Blindness lasts the night, Bless ends, and the disease takes hold");
    for (const auto service :
         {rules::TempleService::cure_blindness, rules::TempleService::cure_disease})
    {
        check(module->temple_service_helps(sheet, blinded, service),
              "The temple can cure what the member has");
        module->temple_service(blinded, sheet, service, random);
    }
    check(blinded.resources.empty() &&
              !module->temple_service_helps(sheet, blinded, rules::TempleService::cure_blindness),
          "Cured, it carries nothing");

    auto cursed = left_with(sheet, {{36, 0, 4, false}});
    check(module->temple_service_helps(sheet, cursed, rules::TempleService::remove_curse),
          "Remove Curse lifts a curse");
    module->temple_service(cursed, sheet, rules::TempleService::remove_curse, random);
    check(!carries(sheet, cursed, 36), "The curse is lifted");

    // Curse's temple neutralizes the poison of the living only; the poison
    // a member died of goes with its raising, which costs as ever.
    auto poisoned_dead = left_with(sheet, {{55, 0, 0, false}}, true);
    check(!module->temple_service_helps(sheet, poisoned_dead,
                                        rules::TempleService::neutralize_poison),
          "Curse's temple does not stand up the poisoned dead");
    module->temple_service(poisoned_dead, sheet, rules::TempleService::raise_dead, random);
    check(!poisoned_dead.dead && !carries(sheet, poisoned_dead, 55) &&
              module->revival_changes(sheet, rules::Revival::temple).size() == 1,
          "Raise Dead takes the poison away");

    // Camp: Cure Blindness and Neutralize Poison (Curse's camp spells), the
    // second standing the poisoned dead up at no cost.
    auto priest = sheet;
    priest.prepared_spells = {"cleric:cure_blindness", "cleric:neutralize_poison"};
    rules::VitalState own{priest.hit_points, false, {}, {}};
    auto blind = left_with(sheet, {{33, 0, 4, false}});
    module->use_camp_action(priest, own, sheet, blind, "cast:cleric:cure_blindness", random);
    check(!carries(sheet, blind, 33), "Cure Blindness in camp");
    auto dead = left_with(sheet, {{55, 0, 0, false}}, true);
    module->use_camp_action(priest, own, sheet, dead, "cast:cleric:neutralize_poison", random);
    auto raised = sheet;
    const auto cost = module->revival_changes(raised, rules::Revival::spell);
    check(!dead.dead && dead.hit_points >= 1 && cost.size() == 1 &&
              module->advance_character(raised, dead, cost.front()) &&
              raised.scores[rules::Ability::constitution] ==
                  sheet.scores[rules::Ability::constitution],
          "Neutralize Poison stands the poisoned dead up, at no cost");
}

// Secret's and Gateway's temples stand up one poison killed (their
// NeutralizePoison), and Gateway's Raise Dead raises one at no cost.
void later_temples_stand_up_the_poisoned()
{
    const auto module = original::rules_module();
    RandomState random{41};
    for (const auto game :
         {GoldBoxGame::secret_of_the_silver_blades, GoldBoxGame::gateway_to_the_savage_frontier})
    {
        const auto sheet = original_character(game, "fighter", "neutral_good", 43);
        auto dead = left_with(sheet, {{55, 0, 0, false}}, true);
        check(module->temple_service_helps(sheet, dead, rules::TempleService::neutralize_poison),
              "The temple can stand up the poisoned dead");
        module->temple_service(dead, sheet, rules::TempleService::neutralize_poison, random);
        auto raised = sheet;
        const auto cost = module->revival_changes(raised, rules::Revival::temple);
        check(!dead.dead && module->advance_character(raised, dead, cost.front()) &&
                  raised.scores[rules::Ability::constitution] ==
                      sheet.scores[rules::Ability::constitution] &&
                  raised.hit_points == sheet.hit_points,
              "Neutralize Poison stands it up, at no cost");
    }
    const auto gateway = GoldBoxGame::gateway_to_the_savage_frontier;
    const auto sheet = original_character(gateway, "fighter", "neutral_good", 47);
    auto dead = left_with(sheet, {{55, 0, 0, false}}, true);
    module->temple_service(dead, sheet, rules::TempleService::raise_dead, random);
    auto raised = sheet;
    const auto cost = module->revival_changes(raised, rules::Revival::temple);
    check(module->advance_character(raised, dead, cost.front()) &&
              raised.scores[rules::Ability::constitution] ==
                  sheet.scores[rules::Ability::constitution],
          "Gateway raises one poison killed at no cost");
}

// A paladin cures disease once a week, and once more for each five levels
// past the first (Curse's PaladinCureDisease and its week-long effect 141).
void a_paladin_cures_disease()
{
    const auto module = original::rules_module();
    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    const auto paladin = original_character(curse, "paladin", "lawful_good", 53);
    const auto offers_cure = [&](const rules::VitalState &state)
    {
        return std::ranges::any_of(module->camp_actions(paladin, state),
                                   [](const rules::CampAction &a)
                                   {
                                       return a.id == "paladin:cure_disease";
                                   });
    };
    RandomState random{59};
    rules::VitalState own{paladin.hit_points, false, {}, {}};
    check(paladin.original->class_levels[3] <= 5 && offers_cure(own), "A paladin may cure disease");
    auto sick = left_with(paladin, {{43, 0, 1, false}, {44, 0, 1, false}});
    module->use_camp_action(paladin, own, paladin, sick, "paladin:cure_disease", random);
    check(!carries(paladin, sick, 43) && !carries(paladin, sick, 44) && !offers_cure(own),
          "It cures, once this week");
    for (int day = 0; day < 6; ++day)
    {
        rest_a_day(*module, own, paladin);
    }
    check(!offers_cure(own), "Not again within the week");
    rest_a_day(*module, own, paladin);
    check(offers_cure(own), "Again the next week");
}

// A fight starts with the conditions its members carry (the original's
// effects stay on a character between fights).
void a_fight_starts_with_lasting_conditions()
{
    const auto module = original::rules_module();
    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    const auto sheet = original_character(curse, "fighter", "lawful_good", 61);
    auto state = left_with(sheet, {{33, 0, 4, false}});
    rest_a_day(*module, state, sheet);
    rules::Encounter encounter;
    encounter.battlefield = {8, 8, std::vector<rules::Terrain>(64, rules::Terrain::open)};
    rules::Participant member;
    member.id = 1;
    member.name = "Aldo";
    member.definition = "member";
    member.side = rules::Side::party;
    member.cell = {1, 1};
    member.character_profile = module->character_profile(sheet, {}).data;
    member.state = state;
    original::Combatant kobold;
    kobold.hit_points = kobold.max_hit_points = 5;
    rules::Participant foe;
    foe.id = 2;
    foe.name = "Kobold";
    foe.definition = "monster";
    foe.side = rules::Side::opposition;
    foe.cell = {6, 6};
    foe.character_profile = kobold.encode();
    encounter.participants = {member, foe};
    const auto session = original::rules_module({{}, {}, curse})->create(std::move(encounter), 67);
    const auto snapshot = session->snapshot();
    const auto &aldo =
        *std::ranges::find(snapshot.combatants, std::string("Aldo"), &rules::CombatantView::name);
    check(original::carried_state(aldo.persistent.resources, curse).conditions.size() == 1,
          "The fighter starts its fight still blind");
}

// The first combatant of the party a fight starts from this state.
original::Combatant fought_from(const rules::RulesModule &module,
                                const rules::CharacterSheet &sheet, const rules::VitalState &state,
                                GoldBoxGame game)
{
    rules::Encounter encounter;
    encounter.battlefield = {8, 8, std::vector<rules::Terrain>(64, rules::Terrain::open)};
    rules::Participant member;
    member.id = 1;
    member.name = "Aldo";
    member.definition = "member";
    member.side = rules::Side::party;
    member.cell = {1, 1};
    member.character_profile = module.character_profile(sheet, {}).data;
    member.state = state;
    original::Combatant kobold;
    rules::Participant foe;
    foe.id = 2;
    foe.name = "Kobold";
    foe.definition = "monster";
    foe.side = rules::Side::opposition;
    foe.cell = {6, 6};
    foe.character_profile = kobold.encode();
    encounter.participants = {member, foe};
    const auto session = original::rules_module({{}, {}, game})->create(std::move(encounter), 71);
    const auto snapshot = session->snapshot();
    const auto &aldo =
        *std::ranges::find(snapshot.combatants, std::string("Aldo"), &rules::CombatantView::name);
    return *original::Combatant::decode(aldo.persistent.resources);
}

// What Enlarge cast in camp by a magic-user of `level` leaves on a member of
// this Strength, who has `before` on it already.
std::vector<original::Effect> enlarged_in_camp(GoldBoxGame game, int level, int own_strength,
                                               std::vector<original::Effect> before)
{
    const auto module = original::rules_module({{}, {}, game});
    auto mage = original_character(game, "magic_user", "neutral_good", 73);
    mage.original->class_levels[5] = level;
    mage.prepared_spells = {"magic_user:enlarge"};
    auto fighter = original_character(game, "fighter", "neutral_good", 79);
    fighter.scores[rules::Ability::strength] = own_strength;
    fighter.original->exceptional_strength = 0;
    RandomState random{83};
    rules::VitalState own{mage.hit_points, false, {}, {}};
    auto state = left_with(fighter, std::move(before));
    module->use_camp_action(mage, own, fighter, state, "cast:magic_user:enlarge", random);
    auto left = original::carried_state(state.resources, game).conditions;
    std::erase_if(left,
                  [](const original::Effect &effect)
                  {
                      return effect.code != 12;
                  });
    return left;
}

// Enlarge in camp follows each game's own spell (magic.pas, SpellEnlarge):
// after Pool of Radiance it lays nothing on one it would not strengthen; a
// second casting joins the first, whose greater Strength still counts;
// Secret's only lengthens the first.
void camp_enlarge_keeps_the_stronger()
{
    const auto pool = GoldBoxGame::pool_of_radiance;
    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    const auto secret = GoldBoxGame::secret_of_the_silver_blades;
    check(enlarged_in_camp(curse, 1, 18, {}).empty(),
          "Curse's Enlarge does nothing for one as strong already");
    check(enlarged_in_camp(pool, 1, 18, {}).size() == 1,
          "Pool's Enlarge lies on one as strong already");
    const original::Effect strong{12, 5, original::strength_code(18, 100), false};
    const auto twice = enlarged_in_camp(curse, 1, 12, {strong});
    check(twice.size() == 2 && twice.front().strength == strong.strength,
          "A weaker Enlarge leaves the stronger one");
    const auto longer = enlarged_in_camp(secret, 1, 12, {strong});
    check(longer.size() == 1 && longer.front().strength == strong.strength &&
              longer.front().minutes == 10,
          "Secret's second Enlarge only lengthens the first");
    const original::Effect globe{263, 5, 7, false};
    check(enlarged_in_camp(GoldBoxGame::pools_of_darkness, 5, 12, {globe}).empty(),
          "Pools of Darkness's Enlarge stops at a globe");
    check(enlarged_in_camp(curse, 5, 12, {globe}).size() == 1, "Curse's Enlarge passes a globe");
}

// Casting ends the caster's invisibility, in camp too (magic.pas, CastSpell),
// before the spell takes hold: Invisibility cast on oneself still hides, and
// the target of a spell stays hidden.
void casting_in_camp_ends_invisibility()
{
    constexpr int invisible = 25;
    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    const auto module = original::rules_module({{}, {}, curse});
    auto mage = original_character(curse, "magic_user", "neutral_good", 73);
    mage.original->class_levels[5] = 5;
    const auto fighter = original_character(curse, "fighter", "neutral_good", 79);
    RandomState random{83};
    // Hidden, with the spells of the sheet still in memory.
    const auto hidden = [](const rules::CharacterSheet &sheet)
    {
        const std::array effects{original::Effect{invisible, 0, 5, false}};
        return rules::VitalState{sheet.hit_points, false, original::rested_state(effects), {}};
    };
    const auto after = [&](const std::string &spell, bool on_self)
    {
        mage.prepared_spells = {spell};
        auto own = hidden(mage);
        auto other = hidden(fighter);
        module->use_camp_action(mage, own, on_self ? mage : fighter, on_self ? own : other,
                                "cast:" + spell, random);
        check(carries(fighter, other, invisible), "The target of " + spell + " stays invisible");
        return carries(mage, own, invisible);
    };
    check(!after("magic_user:enlarge", false), "Casting on another shows the caster");
    check(!after("magic_user:enlarge", true), "Casting on itself shows the caster");
    check(after("magic_user:invisibility", true), "Invisibility on itself hides it again");

    // A spell on the whole party ends it as well.
    auto priest = original_character(curse, "cleric", "neutral_good", 91);
    priest.prepared_spells = {"cleric:bless"};
    auto own = hidden(priest);
    std::vector<rules::CampTarget> party{{priest, own}};
    module->use_party_camp_action(priest, own, party, "cast:cleric:bless", random);
    check(!carries(priest, own, invisible) && carries(priest, own, 1),
          "Bless shows its caster, who is blessed");
}

// The Strength spells cast in camp last into the next fight (magic.pas);
// a disease that has taken hold wastes Strength and Hit Points through a
// day's rest and leaves its member helpless (effhndlr.pas, 43 and 44), until
// its cure gives the Strength back; Slow Poison stands one poison killed up
// for a while, and the poison kills again when it runs out.
void camp_spells_last_and_diseases_waste()
{
    const auto module = original::rules_module();
    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    auto mage = original_character(curse, "magic_user", "neutral_good", 73);
    mage.prepared_spells = {"magic_user:enlarge"};
    const auto fighter = original_character(curse, "fighter", "neutral_good", 79);
    RandomState random{83};
    rules::VitalState own{mage.hit_points, false, {}, {}};
    rules::VitalState fresh{fighter.hit_points, false, {}, {}};
    module->use_camp_action(mage, own, fighter, fresh, "cast:magic_user:enlarge", random);
    const auto enlarged = fought_from(*module, fighter, fresh, curse);
    const auto own_strength = fighter.scores[rules::Ability::strength];
    const auto [base, exceptional] =
        original::enlarged_strength(mage.original->class_levels[5], curse);
    const bool gains = original::stronger_than(base, exceptional, own_strength,
                                               fighter.original->exceptional_strength);
    check(carries(fighter, fresh, 12) == gains &&
              (gains ? enlarged.strength == base && enlarged.exceptional_strength == exceptional
                     : enlarged.strength == own_strength),
          "Enlarge cast in camp makes the next fight's Strength");
    camp_enlarge_keeps_the_stronger();
    casting_in_camp_ends_invisibility();

    auto sick = left_with(fighter, {{43, 0, 1, false}, {44, 0, 1, false}});
    rest_a_day(*module, sick, fighter);
    check(sick.hit_points == 1 && carries(fighter, sick, 31) &&
              carries(fighter, sick, original::strength_wasted),
          "A day's disease wastes Hit Points and Strength and leaves one helpless");
    const auto weak = fought_from(*module, fighter, sick, curse);
    check(weak.strength == std::max(3, own_strength - 24), "The next fight starts weak");
    module->temple_service(sick, fighter, rules::TempleService::cure_disease, random);
    check(sick.resources.empty() &&
              fought_from(*module, fighter, sick, curse).strength == own_strength,
          "Cured, the Strength comes back");

    for (const auto game : {curse, GoldBoxGame::secret_of_the_silver_blades,
                            GoldBoxGame::champions_of_krynn, GoldBoxGame::unlimited_adventures})
    {
        auto priest = original_character(game, "cleric", "lawful_good", 89);
        const auto patient = original_character(game, "fighter", "lawful_good", 79);
        priest.prepared_spells = {"cleric:slow_poison"};
        rules::VitalState priest_state{priest.hit_points, false, {}, {}};
        auto dead = left_with(patient, {{55, 0, 0, false}}, true);
        module->use_camp_action(priest, priest_state, patient, dead, "cast:cleric:slow_poison",
                                random);
        check(!dead.dead && dead.hit_points >= 1,
              "Camp Slow Poison revives the chosen poisoned patient");
        rest_a_day(*module, dead, patient);
        check(dead.dead, "The poison kills again when the camp spell runs out");
    }
}

// Spells cast in camp for their effects carry into the next fight
// (camp.pas, NoncombatCastMenu): Bless on the whole party, Protection from
// Evil on one member; Blink only where the game's table lets it be cast out
// of a fight (Gateway's).
void camp_effects_carry_into_fights()
{
    const auto module = original::rules_module();
    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    auto priest = original_character(curse, "cleric", "lawful_good", 101);
    priest.prepared_spells = {"cleric:bless", "cleric:protection_from_evil"};
    const auto fighter = original_character(curse, "fighter", "lawful_good", 103);
    RandomState random{107};
    rules::VitalState own{priest.hit_points, false, {}, {}};
    rules::VitalState guard{fighter.hit_points, false, {}, {}};
    const auto actions = module->camp_actions(priest, own);
    const auto bless =
        std::ranges::find(actions, std::string("cast:cleric:bless"), &rules::CampAction::id);
    check(bless != actions.end() && bless->whole_party, "Bless is cast on the party in camp");
    std::vector<rules::CampTarget> party{{priest, own}, {fighter, guard}};
    module->use_party_camp_action(priest, own, party, "cast:cleric:bless", random);
    module->use_camp_action(priest, own, fighter, guard, "cast:cleric:protection_from_evil",
                            random);
    const auto blessed = fought_from(*module, fighter, guard, curse);
    const auto has = [&blessed](int code)
    {
        return std::ranges::any_of(blessed.effects,
                                   [code](const original::Effect &e)
                                   {
                                       return e.code == code;
                                   });
    };
    check(has(1) && has(8) && carries(priest, own, 1),
          "Bless and Protection from Evil cast in camp start the next fight");

    auto mage = original_character(curse, "magic_user", "neutral_good", 109);
    mage.prepared_spells = {"magic_user:blink"};
    rules::VitalState mage_state{mage.hit_points, false, {}, {}};
    const auto offers_blink = [&](const rules::CharacterSheet &sheet)
    {
        return std::ranges::any_of(module->camp_actions(sheet, mage_state),
                                   [](const rules::CampAction &a)
                                   {
                                       return a.id == "cast:magic_user:blink";
                                   });
    };
    auto gateway_mage = original_character(GoldBoxGame::gateway_to_the_savage_frontier,
                                           "magic_user", "neutral_good", 113);
    gateway_mage.prepared_spells = {"magic_user:blink"};
    check(!offers_blink(mage) && offers_blink(gateway_mage),
          "Blink is cast in camp only in Gateway");
}

// Secret's manual marks both globes and Mass Invisibility for use outside a
// fight. Preparing them must expose camp actions and carry their defenses.
void high_level_wards_can_be_cast_before_combat()
{
    const auto game = GoldBoxGame::secret_of_the_silver_blades;
    const auto module = original::rules_module({{}, {}, game});
    auto mage = original_character(game, "magic_user", "neutral_good", 127);
    mage.level = 15;
    mage.original->class_levels[5] = 15;
    mage.scores[rules::Ability::intelligence] = 18;
    mage.original->magic_user_slots = original::spell_slots(
        original::ClassSlot::magic_user, 15, mage.scores[rules::Ability::wisdom], 18, game);
    mage.original->known_spells.insert(mage.original->known_spells.end(), {188, 312, 316});
    mage.prepared_spells = {"magic_user:minor_globe_of_invulnerability",
                            "magic_user:globe_of_invulnerability", "magic_user:mass_invisibility"};
    const auto fighter = original_character(game, "fighter", "neutral_good", 131);
    rules::VitalState own{mage.hit_points, false, {}, {}};
    rules::VitalState guard{fighter.hit_points, false, {}, {}};
    const auto offered = [&](std::string_view id, bool whole_party)
    {
        return std::ranges::any_of(module->camp_actions(mage, own),
                                   [&](const rules::CampAction &action)
                                   {
                                       return action.id == id && action.whole_party == whole_party;
                                   });
    };
    check(offered("cast:magic_user:minor_globe_of_invulnerability", false) &&
              offered("cast:magic_user:globe_of_invulnerability", false) &&
              offered("cast:magic_user:mass_invisibility", true),
          "Prepared globes and Mass Invisibility are offered in camp");
    RandomState random{137};
    module->use_camp_action(mage, own, fighter, guard,
                            "cast:magic_user:minor_globe_of_invulnerability", random);
    module->use_camp_action(mage, own, fighter, guard, "cast:magic_user:globe_of_invulnerability",
                            random);
    check(carries(mage, own, 263) && carries(mage, own, 457) && !carries(fighter, guard, 263) &&
              !carries(fighter, guard, 457),
          "The globes protect their caster, even when another member is selected");
    std::vector<rules::CampTarget> party{{mage, own}, {fighter, guard}};
    module->use_party_camp_action(mage, own, party, "cast:magic_user:mass_invisibility", random);
    check(carries(mage, own, 25) && carries(fighter, guard, 25),
          "Mass Invisibility cast in camp protects the party");
    const auto starts = fought_from(*module, mage, own, game);
    for (const int code : {263, 457, 25})
    {
        check(std::ranges::any_of(starts.effects,
                                  [code](const original::Effect &effect)
                                  {
                                      return effect.code == code;
                                  }),
              "The next fight starts with the camp wards");
    }
    check(!offered("cast:magic_user:globe_of_invulnerability", false) &&
              !offered("cast:magic_user:mass_invisibility", true),
          "Each ward consumes its memorized spell");
}

// The races' innate effects as each game gives them (chargen.pas): Secret's
// gnome has no defense against giants (47) and no race the Constitution save
// against poison (90); its arrows and quarrels are item types 30 and 12, and
// an elf's bows and swords 18, 19 and 22 to 26.
void secret_races_and_items()
{
    const auto module = original::rules_module();
    const auto effects_of = [&](GoldBoxGame game, std::string race)
    {
        const auto creation = original::character_rules(original::default_aging, game);
        RandomState random{97};
        rules::CharacterDraft draft;
        draft.race = std::move(race);
        draft.gender = "male";
        draft.character_class = "fighter";
        draft.alignment = "neutral_good";
        draft.name = "Bolo";
        creation->roll_in_place(draft, random);
        const auto sheet = creation->evaluate(draft, rules::NameRequirement::required);
        std::vector<int> codes;
        const auto numbers =
            *original::Combatant::decode(module->character_profile(sheet, {}).data);
        for (const auto &e : numbers.effects)
        {
            codes.push_back(e.code);
        }
        return codes;
    };
    const auto has = [](const std::vector<int> &codes, int code)
    {
        return std::ranges::find(codes, code) != codes.end();
    };
    const auto curse_gnome = effects_of(GoldBoxGame::curse_of_the_azure_bonds, "gnome");
    const auto secret_gnome = effects_of(GoldBoxGame::secret_of_the_silver_blades, "gnome");
    const auto secret_dwarf = effects_of(GoldBoxGame::secret_of_the_silver_blades, "dwarf");
    check(has(curse_gnome, 47) && !has(secret_gnome, 47) && has(secret_gnome, 48) &&
              has(secret_dwarf, 47) && has(secret_dwarf, 90) && has(secret_dwarf, 97),
          "Secret's gnome has no defense against giants, and its dwarf the poison save its "
          "manual promises (the owner, 2026-12-20)");
    const auto secret = original::ammunition_types(GoldBoxGame::secret_of_the_silver_blades);
    const auto pool = original::ammunition_types(GoldBoxGame::pool_of_radiance);
    check(secret.arrows == 30 && secret.quarrels == 12 && pool.arrows == 73 &&
              pool.quarrels == 28 &&
              original::elf_weapon(22, GoldBoxGame::secret_of_the_silver_blades) &&
              !original::elf_weapon(22, GoldBoxGame::pool_of_radiance) &&
              original::elf_weapon(41, GoldBoxGame::curse_of_the_azure_bonds),
          "Secret numbers its arrows, quarrels and an elf's weapons its own way");
}

// Raise Dead's cost (temple.pas, RaiseDead): a point of Constitution, and at
// the temple the Hit Points its formula takes; the cost is in the member's
// level history, so a saved game keeps it.
void raise_dead_costs_constitution()
{
    using original::raised_hit_point_loss;
    constexpr original::ClassLevels fighter_9{0, 0, 9, 0, 0, 0, 0, 0};
    constexpr original::ClassLevels mage_5{0, 0, 0, 0, 0, 5, 0, 0};
    constexpr original::ClassLevels cleric_4{4, 0, 0, 0, 0, 0, 0, 0};
    check(raised_hit_point_loss(fighter_9, 16, 90, 63) == 1,
          "A fighter's 27 bonus Hit Points over its 18 at Constitution 16 lose 1");
    check(raised_hit_point_loss(cleric_4, 15, 30, 22) == 2,
          "A cleric's 8 bonus Hit Points over its 4 at Constitution 15 lose 2");
    check(raised_hit_point_loss(cleric_4, 13, 30, 22) == 0, "Below Constitution 14 none are lost");
    check(raised_hit_point_loss(mage_5, 17, 30, 20) == 0,
          "At 17 or more one without fighter levels loses none");

    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto id = party.add_pc(made_fighter(creation));
    party.add_coins(Coin::gold, 20000);
    party.award_experience(5000, "test:raised-training");
    party.train_at_hall_level(id, TrainingHall::fighters, {});
    const auto before = party.member(id).character.sheet();
    check(before.original->rolled_hit_points > 0 &&
              before.original->rolled_hit_points <= before.hit_points + 2,
          "The sheet keeps the Hit Points its dice rolled");
    auto state = party.state();
    state.roster.front().vitals.dead = true;
    state.roster.front().vitals.hit_points = 0;
    party.restore(state);
    party.temple_service(id, rules::TempleService::raise_dead, 5500);
    const auto &raised = party.member(id);
    const int constitution = before.scores[rules::Ability::constitution] - 1;
    const int expected =
        std::max(1, before.hit_points - raised_hit_point_loss(before.original->class_levels,
                                                              constitution, before.hit_points,
                                                              before.original->rolled_hit_points));
    check(!raised.vitals.dead && raised.vitals.hit_points == 1 &&
              raised.character.sheet().scores[rules::Ability::constitution] == constitution &&
              raised.character.sheet().hit_points == expected,
          "The temple raises it with 1 Hit Point, a point of Constitution and its formula's loss");
    const auto module = original::rules_module();
    const auto loaded = decode_campaign(encode_campaign(party, nullptr, "raised-check"), *creation,
                                        *module, "raised-check", nullptr);
    const auto &kept = loaded.party.roster.front().character.sheet();
    check(kept.scores[rules::Ability::constitution] == constitution && kept.hit_points == expected,
          "A saved game keeps the cost");

    // Curse's characters start above level 1 with no history to replay.
    std::shared_ptr<const rules::CharacterRules> curse =
        original::character_rules(original::default_aging, GoldBoxGame::curse_of_the_azure_bonds);
    original::Content curse_content;
    curse_content.game = GoldBoxGame::curse_of_the_azure_bonds;
    CampaignParty started(original::rules_module(curse_content), curse);
    const auto &curse_module = started.rule_module();
    const int level = started.member(started.add_pc(made_fighter(curse))).character.sheet().level;
    const auto reloaded = decode_campaign(encode_campaign(started, nullptr, "curse-check"), *curse,
                                          curse_module, "curse-check", nullptr);
    check(level > 1 && reloaded.party.roster.front().character.sheet().level == level,
          "A Curse character saved at its starting level loads");
}

// A script's harm under the original rules: an arrow of THAC0 20 hits an
// unarmored fighter on 11 and up; a save of the script's category avoids
// the damage; a member falls at 0 and dies at -10.
void scripts_harm_as_the_original()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto id = member_with(party, creation, "fighter", "Gareth");
    const auto &sheet = party.member(id).character.sheet();
    const auto module = original::rules_module();
    const auto armor_class = original::Combatant::decode(party.profile(id).data)->armor_class;
    RandomState random{9};
    int hits = 0;
    for (int n = 0; n < 400; ++n)
    {
        rules::VitalState state{100, false, {}, {}};
        rules::HazardAttack arrow{0, 1, 6, 0, "piercing"};
        arrow.original_attack = 40;
        const auto result = module->hazard_attack(state, sheet, {}, arrow, random);
        check(result.hit == (result.natural == 20 ||
                             (result.natural > 1 && result.natural + 40 > 60 - armor_class)),
              "An arrow hits by the original's roll");
        hits += result.hit ? 1 : 0;
    }
    check(hits > 0 && hits < 400, "Some arrows hit and some miss");
    rules::HazardAttack gas{0, 30, 1, 0, "poison"};
    gas.automatic = true;
    gas.original_save = 0;
    int saved = 0;
    for (int n = 0; n < 200; ++n)
    {
        rules::VitalState state{5, false, {}, {}};
        const auto result = module->hazard_attack(state, sheet, {}, gas, random);
        saved += result.saved ? 1 : 0;
        check(result.saved ? state.hit_points == 5 : state.dead && state.hit_points == 0,
              "A save avoids the damage; 30 damage kills a member of 5 Hit Points");
    }
    check(saved > 0 && saved < 200, "Some save and some do not");
}

// The original's Potion of Healing outside a fight heals 2d4+2; an item of no
// such power is not used out of one.
void a_potion_heals_outside_a_fight()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto id = member_with(party, creation, "fighter", "Gareth");
    const auto &sheet = party.member(id).character.sheet();
    std::array<std::uint8_t, 63> raw{};
    raw[46] = 65;
    raw[60] = 1;
    raw[61] = 62 + 23;
    const auto potion = por::original_item_key(por::decode_items(raw)->front());
    std::array<std::uint8_t, 63> plain{};
    plain[46] = 36;
    const auto sword = por::original_item_key(por::decode_items(plain)->front());
    const auto module = original::rules_module();
    check(module->usable_outside_combat(potion) && !module->usable_outside_combat(sword),
          "A Potion of Healing is drunk outside a fight; a sword is not used");
    RandomState random{12};
    rules::VitalState state{1, false, {}, {}};
    module->drink_potion(sheet, state, potion, random);
    check(state.hit_points >= std::min(5, sheet.hit_points) &&
              state.hit_points <= std::min(11, sheet.hit_points),
          "The Potion of Healing heals 2d4+2");
}

// Secret's and Darkness's protection scroll is usable before combat
// (viewchar.pas, UseItem; spell table 95, cast anywhere), at item level 12,
// and protects only its user. Secret's scroll is item type 38.
void a_dragon_breath_scroll_protects_before_combat()
{
    for (const auto &[game, scroll_type] :
         {std::pair<GoldBoxGame, std::uint8_t>{GoldBoxGame::secret_of_the_silver_blades,
                                               std::uint8_t{38}},
          {GoldBoxGame::pools_of_darkness, std::uint8_t{66}},
          {GoldBoxGame::treasures_of_the_savage_frontier, std::uint8_t{66}}})
    {
        std::vector<por::ItemTemplate> types(256);
        types[scroll_type].class_restrictions = 0xFF;
        const std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, game);
        CampaignParty party(original::rules_module({{}, types, game}), creation);
        const auto &module = party.rule_module();
        const auto user = member_with(party, creation, "fighter", "Reader");
        const auto other = member_with(party, creation, "fighter", "Companion");
        auto scroll = original_item(types, scroll_type, 1);
        scroll.stored.raw[60] = 1;
        scroll.stored.raw[61] = 95;
        scroll.stored.effect_codes = {1, 95, 0};
        const auto item = carried(party, user, scroll);
        const auto key = party.member(user).character.inventory().find(item)->get().definition_id;
        check(module.usable_outside_combat(key), "The protection scroll is offered before combat");
        party.drink_potion(user, item);
        check(!party.member(user).character.inventory().find(item), "The used scroll is consumed");
        const auto &reader = party.member(user);
        check(carries(reader.character.sheet(), reader.vitals, 273) &&
                  !carries(party.member(other).character.sheet(), party.member(other).vitals, 273),
              "The scroll protects its reader alone");
        const auto next = fought_from(module, reader.character.sheet(), reader.vitals, game);
        check(std::ranges::any_of(next.effects,
                                  [](const original::Effect &effect)
                                  {
                                      return effect.code == 273 && effect.minutes == 12;
                                  }),
              "The next combat retains the scroll's twelve-minute protection");
        auto state = reader.vitals;
        module.pass_time(state, reader.character.sheet(), 0, 11);
        check(carries(reader.character.sheet(), state, 273),
              "Protection lasts through minute eleven");
        module.pass_time(state, reader.character.sheet(), 11, 12);
        check(!carries(reader.character.sheet(), state, 273),
              "Protection expires at minute twelve");
    }
}

// A script's saving throw (eclvm.pas, EclDamage; fxengine.pas,
// RollSavingThrow) counts the member's own effects as a fight's does: a
// readied Stone of Good Luck (Secret's effect 78) saves a trap's dart 1 better.
void a_script_save_counts_the_members_effects()
{
    constexpr auto game = GoldBoxGame::secret_of_the_silver_blades;
    std::vector<por::ItemTemplate> types(256);
    constexpr std::uint8_t stone_type = 47;
    types[stone_type].class_restrictions = 0xFF;
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    CampaignParty party(original::rules_module({{}, types, game}), creation);
    const auto id = member_with(party, creation, "fighter", "Lucky");
    const auto &sheet = party.member(id).character.sheet();
    std::array<std::uint8_t, 63> raw{};
    raw[46] = stone_type;
    raw[61] = 78;
    raw[62] = 0x80;
    const std::vector<std::string> stone{por::original_item_key(por::decode_items(raw)->front())};
    rules::HazardAttack dart{0, 1, 1, 0, "piercing"};
    dart.automatic = true;
    dart.original_save = 3;
    for (std::uint64_t seed = 1; seed < 20; ++seed)
    {
        rules::VitalState bare{sheet.hit_points, false, {}, {}}, lucky = bare;
        RandomState bare_dice{seed}, lucky_dice{seed};
        const auto plain = party.rule_module().hazard_attack(bare, sheet, {}, dart, bare_dice);
        const auto stoned =
            party.rule_module().hazard_attack(lucky, sheet, stone, dart, lucky_dice);
        check(stoned.save_total == plain.save_total + 1,
              "The Stone of Good Luck saves the trap's dart 1 better");
    }
}

// An NPC who joins under the original rules is its record: its scores,
// class levels and Hit Points.
void an_npc_joins_as_its_record()
{
    const auto game =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    if (game.empty())
    {
        return;
    }
    const auto catalog = por::CreatureCatalog::load(game);
    const auto rules = original::character_rules();
    unsigned made = 0;
    for (const auto &[id, creature] : catalog.all())
    {
        const auto &record = creature.stored;
        const auto &l = record.levels;
        if (record.race < 1 || record.race > 7 || l.fighter + l.cleric + l.mage + l.thief == 0 ||
            record.max_hit_points == 0)
        {
            continue;
        }
        const auto draft = rules->record_draft(record.raw);
        check(draft.has_value(), "The original rules make a draft of a record");
        const Character npc(*rules, *draft, {});
        const auto &sheet = npc.sheet();
        check(sheet.hit_points == record.max_hit_points && sheet.original &&
                  sheet.original->class_levels[2] == l.fighter &&
                  sheet.original->class_levels[5] == l.mage,
              id.key() + " joins with its record's levels and Hit Points");
        ++made;
    }
    check(made > 0, "Some records are characters who could join");
}

// A level drain outlasts the fight (effhndlr.pas, the level drain): the
// character keeps the lower level and Hit Points, its experience drops to
// what the lower level needs (DrainLevels), and its next training, once it
// has earned the experience again, gives the level back (chargen.pas,
// TrainingMenu).
void a_drain_lasts_beyond_the_fight()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto id = party.add_pc(made_fighter(creation));
    party.add_coins(Coin::gold, 3000);
    party.award_experience(2001, "test:drain-first");
    party.train_at_hall_level(id, TrainingHall::fighters, {});
    party.award_experience(2001, "test:drain-second");
    party.train_at_hall_level(id, TrainingHall::fighters, {});
    const auto &module = party.rule_module();
    auto character = party.member(id).character;
    const auto before = character.sheet();
    check(before.original->class_levels[2] == 3, "The fighter trained to level 3");

    // What a wight's touch leaves at the fight's end: a level and its share.
    auto drained = *original::Combatant::decode(module.character_profile(before, {}).data);
    --drained.class_levels[2];
    drained.level = 2;
    drained.max_hit_points -= before.hit_points / 3;
    rules::VitalState after{
        std::min(before.hit_points, drained.max_hit_points), false, drained.encode(), {}};
    const auto changes = module.lasting_changes(before, after);
    check(changes.size() == 1, "The drain is a lasting change");
    check(module.lasting_changes(before, {before.hit_points, false, {}, {}}).empty(),
          "A fight that drains nothing leaves nothing");
    check(character.advance(module, after, changes.front()), "The character takes the drain");
    const auto &lower = character.sheet();
    check(lower.original->class_levels[2] == 2 && lower.level == 2 &&
              lower.hit_points == drained.max_hit_points &&
              module.hit_point_maximum(lower, after) == drained.max_hit_points &&
              lower.original->drained_levels == 1 &&
              lower.original->drained_hit_points == before.hit_points / 3 &&
              lower.original->thac0 == 19,
          "It is a level-2 fighter with the drained Hit Points gone");
    const auto left =
        module.experience_after_lasting_change(lower, changes.front(), party.member(id).experience);
    check(party.member(id).experience == 4002 && left == 2001,
          "The drain leaves the 2001 experience level 2 needs");
    check(module.classes_to_train(lower, left).empty(),
          "With it the fighter cannot train the level straight back");

    constexpr unsigned earned_again = 4001;
    check(!module.classes_to_train(lower, earned_again).empty(),
          "With level 3's experience earned again it can");
    auto training = module.default_advancement(lower);
    RandomState random{5};
    module.roll_advancement(lower, earned_again, training, random);
    check(character.advance(module, after, training) &&
              character.sheet().original->class_levels[2] == 3 &&
              character.sheet().original->drained_levels == 0,
          "Training gives the drained level back");
}

// The member a fight left in the party, as its numbers carry it out of the
// fight: `levels_drained` fewer fighter levels and their share of its Hit
// Points, which the game keeps at the fight's end, and 1 Hit Point left.
void leave_a_fight(CampaignParty &party, MemberId id, int levels_drained)
{
    const auto &module = party.rule_module();
    auto state = party.checkpoint();
    for (auto &member : state.roster)
    {
        if (member.id != id)
        {
            continue;
        }
        constexpr auto fighter_slot = static_cast<std::size_t>(original::ClassSlot::fighter);
        const auto sheet = member.character.sheet();
        auto numbers = *original::Combatant::decode(module.character_profile(sheet, {}).data);
        numbers.class_levels[fighter_slot] -= levels_drained;
        numbers.max_hit_points -=
            levels_drained * sheet.hit_points / sheet.original->class_levels[fighter_slot];
        member.vitals = {1, false, numbers.encode(), {}};
        for (const auto &change : module.lasting_changes(sheet, member.vitals))
        {
            check(member.character.advance(module, member.vitals, change),
                  "The member keeps what the fight left");
        }
    }
    party.restore(std::move(state));
}

// A training since the member's last fight is its own: a cleric's cure in
// camp before the next fight leaves its level, Hit Points and experience as
// trained. A level a fight drained stays drained after a camp spell.
void a_camp_cure_keeps_a_training_since_the_fight()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto cleric = member_with(party, creation, "cleric", "Tobin");
    const auto fighter = member_with(party, creation, "fighter", "Gareth");
    party.add_coins(Coin::gold, 3000);
    check(party.rest(), "The party rests a day");
    party.choose_spells(cleric, {{}, std::vector<std::string>{"cleric:cure_light_wounds"}});
    leave_a_fight(party, fighter, 0);
    party.award_experience(2 * 2001, "test:trained-since-the-fight");
    party.train_at_hall_level(fighter, TrainingHall::fighters, {});
    const auto trained = party.member(fighter);
    check(trained.character.sheet().original->class_levels[2] == 2,
          "The fighter trained to level 2 since the fight");

    party.use_camp_action(cleric, fighter, "cast:cleric:cure_light_wounds");
    const auto &cured = party.member(fighter);
    check(cured.vitals.hit_points > trained.vitals.hit_points, "The cure heals the fighter");
    check(cured.character.sheet().original->class_levels[2] == 2 &&
              cured.character.sheet().hit_points == trained.character.sheet().hit_points &&
              cured.experience == trained.experience &&
              cured.character.advancements().size() == trained.character.advancements().size(),
          "The cure leaves the level, Hit Points and experience as trained");

    check(party.rest(), "The party rests again");
    party.choose_spells(cleric, {{}, std::vector<std::string>{"cleric:cure_light_wounds"}});
    leave_a_fight(party, fighter, 1);
    const auto drained = party.member(fighter);
    check(drained.character.sheet().original->class_levels[2] == 1 &&
              drained.character.sheet().original->drained_levels == 1,
          "A fight drains the fighter a level");
    party.use_camp_action(cleric, fighter, "cast:cleric:cure_light_wounds");
    const auto &after_cure = party.member(fighter);
    check(after_cure.character.sheet().original->class_levels[2] == 1 &&
              after_cure.character.sheet().original->drained_levels == 1 &&
              after_cure.character.sheet().hit_points == drained.character.sheet().hit_points &&
              after_cure.character.advancements().size() == drained.character.advancements().size(),
          "The drained level stays drained after the cure");
}

// Pools of Darkness's Restoration in camp (magic.pas, SpellRestoration):
// a drained member gets a level of its drained class back at a time, with
// the drained Hit Points' share of a level and the experience that level
// needs; the level is the member's in a save. On one never drained it does
// nothing.
void darkness_restoration_gives_levels_back()
{
    const auto darkness = GoldBoxGame::pools_of_darkness;
    original::Content content;
    content.game = darkness;
    std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, darkness);
    CampaignParty party(original::rules_module(content), creation);
    const auto &module = party.rule_module();
    // A cleric of Wisdom 18, which its seventh-level spells need, trained
    // until it has them.
    MemberId cleric{};
    for (std::uint64_t seed = 1; seed < 400 && !cleric; ++seed)
    {
        rules::CharacterDraft draft;
        draft.race = "human";
        draft.gender = "female";
        draft.alignment = "neutral_good";
        draft.character_class = "cleric";
        draft.name = "Ilsa";
        RandomState random{seed};
        creation->roll_in_place(draft, random);
        const Character candidate(*creation, draft, {});
        if (candidate.sheet().scores[rules::Ability::wisdom] >= 18)
        {
            cleric = party.add_pc(candidate);
        }
    }
    check(cleric != MemberId{}, "A cleric of Wisdom 18 is rolled");
    const auto fighter = party.add_pc(made_fighter(creation));
    const auto before = party.member(fighter).character.sheet();
    check(before.original->class_levels[2] == 14, "The fighter starts at level 14");

    // A fight drains two levels and a third of its Hit Points, and its
    // experience is set low to see Restoration raise it.
    auto drained = *original::Combatant::decode(module.character_profile(before, {}).data);
    drained.class_levels[2] -= 2;
    const int lost_hit_points = before.hit_points / 3;
    drained.max_hit_points -= lost_hit_points;
    rules::VitalState after{drained.max_hit_points, false, drained.encode(), {}};
    const auto drain = module.lasting_changes(before, after);
    check(drain.size() == 1, "The drain is a lasting change");
    auto state = party.checkpoint();
    RandomState random{41};
    for (auto &member : state.roster)
    {
        if (member.id == fighter)
        {
            check(member.character.advance(module, member.vitals, drain.front()),
                  "The fighter takes the drain");
            member.experience = 0;
        }
        // Trained past the halls' level 15, as a level history may hold.
        while (member.id == cleric && member.character.sheet().original->cleric_slots[6] == 0 &&
               member.character.sheet().original->class_levels[0] < 20)
        {
            const auto &sheet = member.character.sheet();
            auto training = module.default_advancement(sheet);
            module.roll_advancement(sheet, 10'000'000, training, random);
            check(member.character.advance(module, member.vitals, training), "The cleric trains");
        }
    }
    party.restore(std::move(state));
    check(party.member(cleric).character.sheet().original->cleric_slots[6] > 0,
          "The cleric casts seventh-level spells");
    const auto &low = party.member(fighter).character.sheet();
    check(low.original->class_levels[2] == 12 && low.original->peak_class_levels[2] == 14,
          "The fighter is level 12, its peak 14");

    check(party.rest(), "The party rests a day");
    party.choose_spells(cleric, {{}, std::vector<std::string>{"cleric:restoration"}});
    const int current = party.member(fighter).vitals.hit_points;
    party.use_camp_action(cleric, fighter, "cast:cleric:restoration");
    const auto &restored = party.member(fighter);
    const int share = lost_hit_points / 2;
    check(restored.character.sheet().original->class_levels[2] == 13 &&
              restored.character.sheet().hit_points ==
                  before.hit_points - lost_hit_points + share &&
              restored.vitals.hit_points == current + share,
          "Restoration gives a level and its share of the Hit Points back");
    check(restored.experience == static_cast<unsigned>(*original::experience_for_level(
                                     original::ClassSlot::fighter, 13, darkness)),
          "and the experience level 13 needs");
    check(restored.character.advancements().back().rules_data.starts_with("restore 2 "),
          "The level given back is in the level history");
    check(original::carried_state(restored.vitals.resources, darkness).conditions.empty(),
          "Nothing is left marked on the fighter");

    const auto saved = encode_campaign(party, nullptr, "restoration-check");
    const auto loaded = decode_campaign(saved, *creation, module, "restoration-check", nullptr);
    const auto kept = std::ranges::find(loaded.party.roster, fighter, &PartyMember::id);
    check(kept != loaded.party.roster.end() &&
              kept->character.sheet().original->class_levels[2] == 13 &&
              kept->character.sheet().hit_points == restored.character.sheet().hit_points &&
              kept->character.sheet().original->peak_class_levels[2] == 14,
          "A save keeps the level given back");

    // The temple's Restoration (temple.pas, Restoration) gives the second
    // drained level back, for nothing; not to one never drained.
    check(party.temple_service_helps(fighter, rules::TempleService::restoration) &&
              !party.temple_service_helps(cleric, rules::TempleService::restoration),
          "The temple offers Restoration to the drained");
    party.temple_service(fighter, rules::TempleService::restoration, 0);
    check(party.member(fighter).character.sheet().original->class_levels[2] == 14 &&
              !party.temple_service_helps(fighter, rules::TempleService::restoration),
          "The temple's Restoration gives the last drained level back");
    const auto offered = original_temple_offerings(GoldBoxGame::pools_of_darkness);
    check(offered.back().service == rules::TempleService::restoration &&
              offered.back().price_gp == 0 &&
              std::ranges::none_of(original_temple_offerings(GoldBoxGame::curse_of_the_azure_bonds),
                                   [](const TempleOffering &offering)
                                   {
                                       return offering.service == rules::TempleService::restoration;
                                   }),
          "Pools of Darkness's and Treasures' temples offer it last and free, no other");

    // On the cleric, never drained, it is spent and does nothing.
    check(party.rest(), "The party rests again");
    party.choose_spells(cleric, {{}, std::vector<std::string>{"cleric:restoration"}});
    const auto history = party.member(cleric).character.advancements().size();
    party.use_camp_action(cleric, cleric, "cast:cleric:restoration");
    check(party.member(cleric).character.advancements().size() == history &&
              party.camp_actions(cleric).empty(),
          "On a member never drained Restoration does nothing");
}

// An age that changes after creation goes into the level history: Haste ages
// a member a year the first time it works on it (effhndlr.pas, EffHasted),
// and Youth (Secret's SpellYouth) takes 1d4+1 years off, not below 18. Only
// under AD&D aging do the scores follow.
void ages_change_after_creation()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto id = party.add_pc(made_fighter(creation));
    const int age = party.member(id).character.sheet().original->age;
    const auto scores = party.member(id).character.sheet().scores;

    por::CharacterRecord kobold;
    kobold.name = "KOBOLD";
    kobold.max_hit_points = 4;
    kobold.base_thac0 = 20;
    kobold.base_armor_class = 7;
    original::Content content;
    content.bestiary.emplace("MON2CHA.DAX:0", original::combatant_from_record(kobold));
    rules::Encounter encounter;
    encounter.battlefield = {8, 4, std::vector<rules::Terrain>(32, rules::Terrain::open)};
    encounter.participants = party.participants();
    auto hasted = party.member(id).vitals;
    constexpr int haste = 39;
    // Cast at level 20, whose strength the original took for the bit that
    // marks one aged (Bugs).
    const std::array camp_haste{original::Effect{haste, 30, 20, false}};
    hasted.resources = original::rested_state(camp_haste);
    encounter.participants.front().state = hasted;
    rules::Participant foe;
    foe.id = 1000;
    foe.definition = "MON2CHA.DAX:0";
    foe.name = "Kobold";
    foe.side = rules::Side::opposition;
    foe.cell = {7, 3};
    encounter.participants.push_back(foe);
    party.begin_combat();
    auto session = original::rules_module(content)->create(encounter, 9);
    for (int step = 0; step < 20 && session->snapshot().round < 3; ++step)
    {
        const auto commands = session->legal_commands();
        check(session->submit(
                  *std::ranges::find(commands, std::string("end"), &rules::Command::verb)),
              "The turn ends");
    }
    const auto snapshot = session->snapshot();
    const auto aged = std::ranges::count_if(snapshot.log_entries,
                                            [](const rules::LogEntry &entry)
                                            {
                                                return entry.message.source == "{name} ages.";
                                            });
    check(snapshot.round >= 3 && aged == 1, "Haste ages its creature once, as it first works");
    party.apply_combat(snapshot);
    party.end_combat();
    const auto &older = party.member(id).character;
    check(older.sheet().original->age == age + 1 &&
              older.advancements().back().rules_data == "age 1",
          "The year Haste added is the fighter's, in its level history");
    check(older.sheet().scores == scores, "As the original ages, the scores stay");
    const auto saved = encode_campaign(party, nullptr, "age-check");
    const auto loaded =
        decode_campaign(saved, *creation, *original::rules_module(), "age-check", nullptr);
    check(loaded.party.roster.front().character.sheet().original->age == age + 1,
          "A save keeps the age");

    // Youth, used outside a fight in Secret.
    const auto secret = GoldBoxGame::secret_of_the_silver_blades;
    original::Content secret_content;
    secret_content.game = secret;
    secret_content.item_types.resize(256);
    std::shared_ptr<const rules::CharacterRules> secret_creation =
        original::character_rules(original::default_aging, secret);
    CampaignParty secret_party(original::rules_module(secret_content), secret_creation);
    const auto elder = secret_party.add_pc(made_fighter(secret_creation));
    const int secret_age = secret_party.member(elder).character.sheet().original->age;
    std::array<std::uint8_t, 63> raw{};
    raw[46] = 65;
    raw[60] = 1;
    raw[61] = 63;
    por::Equipment elixir;
    elixir.stored = por::decode_items(raw)->front();
    secret_party.take_item(elder, elixir);
    const auto bottle = secret_party.member(elder).character.inventory().items().back().id;
    check(secret_party.rule_module().usable_outside_combat(
              secret_party.member(elder).character.inventory().find(bottle)->get().definition_id),
          "Youth is used outside a fight");
    secret_party.drink_potion(elder, bottle);
    const int younger = secret_party.member(elder).character.sheet().original->age;
    check(younger >= std::max(18, secret_age - 5) && younger <= std::max(18, secret_age - 2),
          "Youth takes 1d4+1 years off, not below 18");
    check(!secret_party.member(elder).character.inventory().find(bottle), "Its one use is spent");

    // Under AD&D aging the scores follow the age; under the original's they stay.
    const auto module = original::rules_module();
    for (const auto aging : {original::Aging::add, original::Aging::original})
    {
        const auto rules = original::character_rules(aging);
        RandomState random{77};
        rules::CharacterDraft draft;
        draft.race = "human";
        draft.gender = "male";
        draft.character_class = "fighter";
        draft.alignment = "neutral_good";
        draft.name = "Aldo";
        rules->roll_in_place(draft, random);
        const auto young = rules->evaluate(draft, rules::NameRequirement::required);
        auto old = young;
        rules::VitalState state{young.hit_points, false, {}, {}};
        rules::AdvancementChoice years;
        years.rules_data = "age 50";
        check(module->advance_character(old, state, years) &&
                  old.original->age == young.original->age + 50,
              "Fifty years pass");
        const auto then =
            original::age_changes(original::Aging::add, original::Race::human, young.original->age,
                                  opengold::GoldBoxGame::pool_of_radiance);
        const auto now =
            original::age_changes(original::Aging::add, original::Race::human, old.original->age,
                                  opengold::GoldBoxGame::pool_of_radiance);
        const auto limits = original::ability_limits(original::Race::human, original::Gender::male);
        bool follows = true;
        for (const auto ability : rules::all_abilities)
        {
            const int change = now[ability] - then[ability];
            const int expected =
                aging == original::Aging::add && change != 0
                    ? std::clamp(young.scores[ability] + change, 3, limits.maximum[ability])
                    : young.scores[ability];
            follows = follows && old.scores[ability] == expected;
        }
        check(follows, aging == original::Aging::add ? "Under AD&D aging the scores follow"
                                                     : "Under the original's aging they stay");
    }

    // Under AD&D aging each year of the clock (12 months of 30 days) adds a
    // year; under the original's the clock ages no one.
    for (const auto aging : {original::Aging::add, original::Aging::original})
    {
        std::shared_ptr<const rules::CharacterRules> rules = original::character_rules(aging);
        CampaignParty aging_party(original::rules_module(), rules);
        const auto member = aging_party.add_pc(made_fighter(rules));
        const int born = aging_party.member(member).character.sheet().original->age;
        aging_party.advance_time(std::chrono::minutes{360 * 24 * 60 - 1});
        const int before_a_year = aging_party.member(member).character.sheet().original->age;
        aging_party.advance_time(std::chrono::minutes{2 * 360 * 24 * 60 + 1});
        const int added = aging_party.member(member).character.sheet().original->age - born;
        check(before_a_year == born && added == (aging == original::Aging::add ? 3 : 0),
              aging == original::Aging::add ? "Under AD&D aging a year of the clock adds a year"
                                            : "Under the original's aging the clock adds none");
    }
}

// A fight's command of this verb for this item, if offered.
std::optional<rules::Command> offered_for(const rules::CombatSession &session,
                                          std::string_view verb, std::string_view label)
{
    for (const auto &command : session.legal_commands())
    {
        if (command.verb == verb && command.label == label)
        {
            return command;
        }
    }
    return std::nullopt;
}

// Time between rests (gametime.pas): the clock's walking time runs a member's
// conditions down as a rest's does. A camp Bless ends as the party walks; a
// disease that has taken hold wastes a point of Strength each hour and a Hit
// Point each ten minutes the clock passes; Slow Poison running out lets its
// poison kill.
void time_passes_between_rests()
{
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(), creation);
    const auto priest = member_with(party, creation, "cleric", "Kirin");
    check(party.rest(), "The party rests a day");
    party.choose_spells(priest, {{}, std::vector<std::string>{"cleric:bless"}});
    party.use_camp_action(priest, priest, "cast:cleric:bless");
    const auto &sheet = party.member(priest).character.sheet();
    check(carries(sheet, party.member(priest).vitals, 1), "Bless is on the cleric");
    for (int step = 0; step < 30; ++step)
    {
        party.advance_time(std::chrono::seconds{6});
    }
    check(carries(sheet, party.member(priest).vitals, 1), "Three minutes' walk later it lasts");
    for (int step = 0; step < 100; ++step)
    {
        party.advance_time(std::chrono::seconds{6});
    }
    check(!carries(sheet, party.member(priest).vitals, 1), "Ten minutes' more walk end it");

    const auto module = original::rules_module();
    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    const auto fighter = original_character(curse, "fighter", "lawful_good", 83);
    auto sick = left_with(fighter, {{43, 0, 1, false}, {44, 0, 1, false}});
    const int hit_points = sick.hit_points;
    module->pass_time(sick, fighter, 50, 175);
    const auto carried = original::carried_state(sick.resources, curse);
    const auto wasted =
        std::ranges::find(carried.conditions, original::strength_wasted, &original::Effect::code);
    check(wasted != carried.conditions.end() && wasted->strength == 2 &&
              sick.hit_points == std::max(std::min(hit_points, 1), hit_points - 12),
          "Two hours and twelve ten minutes struck: 2 Strength and 12 Hit Points wasted");

    auto priest_sheet = original_character(curse, "cleric", "lawful_good", 89);
    priest_sheet.prepared_spells = {"cleric:slow_poison"};
    rules::VitalState priest_state{priest_sheet.hit_points, false, {}, {}};
    auto dead = left_with(fighter, {{55, 0, 0, false}}, true);
    RandomState random{91};
    module->use_camp_action(priest_sheet, priest_state, fighter, dead, "cast:cleric:slow_poison",
                            random);
    check(!dead.dead, "Slow Poison stands the poisoned up");
    module->pass_time(dead, fighter, 0, 30);
    check(!dead.dead, "Half an hour later it still holds the poison back");
    module->pass_time(dead, fighter, 30, 24 * 60);
    check(dead.dead, "The poison kills as the spell runs out on the road");
}

// Pool's RestoreHitPoints and the kit's fx_heal check the ten-day prevention
// after the cure dice have rolled, at the instant the healing is attempted.
void mummy_rot_blocks_ordinary_healing()
{
    for (const auto game : {GoldBoxGame::pool_of_radiance, GoldBoxGame::unlimited_adventures,
                            GoldBoxGame::curse_of_the_azure_bonds})
    {
        const bool blocked = game != GoldBoxGame::curse_of_the_azure_bonds;
        const std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, game);
        CampaignParty party(original::rules_module({{}, {}, game}), creation);
        const auto cleric = member_with(party, creation, "cleric", "Tobin");
        const auto fighter = member_with(party, creation, "fighter", "Gareth");
        check(party.rest(), "The cleric rests before preparing a cure");
        party.choose_spells(cleric, {{}, std::vector<std::string>{"cleric:cure_light_wounds"}});
        auto initial = party.checkpoint();
        auto &patient = *std::ranges::find(initial.roster, fighter, &PartyMember::id);
        auto combatant = *original::Combatant::decode(
            party.rule_module().character_profile(patient.character.sheet(), {}).data);
        combatant.effects.push_back({50, 14400, 255, true});
        patient.vitals.resources = combatant.encode();
        patient.vitals.hit_points = 1;
        party.restore(initial);
        const DesignSave design{"ROT.DSN", {}};
        const auto bytes =
            encode_campaign(party, nullptr, "rot", game,
                            game == GoldBoxGame::unlimited_adventures ? &design : nullptr);
        party.restore(decode_campaign(bytes, *creation, party.rule_module(), "rot", nullptr).party);
        check(!blocked || carries(party.member(fighter).character.sheet(),
                                  party.member(fighter).vitals, 50),
              "The rot prevention from combat survives reloading");
        const auto cast = [&]
        {
            party.use_camp_action(cleric, fighter, "cast:cleric:cure_light_wounds");
            check(party.camp_actions(cleric).empty(), "Cure Light Wounds spends its slot");
        };
        cast();
        const auto rolled = party.state().random_state;
        check((party.member(fighter).vitals.hit_points == 1) == blocked,
              "Only Pool and the kit block the wound cure for condition 50");
        party.restore(initial);
        if (blocked)
        {
            auto &vitals = patient.vitals;
            const auto &sheet = patient.character.sheet();
            RandomState die{1};
            party.rule_module().temple_service(vitals, sheet,
                                               rules::TempleService::cure_light_wounds, die);
            check(vitals.hit_points == 1, "A paid wound cure also observes the prevention");
            party.rule_module().temple_service(vitals, sheet, rules::TempleService::cure_disease,
                                               die);
            party.restore(initial);
            cast();
            check(party.member(fighter).vitals.hit_points > 1 &&
                      party.state().random_state == rolled,
                  "Curing disease enables healing with the same dice as a blocked cure");
            patient.vitals.resources = combatant.encode();
            patient.vitals.hit_points = 1;
            party.restore(initial);
            check(party.rest(std::chrono::minutes{9 * 1440}).has_value() &&
                      party.member(fighter).vitals.hit_points == 1,
                  "Rot prevents nine daily heals");
            party.restore(initial);
            check(party.rest(std::chrono::minutes{11 * 1440}).has_value() &&
                      party.member(fighter).vitals.hit_points == std::min(2, sheet.hit_points) &&
                      carries(sheet, party.member(fighter).vitals, 50),
                  "Rot renews itself on its tenth day, giving a single Hit Point as it does "
                  "(Pool's EffRotNoHeal, the kit's fx_rot_touch)");
        }
    }
}

// Pool of Radiance's Clerics' hall trains Paladins while the game's Enable
// Paladins option offers them (#1462). The hall's mask is the one rule its
// greeting, its list of members and its training read; no other hall and no
// other game gains a class by it.
void pool_clerics_hall_trains_paladins()
{
    const auto pool = GoldBoxGame::pool_of_radiance;
    bool enabled = true;

    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::Aging::off, pool,
                                  [&]
                                  {
                                      return enabled;
                                  });

    CampaignParty party(original::rules_module({{}, {}, pool}), creation);
    const auto paladin = member_with(party, creation, "paladin", "Rowan");
    const auto cleric = member_with(party, creation, "cleric", "Mara");
    auto ready = party.checkpoint();
    ready.wealth[3] = 5000;
    ready.roster[0].experience = 2751;
    ready.roster[1].experience = 1501;
    party.restore(std::move(ready));
    using Classes = std::vector<std::string>;
    check(party.hall_class_mask(TrainingHall::clerics) == (0x02U | 0x10U) &&
              party.classes_trained(TrainingHall::clerics) == Classes{"cleric", "paladin"} &&
              party.hall_class_mask(TrainingHall::magic_users) == 0x01U &&
              party.hall_class_mask(TrainingHall::thieves) == 0x04U &&
              party.hall_class_mask(TrainingHall::fighters) ==
                  original_class_mask(TrainingHall::fighters),
          "With Paladins enabled the Clerics' hall's mask adds them, and no other hall's changes");
    const auto offer = party.hall_training(paladin, TrainingHall::clerics);
    check(offer.denial == TrainingDenial::none && offer.classes == Classes{"paladin"} &&
              party.hall_training(cleric, TrainingHall::clerics).denial == TrainingDenial::none &&
              party.hall_training(paladin, TrainingHall::magic_users).denial ==
                  TrainingDenial::other_hall,
          "The Clerics' hall offers the Paladin its own class, and the Magic-Users' hall none");
    enabled = false;
    check(party.hall_class_mask(TrainingHall::clerics) == 0x02U &&
              party.classes_trained(TrainingHall::clerics) == Classes{"cleric"} &&
              party.hall_training(paladin, TrainingHall::clerics).denial ==
                  TrainingDenial::other_hall &&
              party.hall_training(cleric, TrainingHall::clerics).denial == TrainingDenial::none &&
              party.hall_training(paladin, TrainingHall::fighters).denial == TrainingDenial::none,
          "With Paladins off the Clerics' hall trains clerics alone; a saved Paladin still "
          "trains with the fighters");

    check(throws(
              [&]
              {
                  party.train_at_hall_level(paladin, TrainingHall::clerics, {});
              }) &&
              party.member(paladin).character.sheet().level == 1,
          "The training refuses whom the hall's mask leaves out");
    enabled = true;
    party.train_at_hall_level(paladin, TrainingHall::clerics, {});
    check(party.member(paladin).character.sheet().level == 2 &&
              party.member(paladin).character.sheet().character_class == "Paladin" &&
              party.member(paladin).character.sheet().original->class_levels.at(3) == 2 &&
              party.state().wealth[3] == 4000,
          "The Clerics' hall trains the Paladin a level of Paladin for the hall's fee");

    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    const CampaignParty later(original::rules_module({{}, {}, curse}),
                              original::character_rules(original::Aging::off, curse));
    check(later.hall_class_mask(TrainingHall::clerics) == 0x02U,
          "A later game's clerics' mask stays its script's");
}

void pool_paladin_progression_and_camp()
{
    const auto pool = GoldBoxGame::pool_of_radiance;
    bool enabled = true;
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::Aging::off, pool,
                                  [&]
                                  {
                                      return enabled;
                                  });
    CampaignParty party(original::rules_module({{}, {}, pool}), creation);
    const auto paladin = member_with(party, creation, "paladin", "Rowan");
    const auto ally = member_with(party, creation, "fighter", "Gareth");
    const auto &sheet = party.member(paladin).character.sheet();
    check(sheet.level == 1 && sheet.character_class == "Paladin" &&
              sheet.alignment == "Lawful Good" && sheet.base[rules::Ability::strength] >= 12 &&
              sheet.base[rules::Ability::intelligence] >= 9 &&
              sheet.base[rules::Ability::wisdom] >= 13 &&
              sheet.base[rules::Ability::constitution] >= 9 &&
              sheet.base[rules::Ability::charisma] >= 17,
          "The new Pool Paladin has the First Edition eligibility scores and alignment");
    auto initial = party.checkpoint();
    initial.wealth[3] = 50'000;
    initial.roster[1].vitals = left_with(party.member(ally).character.sheet(), {{34, 0, 2, false}});
    initial.roster[1].vitals.hit_points = 1;
    party.restore(initial);
    constexpr std::string_view hands = "paladin:lay_on_hands", cure = "paladin:cure_disease";
    const auto offers = [&](std::string_view action)
    {
        const auto actions = party.camp_actions(paladin);
        return std::ranges::find(actions, action, &rules::CampAction::id) != actions.end();
    };
    const auto reload = [&]
    {
        const auto saved = encode_campaign(party, nullptr, "pool-paladin", pool);
        party.restore(
            decode_campaign(saved, *creation, party.rule_module(), "pool-paladin", nullptr).party);
    };
    party.use_camp_action(paladin, ally, hands);
    check(party.member(ally).vitals.hit_points ==
              std::min(3, party.member(ally).character.sheet().hit_points),
          "The Paladin heals up to two points on another party member");
    party.use_camp_action(paladin, ally, cure);
    check(!carries(party.member(ally).character.sheet(), party.member(ally).vitals, 34),
          "The Paladin cures disease on another party member");
    enabled = false;
    reload();
    const auto choices = creation->choices(CreationField::character_class);
    check(
        std::ranges::find(choices, "paladin", &rules::CreationChoice::id) == choices.end() &&
            party.member(paladin).character.sheet().character_class == "Paladin" &&
            !offers(hands) && !offers(cure),
        "Off removes the creation choice and reload preserves the Paladin and its spent abilities");
    party.advance_time(std::chrono::minutes{1440});
    check(offers(hands) && !offers(cure), "The daily ability refreshes before the weekly cure");
    party.advance_time(std::chrono::minutes{6 * 1440});
    check(offers(cure), "The weekly cure refreshes after seven days");

    for (const auto &[level, xp] : {std::pair{2, 2751u},
                                    {3, 5501u},
                                    {4, 12001u},
                                    {5, 24001u},
                                    {6, 45001u},
                                    {7, 95001u},
                                    {8, 175001u}})
    {
        auto ready = party.checkpoint();
        ready.roster[0].experience = xp - 1;
        party.restore(ready);
        check(party.hall_training(paladin, TrainingHall::fighters).denial ==
                  TrainingDenial::experience,
              "One point below the threshold, the fighter hall cannot train a Paladin");
        ready.roster[0].experience = xp;
        party.restore(std::move(ready));
        const auto offer = party.hall_training(paladin, 0x08U);
        check(offer.denial == TrainingDenial::none &&
                  offer.classes == std::vector<std::string>{"paladin"},
              "The original fighter hall's script mask trains Paladins at their own XP threshold");
        party.train_at_hall_level(paladin, 0x08U, {});
        check(party.member(paladin).character.sheet().level == level,
              "The same level the class table shows is gained at the training hall");
    }
    auto capped = party.checkpoint();
    capped.roster[0].experience = 350001;
    party.restore(std::move(capped));
    check(party.hall_training(paladin, TrainingHall::fighters).classes.empty(),
          "Pool caps the Paladin at eight even when it has enough XP for nine");
    const auto profile = original::Combatant::decode(party.profile(paladin).data);
    check(profile &&
              std::ranges::find(profile->effects, 45, &original::Effect::code) !=
                  profile->effects.end() &&
              std::ranges::find(profile->effects, 676, &original::Effect::code) !=
                  profile->effects.end(),
          "The Paladin starts fights with the protection aura and disease immunity");

    rules::Encounter battle;
    battle.battlefield = {12, 8, std::vector<rules::Terrain>(96, rules::Terrain::open)};
    battle.participants = party.participants();
    const auto enemy = [](rules::EntityId id, rules::Cell cell, int alignment)
    {
        original::Combatant creature;
        creature.hit_points = creature.max_hit_points = 12;
        creature.alignment = alignment;
        creature.undead_level = 1;
        return rules::Participant{id,   "test-undead",    "Undead", rules::Side::opposition,
                                  cell, creature.encode()};
    };
    battle.participants.push_back(enemy(101, {4, 1}, 8));
    battle.participants.push_back(enemy(102, {10, 7}, 8));
    auto combat = party.rule_module().create(std::move(battle), 19);
    for (unsigned attempt = 0; attempt < 20 && combat->snapshot().actor != paladin; ++attempt)
    {
        const auto commands = combat->legal_commands();
        const auto next = std::ranges::find(commands, "end", &rules::Command::verb);
        const auto quick = std::ranges::find(commands, "quick", &rules::Command::verb);
        check(next != commands.end() ? combat->submit(*next)
                                     : quick != commands.end() && combat->submit(*quick),
              "Wait for the Paladin's turn");
    }
    const auto commands = combat->legal_commands();
    const auto detect =
        std::ranges::find_if(commands,
                             [](const rules::Command &entry)
                             {
                                 return entry.verb == "detect_evil" && entry.target == 101;
                             });
    check(detect != commands.end() && !std::ranges::any_of(commands,
                                                           [](const rules::Command &entry)
                                                           {
                                                               return entry.verb == "detect_evil" &&
                                                                      entry.target == 102;
                                                           }),
          "Detect Evil is directed at a visible creature within sixty feet");
    check(combat->submit(*detect) && combat->snapshot().actor == paladin,
          "Detect Evil leaves the Paladin's combat turn available");
    const auto after = combat->legal_commands();
    const auto turn = std::ranges::find(after, "turn", &rules::Command::verb);
    check(turn != after.end() && combat->submit(*turn),
          "A Pool Paladin may use the shared undead turning command");
}

void ua_paladins_confirm_healthy_cures()
{
    const auto ua = GoldBoxGame::unlimited_adventures;
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::design_character_rules(original::Aging::off, {500001, 1000});
    CampaignParty party(original::rules_module({{}, {}, ua}), creation);
    const auto paladin = member_with(party, creation, "paladin", "Sir Rowan");
    const auto ally = member_with(party, creation, "fighter", "Gareth");
    constexpr std::string_view hands = "paladin:lay_on_hands", cure = "paladin:cure_disease";
    const auto offered = [&](std::string_view action)
    {
        const auto actions = party.camp_actions(paladin);
        return std::ranges::find(actions, action, &rules::CampAction::id) != actions.end();
    };
    const DesignSave design{"CURE.DSN", {}};
    const auto reload = [&]
    {
        const auto saved = encode_campaign(party, nullptr, "ua-paladin", ua, &design);
        party.restore(
            decode_campaign(saved, *creation, party.rule_module(), "ua-paladin", nullptr).party);
    };
    const int level = party.member(paladin).character.sheet().level;
    check(level >= 5, "The paladin's renewed allowance exceeds its starting one");
    auto down = party.checkpoint();
    auto legacy = down;
    // Saves from before the DOS counter stored only the uses already spent.
    legacy.roster.front().vitals.resources.clear();
    party.restore(legacy);
    reload();
    for (int charge = 0; charge < (level - 1) / 5 + 1; ++charge)
    {
        party.use_camp_action(paladin, ally, cure, true);
    }
    check(!offered(cure), "Legacy allowances migrate with every unspent charge available");
    legacy.roster.front().vitals.resources =
        original::rested_state(std::array{original::Effect{341, 5, 1, false}});
    party.restore(legacy);
    reload();
    for (int charge = 0; charge < (level - 1) / 5; ++charge)
    {
        party.use_camp_action(paladin, ally, cure, true);
    }
    check(!offered(cure), "An old active week preserves its uses and timer");
    party.advance_time(std::chrono::minutes{5});
    check(offered(cure), "A migrated cooldown refreshes at its original deadline");
    down.roster.front().vitals.hit_points = 0;
    party.restore(down);
    check(!offered(hands) && !offered(cure) &&
              throws(
                  [&]
                  {
                      party.use_camp_action(paladin, ally, hands);
                  }) &&
              throws(
                  [&]
                  {
                      party.use_camp_action(paladin, ally, cure, true);
                  }),
          "An unconscious UA paladin cannot offer or use either ability");
    down.roster.front().vitals.hit_points = 1;
    party.restore(down);
    reload();
    check(offered(hands) && offered(cure) && party.camp_action_needs_confirmation(ally, cure),
          "Conscious again, the paladin can inspect a healthy target");
    check(throws(
              [&]
              {
                  party.use_camp_action(paladin, ally, cure);
              }) &&
              offered(cure),
          "Leaving the healthy cure unconfirmed spends nothing");
    party.use_camp_action(paladin, ally, cure, true);
    reload();
    check(!offered(cure) && offered(hands),
          "The accepted healthy cure spends the one starting charge");
    auto rotting = party.checkpoint();
    auto &patient = rotting.roster.back();
    auto record = *original::Combatant::decode(
        party.rule_module().character_profile(patient.character.sheet(), {}).data);
    record.effects.push_back({50, 14400, 255, true});
    patient.vitals.resources = record.encode();
    patient.vitals.hit_points = 1;
    party.restore(rotting);
    party.use_camp_action(paladin, ally, hands);
    check(party.member(ally).vitals.hit_points == 1 && !offered(hands),
          "Hands spends its daily use even when rot prevents healing");
    party.advance_time(std::chrono::minutes{1439});
    check(!offered(hands), "Hands remains spent for its last minute");
    party.advance_time(std::chrono::minutes{1});
    check(offered(hands) && !offered(cure), "Only Hands returns after one day");
    party.advance_time(std::chrono::minutes{6 * 1440 - 1});
    check(!offered(cure), "The weekly allowance remains spent through the last minute");
    party.advance_time(std::chrono::minutes{1});
    reload();
    check(offered(cure) && !party.camp_action_needs_confirmation(ally, cure),
          "A diseased target needs no confirmation after the week refreshes");
    party.use_camp_action(paladin, ally, cure);
    check(party.camp_action_needs_confirmation(ally, cure), "The cure removes mummy rot");
    for (int charge = 0; charge < level / 5; ++charge)
    {
        party.use_camp_action(paladin, ally, cure, true);
    }
    check(!offered(cure), "The renewed week supplies exactly one cure plus one per five levels");
    party.use_camp_action(paladin, ally, hands);
    check(party.member(ally).vitals.hit_points > 1, "Hands heals the cured ally");
}

void barkskin_in_camp_uses_the_titles_handler()
{
    using enum GoldBoxGame;
    for (const auto game :
         {secret_of_the_silver_blades, pools_of_darkness, treasures_of_the_savage_frontier,
          death_knights_of_krynn, dark_queen_of_krynn, unlimited_adventures})
    {
        const auto module = original::rules_module({{}, {}, game});
        auto ranger = original_character(game, "fighter", "lawful_good", 31);
        ranger.original->class_levels[static_cast<unsigned>(original::ClassSlot::ranger)] = 12;
        ranger.prepared_spells = {original::spell_id(290)};
        auto patient = original_character(game, "fighter", "lawful_good", 51);
        patient.hit_points = 50;
        rules::VitalState own{ranger.hit_points}, wounded{1};
        auto before = *original::Combatant::decode(module->character_profile(patient, {}).data);
        before.effects.push_back({34, 0, 1, false});
        wounded.resources = before.encode();
        const auto action = "cast:" + original::spell_id(290);
        const auto choices = module->camp_actions(ranger, own);
        check(std::ranges::count(choices, action, &rules::CampAction::id) == 1,
              "Barkskin is offered exactly once in camp");
        RandomState dice{17};
        module->use_camp_action(ranger, own, patient, wounded, action, dice);
        check(module->memorized_spells(ranger, own).empty(), "Casting spends the druid spell");
        if (game == secret_of_the_silver_blades)
        {
            check(wounded.hit_points >= 46 && !carries(patient, wounded, 34),
                  "Secret dispatches spell 90 to Heal");
            continue;
        }
        const int code = original::canonical_effect(game == death_knights_of_krynn ? 48 : 13, game);
        const auto prepared = original::carried_state(wounded.resources, game).conditions;
        const auto ward = std::ranges::find(prepared, code, &original::Effect::code);
        check(
            wounded.hit_points == 1 && carries(patient, wounded, 34) && ward != prepared.end() &&
                ward->minutes == 4 + ward->strength && !carries(ranger, own, code),
            "Barkskin guards the selected member for four plus caster level and preserves disease and wounds");
        const auto duration = static_cast<unsigned>(ward->minutes);
        module->pass_time(wounded, patient, 0, duration - 1);
        check(carries(patient, wounded, code), "The bark lasts to its final minute");
        module->pass_time(wounded, patient, duration - 1, duration);
        check(!carries(patient, wounded, code), "Barkskin then expires");
    }
}

void camp_invisibility_to_animals_follows_each_dispatch()
{
    using enum GoldBoxGame;
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, secret_of_the_silver_blades);
    CampaignParty party(original::rules_module({{}, {}, secret_of_the_silver_blades}), creation);
    const auto woodsman = member_with(party, creation, "ranger", "Tamsin");
    const auto companion = member_with(party, creation, "fighter", "Gareth");
    const auto spell_id = original::spell_id(180);
    const auto action_id = "cast:" + spell_id;
    check(party.rest(), "A Secret ranger may prepare a first-level druid spell");
    party.choose_spells(woodsman, {{}, std::vector<std::string>{spell_id}});
    const auto own_actions = party.camp_actions(woodsman);
    const auto companion_actions = party.camp_actions(companion);
    check(std::ranges::find(own_actions, action_id, &rules::CampAction::id) != own_actions.end() &&
              std::ranges::find(companion_actions, action_id, &rules::CampAction::id) ==
                  companion_actions.end(),
          "Only the ranger with a memorized copy can cast from camp");
    party.use_camp_action(woodsman, companion, action_id);
    const auto bytes = encode_campaign(party, nullptr, "animal-ward", secret_of_the_silver_blades);
    party.restore(
        decode_campaign(bytes, *creation, party.rule_module(), "animal-ward", nullptr).party);
    check(
        carries(party.member(companion).character.sheet(), party.member(companion).vitals, 269) &&
            !carries(party.member(woodsman).character.sheet(), party.member(woodsman).vitals, 269),
        "Saving and reopening retains the spell on the chosen companion");
    for (const auto game :
         {pool_of_radiance, curse_of_the_azure_bonds, secret_of_the_silver_blades,
          pools_of_darkness, gateway_to_the_savage_frontier, treasures_of_the_savage_frontier,
          champions_of_krynn, death_knights_of_krynn, dark_queen_of_krynn, unlimited_adventures})
    {
        const auto rules = original::rules_module({{}, {}, game});
        // A prepared copy isolates the native dispatch from the title's learning rules.
        auto ranger = original_character(game, "fighter", "lawful_good", 151);
        const auto subject = ranger;
        const auto id = original::spell_id(180);
        ranger.prepared_spells = {id};
        rules::VitalState own{ranger.hit_points}, other{subject.hit_points};
        const std::string action = "cast:" + id;
        const auto menu = rules->camp_actions(ranger, own);
        const bool offered = std::ranges::find(menu, action, &rules::CampAction::id) != menu.end();
        check(offered == (game != pool_of_radiance), "The later native tables offer spell 80");
        if (!offered)
        {
            continue;
        }
        RandomState random{29};
        rules->use_camp_action(ranger, own, subject, other, action, random);
        check(rules->camp_actions(ranger, own).empty(), "Casting spends one memorized copy");
        if (game == champions_of_krynn)
        {
            check(other.resources.empty(), "Champions dispatches an empty spell 80 handler");
            continue;
        }
        const int code =
            game == death_knights_of_krynn ? original::canonical_effect(69, game) : 269;
        const auto effects = original::carried_state(other.resources, game).conditions;
        const auto found = std::ranges::find(effects, code, &original::Effect::code);
        check(found != effects.end() && found->minutes >= 10 && !carries(ranger, own, code),
              "The selected member carries the spell's native effect into combat");
        const auto duration = static_cast<unsigned>(found->minutes);
        rules->pass_time(other, subject, 0, duration - 1);
        check(carries(subject, other, code),
              "Animal invisibility lasts through its penultimate minute");
        rules->pass_time(other, subject, duration - 1, duration);
        check(!carries(subject, other, code), "Animal invisibility expires at the native minute");
    }
}

// Unlimited Adventures' rot as the clock passes (effects.c, fx_rotting):
// each month takes 2 Charisma, never below 3, which the clock's change takes
// off the sheet, and the last month leaves the member dead; a cure takes the
// rot, not the Charisma lost.
void the_kits_rot_takes_charisma_month_by_month()
{
    const auto module = original::rules_module();
    const auto ua = GoldBoxGame::unlimited_adventures;
    auto member = original_character(ua, "fighter", "lawful_good", 97);
    member.scores[rules::Ability::charisma] = member.base[rules::Ability::charisma] = 9;
    constexpr int month = 43200;
    // Two months to rot, its strength the months by 32s (1d6 x 32 + 31).
    auto rotting =
        left_with(member, {{50, 14400, 255, true}, {original::kit_rotting, month, 95, true}});
    const auto charisma = [&]
    {
        return member.scores[rules::Ability::charisma];
    };
    const auto take_the_clock = [&](std::uint64_t from, std::uint64_t to)
    {
        module->pass_time(rotting, member, from, to);
        for (const auto &change : module->clock_changes(member, rotting, from, to))
        {
            check(module->advance_character(member, rotting, change), "The rot's change is kept");
        }
    };
    take_the_clock(0, month - 1);
    check(charisma() == 9 && carries(member, rotting, 50) &&
              carries(member, rotting, original::kit_rotting),
          "Before its first month the rot takes nothing, and still stops healing");
    take_the_clock(month - 1, month);
    check(charisma() == 7 && !rotting.dead && carries(member, rotting, original::kit_rotting) &&
              !carries(member, rotting, original::charisma_rotted),
          "A month on it has taken 2 Charisma");
    take_the_clock(month, 2 * month);
    check(charisma() == 5 && rotting.dead && !carries(member, rotting, original::kit_rotting),
          "At its last month it takes 2 more and the member's life");

    auto lowly = original_character(ua, "fighter", "lawful_good", 97);
    lowly.scores[rules::Ability::charisma] = lowly.base[rules::Ability::charisma] = 4;
    auto long_rot = left_with(lowly, {{original::kit_rotting, month, 6 * 32 + 31, true}});
    module->pass_time(long_rot, lowly, 0, 3 * month);
    for (const auto &change : module->clock_changes(lowly, long_rot, 0, 3 * month))
    {
        check(module->advance_character(lowly, long_rot, change), "The rot's change is kept");
    }
    check(lowly.scores[rules::Ability::charisma] == 3 && !long_rot.dead &&
              carries(lowly, long_rot, original::kit_rotting),
          "Three months at once take Charisma to 3, and no lower");
    RandomState random{101};
    module->temple_service(long_rot, lowly, rules::TempleService::cure_disease, random);
    check(!carries(lowly, long_rot, original::kit_rotting) &&
              lowly.scores[rules::Ability::charisma] == 3,
          "Cure Disease takes the rot, not the Charisma it took");

    // The campaign's clock plays it: a month on the road, the rot's last.
    const std::shared_ptr<const rules::CharacterRules> kit_rules =
        original::character_rules(original::default_aging, ua);
    CampaignParty party(original::rules_module({{}, {}, ua}), kit_rules);
    const auto id = party.add_pc(made_fighter(kit_rules));
    auto state = party.state();
    auto &rotter = *std::ranges::find(state.roster, id, &PartyMember::id);
    rotter.vitals = left_with(rotter.character.sheet(), {{original::kit_rotting, month, 31, true}});
    const int before = rotter.character.sheet().scores[rules::Ability::charisma];
    party.restore(std::move(state));
    party.advance_time(std::chrono::minutes{month});
    check(party.member(id).vitals.dead &&
              party.member(id).character.sheet().scores[rules::Ability::charisma] ==
                  std::max(before - 2, 3),
          "A month on the road, the rot's last takes 2 Charisma and the member's life");
}

void girdle_hit_points()
{
    original::Content content;
    content.game = GoldBoxGame::curse_of_the_azure_bonds;
    content.item_types.resize(64);
    const auto module = original::rules_module(content);
    por::ItemRecord record;
    record.type = 1;
    record.effect_codes = {0, 0, 0x86};
    record.write_item_fields();
    const std::array gear{por::original_item_key(record)};
    const auto verify = [&](original::ClassLevels levels, int bonus, int gain)
    {
        rules::CharacterSheet sheet;
        sheet.identity = original::identity(content.game);
        sheet.original.emplace();
        sheet.original->rolled_hit_points = 40;
        sheet.original->class_levels = levels;
        sheet.base[rules::Ability::constitution] = sheet.scores[rules::Ability::constitution] = 16;
        sheet.hit_points = 40 + bonus;
        rules::VitalState state{};
        state.hit_points = 20;
        auto restored = sheet;
        module->apply_gear_hit_points(sheet, &state, {}, gear);
        check(sheet.hit_points == 40 + bonus + gain && state.hit_points == 20 + gain,
              "Wearing the girdle retains damage");
        module->apply_gear_hit_points(restored, nullptr, {}, gear);
        check(restored.hit_points == sheet.hit_points, "Replay restores the worn maximum");
        module->apply_gear_hit_points(sheet, &state, gear, {});
        check(sheet.hit_points == 40 + bonus && state.hit_points == 20,
              "Removing reverses the bonus");
        state.hit_points = 1;
        module->apply_gear_hit_points(restored, &state, gear, {});
        check(state.hit_points == 0, "Removing the girdle cannot take HP below zero");
    };
    verify({0, 0, 12}, 18, 9);
    verify({4, 0, 4}, 8, 2);
    verify({0, 0, 0, 0, 1}, 4, 2);
}

void readied_weapons_survive_entering_combat()
{
    constexpr std::uint8_t sword_type = 36, dagger_type = 8;
    std::vector<por::ItemTemplate> types(256);
    for (const auto type : {sword_type, dagger_type})
    {
        types[type].class_restrictions = 0xFF;
        types[type].hands = 1;
        types[type].small_medium_damage = {1, 4, 0};
        types[type].large_damage = {1, 4, 0};
    }
    por::CharacterRecord kobold;
    kobold.name = "Kobold";
    kobold.max_hit_points = 10;
    kobold.base_thac0 = 20;
    kobold.base_armor_class = 7;
    kobold.base_movement = 1;
    kobold.base_attacks[0] = {2, {1, 4, 0}};
    original::Content content{{}, types};
    content.bestiary.emplace("MON2CHA.DAX:0", original::combatant_from_record(kobold, {}));
    const std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    const auto party = std::make_shared<CampaignParty>(original::rules_module(content), creation);
    const auto dwarf = member_with(*party, creation, "fighter", "Brok", "dwarf");
    const auto half_elf =
        member_with(*party, creation, "cleric_fighter_magic_user", "Tanis", "half_elf");
    const auto fighter_thief = member_with(*party, creation, "fighter_thief", "Barak", "dwarf");
    const auto sword = original_item(types, sword_type, 60);
    const auto dagger = original_item(types, dagger_type, 10);
    const std::array members{dwarf, half_elf, fighter_thief};
    const std::array weapons{sword, dagger, sword};
    std::array<std::uint64_t, members.size()> readied{};
    for (std::size_t i = 0; i < members.size(); ++i)
    {
        // Give each member an unready backup to distinguish the equipped weapon.
        (void)carried(*party, members[i], weapons[i].stored.type == sword_type ? dagger : sword);
        readied[i] = carried(*party, members[i], weapons[i]);
        party->equip(members[i], readied[i], rules::EquipmentOperation::equip);
    }
    const auto save = encode_campaign(*party, nullptr, "ready-gear");
    const auto verify_start = [&](const std::shared_ptr<CampaignParty> &ready_party)
    {
        CampaignEncounter encounter;
        encounter.field.geometry = {12, 8, std::vector<rules::Terrain>(96, rules::Terrain::open)};
        encounter.enemies.push_back(
            {1000, "MON2CHA.DAX:0", "Kobold", rules::Side::opposition, {8, 1}});
        CombatDemo fight(original::rules_module(content));
        fight.campaign_party(ready_party);
        fight.encounter(std::move(encounter), 5);
        const auto state = fight.combat().snapshot();
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            check(ready_party->member(members[i]).equipped == std::vector{readied[i]},
                  "Exactly the intended weapon is equipped when combat begins");
            const auto combatant =
                std::ranges::find(state.combatants, members[i], &rules::CombatantView::id);
            check(combatant != state.combatants.end() &&
                      combatant->weapon_in_hand == por::original_item_key(weapons[i].stored) &&
                      !combatant->weapon_in_hand_name.empty(),
                  "The battlefield reports the equipped weapon at the start of combat");
        }
    };
    verify_start(party);
    const auto restored =
        std::make_shared<CampaignParty>(original::rules_module(content), creation);
    restored->restore(
        decode_campaign(save, *creation, restored->rule_module(), "ready-gear", nullptr).party);
    verify_start(restored);
}

// Readying mid-fight (viewchar.pas, ToggleReadyItem; charhlp.pas,
// RecalcStats): a party member puts its sword away and readies its bow,
// which its hands did not leave room for, and shoots; the fight keeps it
// through a save, and the inventory keeps what it readied. A monster readies
// the shield it carries (combatai.pas, EquipWeaponAndArmor).
void items_are_readied_mid_fight()
{
    std::vector<por::ItemTemplate> types(256);
    constexpr std::uint8_t sword = 36, bow = 41, shield = 59, ring = 69;
    for (const auto type : {sword, bow, shield, ring})
    {
        types[type].class_restrictions = 0xFF;
    }
    types[sword].hands = 1;
    types[sword].small_medium_damage = {1, 8, 0};
    types[sword].large_damage = {1, 12, 0};
    types[bow].hands = 2;
    types[bow].range = 8;
    types[bow].rate_of_fire = 2;
    types[bow].small_medium_damage = {1, 6, 0};
    namespace bit = por::item_property;
    types[bow].properties = bit::fires_arrows | bit::fires_ammunition | bit::dexterity_missile;
    types[shield].worn_location = 1;
    types[shield].hands = 1;
    types[shield].protection_raw = 0x81;
    types[ring].worn_location = 9;

    por::CharacterRecord kobold;
    kobold.name = "KOBOLD";
    kobold.max_hit_points = 40;
    kobold.base_thac0 = 20;
    kobold.base_armor_class = 7;
    kobold.base_movement = 1;
    kobold.base_attacks[0] = {2, {1, 4, 0}};
    kobold.item_limit = 0xFF;
    original::Content content{{}, types};
    std::array<std::uint8_t, 63> raw{};
    raw[46] = shield;
    const original::CarriedItem kobold_shield{por::decode_items(raw)->front(), types[shield]};
    const std::array kobold_items{kobold_shield};
    content.bestiary.emplace("MON2CHA.DAX:0",
                             original::combatant_from_record(kobold, kobold_items));
    content.gear.emplace("MON2CHA.DAX:0", original::MonsterGear{kobold, {kobold_shield}});

    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(content), creation);
    const auto archer = member_with(party, creation, "fighter", "Robin");
    const auto blade = carried(party, archer, original_item(types, sword, 60));
    const auto longbow = carried(party, archer, original_item(types, bow, 30));
    // A Ring of Fire Resistance: its special byte's handler 129 lays effect
    // 61, the fight's 661.
    auto fire_ring = original_item(types, ring, 1);
    fire_ring.stored.effect_codes = {0, 61, 0x81};
    fire_ring.stored.raw[61] = 61;
    fire_ring.stored.raw[62] = 0x81;
    const auto ring_id = carried(party, archer, fire_ring);
    party.equip(archer, blade, rules::EquipmentOperation::equip);
    const auto &names = party.member(archer).character.inventory();
    const auto sword_name = names.find(blade)->get().name;
    const auto bow_name = names.find(longbow)->get().name;
    const auto ring_name = names.find(ring_id)->get().name;

    const auto module = original::rules_module(content);
    rules::Encounter encounter;
    encounter.battlefield = {12, 6, std::vector<rules::Terrain>(72, rules::Terrain::open)};
    encounter.participants = party.participants();
    rules::Participant target;
    target.id = 1000;
    target.definition = "MON2CHA.DAX:0";
    target.name = "Kobold";
    target.side = rules::Side::opposition;
    target.cell = {6, 1};
    encounter.participants.push_back(target);
    party.begin_combat();
    auto session = module->create(encounter, 5);
    const auto started = session->snapshot();
    const auto kobold_ac =
        std::ranges::find(started.combatants, rules::EntityId{1000}, &rules::CombatantView::id)
            ->armor_class;
    bool readied = false, kobold_acted = false;
    for (int step = 0; step < 40 && !readied; ++step)
    {
        if (session->snapshot().actor != archer)
        {
            const auto commands = session->legal_commands();
            const auto quick =
                std::ranges::find(commands, std::string("quick"), &rules::Command::verb);
            check(session->submit(*quick), "The kobold takes its turn");
            kobold_acted = true;
            continue;
        }
        const auto movement_left = [&]
        {
            const auto state = session->snapshot();
            return std::ranges::find(state.combatants, archer, &rules::CombatantView::id)
                ->movement_feet;
        };
        const int before_readying = movement_left();
        check(session->submit(*offered_for(*session, "unready", sword_name)),
              "The sword is put away");
        const auto ready_bow = offered_for(*session, "ready", bow_name);
        check(ready_bow && ready_bow->inventory_id == longbow && session->submit(*ready_bow),
              "The action for the bow's inventory item readies it");
        check(session->snapshot().actor == archer && movement_left() == before_readying,
              "The fighter can change weapons without spending movement or ending their turn");
        const auto fire_resistant = [&]
        {
            const auto now = session->snapshot();
            const auto &view =
                *std::ranges::find(now.combatants, archer, &rules::CombatantView::id);
            const auto numbers = original::Combatant::decode(view.persistent.resources);
            return numbers && std::ranges::find(numbers->effects, 661, &original::Effect::code) !=
                                  numbers->effects.end();
        };
        check(!fire_resistant() && session->submit(*offered_for(*session, "ready", ring_name)) &&
                  fire_resistant(),
              "A ring readied mid-fight lays its effect on its wearer");
        check(session->submit(*offered_for(*session, "unready", ring_name)) && !fire_resistant(),
              "Put away, it takes its effect with it");
        readied = true;
    }
    check(readied, "The archer's turn came");
    const auto shoots =
        std::ranges::any_of(session->legal_commands(),
                            [](const rules::Command &command)
                            {
                                return command.verb == "ranged" && command.target == 1000;
                            });
    check(shoots, "With its bow readied it shoots");
    const auto restored = module->restore(session->save());
    check(offered_for(*restored, "unready", bow_name).has_value(), "A save keeps the bow readied");
    bool logged_hit = false, logged_miss = false;
    for (int step = 0; step < 20 && !(logged_hit && logged_miss); ++step)
    {
        const auto before = restored->snapshot();
        const auto commands = restored->legal_commands();
        const auto shot =
            std::ranges::find_if(commands,
                                 [](const auto &command)
                                 {
                                     return command.verb == "ranged" && command.target == 1000;
                                 });
        if (shot == commands.end())
        {
            const auto next = std::ranges::find(commands, "end", &rules::Command::verb);
            check(next != commands.end() && restored->submit(*next),
                  "The practice fight continues after " + before.log_entries.back().english);
            continue;
        }
        check(restored->submit(*shot), "Fire the readied bow");
        const auto after = restored->snapshot();
        bool rolled_to_hit = false;
        for (std::size_t i = before.log_entries.size(); i < after.log_entries.size(); ++i)
        {
            const auto &message = after.log_entries[i].message;
            if (message.source.starts_with("{attacker} rolls {roll} on d20"))
            {
                const auto number = [&](std::string_view name)
                {
                    return std::stoi(
                        std::ranges::find(message.arguments, name, &rules::MessageArgument::name)
                            ->value);
                };
                check(number("roll") >= 1 && number("roll") <= 20 &&
                          number("roll") + number("modifier") == number("total"),
                      "The combat history records the natural roll and adjusted total");
                rolled_to_hit = true;
            }
            else if (message.source == "{attacker} misses {name}.")
            {
                check(rolled_to_hit, "The missed shot follows its attack roll");
                rolled_to_hit = false;
                logged_miss = true;
            }
            else if (message.source == "{attacker} hits {name} for {damage}.")
            {
                check(rolled_to_hit && message.detail.starts_with(" (1d6: ") &&
                          message.detail.find(" = ") != std::string::npos,
                      "The hit follows its attack roll and shows the bow's actual damage die");
                rolled_to_hit = false;
                logged_hit = true;
            }
        }
    }
    check(logged_hit && logged_miss, "The fight records both a hit and a miss with their rolls");
    for (int step = 0; step < 40 && !kobold_acted; ++step)
    {
        const auto commands = session->legal_commands();
        const bool kobold_turn = session->snapshot().actor == 1000;
        const auto next = std::ranges::find(commands, std::string(kobold_turn ? "quick" : "end"),
                                            &rules::Command::verb);
        check(session->submit(*next), "The fight goes on");
        kobold_acted = kobold_turn;
    }
    const auto snapshot = session->snapshot();
    const auto &view = *std::ranges::find(snapshot.combatants, archer, &rules::CombatantView::id);
    check(view.readied_items && *view.readied_items == std::vector{longbow},
          "The fight reports the bow readied");
    const auto &monster =
        *std::ranges::find(snapshot.combatants, rules::EntityId{1000}, &rules::CombatantView::id);
    check(monster.armor_class == kobold_ac - 1, "The kobold readied its shield on its turn");
    party.apply_combat(snapshot);
    party.end_combat();
    const auto &equipped = party.member(archer).equipped;
    check(std::ranges::find(equipped, longbow) != equipped.end() &&
              std::ranges::find(equipped, blade) == equipped.end(),
          "The inventory keeps the bow readied and the sword put away");
}

// An Unlimited Adventures black pudding's acid (the kit's 186, docs/PROJECT-REFERENCE.md,
// Monsters' effects): each blow on a member in armor eats a plus off the armor
// and does no harm, then dissolves the armor; the inventory keeps what the
// fight leaves of it.
void a_black_pudding_eats_armor()
{
    std::vector<por::ItemTemplate> types(256);
    constexpr std::uint8_t chain_mail = 34;
    types[chain_mail].class_restrictions = 0xFF;
    types[chain_mail].worn_location = 2;
    types[chain_mail].protection_raw = 0x85;
    por::CharacterRecord record;
    record.name = "BLACK PUDDING";
    record.max_hit_points = 200;
    record.base_thac0 = -20;
    record.base_armor_class = 6;
    record.base_movement = 12;
    record.base_attacks[0] = {2, {3, 8, 0}};
    auto pudding = original::combatant_from_record(record);
    pudding.effects.push_back({186 + original::kit_effect_offset, 0, 255, false});
    original::Content content{{}, types};
    content.bestiary.emplace("MON2CHA.DAX:0", pudding);

    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(content), creation);
    const auto knight = member_with(party, creation, "fighter", "Gareth");
    auto mail = original_item(types, chain_mail, 300);
    mail.stored.magic_bonus = 1;
    mail.stored.raw[50] = 1;
    const auto armor = carried(party, knight, mail);
    party.equip(knight, armor, rules::EquipmentOperation::equip);

    const auto module = original::rules_module(content);
    rules::Encounter encounter;
    encounter.battlefield = {12, 6, std::vector<rules::Terrain>(72, rules::Terrain::open)};
    encounter.participants = party.participants();
    rules::Participant target;
    target.id = 1000;
    target.definition = "MON2CHA.DAX:0";
    target.name = "Pudding";
    target.side = rules::Side::opposition;
    target.cell = {6, 1};
    encounter.participants.push_back(target);
    party.begin_combat();
    auto session = module->create(encounter, 7);
    const auto logged = [&session](std::string_view source)
    {
        return std::ranges::count(session->snapshot().log_entries, source,
                                  [](const rules::LogEntry &entry)
                                  {
                                      return std::string_view(entry.message.source);
                                  });
    };
    const auto play_until = [&](std::string_view source)
    {
        for (int step = 0; step < 200 && logged(source) == 0; ++step)
        {
            const auto commands = session->legal_commands();
            const bool pudding_acts = session->snapshot().actor == 1000;
            const auto next = std::ranges::find(
                commands, std::string(pudding_acts ? "quick" : "end"), &rules::Command::verb);
            check(session->submit(*next), "The fight goes on");
        }
    };
    const auto hit_points = party.member(knight).vitals.hit_points;
    const auto knight_view = [&]
    {
        const auto snapshot = session->snapshot();
        return *std::ranges::find(snapshot.combatants, knight, &rules::CombatantView::id);
    };
    play_until("{name} is dissolving {target}'s armor!");
    check(knight_view().hit_points == hit_points, "The blow spends itself on the armor");
    party.apply_combat(session->snapshot());
    const auto eaten = por::item_of_original_key(
        party.member(knight).character.inventory().find(armor)->get().definition_id);
    check(eaten && eaten->magic_bonus == 0 &&
              party.member(knight).item_sources.at(armor).stored.magic_bonus == 0,
          "The armor keeps the plus the acid left it");
    play_until("{name} dissolves {target}'s armor!");
    party.apply_combat(session->snapshot());
    party.end_combat();
    check(!party.member(knight).character.inventory().find(armor),
          "Armor with no plus left dissolves");
}

// A member made under the party's original rules, as a player makes one.
MemberId original_member(CampaignParty &party, std::string_view profession, std::string name,
                         std::uint64_t seed = 30)
{
    return test::add_original_character(party, party.character_rules(),
                                        {seed, "human", profession, std::move(name)});
}

// The value LOAD CHARACTER gives the record's byte `offset`.
std::uint16_t record_field(const CampaignParty &party, unsigned slot, unsigned offset)
{
    const auto reply = por::party_character_reply(party, PartySlot{slot});
    const auto found = std::ranges::find(
        reply.writes, por::EclAddress(static_cast<std::uint16_t>(0x6B00 + offset)),
        &por::EclMemoryWrite::address);
    check(found != reply.writes.end(), "LOAD CHARACTER writes the record's byte");
    return found->value;
}

// Pool of Radiance's BashDoor forces a barred door, a wizard lock, on its own
// column: Strength 18/91 and up only, from 1 in 6 to always; an ordinary
// door keeps the open-doors table's chance.
void wizard_locks_bash_on_the_barred_column()
{
    for (const auto game :
         {GoldBoxGame::pool_of_radiance, GoldBoxGame::curse_of_the_azure_bonds,
          GoldBoxGame::secret_of_the_silver_blades, GoldBoxGame::gateway_to_the_savage_frontier,
          GoldBoxGame::champions_of_krynn})
    {
        original::Content content;
        content.game = game;
        const auto module = original::rules_module(std::move(content));
        auto sheet = original_character(game, "fighter", "neutral", 41);
        for (const auto &[strength, exceptional, faces, sides] :
             {std::tuple{17, 0, 0U, 6U}, std::tuple{18, 90, 0U, 6U}, std::tuple{18, 91, 1U, 6U},
              std::tuple{18, 99, 1U, 6U}, std::tuple{18, 100, 2U, 6U}, std::tuple{19, 0, 3U, 6U},
              std::tuple{22, 0, 4U, 6U}, std::tuple{23, 0, 5U, 6U}, std::tuple{24, 0, 7U, 8U},
              std::tuple{25, 0, 1U, 1U}})
        {
            sheet.scores[rules::Ability::strength] = strength;
            sheet.original->exceptional_strength = exceptional;
            check(module->check_chance(sheet, {}, {}, rules::Ability::strength, "athletics", 35) ==
                      faces * 100 / sides,
                  "A wizard lock's chance follows the barred column");
            RandomState random{47};
            for (unsigned attempt = 0; attempt < 64; ++attempt)
            {
                const auto before = random.value;
                const auto roll = module->roll_ability_check_against(
                    sheet, {}, {}, rules::Ability::strength, "athletics", 35, random);
                check((faces && sides > 1) || random.value == before,
                      "Automatic and impossible Bash spend no die");
                check((roll.total >= 35) == (faces && roll.die <= static_cast<int>(faces)),
                      "A wizard lock is forced on the barred column's die");
            }
        }
        sheet.scores[rules::Ability::strength] = 17;
        check(module->check_chance(sheet, {}, {}, rules::Ability::strength, "athletics", 15) == 50,
              "An ordinary door keeps the open-doors table's 3 in 6");
    }
}

// A map of one wizard-locked door: (0,0) east is door code 3.
por::GeoMap wizard_locked_map()
{
    por::GeoMap map;
    map.cells[0].walls[1] = 1;
    map.cells[0].doors[1] = 3;
    map.cells[1].walls[3] = 1;
    map.cells[1].doors[3] = 1;
    return map;
}

std::shared_ptr<const por::EclProgram> synthetic_program(std::vector<std::uint8_t> body)
{
    std::vector<std::uint8_t> bytes{0, 0};
    for (int n = 0; n < 5; ++n)
    {
        bytes.insert(bytes.end(), {1, 1, 0x15, 0x99});
    }
    bytes.push_back(0);
    bytes.insert(bytes.end(), body.begin(), body.end());
    return std::make_shared<const por::EclProgram>(por::EclProgram::decode(bytes, "test event"));
}

void settle_event(por::RolfTourSession &town)
{
    for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
    {
        town.advance(.5);
    }
}

// The party faces the wizard lock east of its square, a step from it.
std::unique_ptr<por::RolfTourSession> before_the_lock(const std::shared_ptr<CampaignParty> &party)
{
    auto town = std::make_unique<por::RolfTourSession>(
        wizard_locked_map(), synthetic_program({0}), std::array<Image, 3>{}, 0x9914,
        por::WallArtSet{}, std::make_shared<por::PhlanResources>());
    town->campaign_party(party);
    settle_event(*town);
    town->explore(por::ExplorationCommand::turn_right);
    return town;
}

// Steps into the lock and answers its menu with `choice`: the choices it
// offered, and whether the party got through.
std::pair<std::vector<std::string>, bool> try_the_lock(por::RolfTourSession &town,
                                                       std::string_view choice)
{
    town.explore(por::ExplorationCommand::forward);
    settle_event(town);
    const auto &s = town.snapshot();
    check(s.dialogue == "Wizard locked.", "The door is wizard locked");
    auto offered = s.choices;
    const auto chosen = std::ranges::find(offered, choice);
    check(chosen != offered.end(), "The lock offers the choice");
    town.choose(s.continue_ticket, static_cast<std::size_t>(chosen - offered.begin()));
    settle_event(town);
    return {std::move(offered), town.snapshot().pose.x == 1};
}

// Under the original rules only a member of Strength 18/91 and up forces a
// wizard lock, and a weaker member who tries takes Bash away there until
// the party moves; Pick never opens one (explore.pas, BashDoor and
// ResolveMovement).
void pool_wizard_locks_open_to_great_strength()
{
    const std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    const auto strong_party = [&]
    {
        auto party = std::make_shared<CampaignParty>(original::rules_module(), creation);
        const auto fighter = original_member(*party, "fighter", "Strong");
        test::modify_to_the_highest(*party, fighter);
        return std::pair{party, fighter};
    };
    const auto [strong, fighter] = strong_party();
    const auto &sheet = strong->member(fighter).character.sheet();
    check(sheet.scores[rules::Ability::strength] == 18 &&
              sheet.original->exceptional_strength == 100,
          "The fighter has Strength 18/00");
    bool forced = false;
    for (unsigned tries = 0; tries < 40 && !forced; ++tries)
    {
        auto town = before_the_lock(strong);
        const auto [offered, through] = try_the_lock(*town, "Bash");
        check(offered == std::vector<std::string>{"Bash", "Exit"},
              "A strong party is offered Bash at the wizard lock");
        forced = through;
        if (!forced)
        {
            check(try_the_lock(*town, "Exit").first == std::vector<std::string>{"Bash", "Exit"},
                  "A strong party may Bash again");
        }
    }
    check(forced, "Strength 18/00 forces a wizard lock");

    const auto mixed = strong_party().first;
    (void)original_member(*mixed, "magic_user", "Weak");
    bool closed = false;
    for (unsigned tries = 0; tries < 40 && !closed; ++tries)
    {
        auto town = before_the_lock(mixed);
        if (try_the_lock(*town, "Bash").second)
        {
            continue;
        }
        check(try_the_lock(*town, "Exit").first == std::vector<std::string>{"Exit"},
              "A weak member's Bash takes Bash away at the wizard lock");
        closed = true;
    }
    check(closed, "The mixed party fails to force the lock at least once");

    auto thieves = std::make_shared<CampaignParty>(original::rules_module(), creation);
    (void)original_member(*thieves, "thief", "Sly");
    for (unsigned tries = 0; tries < 20; ++tries)
    {
        auto town = before_the_lock(thieves);
        check(!try_the_lock(*town, "Pick").second, "No Pick opens a wizard lock");
    }
}

void shipped_wizard_locks_follow_the_native_party_order()
{
    using G = GoldBoxGame;
    using D = por::MapDirection;
    for (const auto &[game, district, pose] :
         {std::tuple{G::curse_of_the_azure_bonds, 1U, por::PartyPose{12, 5, D::east}},
          std::tuple{G::secret_of_the_silver_blades, 68U, por::PartyPose{1, 13, D::east}},
          std::tuple{G::gateway_to_the_savage_frontier, 2U, por::PartyPose{8, 4, D::east}},
          std::tuple{G::champions_of_krynn, 68U, por::PartyPose{5, 8, D::west}}})
    {
        const auto folder = test::installed_game_folder(game);
        if (folder.empty())
        {
            continue;
        }
        auto world = load_campaign(folder, game);
        auto data = std::make_shared<por::PhlanResources>(*world.resources());
        data->opening_script.reset();
        const auto &map = *data->districts.at(district)->map;
        check(map.at(pose.x, pose.y).doors[por::index(pose.facing)] == 3,
              "The shipped face is wizard-held");
        const auto memory = por::ecl_memory(game);
        const auto address = memory.origin + 20;
        std::vector<std::uint8_t> bytes(memory.record_header_size, 0);
        for (int n = 0; n < 5; ++n)
        {
            bytes.insert(bytes.end(), {1, 1, static_cast<std::uint8_t>(address),
                                       static_cast<std::uint8_t>(address >> 8)});
        }
        bytes.push_back(0);
        auto event =
            std::make_shared<por::EclProgram>(por::EclProgram::decode(bytes, "door", game));
        std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, game);
        auto party = std::make_shared<CampaignParty>(
            original::rules_module(load_original_content(folder, game)), creation);
        auto veteran = [&](std::string name, int strength)
        {
            auto sheet = original_character(game, "fighter", "neutral", 71);
            sheet.name = std::move(name);
            sheet.scores[rules::Ability::strength] = sheet.base[rules::Ability::strength] =
                strength;
            // Use a saved veteran's actual first ability field. Transferring a
            // newly imported PC through the creation screen caps it at 18.
            auto draft = *creation->imported_draft(sheet, 10000);
            auto &record = draft.rules_data;
            const auto first = record.find(' ') + 1;
            record.replace(first, record.find(' ', first) - first, std::to_string(strength));
            return party->add_pc(Character(*creation, draft, {}));
        };
        veteran("First", 12);
        por::RolfTourSession site(map, event, {}, address, {}, data);
        site.campaign_party(party);
        settle_event(site);
        test::TourAccess::enter_indoor_map(site, district);
        test::TourAccess::place(site, pose);
        auto *current = &site;
        const auto prompt = [&]
        {
            check(current->explore(por::ExplorationCommand::forward),
                  "The party tries the shipped door in " + std::string(game_title(game)));
            settle_event(*current);
            return current->snapshot().choices;
        };
        const auto choose = [&](std::string_view label)
        {
            const auto &choices = current->snapshot().choices;
            const auto found = std::ranges::find(choices, label);
            check(found != choices.end(), std::string(game_title(game)) + " door offers " +
                                              std::string(label) + " " +
                                              current->snapshot().dialogue);
            current->choose(current->snapshot().continue_ticket, found - choices.begin());
            settle_event(*current);
        };
        prompt();
        choose("Bash");
        const auto after_failure = prompt();
        check(std::ranges::find(after_failure, "Bash") == after_failure.end(),
              "Weak member closes Bash until movement");
        choose("Exit");
        const por::PartyPose nearby{0, 0, D::east};
        // A successful step anywhere resets the native door options.
        bool moved = false;
        for (unsigned y = 0; y < map.height && !moved; ++y)
        {
            for (unsigned x = 0; x < map.width && !moved; ++x)
            {
                if (map.at(x, y).doors[por::index(nearby.facing)] == 1)
                {
                    test::TourAccess::place(site, {x, y, nearby.facing});
                    site.explore(por::ExplorationCommand::forward);
                    settle_event(site);
                    moved = site.snapshot().pose.x != x;
                }
            }
        }
        check(moved, "A step resets Bash");
        test::TourAccess::place(site, pose);
        veteran("Second", 25);
        prompt();
        choose("Bash");
        check(site.snapshot().door_opened && site.snapshot().pose != pose &&
                  site.snapshot().door_checks.size() >= 2,
              "The later strong member opens both faces in " + std::string(game_title(game)));
        const auto race = krynn_game(game) ? "krynn_human" : "human";
        member_with(*party, creation, "thief", "Locksmith", race);
        const auto mage =
            test::add_original_character(*party, creation, {29, race, "magic_user", "Opener"});
        auto checkpoint = party->checkpoint();
        auto &reader = *std::ranges::find(checkpoint.roster, mage, &PartyMember::id);
        auto previous = *original::Combatant::decode(
            party->rule_module().character_profile(reader.character.sheet(), {}).data);
        previous.spells = {31};
        reader.vitals.resources = previous.encode();
        party->restore(std::move(checkpoint));
        por::RolfTourSession locked(map, event, {}, address, {}, data);
        locked.campaign_party(party);
        settle_event(locked);
        current = &locked;
        test::TourAccess::enter_indoor_map(locked, district);
        test::TourAccess::place(locked, pose);
        prompt();
        choose("Pick");
        const auto options = prompt();
        check(std::ranges::find(options, "Pick") == options.end(),
              "Wizard lock suppresses Pick after one try");
        choose("Knock");
        check(locked.snapshot().pose != pose && !party->can_try_door(DoorMethod::knock),
              "One Knock spends one memorized spell and passes the door");
        test::TourAccess::place(locked, pose);
        prompt();
        choose("Exit");
        check(locked.snapshot().pose == pose, "Knock leaves the wizard lock in place");
    }
}

// The record's thief skills are eight bytes from 0xA5 in the original's
// order; Pool of Radiance's 0xA5, which only Kovel Mansion's lock reads,
// holds open locks (DEVIATIONS.md).
void scripts_read_each_thief_skill()
{
    using original::ThiefSkill;
    const auto read_skills = []
    {
        auto party =
            std::make_shared<CampaignParty>(original::rules_module(), original::character_rules());
        const auto thief = original_member(*party, "thief", "Sly");
        const auto skills = party->member(thief).character.sheet().original->thief_skills;
        std::array<unsigned, 8> fields{};
        for (unsigned n = 0; n < 8; ++n)
        {
            fields[n] = record_field(*party, 0, 0xA5 + n);
        }
        return std::tuple{party, skills, fields};
    };
    const auto chance = [](const std::array<int, 8> &skills, ThiefSkill skill)
    {
        return static_cast<unsigned>(std::max(original::skill_chance(skills, skill), 0));
    };
    const auto [pool_party, pool_skills, pool] = read_skills();
    check(chance(pool_skills, ThiefSkill::find_remove_traps) !=
              chance(pool_skills, ThiefSkill::open_locks),
          "The thief's traps and locks chances differ");
    check(pool[0] == chance(pool_skills, ThiefSkill::open_locks) &&
              pool[1] == chance(pool_skills, ThiefSkill::open_locks) &&
              pool[2] == chance(pool_skills, ThiefSkill::find_remove_traps) &&
              pool[3] == chance(pool_skills, ThiefSkill::move_silently) &&
              pool[4] == chance(pool_skills, ThiefSkill::hide_in_shadows) &&
              pool[5] == chance(pool_skills, ThiefSkill::hear_noise) &&
              pool[6] == chance(pool_skills, ThiefSkill::climb_walls) &&
              pool[7] == chance(pool_skills, ThiefSkill::read_languages),
          "Each byte holds its own skill, Pool's lock byte open locks");
    const auto traps =
        por::check_party(*pool_party, por::EclAddress{0x6BA7}, 0, GoldBoxGame::pool_of_radiance);
    check(traps[0] == pool[2] && traps[1] == pool[2] && traps[2] == pool[2],
          "CHECK PARTY reads find/remove traps at 0xA7");
}

// LOAD CHARACTER gives the petrification save (0x9B), which Valjevo
// Castle's trap door rolls, and the current movement (0x11B), which its well
// slows a swimmer by; a status of 87h written back turns the member to stone.
void scripts_read_the_save_and_movement_and_stone()
{
    auto party =
        std::make_shared<CampaignParty>(original::rules_module(), original::character_rules());
    const auto fighter = original_member(*party, "fighter", "Gareth");
    const auto &sheet = party->member(fighter).character.sheet();
    check(std::cmp_equal(record_field(*party, 0, 0x9B), sheet.original->saving_throws[1]),
          "0x9B holds the petrification save");
    const auto movement = original::Combatant::decode(party->profile(fighter).data)->movement;
    check(movement == 12 && std::cmp_equal(record_field(*party, 0, 0x11B), movement),
          "0x11B holds the original's movement");
    check(por::check_party(*party, por::EclAddress{0x6C1B}, 0, GoldBoxGame::pool_of_radiance)[0] ==
              12,
          "CHECK PARTY reads the same movement");
    check(por::member_movement(*party, fighter) == 12,
          "An encounter's flight compares the original's movement, not twice it");
    auto curse = std::make_shared<CampaignParty>(
        original::rules_module(),
        original::character_rules(original::default_aging, GoldBoxGame::curse_of_the_azure_bonds));
    const auto curse_fighter = original_member(*curse, "fighter", "Tarl");
    check(por::member_movement(*curse, curse_fighter) == 12,
          "Every game's original-rules character moves 12, as its record holds it");

    // On a Look: SAVE 87h to the status; LOAD CHARACTER 128 stores the record.
    const auto stoning = synthetic_program({9, 0, 0x87, 1, 0x00, 0x6C, 10, 0, 128, 0});
    por::RolfTourSession town({}, stoning, {}, 0x9914, {}, std::make_shared<por::PhlanResources>());
    town.campaign_party(party);
    settle_event(town);
    town.explore(por::ExplorationCommand::look);
    settle_event(town);
    const auto &vitals = party->member(fighter).vitals;
    check(vitals.description == original::stoned_description && vitals.hit_points == 0 &&
              !vitals.dead,
          "A status of 87h turns the member to stone");
    check(party->temple_service_helps(fighter, rules::TempleService::stone_to_flesh),
          "Stone to Flesh can bring the statue back");
}

// Pool of Radiance's Restoration raises the class the original chooses
// (magic.pas, SpellRestoration): of those at the lowest level, the one whose
// next level needs least, whichever class was drained. A fighter 3 drained
// from magic-user 4 to 3 is restored as a fighter 4.
void pool_restoration_raises_the_original_class()
{
    const auto module = original::rules_module();
    auto sheet = original_character(GoldBoxGame::pool_of_radiance, "fighter", "neutral", 41);
    auto &numbers = *sheet.original;
    constexpr auto fighter = static_cast<std::size_t>(original::ClassSlot::fighter);
    constexpr auto magic_user = static_cast<std::size_t>(original::ClassSlot::magic_user);
    numbers.class_levels = {};
    numbers.class_levels[fighter] = 3;
    numbers.class_levels[magic_user] = 3;
    numbers.peak_class_levels = numbers.class_levels;
    numbers.peak_class_levels[magic_user] = 4;
    numbers.drained_levels = 1;
    numbers.drained_hit_points = 4;
    const std::array marked{original::Effect{original::restoring}};
    const rules::VitalState state{sheet.hit_points, false, original::rested_state(marked), {}};
    const auto changes = module->lasting_changes(sheet, state);
    check(changes.size() == 1 && changes[0].rules_data.starts_with("restore 2 "),
          "Pool's Restoration raises the fighter, whose next level needs less");
}

// A script's saving throw counts the member's own lasting effects, as a
// fight's does (fxengine.pas, RollSavingThrow): Shield saves 1 better, a
// curse 4 worse.
void script_saves_count_lasting_effects()
{
    const auto module = original::rules_module();
    const auto sheet = original_character(GoldBoxGame::pool_of_radiance, "fighter", "neutral", 43);
    rules::HazardAttack gas{0, 30, 1, 0, "poison"};
    gas.automatic = true;
    gas.original_save = 0;
    const auto saved = [&](const rules::VitalState &before, std::uint64_t seed)
    {
        auto state = before;
        RandomState random{seed};
        return module->hazard_attack(state, sheet, {}, gas, random).saved;
    };
    const rules::VitalState plain{sheet.hit_points, false, {}, {}};
    const auto shielded = left_with(sheet, {{17, 30, 0, false}});
    const auto cursed = left_with(sheet, {{36, 0, 0, false}});
    bool shield_helps = false, curse_hurts = false;
    for (std::uint64_t seed = 1; seed <= 200; ++seed)
    {
        const bool base = saved(plain, seed);
        check(saved(shielded, seed) >= base && saved(cursed, seed) <= base,
              "Shield never saves worse, a curse never better");
        shield_helps = shield_helps || (saved(shielded, seed) && !base);
        curse_hurts = curse_hurts || (!saved(cursed, seed) && base);
    }
    check(shield_helps && curse_hurts, "Shield and a curse change some saves");
}

// PARTY STRENGTH under the original rules is the original's own rating
// (eclvm.pas, EclPartyStrength): each member's cleric and magic-user levels,
// Hit Points, and Armor Class and THAC0 as it stands, the dead among them.
void party_strength_rates_as_the_original()
{
    CampaignParty party(original::rules_module(), original::character_rules());
    const auto cleric = original_member(party, "cleric", "Prior");
    const auto mage = original_member(party, "magic_user", "Mage");
    const auto share = [&](MemberId id, int hit_points)
    {
        const auto numbers = *original::Combatant::decode(party.profile(id).data);
        const auto &levels = party.member(id).character.sheet().original->class_levels;
        return static_cast<unsigned>((levels[0] * 4 + hit_points +
                                      5 * std::max(0, -numbers.armor_class) +
                                      5 * std::max(0, 21 - numbers.thac0) + levels[5] * 8) /
                                     10);
    };
    // A magic-user at 2 Hit Points has THAC0 20: (2 + 5 + 8) / 10 = 1, which
    // a fighter's reading of it, with no magic-user level, makes 0.
    const int cleric_hp = std::min(6, party.member(cleric).character.sheet().hit_points);
    const int mage_hp = std::min(2, party.member(mage).character.sheet().hit_points);
    auto state = party.state();
    for (auto &member : state.roster)
    {
        member.vitals.hit_points = member.id == cleric ? cleric_hp : mage_hp;
    }
    party.restore(state);
    state = party.state();
    check(original::Combatant::decode(party.profile(mage).data)->thac0 == 20 &&
              std::cmp_equal(share(mage, mage_hp), (mage_hp + 13) / 10) &&
              por::party_strength(party) == share(cleric, cleric_hp) + share(mage, mage_hp),
          "The original rates its own classes");
    for (auto &member : state.roster)
    {
        if (member.id == mage)
        {
            member.vitals.dead = true;
            member.vitals.hit_points = 0;
        }
    }
    party.restore(state);
    check(por::party_strength(party) == share(cleric, cleric_hp) + share(mage, 0),
          "The dead are rated too");
}

// Pool of Radiance's camp casts every memorized spell with a camp target
// (magic.pas, CastSpell): Blink and Spiritual Hammer for the next fight,
// Dispel Magic on a member, Friends and Find Traps on the caster, and
// Animate Dead across the party.
void pool_camp_casts_its_own_spells()
{
    const auto module = original::rules_module();
    const auto pool = GoldBoxGame::pool_of_radiance;
    auto mage = original_character(pool, "magic_user", "neutral", 211);
    mage.original->class_levels[static_cast<std::size_t>(original::ClassSlot::magic_user)] = 5;
    mage.prepared_spells = {"magic_user:blink", "magic_user:friends", "magic_user:dispel_magic"};
    auto priest = original_character(pool, "cleric", "lawful_good", 213);
    priest.original->class_levels[static_cast<std::size_t>(original::ClassSlot::cleric)] = 10;
    priest.prepared_spells = {"cleric:find_traps", "cleric:spiritual_hammer", "cleric:dispel_magic",
                              "cleric:animate_dead"};
    rules::VitalState mage_state{mage.hit_points, false, {}, {}};
    rules::VitalState priest_state{priest.hit_points, false, {}, {}};
    const auto offers = [&](const rules::CharacterSheet &sheet, const rules::VitalState &state,
                            const std::string &id)
    {
        const auto actions = module->camp_actions(sheet, state);
        return std::ranges::find(actions, id, &rules::CampAction::id) != actions.end();
    };
    check(offers(mage, mage_state, "cast:magic_user:blink") &&
              offers(mage, mage_state, "cast:magic_user:friends") &&
              offers(mage, mage_state, "cast:magic_user:dispel_magic") &&
              offers(priest, priest_state, "cast:cleric:find_traps") &&
              offers(priest, priest_state, "cast:cleric:spiritual_hammer") &&
              offers(priest, priest_state, "cast:cleric:dispel_magic"),
          "Pool's camp casts Blink, Friends, Find Traps, Spiritual Hammer and Dispel Magic");
    check(offers(priest, priest_state, "cast:cleric:animate_dead"),
          "Pool offers prepared Animate Dead outside combat");

    RandomState random{217};
    module->use_camp_action(mage, mage_state, mage, mage_state, "cast:magic_user:blink", random);
    module->use_camp_action(priest, priest_state, priest, priest_state,
                            "cast:cleric:spiritual_hammer", random);
    constexpr int blinking = 37, hammer = 23;
    check(carries(mage, mage_state, blinking) && carries(priest, priest_state, hammer),
          "Blink and Spiritual Hammer last into the next fight");
    const auto hammer_given = module->camp_spell_outcome(priest, "cast:cleric:spiritual_hammer");
    check(hammer_given.gained && !hammer_given.gained->readied &&
              original::is_spiritual_hammer(
                  *por::item_of_original_key(hammer_given.gained->definition), pool),
          "The caster gains Pool's hammer, unreadied");
    const auto friends = module->camp_spell_outcome(mage, "cast:magic_user:friends");
    const auto traps = module->camp_spell_outcome(priest, "cast:cleric:find_traps");
    const auto sight = module->camp_spell_outcome(mage, "cast:magic_user:detect_magic");
    check(
        friends.friends == std::chrono::minutes{5} &&
            traps.find_traps == std::chrono::minutes{30} &&
            sight.detect_magic == std::chrono::minutes{10},
        "Friends lasts a minute a level, Find Traps 30 minutes, a magic-user's Detect Magic 2 a level");
    check(module->camp_spell_outcome(priest, "0:cast:cleric:detect_magic").detect_magic ==
                  std::chrono::minutes{10} &&
              module->camp_spell_outcome(mage, "1:cast:magic_user:friends").friends ==
                  std::chrono::minutes{6},
          "A scroll's spell is cast at the sixth level");

    // Dispel Magic by a tenth-level cleric takes an effect of level 0 every
    // time, but never OpenGoldBox's own marker of a paladin's gift used.
    const auto fighter = original_character(pool, "fighter", "lawful_good", 219);
    // OpenGoldBox marks a paladin's laying on of hands used with 340.
    constexpr int bless = 1, laid_on_hands = 340;
    auto guard = left_with(fighter, {{bless, 10, 0, false}, {laid_on_hands, 1440, 0, false}});
    module->use_camp_action(priest, priest_state, fighter, guard, "cast:cleric:dispel_magic",
                            random);
    check(!carries(fighter, guard, bless) && carries(fighter, guard, laid_on_hands),
          "Dispel Magic in camp takes the member's effects, not OpenGoldBox's markers");
}

// Pool scans roster order by native creature type and spends the spell even
// when no dead human-type creature can be raised.
void pool_animates_dead_in_camp()
{
    const auto pool = GoldBoxGame::pool_of_radiance;
    const auto module = original::rules_module({{}, {}, pool});
    auto priest = original_character(pool, "cleric", "lawful_good", 73);
    priest.original->class_levels[0] = 1;
    priest.prepared_spells = {"cleric:animate_dead", "cleric:animate_dead", "cleric:animate_dead"};
    auto fighter = original_character(pool, "fighter", "lawful_good", 74);
    auto base = *original::Combatant::decode(module->character_profile(fighter, {}).data);
    base.spells = {7};
    rules::VitalState first{0, true, base.encode(), {}}, second = first;
    base.creature_type = 19;
    rules::VitalState monster{0, true, base.encode(), {}};
    rules::VitalState own{priest.hit_points, false, {}, {}};
    std::array<rules::CampTarget, 4> party{
        {{fighter, monster}, {fighter, first}, {fighter, second, true}, {priest, own}}};
    RandomState random{19};
    const auto cast = [&]
    {
        module->use_party_camp_action(priest, own, party, "cast:cleric:animate_dead", random);
    };
    cast();
    auto risen = *original::Combatant::decode(first.resources);
    check(monster.dead && second.dead && !first.dead && first.description == "Animated" &&
              first.hit_points == fighter.hit_points && risen.creature_type == 4 &&
              risen.movement == 6 && risen.undead_level == 2 && risen.attack_level == 0 &&
              risen.spells.empty() && risen.morale == 0xB3 &&
              module->memorized_spells(priest, own).size() == 2,
          "One caster level raises the first dead type-0 PC to full HP and spends one spell");
    module->end_rest(first, fighter);
    const auto in_combat = fought_from(*module, fighter, first, pool);
    check(in_combat.creature_type == 4 && in_combat.morale == 0xB3 && in_combat.undead_level == 2 &&
              in_combat.movement == 6 && in_combat.spells.empty() &&
              std::ranges::find(in_combat.effects, 32, &original::Effect::code) !=
                  in_combat.effects.end(),
          "The animated member keeps its native profile and forgotten spells into the next fight");
    cast();
    check(!second.dead && original::Combatant::decode(second.resources)->morale == 0xB2,
          "A native NPC rises with the animated creature flag");
    cast();
    check(monster.dead && module->memorized_spells(priest, own).empty() &&
              first.resources == risen.encode(),
          "No eligible dead still spends the spell");
    priest.original->class_levels[0] = 20;
    priest.prepared_spells = {"cleric:dispel_magic"};
    own.resources.clear();
    module->use_camp_action(priest, own, fighter, first, "cast:cleric:dispel_magic", random);
    const auto fallen = *original::Combatant::decode(first.resources);
    check(
        first.dead && first.hit_points == 0 && fallen.undead_level == 0 &&
            fallen.creature_type == 0 && fallen.morale == 0 && fallen.movement == 12 &&
            fallen.attack_level == fighter.original->class_levels[2] && fallen.spells.empty(),
        "Dispelling a Pool animated PC collapses it and restores native fighter movement and type");
}

void pool_adventure_and_camp_animate_the_same_roster()
{
    const auto pool = GoldBoxGame::pool_of_radiance;
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, pool);
    auto party = std::make_shared<CampaignParty>(original::rules_module({{}, {}, pool}), creation);
    const auto priest = member_with(*party, creation, "cleric", "Tobin");
    const auto guard = member_with(*party, creation, "fighter", "Gareth");
    auto start = party->checkpoint();
    auto &caster = *std::ranges::find(start.roster, priest, &PartyMember::id);
    auto &dead = *std::ranges::find(start.roster, guard, &PartyMember::id);
    auto prepared = *original::Combatant::decode(
        party->rule_module().character_profile(caster.character.sheet(), {}).data);
    prepared.spells = {36};
    caster.vitals.resources = prepared.encode();
    dead.vitals = {0, true, {}, {}};
    auto town = camp_of({party, priest}, 0, 0);
    for (const bool adventure : {false, true})
    {
        party->restore(start);
        const auto choices = party->camp_actions(priest);
        const auto action =
            std::ranges::find(choices, "cast:cleric:animate_dead", &rules::CampAction::id);
        check(action != choices.end() && action->whole_party, "Cast offers the roster-wide spell");
        if (adventure)
        {
            town->cast_outside_combat(priest, priest, action->id);
        }
        else
        {
            party->use_camp_action(priest, priest, action->id);
        }
        auto saved = encode_campaign(*party, nullptr, "pool-animation", pool);
        party->restore(
            decode_campaign(saved, *creation, party->rule_module(), "pool-animation", nullptr)
                .party);
        const auto &member = party->member(guard);
        check(record_field(*party, 1, 0xB8) == 0xB3 && record_field(*party, 1, 0x10C) == 0x80 &&
                  record_field(*party, 1, 0x100) == 1 && record_field(*party, 1, 0x11B) == 6 &&
                  !member.vitals.dead &&
                  member.vitals.hit_points == member.character.sheet().hit_points &&
                  member.vitals.description == "Animated" &&
                  original::Combatant::decode(member.vitals.resources)->morale == 0xB3 &&
                  party->rule_module()
                      .memorized_spells(party->member(priest).character.sheet(),
                                        party->member(priest).vitals)
                      .empty(),
              "Both campaign casting entries persist native animation and spell expenditure");
    }
}

// The native Dispel Magic reads four or five level bits and rolls d100
// separately for each removable effect on the chosen member.
void cast_dispel_from_camp()
{
    for (const auto game : gold_box_games)
    {
        if (is_buck_rogers(game))
        {
            continue;
        }
        original::Content content;
        content.game = game;
        auto module = original::rules_module(std::move(content));
        auto patient = original_character(game, "fighter", "lawful_good", 11);
        for (const std::string klass : {"cleric", "magic_user"})
        {
            auto caster = original_character(game, klass, "lawful_good", 73);
            caster.original->class_levels[klass == "cleric" ? 0 : 5] = 16;
            caster.original->krynn_moon_phases.fill(3);
            const auto spell = klass + ":dispel_magic";
            caster.prepared_spells = {spell};
            for (const int wanted : {50, 51})
            {
                RandomState random;
                for (std::uint64_t seed = 1;; ++seed)
                {
                    random.value = seed;
                    auto probe = random;
                    if (roll_die(probe, 100) == wanted)
                    {
                        break;
                    }
                }
                rules::VitalState own{caster.hit_points, false, {}, {}};
                auto guard = left_with(patient, {{1, 30, 16 + 64, false}, {17, 20, 255, false}});
                const auto action = "cast:" + spell;
                const auto actions = module->camp_actions(caster, own);
                check(std::ranges::count(actions, action, &rules::CampAction::id) == 1,
                      "The memorized version appears once in the camp menu");
                module->use_camp_action(caster, own, patient, guard, action, random);
                const bool five_bits =
                    vga_engine(game) || game == GoldBoxGame::unlimited_adventures;
                check(carries(patient, guard, 1) == (five_bits && wanted > 50) &&
                          carries(patient, guard, 17),
                      "Camp Dispel roll " + std::to_string(wanted) + " game " +
                          std::to_string(static_cast<int>(game)) + " " + klass + " bless " +
                          std::to_string(carries(patient, guard, 1)) + " shield " +
                          std::to_string(carries(patient, guard, 17)));
                const auto after = module->camp_actions(caster, own);
                check(std::ranges::find(after, action, &rules::CampAction::id) == after.end(),
                      "Only one prepared Dispel is spent");
            }
        }
    }
}

void prayer_targets_and_secret_memory()
{
    for (const auto game : gold_box_games)
    {
        if (is_buck_rogers(game))
        {
            continue;
        }
        original::Content content;
        content.game = game;
        const auto module = original::rules_module(content);
        auto priest = original_character(game, "cleric", "lawful_good", 131);
        priest.prepared_spells = {"cleric:prayer", "cleric:cure_light_wounds"};
        priest.original->class_levels[0] = 7;
        const auto guard = original_character(game, "fighter", "lawful_good", 103);
        rules::VitalState own{priest.hit_points, false, {}, {}}, first{1, false, {}, {}},
            second = first;
        std::array<rules::CampTarget, 3> party{{{priest, own}, {guard, first}, {guard, second}}};
        RandomState random{173};
        constexpr std::string_view action = "cast:cleric:prayer";
        if (game == GoldBoxGame::secret_of_the_silver_blades)
        {
            own.resources = original::rested_state(std::array{original::Effect{268, 0, 7, false}});
            const auto before = own;
            const auto dice = random.value;
            check(module->camp_actions(priest, own).empty() &&
                      throws(
                          [&]
                          {
                              module->use_camp_action(priest, own, guard, first,
                                                      "cast:cleric:cure_light_wounds", random);
                          }) &&
                      throws(
                          [&]
                          {
                              module->use_party_camp_action(priest, own, party, action, random);
                          }),
                  "Feeblemind prevents both individual and party spells from memory in Secret");
            check(own == before && first.hit_points == 1 && random.value == dice,
                  "A rejected memorized spell leaves preparations, patient and dice untouched");
            module->temple_service(own, priest, rules::TempleService::heal, random);
        }
        const auto offers = module->camp_actions(priest, own);
        const auto prayer = std::ranges::find(offers, action, &rules::CampAction::id);
        const bool whole = game != GoldBoxGame::pool_of_radiance;
        check(prayer != offers.end() && prayer->whole_party == whole,
              "The camp uses the DOS Prayer target");
        if (whole)
        {
            module->use_party_camp_action(priest, own, party, action, random);
        }
        else
        {
            module->use_camp_action(priest, own, guard, first, action, random);
        }
        check(carries(priest, own, 49) && carries(guard, first, 49) == whole &&
                  carries(guard, second, 49) == whole,
              "Every intended recipient carries Prayer");
        const auto remaining = module->camp_actions(priest, own);
        check(std::ranges::find(remaining, action, &rules::CampAction::id) == remaining.end(),
              "One party Prayer spends a single preparation");
        if (whole)
        {
            const auto battle = fought_from(*module, guard, second, game);
            check(std::ranges::find(battle.effects, 49, &original::Effect::code) !=
                      battle.effects.end(),
                  "A companion enters combat already affected by Prayer");
            module->pass_time(second, guard, 0, 7);
            check(!carries(guard, second, 49), "The companion's own Prayer expires");
        }
    }
}

void find_traps_follows_its_caster()
{
    for (const auto game : gold_box_games)
    {
        if (is_buck_rogers(game))
        {
            continue;
        }
        original::Content content;
        content.game = game;
        auto module = original::rules_module(content);
        auto priest = original_character(game, "cleric", "lawful_good", 131);
        priest.prepared_spells = {"cleric:find_traps"};
        rules::VitalState own{priest.hit_points, false, {}, {}}, companion = own;
        RandomState random{489};
        constexpr std::string_view action = "cast:cleric:find_traps";
        const auto menu = module->camp_actions(priest, own);
        check(std::ranges::count(menu, action, &rules::CampAction::id) == 1,
              "Find Traps appears once in camp");
        module->use_camp_action(priest, own, priest, companion, action, random);
        const auto spent = module->camp_actions(priest, own);
        check(std::ranges::count(spent, action, &rules::CampAction::id) == 0 &&
                  carries(priest, own, 19) && !carries(priest, companion, 19),
              "Find Traps spends its copy and attaches to the caster");
        module->pass_time(own, priest, 0, 29);
        check(carries(priest, own, 19), "Detection continues through minute 29");
        module->pass_time(own, priest, 29, 30);
        check(!carries(priest, own, 19), "The party loses detection at minute 30");
    }
}

void friends_in_every_camp()
{
    constexpr std::string_view action = "cast:magic_user:friends";
    for (const auto game : gold_box_games)
    {
        if (is_buck_rogers(game))
        {
            continue;
        }
        original::Content content;
        content.game = game;
        const auto module = original::rules_module(content);
        auto mage = original_character(game, "magic_user", "neutral", 211);
        mage.original->class_levels[static_cast<std::size_t>(original::ClassSlot::magic_user)] = 5;
        mage.original->krynn_moon_phases.fill(3);
        mage.scores[rules::Ability::charisma] = 24;
        mage.prepared_spells = {"magic_user:friends"};
        for (const int bonus : {2, 8})
        {
            RandomState random;
            for (std::uint64_t seed = 1;; ++seed)
            {
                random.value = seed;
                auto probe = random;
                if (roll_die(probe, 4) + roll_die(probe, 4) == bonus)
                {
                    break;
                }
            }
            rules::VitalState own{mage.hit_points, false, {}, {}};
            auto other = own;
            const auto actions = module->camp_actions(mage, own);
            check(std::ranges::count(actions, action, &rules::CampAction::id) == 1 &&
                      original::spell(14, game)->when == 0,
                  "Friends is a prepared noncombat spell");
            module->use_camp_action(mage, own, mage, other, action, random);
            const int expected = game == GoldBoxGame::pool_of_radiance ? 1 : bonus;
            check(module->friends_bonus(mage, own) == expected &&
                      module->friends_bonus(mage, other) == 0,
                  "Only the caster receives the title's native Charisma increase");
            module->pass_time(own, mage, 0, 4);
            check(module->friends_bonus(mage, own) == expected,
                  "Friends lasts through minute four");
            module->pass_time(own, mage, 4, 5);
            check(module->friends_bonus(mage, own) == 0, "Friends expires at the caster's level");
        }
    }
}

// A cleric's and a magic-user's scrolls of the four magic-user and cleric
// spell types (equip slots 11 and 12).
std::vector<por::ItemTemplate> scroll_types()
{
    std::vector<por::ItemTemplate> types(256);
    types[61].worn_location = 11;
    types[61].class_restrictions = 0xFF;
    types[62].worn_location = 12;
    types[62].class_restrictions = 0xFF;
    return types;
}

por::Equipment cleric_scroll(const std::vector<por::ItemTemplate> &types,
                             std::array<std::uint8_t, 3> spells)
{
    constexpr std::uint8_t scroll_type = 62;
    auto scroll = original_item(types, scroll_type, 5);
    scroll.stored.raw[0] = 1;
    scroll.stored.raw[53] = 4;
    for (std::size_t at = 0; at < spells.size(); ++at)
    {
        scroll.stored.raw[60 + at] = spells[at];
    }
    scroll.stored = por::decode_items(scroll.stored.raw)->front();
    return scroll;
}

void scroll_identification_and_scribing()
{
    using enum GoldBoxGame;
    for (const auto game :
         {pool_of_radiance, curse_of_the_azure_bonds, gateway_to_the_savage_frontier,
          pools_of_darkness, treasures_of_the_savage_frontier})
    {
        const bool late = game == pools_of_darkness || game == treasures_of_the_savage_frontier;
        const std::uint8_t magic = late ? 39 : 61;
        const std::uint8_t divine = late ? 40 : 62;
        original::Content content;
        content.game = game;
        content.item_types.resize(64);
        content.item_types[magic].worn_location = 11;
        content.item_types[divine].worn_location = 12;
        const auto module = original::rules_module(content);
        rules::CharacterSheet sheet;
        sheet.identity = original::identity(game);
        sheet.original = rules::CharacterSheet::Original{};
        sheet.original->race = static_cast<int>(original::Race::human);
        sheet.original->class_levels[5] = 1;
        sheet.original->magic_user_slots[0] = 1;
        const rules::VitalState state{10, false, {}, {}};
        por::ItemRecord record;
        record.type = magic;
        // One camp cure and one spell a magic-user with a free slot can copy.
        record.effect_codes = {static_cast<std::uint8_t>(original::native_spell(3, game)),
                               static_cast<std::uint8_t>(original::native_spell(15, game)), 0};
        for (const std::uint8_t mask : std::array<std::uint8_t, 3>{0, 4, 0x20})
        {
            record.hidden_name_words = mask;
            record.write_item_fields();
            const auto key = por::original_item_key(record);
            const bool readable = mask == 0 || (late && mask == 0x20);
            const std::array carried{original::CarriedItem{record, content.item_types[magic]}};
            const auto usable = original::usable_items(carried, game);
            check(usable.size() == 1 && usable.front().identified == readable &&
                      module->scroll_actions(sheet, state, key).empty() == !readable &&
                      module->scroll_copies(sheet, state, key).empty() == !readable,
                  "Camp, combat and Scribe agree on the scroll's identification mask in " +
                      std::string(game_title(game)));
        }
        record.type = divine;
        record.hidden_name_words = 0;
        record.write_item_fields();
        const auto key = por::original_item_key(record);
        check(
            !module->scroll_actions(sheet, state, key).empty() &&
                module->scroll_copies(sheet, state, key).empty() == late,
            "Only Darkness and Treasures among the Realms games tested exclude slot 12 from Scribe");
    }

    // Dark Queen's native class 3 is represented by level-zero cleric spells.
    por::CharacterRecord priest;
    priest.game = dark_queen_of_krynn;
    priest.levels.cleric = 1;
    for (int gift = 501; gift <= 507; ++gift)
    {
        const auto *known = original::spell(gift, priest.game);
        priest.current_abilities.wisdom = 9;
        check(known && original::scroll_entry_usable(priest, *known),
              "A Dark Queen cleric can read a deity gift with Wisdom 9");
        priest.current_abilities.wisdom = 8;
        check(!original::scroll_entry_usable(priest, *known), "A deity gift needs Wisdom above 8");
    }
}

void original_inventory_scrolls_use_each_games_table(
    const std::filesystem::path &fixture_folder = {},
    const std::filesystem::path &design_folder = {})
{
    for (const auto game : gold_box_games)
    {
        if (!fixture_folder.empty() && game != GoldBoxGame::secret_of_the_silver_blades &&
            game != GoldBoxGame::dark_queen_of_krynn && game != GoldBoxGame::unlimited_adventures)
        {
            continue;
        }
        if (!fixture_folder.empty())
        {
            std::filesystem::remove(fixture_folder / (std::string(game_folder(game)) + ".ogs"));
        }
        if (is_buck_rogers(game))
        {
            continue;
        }
        const auto folder = test::installed_game_folder(game);
        if (folder.empty())
        {
            continue;
        }
        auto content = game == GoldBoxGame::unlimited_adventures
                           ? ua::load_design_content(ua::DesignFiles(folder, design_folder))
                           : load_original_content(folder, game);
        const auto types = content.item_types;
        const auto scroll_template =
            std::ranges::find(types, 12, &por::ItemTemplate::worn_location);
        const auto type = static_cast<std::uint8_t>(
            scroll_template == types.end() ? 40 : scroll_template - types.begin());
        check(type < types.size() &&
                  original::original_scroll_type(game, type, types[type].worn_location),
              "The installed game supplies a readable scroll template");
        auto item = original_item(types, type, 5);
        item.stored.raw[0] = 1;
        item.stored.raw[60] = static_cast<std::uint8_t>(original::native_spell(3, game));
        item.stored.raw[61] = static_cast<std::uint8_t>(original::native_spell(1, game));
        item.stored = *por::decode_items(item.stored.raw)->begin();
        std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, game);
        if (game == GoldBoxGame::unlimited_adventures && !design_folder.empty())
        {
            const ua::DesignFiles files(folder, design_folder);
            const auto settings = ua::decode_game_settings(*files.data("GAME", 1));
            check(settings.has_value(), "The UA design supplies its starting experience");
            creation = original::design_character_rules(original::default_aging,
                                                        ua::starting_stock(*settings));
        }
        CampaignParty party(original::rules_module(std::move(content)), creation);
        const auto race = krynn_game(game) ? "krynn_human" : "human";
        const auto reader = member_with(party, creation, "cleric", "Tobin", race);
        const auto subject = member_with(party, creation, "fighter", "Gareth", race);
        auto injured = party.checkpoint();
        std::ranges::find(injured.roster, subject, &PartyMember::id)->vitals.hit_points = 1;
        party.restore(std::move(injured));
        const auto id = carried(party, reader, item);
        check(party.scroll_actions(reader, id).empty(), "A packed scroll cannot be used");
        party.equip(reader, id, rules::EquipmentOperation::equip);
        auto actions = party.scroll_actions(reader, id);
        const auto cure =
            std::ranges::find(actions, "0:cast:cleric:cure_light_wounds", &rules::CampAction::id);
        check(cure != actions.end() && !cure->whole_party,
              "Ready scroll offers its single-member cure in game " +
                  std::to_string(static_cast<int>(game)));
        // Use the real camp entry with the same inventory key and target. Only the
        // reader's class history and, for the thief boundary, the native d100 differ.
        auto sheet = party.member(reader).character.sheet();
        auto &history = *sheet.original;
        history.class_levels = {};
        history.earlier_class_levels = {};
        history.class_levels[2] = 8;
        history.class_levels[3] = 9; // Admit the clerical entry in titles that filter it.
        history.earlier_class_levels[5] = 8;
        history.level_at_class_change = 8;
        const auto key = por::original_item_key(party.member(reader).item_sources.at(id).stored);
        const auto read_as = [&](int die)
        {
            RandomState initial;
            for (std::uint64_t seed = 1;; ++seed)
            {
                initial.value = seed;
                auto trial = initial;
                if (roll_die(trial, 100) == die)
                {
                    break;
                }
            }
            auto state = party.member(reader).vitals;
            auto patient = party.member(subject).vitals;
            return party.rule_module().use_original_scroll(sheet, state,
                                                           party.member(subject).character.sheet(),
                                                           patient, key, cure->id, initial);
        };
        const bool pool = game == GoldBoxGame::pool_of_radiance;
        const bool earlier = game == GoldBoxGame::curse_of_the_azure_bonds ||
                             game == GoldBoxGame::secret_of_the_silver_blades ||
                             game == GoldBoxGame::gateway_to_the_savage_frontier ||
                             game == GoldBoxGame::champions_of_krynn;
        const bool effective = game == GoldBoxGame::pools_of_darkness ||
                               game == GoldBoxGame::treasures_of_the_savage_frontier ||
                               game == GoldBoxGame::unlimited_adventures;
        check(read_as(100) == (pool || earlier),
              "A former mage at the change level follows the title's actual UseItem");
        // Native clerical identification is independent of the later reading roll.
        auto unknown = item.stored;
        unknown.raw[53] |= 1;
        unknown = por::decode_items(unknown.raw)->front();
        const auto can_identify = [&]
        {
            return !party.rule_module()
                        .scroll_actions(sheet, party.member(reader).vitals,
                                        por::original_item_key(unknown))
                        .empty();
        };
        const bool clerical_slot = types[type].worn_location == 12;
        history.earlier_class_levels[0] = 8;
        check(!can_identify(), "A previous cleric at the threshold cannot identify this scroll");
        history.class_levels[2] = 9;
        check(
            can_identify() == (clerical_slot &&
                               (effective || game == GoldBoxGame::gateway_to_the_savage_frontier)),
            "Only native effective-level identification uses a requalified cleric at the threshold");
        history.earlier_class_levels[0] = 9;
        check(can_identify() == (clerical_slot && (effective || earlier)),
              "Clerical identification follows the prior level and native slot in game " +
                  std::to_string(static_cast<int>(game)));
        history.earlier_class_levels[0] = 0;
        history.class_levels[2] = 9;
        check(read_as(100) == (pool || earlier || effective),
              "Passing the former class level activates only the native readers");
        history.earlier_class_levels[2] = 1;
        check(
            read_as(100) == (pool || effective),
            "Early engines examine only the first former class; late effective levels examine the requested one");
        history.race = static_cast<int>(krynn_game(game) ? original::Race::silvanesti_elf
                                                         : original::Race::elf);
        check(read_as(100) == pool, "A nonhuman gains no former class scroll access");
        history.race = static_cast<int>(krynn_game(game) ? original::Race::krynn_human
                                                         : original::Race::human);
        history.earlier_class_levels = {};
        history.class_levels[6] = 9;
        history.earlier_class_levels[6] = 9;
        check(read_as(1) == pool,
              "Two ninth-level thief entries never add up to the scroll threshold");
        history.earlier_class_levels[6] = 10;
        check(read_as(75) == (pool || effective) && read_as(76) == pool,
              "An effective former level-ten thief succeeds at exactly 75 on the d100");
        history.class_levels[6] = 10;
        check(read_as(75) && read_as(76) == pool,
              "Every current tenth-level thief uses the native percentile threshold outside Phlan");
        check(throws(
                  [&]
                  {
                      party.read_scroll(reader, id, subject, "2:cast:magic_user:fireball");
                  }) &&
                  party.member(reader).item_sources.at(id).stored.effect_codes ==
                      item.stored.effect_codes,
              "A rejected selection leaves every entry available");
        check(party.read_scroll(reader, id, subject, cure->id).worked &&
                  party.member(subject).vitals.hit_points > 1,
              "Native inventory reads a cure on the wounded member");
        const DesignSave design{"SCROLL.DSN", {}};
        const auto saved =
            encode_campaign(party, nullptr, "native-scroll", game,
                            game == GoldBoxGame::unlimited_adventures ? &design : nullptr);
        party.restore(
            decode_campaign(saved, *creation, party.rule_module(), "native-scroll", nullptr).party);
        actions = party.scroll_actions(reader, id);
        check(actions.size() == 1 && actions.front().id == "1:cast:cleric:bless" &&
                  actions.front().whole_party &&
                  party.member(reader).item_sources.at(id).stored.effect_codes[0] == 0,
              "The original item ID survives reload with just its remaining party spell");
        check(party.member(reader).character.inventory().find(id)->get().quantity == 1 &&
                  party.read_scroll(reader, id, reader, actions.front().id).worked &&
                  !party.member(reader).character.inventory().find(id),
              "Reading the final spell removes the scroll in game " +
                  std::to_string(static_cast<int>(game)));

        if (game == GoldBoxGame::pool_of_radiance)
        {
            continue;
        }

        const auto mage =
            test::add_original_character(party, creation, {30, race, "magic_user", "Mira"});
        const auto native_scroll = [&](std::array<int, 3> spells, bool identified)
        {
            const auto slot = std::ranges::find(types, 11, &por::ItemTemplate::worn_location);
            const auto arcane_type =
                slot == types.end() ? 39U : static_cast<unsigned>(slot - types.begin());
            auto arcane = original_item(types, static_cast<std::uint8_t>(arcane_type), 5);
            const bool early = game == GoldBoxGame::curse_of_the_azure_bonds ||
                               game == GoldBoxGame::gateway_to_the_savage_frontier;
            arcane.stored.raw[early ? 48 : 47] = static_cast<std::uint8_t>(
                (early ? 209 : 99) + std::ranges::count_if(spells,
                                                           [](int n)
                                                           {
                                                               return n != 0;
                                                           }));
            // Curse and Gateway test and clear even a high bit on its own.
            // Krynn must keep both order bits after the scroll is read.
            arcane.stored.raw[53] = (krynn_game(game) ? 0x30 : 0) | (identified ? 0
                                                                     : early    ? 0x20
                                                                                : 1);
            for (std::size_t n = 0; n < spells.size(); ++n)
            {
                arcane.stored.raw[60 + n] = static_cast<std::uint8_t>(
                    spells[n] ? original::native_spell(spells[n], game) : 0);
            }
            arcane.stored = por::decode_items(arcane.stored.raw)->front();
            return arcane;
        };
        if (game == GoldBoxGame::secret_of_the_silver_blades ||
            game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures)
        {
            const auto before_scribing = party.checkpoint();
            std::vector<int> learnable;
            for (const int number : original::castable_spells(game))
            {
                const auto *known = original::spell(number, game);
                if (known->caster_class == original::SpellClass::magic_user &&
                    original::native_spell(number, game) < 128 &&
                    party.rule_module().copyable_spell_level(party.member(mage).character.sheet(),
                                                             original::spell_id(number)))
                {
                    learnable.push_back(number);
                }
                if (learnable.size() == 2)
                {
                    break;
                }
            }
            check(learnable.size() == 2, "The scribe has two spells to learn");
            auto bundle = original_item(types, 73, 0);
            for (unsigned child = 0; child < 5; ++child)
            {
                const int entry = child < 3 ? 16 : learnable[child - 3];
                const auto scroll = native_scroll({0, entry, 0}, true);
                bundle.bundle_scrolls.push_back(
                    {scroll.stored, scroll.base, scroll.decoded_name, scroll.unidentified_name});
            }
            if (game == GoldBoxGame::dark_queen_of_krynn)
            {
                bundle.stored.hidden_name_words = 0x30;
            }
            bundle.stored.stack_size = 5;
            bundle.stored.write_item_fields();
            party.take_item(mage, bundle, ItemAcquisition::native_import);
            const auto bundle_id = party.member(mage).character.inventory().items().back().id;
            if (!fixture_folder.empty())
            {
                const auto &slots = party.state().slots;
                const auto slot = std::ranges::find(slots, mage);
                check(slot != slots.end(), "The scribing mage can be selected");
                party.select({static_cast<unsigned>(slot - slots.begin())});
                std::optional<DesignSave> design_save;
                if (game == GoldBoxGame::unlimited_adventures)
                {
                    design_save = DesignSave{
                        design_folder.string(),
                        ua::UaSession::start(ua::DesignFiles(folder, design_folder)).saved_state()};
                }
                write_campaign_file(fixture_folder / (std::string(game_folder(game)) + ".ogs"),
                                    encode_campaign(party, nullptr, campaign_asset_identity(folder),
                                                    game, design_save ? &*design_save : nullptr));
                continue;
            }
            if (game == GoldBoxGame::dark_queen_of_krynn)
            {
                auto wrong_robe = bundle;
                wrong_robe.stored.hidden_name_words = 0;
                wrong_robe.stored.write_item_fields();
                party.take_item(mage, wrong_robe, ItemAcquisition::native_import);
                const auto denied = party.member(mage).character.inventory().items().back().id;
                check(party.copyable_spells(mage, denied).empty(),
                      "Dark Queen tests the bundle head's robe marks before listing its children");
                const auto refused = party.scroll_uses(mage, denied);

                check(!refused.empty() &&
                          std::ranges::all_of(refused,
                                              [](const auto &use)
                                              {
                                                  return use.copy_refusal ==
                                                         rules::ScrollCopyRefusal::unavailable;
                                              }),
                      "Use says a scroll of another order's cannot be written from");
            }
            const auto copies = party.copyable_spells(mage, bundle_id);
            const auto uses = party.scroll_uses(mage, bundle_id);

            for (const unsigned entry : {10U, 13U})
            {
                check(std::ranges::find(copies, entry, &rules::ScrollCopy::entry) != copies.end(),
                      "A later linked scroll offers the correct physical slot for scribing");
                const auto use =
                    std::ranges::find(uses, entry, &CampaignParty::ScrollUse::copy_entry);
                check(use != uses.end() && use->copy_refusal == rules::ScrollCopyRefusal::none,
                      "Use writes a later linked scroll's spell from the same slot");
                party.copy_scroll_spell(mage, bundle_id, entry);
            }
            const DesignSave bundle_design{"SCROLL.DSN", {}};
            auto bundle_saved = encode_campaign(
                party, nullptr, "scribe-bundle", game,
                game == GoldBoxGame::unlimited_adventures ? &bundle_design : nullptr);
            party.restore(decode_campaign(bundle_saved, *creation, party.rule_module(),
                                          "scribe-bundle", nullptr)
                              .party);
            const auto &marked = party.member(mage).item_sources.at(bundle_id).bundle_scrolls;
            check((marked[3].stored.effect_codes[1] & 128) &&
                      (marked[4].stored.effect_codes[1] & 128) &&
                      party.copyable_spells(mage, bundle_id).empty(),
                  "Pending marks survive reload and cannot be queued again");
            check(party.rest(), "The scribe rests");
            party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:read_magic"}});
            const auto &book = party.member(mage).character.sheet().original->known_spells;
            check(std::ranges::find(book, learnable[0]) != book.end() &&
                      std::ranges::find(book, learnable[1]) != book.end() &&
                      party.member(mage).item_sources.at(bundle_id).bundle_scrolls.size() == 3,
                  "Scribing both spells consumes their separate records after the chain shortens");
            party.restore(before_scribing);
            const auto first_id =
                carried(party, mage, native_scroll({learnable[0], learnable[0], 0}, true));
            party.take_item(mage, bundle, ItemAcquisition::native_import);
            const auto selected_id = party.member(mage).character.inventory().items().back().id;
            party.copy_scroll_spell(mage, selected_id, 10);
            const auto &first = party.member(mage).item_sources.at(first_id).stored;
            check((first.effect_codes[0] & 128) && !(first.effect_codes[1] & 128) &&
                      !(party.member(mage)
                            .item_sources.at(selected_id)
                            .bundle_scrolls[3]
                            .stored.effect_codes[1] &
                        128),
                  "Selecting a repeated spell marks its first occurrence in the carried scrolls");
            check(party.rest(), "The scribe rests to copy the duplicate");
            party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:read_magic"}});
            const auto &remaining = party.member(mage).item_sources.at(first_id).stored;
            check((remaining.effect_codes[0] & 128) && !remaining.effect_codes[1],
                  "The native spending routine consumes the last matching slot");
            for (const auto member : {reader, subject})
            {
                if (party.state().spell_rest &&
                    std::ranges::find(party.state().spell_rest->members, member) !=
                        party.state().spell_rest->members.end())
                {
                    party.choose_spells(member, {});
                }
            }
            check(party.rest(), "Rest again with a pending copy of an already learned spell");
            party.choose_spells(mage, {{}, std::vector<std::string>{"magic_user:read_magic"}});
            check(!party.member(mage).item_sources.contains(first_id),
                  "The next rest clears the remaining marked duplicate");
            party.restore(before_scribing);
        }
        const auto arcane = native_scroll({14, 47, 14}, false);
        const auto scroll = carried(party, mage, arcane);
        party.equip(mage, scroll, rules::EquipmentOperation::equip);
        check(party.scroll_actions(mage, scroll).empty(),
              "Unidentified arcane scroll requires Read Magic");
        auto state = party.checkpoint();
        auto &caster = *std::ranges::find(state.roster, mage, &PartyMember::id);
        original::change_conditions(caster.character.sheet(), caster.vitals,
                                    [](auto &effects)
                                    {
                                        effects.push_back({16, 10, 1, false});
                                    });
        party.restore(std::move(state));
        const auto readable = party.scroll_actions(mage, scroll);
        check(readable.size() == 2 && readable.front().id.ends_with(":friends"),
              "Read Magic enables Friends and excludes Fireball");
        const bool secret = game == GoldBoxGame::secret_of_the_silver_blades;
        const bool queen = game == GoldBoxGame::dark_queen_of_krynn;
        const bool ua_game = game == GoldBoxGame::unlimited_adventures;
        if (secret || queen || ua_game)
        {
            // One ineligible clerical entry followed by an eligible arcane spell.
            const auto mixed = native_scroll({3, 14, 0}, true);
            const auto &wizard = party.member(mage).character.sheet();
            const auto entries = [&](const rules::CharacterSheet &candidate)
            {
                return party.rule_module().scroll_actions(candidate, party.member(mage).vitals,
                                                          por::original_item_key(mixed.stored));
            };
            const auto offered = entries(wizard);
            check(secret ? offered.empty()
                         : offered.size() == 1 && offered.front().id == "1:cast:magic_user:friends",
                  "Secret stops at the first rejected spell while the C engines keep scanning");
            auto thief = wizard;
            thief.original->class_levels = {};
            thief.original->earlier_class_levels = {};
            thief.original->class_levels[6] = 10;
            const auto arcane_key = por::original_item_key(native_scroll({14, 0, 0}, true).stored);
            const auto options = [&]
            {
                return party.rule_module().scroll_actions(thief, party.member(mage).vitals,
                                                          arcane_key);
            };
            check(options().empty(), "A level-ten thief cannot select this arcane spell");
            thief.original->class_levels[6] = 11;
            check(options().size() == 1, "The arcane scroll menu admits a level-eleven thief");
            thief.scores[rules::Ability::intelligence] = 8;
            check(options().empty(),
                  "The arcane scroll menu also requires intelligence above eight");
            if (ua_game)
            {
                thief.scores[rules::Ability::intelligence] = 9;
                thief.original->class_levels = {};
                thief.original->class_levels[7] = 3;
                thief.original->class_levels[2] = 12;
                thief.original->earlier_class_levels[5] = 8;
                thief.original->level_at_class_change = 8;
                check(options().empty(),
                      "CKIT checks the first current class, knight before fighter");
                thief.original->class_levels[7] = 9;
                check(options().size() == 1,
                      "A qualified former mage supplies CKIT scroll entries");
            }
        }
        check(party.read_scroll(mage, scroll, mage, readable.front().id).worked &&
                  party.member(mage).item_sources.at(scroll).stored.hidden_name_words ==
                      (krynn_game(game) ? 0x30 : 0),
              "Reading identifies the remaining scroll and consumes one entry");
        const auto &spent = party.member(mage).item_sources.at(scroll).stored;
        check(spent.effect_codes[0] == arcane.stored.effect_codes[0] &&
                  spent.effect_codes[2] == 0 &&
                  (spent.name_components[0] == 101 || spent.name_components[1] == 211),
              "DOS consumes the last duplicate spell and updates its spell-count name word");
        // Read an identified clerical scroll worn by a noncaster.
        const auto extra = carried(party, subject, item);
        auto worn = party.checkpoint();
        std::ranges::find(worn.roster, subject, &PartyMember::id)->equipped.push_back(extra);
        party.restore(std::move(worn));
        const auto denied = party.scroll_actions(subject, extra);
        if (game == GoldBoxGame::secret_of_the_silver_blades ||
            game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures)
        {
            check(denied.empty() &&
                      party.member(subject).item_sources.at(extra).stored.effect_codes ==
                          item.stored.effect_codes,
                  "Filtering the noncaster from the scroll menu preserves all charges");
        }
        else
        {
            const int hp = party.member(subject).vitals.hit_points;
            check(!denied.empty() &&
                      !party.read_scroll(subject, extra, subject, denied.front().id).worked &&
                      party.member(subject).vitals.hit_points == hp &&
                      party.member(subject).item_sources.at(extra).stored.effect_codes[0] == 0,
                  "Failed reading spends the attempted spell and leaves hit points alone");
        }
        if (game == GoldBoxGame::dark_queen_of_krynn)
        {
            const auto flames = carried(party, mage, native_scroll({185, 185, 0}, true));
            party.equip(mage, flames, rules::EquipmentOperation::equip);
            auto options = party.scroll_actions(mage, flames);
            check(options.size() == 4 &&
                      !party.read_scroll(mage, flames, mage, options.front().id, true).worked,
                  "Underwater hot flames use the first entry without a shield");
            options = party.scroll_actions(mage, flames);
            check(options.size() == 2 &&
                      party.read_scroll(mage, flames, mage, options.back().id, true).worked &&
                      carries(party.member(mage).character.sheet(), party.member(mage).vitals, 254),
                  "The remaining cold flame entry works underwater");
        }
    }
}

void combat_reads_linked_scrolls(CampaignParty &party, MemberId reader, std::uint64_t bundle)
{
    const auto before = party.checkpoint();
    rules::Encounter encounter;
    encounter.battlefield = {8, 5, std::vector<rules::Terrain>(40, rules::Terrain::open)};
    encounter.participants = party.participants();
    original::Combatant numbers;
    numbers.hit_points = numbers.max_hit_points = 75;
    rules::Participant foe;
    foe.id = 1000;
    foe.definition = "monster";
    foe.name = "Ogre";
    foe.side = rules::Side::opposition;
    foe.cell = {6, 3};
    foe.character_profile = numbers.encode();
    encounter.participants.push_back(foe);
    // Before v63 a persisted bundle head carried no child records. Its historical fight
    // remains readable and cannot invent spells from the head's bytes.
    auto historical = encounter;
    for (auto &p : historical.participants)
    {
        for (auto &item : p.inventory)
        {
            item.linked_scrolls.clear();
        }
    }
    const auto old = party.rule_module().create(historical, 7)->save();
    check(old.find("OGORIGINALCOMBAT 40") == std::string::npos &&
              party.rule_module().restore(old)->save() == old,
          "Old-format fights without a scroll chain round-trip");
    auto mixed = encounter;
    const auto game = original::game_of(party.member(reader).character.sheet().identity);
    auto &pack = std::ranges::find(mixed.participants, reader, &rules::Participant::id)->inventory;
    auto &children =
        std::ranges::find(pack, bundle, &rules::CarriedEquipment::inventory_id)->linked_scrolls;
    for (std::size_t n = 0; n < children.size(); ++n)
    {
        auto raw = *por::item_of_original_key(children[n].definition);
        raw.effect_codes = {
            static_cast<std::uint8_t>(original::native_spell(n == 0 ? 15 : 1, game)),
            static_cast<std::uint8_t>(n == 0 ? original::native_spell(3, game) : 0), 0};
        raw.write_item_fields();
        children[n].definition = por::original_item_key(raw);
    }
    auto class_check = party.rule_module().create(mixed, 7);
    for (unsigned turn = 0; turn < 50; ++turn)
    {
        const auto options = class_check->legal_commands();
        if (!options.empty() && options.front().actor == reader)
        {
            const auto offers = [&](int number)
            {
                return std::ranges::any_of(options,
                                           [number](const auto &action)
                                           {
                                               return action.verb == "use" &&
                                                      action.item % 256 ==
                                                          static_cast<unsigned>(number);
                                           });
            };
            check(
                !offers(15) && offers(1) &&
                    offers(3) == (game != GoldBoxGame::secret_of_the_silver_blades),
                "Secret stops at the first wrong-class entry on each child; the C engines continue");
            break;
        }
        const auto end = std::ranges::find(options, "end", &rules::Command::verb);
        check(end != options.end() && class_check->submit(*end) && turn < 49,
              "Reach the reader's class-gated menu");
    }
    party.begin_combat();
    auto fight = party.rule_module().create(encounter, 7);
    for (unsigned count = 1; count <= 2; ++count)
    {
        bool selected = false;
        for (int turn = 0; turn < 100 && !selected; ++turn)
        {
            const auto offered = fight->legal_commands();
            const auto use = std::ranges::find_if(offered,
                                                  [&](const auto &c)
                                                  {
                                                      return c.actor == reader && c.verb == "use" &&
                                                             c.item % 256 == 3;
                                                  });
            if (use != offered.end())
            {
                check(fight->submit(*use), "Read the bundled Cure Light Wounds in combat");
                selected = true;
            }
            else
            {
                const auto end = std::ranges::find(offered, "end", &rules::Command::verb);
                check(end != offered.end() && fight->submit(*end), "Advance to the readied bundle");
            }
        }
        check(selected, "A readied bundle offers its child spells in combat");
        const auto saved = fight->save();
        check(saved.find("OGORIGINALCOMBAT 40") < 8,
              "Aiming with a linked bundle uses the migrated checkpoint");
        check(throws(
                  [&]
                  {
                      (void)party.rule_module().restore(saved + "trailing-data");
                  }),
              "A corrupt linked-scroll checkpoint is rejected without changing the running fight");
        fight = party.rule_module().restore(saved);
        const auto offered = fight->legal_commands();
        const auto aim = std::ranges::find_if(offered,
                                              [&](const auto &c)
                                              {
                                                  return c.verb == "aim" && c.target == reader;
                                              });
        check(aim != offered.end() && fight->submit(*aim), "The restored spell aims at its reader");
        const auto used = fight->save();
        fight = party.rule_module().restore(used);
        const auto snapshot = fight->snapshot();
        party.apply_combat(snapshot);
        party.apply_combat(snapshot);
        const auto &source = party.member(reader).item_sources.at(bundle);
        if (count == 1)
        {
            check(source.bundle_scrolls.size() == 2 &&
                      source.bundle_scrolls[0].stored.effect_codes[1] == 0 &&
                      source.bundle_scrolls[0].stored.effect_codes[0] != 0,
                  "Repeated synchronization spends the last matching slot exactly once");
        }
        else
        {
            check(source.stored.type == 40 && source.bundle_scrolls.empty() &&
                      source.stored.effect_codes[0] != 0 && source.stored.effect_codes[1] != 0,
                  "The next cast promotes the untouched scroll during combat");
        }
    }
    party.end_combat();
    party.restore(before);
}

void original_linked_scrolls_spend_in_native_order()
{
    for (const auto game : {GoldBoxGame::secret_of_the_silver_blades,
                            GoldBoxGame::dark_queen_of_krynn, GoldBoxGame::unlimited_adventures})
    {
        const auto folder = test::installed_game_folder(game);
        if (folder.empty())
        {
            continue;
        }
        auto content = game == GoldBoxGame::unlimited_adventures
                           ? ua::load_design_content(ua::DesignFiles(folder, {}))
                           : load_original_content(folder, game);
        const auto types = content.item_types;
        const std::shared_ptr<const rules::CharacterRules> creation =
            original::character_rules(original::default_aging, game);
        CampaignParty party(original::rules_module(std::move(content)), creation);
        const auto race = krynn_game(game) ? "krynn_human" : "human";
        const auto reader = member_with(party, creation, "cleric", "Tobin", race);
        const auto subject = member_with(party, creation, "fighter", "Gareth", race);
        const auto spell = [&](int number)
        {
            return static_cast<std::uint8_t>(original::native_spell(number, game));
        };
        const auto scroll = [&](std::array<std::uint8_t, 3> spells)
        {
            auto result = original_item(types, 40, 5);
            result.stored.name_components[0] =
                static_cast<std::uint8_t>(99 + std::count_if(spells.begin(), spells.end(),
                                                             [](auto byte)
                                                             {
                                                                 return byte != 0;
                                                             }));
            result.stored.effect_codes = spells;
            result.stored.write_item_fields();
            return result;
        };
        const auto first = scroll({spell(3), static_cast<std::uint8_t>(0x80 | spell(3)), 0});
        const auto second = scroll({spell(3), spell(1), 0});
        std::uint64_t id;
        if (game != GoldBoxGame::dark_queen_of_krynn)
        {
            id = carried(party, reader, first);
            const auto other = carried(party, reader, second);
            party.join_scrolls(reader, id, types.at(73));
            check(!party.member(reader).character.inventory().find(other),
                  "Join retains the selected row and transfers the other physical scroll");
        }
        else
        {
            auto bundle = original_item(types, 73, 0);
            bundle.stored.stack_size = 2;
            bundle.stored.write_item_fields();
            for (const auto &item : {first, second})
            {
                bundle.bundle_scrolls.push_back(
                    {item.stored, item.base, item.decoded_name, item.unidentified_name});
            }
            party.take_item(reader, bundle, ItemAcquisition::native_import);
            id = party.member(reader).character.inventory().items().back().id;
        }
        check(party.scroll_actions(reader, id).empty(), "A packed bundle cannot be read");
        party.equip(reader, id, rules::EquipmentOperation::equip);
        combat_reads_linked_scrolls(party, reader, id);
        const auto options = party.scroll_actions(reader, id);
        const std::string chosen = "1/0:cast:cleric:cure_light_wounds";
        check(options.size() == 4 && options[2].id == chosen,
              "Each linked entry is offered in DOS order, even when spells repeat");
        const auto uses = party.scroll_uses(reader, id);
        check(uses.size() == 2 && uses[0].casts.size() == 1 &&
                  uses[0].casts[0].id == options[0].id && uses[1].casts.size() == 1 &&
                  uses[1].casts[0].id == options[3].id,
              "Use offers a repeated spell once, each by its place in the chain");
        const auto save = [&]
        {
            const DesignSave design{"SCROLL.DSN", {}};
            return encode_campaign(party, nullptr, "bundle", game,
                                   game == GoldBoxGame::unlimited_adventures ? &design : nullptr);
        };
        const auto before = save();
        check(throws(
                  [&]
                  {
                      party.read_scroll(reader, id, subject, "1/0:cast:cleric:bless");
                  }) &&
                  save() == before,
              "A stale choice leaves the complete bundle and random state intact");
        check(party.read_scroll(reader, id, subject, chosen).worked,
              "Read the spell listed on the second child");
        const auto saved = save();
        party.restore(
            decode_campaign(saved, *creation, party.rule_module(), "bundle", nullptr).party);
        const auto &children = party.member(reader).item_sources.at(id).bundle_scrolls;
        check(
            children.size() == 2 &&
                children[0].stored.effect_codes == std::array<std::uint8_t, 3>{spell(3), 0, 0} &&
                children[0].stored.name_components[0] == 100 &&
                children[1].stored.raw == second.stored.raw,
            "DOS consumes the last matching slot of the first child and preserves the next child's record");
        check(party.read_scroll(reader, id, subject, chosen).worked,
              "The remaining first-child cure is readable");
        const auto &promoted = party.member(reader).item_sources.at(id);
        check(
            promoted.bundle_scrolls.empty() && promoted.stored.raw == second.stored.raw &&
                party.member(reader).character.inventory().find(id)->get().quantity == 1 &&
                party.scroll_actions(reader, id).empty(),
            "Removing an empty child promotes the last scroll with its own ready state at the same ID");
        party.equip(reader, id, rules::EquipmentOperation::equip);
        check(party.scroll_actions(reader, id).size() == 2,
              "Both original spells remain on the promoted scroll");
    }
}

// Reading a scroll outside a fight (viewchar.pas, UseItem): a readied scroll
// its reader can read gives its camp spells, cast at the sixth level; the
// spell leaves the scroll, which goes with its last. Detect Magic, Friends
// and Find Traps leave the campaign their effects, Spiritual Hammer its
// hammer.
void pool_scrolls_are_read_in_camp()
{
    const auto types = scroll_types();
    const original::Content content{{}, types};
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(content), creation);
    const auto mage = member_with(party, creation, "magic_user", "Mira");
    const auto priest = member_with(party, creation, "cleric", "Tobin");
    constexpr std::uint8_t detect_magic = 11, friends = 14, blink = 45;
    const auto arcane =
        carried(party, mage, magic_user_scroll(types, {friends, blink, detect_magic}, true));
    check(party.scroll_actions(mage, arcane).empty(), "A scroll not readied is not read");
    party.equip(mage, arcane, rules::EquipmentOperation::equip);
    const auto read = party.scroll_actions(mage, arcane);
    check(read.size() == 3 && read[0].id == "0:cast:magic_user:friends" &&
              read[1].id == "1:cast:magic_user:blink" && !read[1].whole_party,
          "The readied scroll offers its three spells");

    const auto charisma = party.member(mage).character.sheet().scores[rules::Ability::charisma];
    const auto now = party.state().time_minutes;
    check(party.read_scroll(mage, arcane, priest, "0:cast:magic_user:friends").worked,
          "Friends can be read from the first scroll slot");
    const auto effects =
        original::carried_state(party.member(mage).vitals.resources, GoldBoxGame::pool_of_radiance)
            .conditions;
    const auto active = std::ranges::find(effects, friends, &original::Effect::code);
    check(
        active != effects.end() && active->minutes == 6 && active->strength >= 2 &&
            active->strength <= 8 &&
            party.reaction_charisma(mage) == std::min(25, charisma + active->strength) &&
            !carries(party.member(priest).character.sheet(), party.member(priest).vitals, friends),
        "Friends from a scroll affects only the reader for six minutes");
    check(party.read_scroll(mage, arcane, mage, "1:cast:magic_user:blink").worked &&
              carries(party.member(mage).character.sheet(), party.member(mage).vitals, 37),
          "Blink from a scroll lasts into the next fight");
    check(!party.detecting_magic() &&
              party.read_scroll(mage, arcane, mage, "2:cast:magic_user:detect_magic").worked &&
              party.state().detect_magic_until == now + 12 && party.detecting_magic(),
          "A magic-user's Detect Magic from a scroll marks magic items for 12 minutes");
    check(!party.member(mage).character.inventory().find(arcane),
          "The scroll is gone with its last spell");

    // A cleric reads a cleric's scroll unidentified.
    constexpr std::uint8_t find_traps = 22, spiritual_hammer = 28;
    const auto divine =
        carried(party, priest, cleric_scroll(types, {find_traps, spiritual_hammer, 0}));
    party.equip(priest, divine, rules::EquipmentOperation::equip);
    check(!party.finding_traps() &&
              party.read_scroll(priest, divine, priest, "0:cast:cleric:find_traps").worked &&
              carries(party.member(priest).character.sheet(), party.member(priest).vitals, 19) &&
              party.finding_traps(),
          "Find Traps from a scroll warns of traps for 30 minutes");
    const auto items_before = party.member(priest).character.inventory().items().size();
    check(party.read_scroll(priest, divine, priest, "1:cast:cleric:spiritual_hammer").worked,
          "Spiritual Hammer is read");
    const auto &holder = party.member(priest);
    const auto inventory = holder.character.inventory().items();
    const auto hammers = std::ranges::count_if(
        inventory,
        [](const InventoryItem &item)
        {
            const auto record = por::item_of_original_key(item.definition_id);
            return record && original::is_spiritual_hammer(*record, GoldBoxGame::pool_of_radiance);
        });
    check(hammers == 1 && inventory.size() == items_before &&
              carries(holder.character.sheet(), holder.vitals, 23),
          "The reader gains the hammer, and the scroll is gone");

    party.advance_time(std::chrono::minutes{2});
    const auto second = member_with(party, creation, "magic_user", "Sera");
    const auto second_scroll =
        carried(party, second, magic_user_scroll(types, {friends, 0, 0}, true));
    party.equip(second, second_scroll, rules::EquipmentOperation::equip);
    check(party.read_scroll(second, second_scroll, mage, "0:cast:magic_user:friends").worked,
          "A second mage reads Friends before the first expires");
    const int first_score = party.reaction_charisma(mage);
    const int second_score = party.reaction_charisma(second);
    const int second_base = party.member(second).character.sheet().scores[rules::Ability::charisma];
    check(first_score > charisma && second_score > second_base,
          "Two casters keep independent Friends bonuses");
    for (const auto speaker : {mage, second})
    {
        auto talkers = std::make_shared<CampaignParty>(original::rules_module(content), creation);
        talkers->restore(party.state());
        talkers->make_leader(speaker);
        auto town = before_the_lock(talkers);
        check(town->explore(por::ExplorationCommand::forward), "The spokesman enters an event");
        check(town->script_variable(por::EclAddress{0x6DCF}) ==
                  por::reaction_score(speaker == mage ? first_score : second_score),
              "The actual ECL reaction cell follows the selected spokesman's Friends effect");
    }
    const auto bytes = encode_campaign(party, nullptr, "friends", GoldBoxGame::pool_of_radiance);
    party.restore(decode_campaign(bytes, *creation, party.rule_module(), "friends", nullptr).party);
    check(party.reaction_charisma(mage) == first_score &&
              party.reaction_charisma(second) == second_score,
          "Saving and reloading retains both casters' bonuses");
    party.advance_time(std::chrono::minutes{4});
    check(party.reaction_charisma(mage) == charisma &&
              party.reaction_charisma(second) == second_score,
          "The first caster returns to the exact pre-cast score while the second keeps Friends");
    party.advance_time(std::chrono::minutes{2});
    check(party.reaction_charisma(second) == second_base,
          "The second caster returns to its own score");
}

// What the inventory's Use offers for each spell on a scroll outside a fight
// (CampaignParty::scroll_uses): how it is cast and whether it is written into
// the spellbook, each with the reason when it is not.
void a_scrolls_spells_say_what_use_allows()
{
    using CastRefusal = CampaignParty::ScrollCastRefusal;
    using CopyRefusal = rules::ScrollCopyRefusal;
    auto types = scroll_types();
    types[61].class_restrictions = 0x01; // Pool's magic-user scroll.
    const original::Content content{{}, types};
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(content), creation);
    const auto mage = member_with(party, creation, "magic_user", "Mira");
    const auto priest = member_with(party, creation, "cleric", "Tobin");
    const auto fighter = member_with(party, creation, "fighter", "Gareth");
    constexpr std::uint8_t charm_person = 10, detect_magic = 11, enlarge = 12, magic_missile = 15,
                           sleep = 21, fireball = 47, haste = 48, lightning_bolt = 51;

    const auto give = [&](MemberId member, std::array<std::uint8_t, 3> spells)
    {
        return carried(party, member, magic_user_scroll(types, spells, true));
    };

    // Three combat spells: one to learn, one known, one above the slots.
    const auto fighting = give(mage, {magic_missile, sleep, fireball});
    const auto uses = party.scroll_uses(mage, fighting);
    check(uses.size() == 3 && uses[0].spell == "magic_user:magic_missile" &&
              uses[0].name == "Magic Missile" && uses[0].level == 1 &&
              uses[0].copy_refusal == CopyRefusal::none && uses[0].copy_entry == 0,
          "Magic Missile is one the magic-user can write");
    check(uses[1].copy_refusal == CopyRefusal::known && uses[2].copy_refusal == CopyRefusal::level,
          "Sleep is known already and Fireball beyond the slots, and each says so");

    check(std::ranges::all_of(uses,
                              [](const auto &use)
                              {
                                  return use.cast_refusal == CastRefusal::combat_only &&
                                         use.casts.empty();
                              }),
          "None of the three is cast outside a fight");

    // A spell of each kind the exploration's Cast is asked about.
    const auto mixed = give(mage, {detect_magic, haste, charm_person});
    const auto packed = party.scroll_uses(mage, mixed);
    check(packed.size() == 3 && packed[0].cast_refusal == CastRefusal::none &&
              packed[0].casts.size() == 1 && packed[1].cast_refusal == CastRefusal::combat_only &&
              packed[2].cast_refusal == CastRefusal::combat_only,
          "A scroll in the pack offers the one spell it casts here");
    party.equip(mage, mixed, rules::EquipmentOperation::equip);
    const auto readied = party.scroll_uses(mage, mixed);
    check(readied.size() == 3 && readied[0].cast_refusal == CastRefusal::none &&
              readied[0].casts.size() == 1 &&
              readied[0].casts[0].id == "0:cast:magic_user:detect_magic" &&
              readied[0].casts[0].on_caster && !readied[0].casts[0].whole_party,
          "The readied scroll casts Detect Magic, which needs no target");
    check(readied[0].copy_refusal == CopyRefusal::known &&
              readied[1].copy_refusal == CopyRefusal::level &&
              readied[2].copy_refusal == CopyRefusal::none,
          "What can be written does not depend on the spell's casting");
    const auto camp = party.scroll_actions(mage, mixed);
    check(readied[1].cast_refusal == CastRefusal::combat_only && readied[1].casts.empty() &&
              std::ranges::find(camp, "1:cast:magic_user:haste", &rules::CampAction::id) !=
                  camp.end(),
          "Use keeps Haste for a fight, though the original's camp reads it");
    check(readied[2].cast_refusal == CastRefusal::combat_only && readied[2].casts.empty(),
          "Charm Person has no camp target in the original's spell table");
    party.unequip(mage, mixed);

    const auto in_shop = party.scroll_uses(mage, mixed, true);
    check(in_shop[2].casts.size() == 1 && in_shop[2].casts.front().on_shopkeeper,
          "Charm Person can target the current shopkeeper");
    const auto original_gear = party.member(mage).equipped;
    const auto charm = party.read_shopkeeper_scroll(mage, mixed, in_shop[2].casts.front().id);
    check(!charm.miscast && party.scroll_uses(mage, mixed, true).size() == 2 &&
              party.member(mage).equipped == original_gear,
          "Attempting to charm the shopkeeper spends only Charm Person without touching gear");
    const auto detect = party.read_scroll(mage, mixed, mage, packed[0].casts.front().id);
    check(detect.worked && party.detecting_magic() && party.member(mage).equipped == original_gear,
          "Detect Magic works from an unreadied scroll and leaves readied equipment alone");

    // Enlarge is cast on a member; the second Lightning Bolt adds no row.
    const auto aimed = give(mage, {enlarge, lightning_bolt, lightning_bolt});
    party.equip(mage, aimed, rules::EquipmentOperation::equip);
    const auto targeted = party.scroll_uses(mage, aimed);
    check(targeted.size() == 2 && targeted[0].casts.size() == 1 &&
              !targeted[0].casts[0].on_caster && !targeted[0].casts[0].whole_party,
          "Enlarge asks for a member");
    check(targeted[1].spell == "magic_user:lightning_bolt" &&
              targeted[1].cast_refusal == CastRefusal::combat_only,
          "A spell twice on the scroll is offered once, and Lightning Bolt not cast here");

    // A spell marked on one scroll is marked on every scroll.
    const auto again = give(mage, {magic_missile, 0, 0});
    party.copy_scroll_spell(mage, fighting, uses[0].copy_entry);
    check(party.scroll_uses(mage, fighting)[0].copy_refusal == CopyRefusal::marked &&
              party.scroll_uses(mage, again)[0].copy_refusal == CopyRefusal::marked,
          "Magic Missile waits for the next rest on both scrolls");

    check(party.scroll_uses(fighter, give(fighter, {magic_missile, 0, 0})).empty(),
          "A fighter reads no scroll");
    const auto hidden = carried(party, mage, magic_user_scroll(types, {enlarge, 0, 0}, false));
    check(party.scroll_uses(mage, hidden).empty(), "An unknown scroll offers nothing");

    // A cleric's scroll is read by the cleric alone.
    constexpr std::uint8_t cure_light_wounds = 3;
    const auto divine = carried(party, priest, cleric_scroll(types, {cure_light_wounds, 0, 0}));
    party.equip(priest, divine, rules::EquipmentOperation::equip);
    const auto cure = party.scroll_uses(priest, divine);
    check(cure.size() == 1 && cure[0].casts.size() == 1 &&
              cure[0].copy_refusal == CopyRefusal::known,
          "A cleric casts Cure Light Wounds, and has no need to write it");
}

// Pool of Radiance's Restoration, read from one of the city's scrolls in
// camp (magic.pas, SpellRestoration): the drained member gets its level back.
void pool_restoration_scroll_gives_a_level_back()
{
    const auto types = scroll_types();
    const original::Content content{{}, types};
    std::shared_ptr<const rules::CharacterRules> creation = original::character_rules();
    CampaignParty party(original::rules_module(content), creation);
    const auto priest = member_with(party, creation, "cleric", "Tobin");
    const auto fighter = party.add_pc(made_fighter(creation));
    party.add_coins(Coin::gold, 3000);
    party.award_experience(2 * 2001, "test:pool-restoration");
    party.train_at_hall_level(fighter, TrainingHall::fighters, {});
    check(party.member(fighter).character.sheet().original->class_levels[2] == 2,
          "The fighter trained to level 2");
    leave_a_fight(party, fighter, 1);
    check(party.member(fighter).character.sheet().original->class_levels[2] == 1 &&
              party.member(fighter).character.sheet().original->drained_levels == 1,
          "A fight drains the fighter a level");

    constexpr std::uint8_t restoration = 56;
    const auto scroll = carried(party, priest, cleric_scroll(types, {restoration, restoration, 0}));
    party.equip(priest, scroll, rules::EquipmentOperation::equip);
    const auto read = party.scroll_actions(priest, scroll);
    check(read.size() == 2 && read[0].id == "0:cast:cleric:restoration",
          "The scroll offers its two Restorations");
    check(party.read_scroll(priest, scroll, fighter, "0:cast:cleric:restoration").worked,
          "The cleric reads Restoration on the fighter");
    const auto &restored = party.member(fighter);
    check(restored.character.sheet().original->class_levels[2] == 2 &&
              restored.character.sheet().original->drained_levels == 0 &&
              restored.experience >= 2001,
          "Restoration gives the drained level back, with at least its experience");
    check(party.scroll_actions(priest, scroll).size() == 1,
          "One Restoration is left on the scroll");
}
} // namespace

int main(int argc, char **argv)
{
    try
    {
        if (argc > 1)
        {
            if (argc == 3 && std::string_view(argv[1]) == "--write-curse-import-fixtures")
            {
                write_curse_import_fixtures(argv[2]);
                return 0;
            }
            check(argc == 4 && std::string_view(argv[1]) == "--write-scribe-fixtures",
                  "Usage: opengold_original_creation_tests [--write-curse-import-fixtures WORK | "
                  "--write-scribe-fixtures DIRECTORY UA_DESIGN]");
            std::filesystem::create_directories(argv[2]);
            original_inventory_scrolls_use_each_games_table(argv[2], argv[3]);
            return 0;
        }
        creation_points();
        strength_above_18_70_costs_two_points();
        every_fighter_but_a_halfling_can_reach_18_00();
        a_stored_roll_is_restored_whole();
        the_original_pages_in_their_order();
#ifndef PRODUCTION_BUILD
        admin_experience_enables_original_training();
#endif
        a_fighter_trains_and_keeps_the_level();
        ua_fixed_hit_points_survive_replay();
        fixed_levels_add_no_constitution_in_curse_and_gateway();
        the_kit_counts_the_trained_classes_constitution();
        three_rangers_can_join();
        curse_humans_change_class();
        sequel_humans_change_class();
        characters_ready_original_gear();
        item_kinds_name_the_games_own_items();
        a_dual_class_keeps_its_earlier_levels();
        realms_sequels_keep_permanent_scores_and_rolled_hit_points();
        secret_filters_the_curse_spellbook();
        pool_and_shops_by_game();
        the_pool_offers_original_characters();
        pool_archers_omit_legacy_arrows();
        a_magic_user_memorizes_and_learns();
        a_magic_user_scribes_a_scroll();
        scroll_identification_and_scribing();
        high_level_preparation_finishes_on_the_dos_clock();
        spiritual_hammer_is_prepared_in_each_original_camp();
        a_rest_lasts_any_length_and_memorizing_takes_time();
        planned_rest_heals_every_eligible_member();
        an_interrupted_rest_keeps_what_its_time_gave();
        a_camp_is_interrupted_while_it_rests_and_memorizes();
        a_cleric_cures_in_camp();
        the_temple_heals_and_raises();
        conditions_outlast_fights();
        later_temples_stand_up_the_poisoned();
        a_paladin_cures_disease();
        a_fight_starts_with_lasting_conditions();
        camp_spells_last_and_diseases_waste();
        secret_races_and_items();
        camp_effects_carry_into_fights();
        high_level_wards_can_be_cast_before_combat();
        raise_dead_costs_constitution();
        scripts_harm_as_the_original();
        a_potion_heals_outside_a_fight();
        a_dragon_breath_scroll_protects_before_combat();
        a_script_save_counts_the_members_effects();
        an_npc_joins_as_its_record();
        a_drain_lasts_beyond_the_fight();
        a_camp_cure_keeps_a_training_since_the_fight();
        darkness_restoration_gives_levels_back();
        cast_dispel_from_camp();
        pool_camp_casts_its_own_spells();
        pool_animates_dead_in_camp();
        pool_adventure_and_camp_animate_the_same_roster();
        friends_in_every_camp();
        find_traps_follows_its_caster();
        prayer_targets_and_secret_memory();
        pool_scrolls_are_read_in_camp();
        a_scrolls_spells_say_what_use_allows();
        original_inventory_scrolls_use_each_games_table();
        original_linked_scrolls_spend_in_native_order();
        pool_restoration_scroll_gives_a_level_back();
        ages_change_after_creation();
        girdle_hit_points();
        readied_weapons_survive_entering_combat();
        items_are_readied_mid_fight();
        a_black_pudding_eats_armor();
        time_passes_between_rests();
        mummy_rot_blocks_ordinary_healing();
        pool_clerics_hall_trains_paladins();
        pool_paladin_progression_and_camp();
        ua_paladins_confirm_healthy_cures();
        barkskin_in_camp_uses_the_titles_handler();
        camp_invisibility_to_animals_follows_each_dispatch();
        the_kits_rot_takes_charisma_month_by_month();
        curse_clerics_heal_and_raise_in_camp();
        secret_clerics_heal_in_camp();
        darkness_spells_in_camp();
        a_pool_character_comes_to_curse();
        original_saved_characters_come_to_curse();
        curse_paladins_and_rangers();
        secret_rangers_memorize_their_spells();
        secret_characters_start_trained();
        gateway_characters_start_low_and_stop_at_caps();
        darkness_characters_start_high();
        darkness_characters_start_equipped();
        treasures_characters_start_equipped();
        treasures_characters_start_with_their_experience();
        treasures_magic_users_choose_their_spells();
        wizard_locks_bash_on_the_barred_column();
        shipped_wizard_locks_follow_the_native_party_order();
        pool_wizard_locks_open_to_great_strength();
        scripts_read_each_thief_skill();
        scripts_read_the_save_and_movement_and_stone();
        script_saves_count_lasting_effects();
        pool_restoration_raises_the_original_class();
        party_strength_rates_as_the_original();
        std::cout << "Original creation tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
