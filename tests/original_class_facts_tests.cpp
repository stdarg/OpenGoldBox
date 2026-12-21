#include "opengold/original.h"
#include "opengold/original_class_facts.h"
#include "opengold/original_spells.h"
#include "test_support.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>

using namespace opengold;
using namespace opengold::original;
using opengold::test::check;
using Game = GoldBoxGame;

// The class numbers the Class step of creation shows under the original rules.
namespace
{
ClassLevels levels_of(ClassSlot slot, int level)
{
    ClassLevels levels{};
    level_in(levels, slot) = level;
    return levels;
}

rules::AbilityArray<int> every_score(int score)
{
    rules::AbilityArray<int> scores{};
    for (const auto ability : rules::all_abilities)
    {
        scores[ability] = score;
    }
    return scores;
}

void first_level_dice()
{
    const auto pool = first_level_hit_dice(ClassSlot::fighter, Game::pool_of_radiance);
    check(pool.dice == DiceRoll{1, 10} && !pool.better_of_two && pool.least == 6,
          "Pool's fighter rolls a d10 once and keeps at least 6");
    const auto curse = first_level_hit_dice(ClassSlot::ranger, Game::curse_of_the_azure_bonds);
    check(curse.dice == DiceRoll{2, 8} && curse.better_of_two && curse.least == 0,
          "Curse's ranger keeps the better of two rolls of 2d8");
    check(first_level_hit_dice(ClassSlot::cleric, Game::curse_of_the_azure_bonds).dice ==
              DiceRoll{1, 8} &&
              first_level_hit_dice(ClassSlot::cleric, Game::secret_of_the_silver_blades).dice ==
                  DiceRoll{2, 8},
          "Only Secret's cleric of the Realms rolls two dice");
    check(first_level_hit_dice(ClassSlot::cleric, Game::champions_of_krynn, {1, 0, 0}).dice ==
              DiceRoll{2, 8} &&
              first_level_hit_dice(ClassSlot::cleric, Game::champions_of_krynn, {5, 0, 0}).dice ==
                  DiceRoll{1, 8} &&
              first_level_hit_dice(ClassSlot::cleric, Game::dark_queen_of_krynn, {1, 0, 0}).dice ==
                  DiceRoll{1, 8},
          "A good deity's cleric rolls two dice in Champions, one in Dark Queen");
    check(first_level_hit_dice(ClassSlot::monk, Game::death_knights_of_krynn).dice ==
              DiceRoll{2, 10},
          "A Krynn knight rolls 2d10");
}

void training_dice()
{
    const auto pool = training_hit_dice(ClassSlot::fighter, Game::pool_of_radiance);
    check(pool.dice == DiceRoll{1, 10} && !pool.better_of_two && pool.fixed_from_level == 0,
          "Pool rolls a fighter's d10 once at every level");
    const auto fighter = training_hit_dice(ClassSlot::fighter, Game::curse_of_the_azure_bonds);
    check(fighter.dice == DiceRoll{1, 10} && fighter.better_of_two &&
              fighter.fixed_from_level == 10 && fighter.fixed_amount == 3,
          "Curse's fighter gains 3 Hit Points a level from level 10");
    const auto ranger = training_hit_dice(ClassSlot::ranger, Game::secret_of_the_silver_blades);
    check(ranger.dice == DiceRoll{1, 8} && ranger.fixed_from_level == 11 &&
              ranger.fixed_amount == 2,
          "A ranger rolls one d8 at later levels, and gains 2 from level 11");
    const auto mage = training_hit_dice(ClassSlot::magic_user, Game::pools_of_darkness);
    check(mage.fixed_from_level == 12 && mage.fixed_amount == 1,
          "A magic-user gains 1 Hit Point a level from level 12");
    check(training_hit_dice(ClassSlot::cleric, Game::dark_queen_of_krynn).fixed_amount == 1 &&
              training_hit_dice(ClassSlot::cleric, Game::death_knights_of_krynn).fixed_amount == 2,
          "Dark Queen's cleric gains 1 where Death Knights' gains 2");
    const auto knight = training_hit_dice(ClassSlot::monk, Game::death_knights_of_krynn);
    check(knight.dice == DiceRoll{1, 10} && knight.fixed_from_level == 10 &&
              knight.fixed_amount == 3,
          "A Death Knights knight rolls a d10, and gains 3 from level 10");
}

void money()
{
    const auto pool = starting_money(Profession::fighter_thief, Game::pool_of_radiance);
    check(pool.dice == std::vector<DiceRoll>{{5, 4}, {2, 6}} && pool.multiplier == 10 &&
              pool.averaged && pool.platinum == 0 && !pool.dice_are_platinum,
          "Pool averages its classes' dice, times 10, in gold");
    const auto curse = starting_money(Profession::fighter, Game::curse_of_the_azure_bonds);
    check(curse.dice.empty() && curse.platinum == 300, "Curse starts with 300 platinum");
    check(starting_money(Profession::thief, Game::secret_of_the_silver_blades).dice ==
              std::vector<DiceRoll>{{2, 6}} &&
              starting_money(Profession::fighter, Game::secret_of_the_silver_blades).dice.empty(),
          "In Secret only a thief brings gold");
    const auto knight = starting_money(Profession::knight, Game::champions_of_krynn);
    check(knight.dice == std::vector<DiceRoll>{{1, 4}} && knight.bonus_percent == 20 &&
              knight.dice_are_platinum && !knight.averaged,
          "A Champions knight rolls 1d4 and a fifth more");
    check(starting_money(Profession::fighter, Game::dark_queen_of_krynn).platinum == 200 &&
              starting_money(Profession::fighter, Game::death_knights_of_krynn).platinum == 500 &&
              starting_money(Profession::fighter, Game::gateway_to_the_savage_frontier)
                      .platinum == 35,
          "The later games start with platinum alone");
    // Creation rolls the same dice: the money first, as it always has.
    for (std::uint64_t seed = 1; seed < 20; ++seed)
    {
        RandomState creation{seed};
        const auto rolled = roll_character(Race::half_elf, Profession::fighter_thief,
                                           Game::pool_of_radiance, creation);
        check(rolled.gold >= 0 && rolled.gold % 5 == 0 && rolled.gold <= (20 + 12) * 10 / 2,
              "Pool's rolled gold is within its dice");
    }
}

void attacks()
{
    const auto rate = [](ClassSlot slot, int level, Game game)
    {
        return melee_attack_rate(levels_of(slot, level), game);
    };
    check(rate(ClassSlot::fighter, 6, Game::pool_of_radiance) == 2 &&
              rate(ClassSlot::fighter, 7, Game::pool_of_radiance) == 3 &&
              rate(ClassSlot::fighter, 13, Game::pool_of_radiance) == 3,
          "Pool's fighter strikes three times in two rounds from level 7");
    check(rate(ClassSlot::paladin, 7, Game::curse_of_the_azure_bonds) == 3 &&
              rate(ClassSlot::ranger, 7, Game::curse_of_the_azure_bonds) == 2 &&
              rate(ClassSlot::ranger, 8, Game::curse_of_the_azure_bonds) == 3 &&
              rate(ClassSlot::fighter, 13, Game::curse_of_the_azure_bonds) == 3,
          "Curse adds the paladin from level 7 and the ranger from 8");
    check(rate(ClassSlot::fighter, 13, Game::secret_of_the_silver_blades) == 4 &&
              rate(ClassSlot::ranger, 14, Game::pools_of_darkness) == 3 &&
              rate(ClassSlot::ranger, 15, Game::pools_of_darkness) == 4,
          "Secret and the later Realms games strike twice a round from 13, a ranger from 15");
    check(rate(ClassSlot::monk, 7, Game::champions_of_krynn) == 3 &&
              rate(ClassSlot::monk, 13, Game::death_knights_of_krynn) == 4 &&
              rate(ClassSlot::ranger, 15, Game::death_knights_of_krynn) == 3 &&
              rate(ClassSlot::ranger, 15, Game::dark_queen_of_krynn) == 4,
          "Krynn's knights strike as fighters; only Dark Queen's ranger reaches two a round");
    check(rate(ClassSlot::thief, 18, Game::pools_of_darkness) == 2 &&
              rate(ClassSlot::cleric, 18, Game::pools_of_darkness) == 2 &&
              rate(ClassSlot::magic_user, 18, Game::pools_of_darkness) == 2,
          "The other classes strike once a round at every level");
}

void levels()
{
    const auto low = every_score(3), high = every_score(18);
    const auto top = [&](Race race, ClassSlot slot, Game game, bool strong = true)
    {
        return highest_level(race, slot, strong ? high : low, game);
    };
    check(top(Race::human, ClassSlot::fighter, Game::pool_of_radiance) == 8 &&
              top(Race::human, ClassSlot::cleric, Game::pool_of_radiance) == 6 &&
              top(Race::human, ClassSlot::magic_user, Game::pool_of_radiance) == 6 &&
              top(Race::human, ClassSlot::thief, Game::pool_of_radiance) == 9,
          "Pool's experience tables end at levels 8, 6, 6 and 9");
    check(top(Race::half_elf, ClassSlot::cleric, Game::pool_of_radiance) == 5 &&
              top(Race::dwarf, ClassSlot::fighter, Game::pool_of_radiance, false) == 7 &&
              top(Race::dwarf, ClassSlot::fighter, Game::pool_of_radiance) == 8,
          "A race's limit comes first, and may rise with its scores");
    check(top(Race::human, ClassSlot::cleric, Game::gateway_to_the_savage_frontier) == 6 &&
              top(Race::human, ClassSlot::fighter, Game::gateway_to_the_savage_frontier) == 8 &&
              top(Race::human, ClassSlot::cleric, Game::treasures_of_the_savage_frontier) == 10 &&
              top(Race::human, ClassSlot::fighter, Game::treasures_of_the_savage_frontier) == 11,
          "Gateway and Treasures cap each class");
    check(top(Race::human, ClassSlot::fighter, Game::pools_of_darkness) == 40,
          "Pools of Darkness's tables run to level 40");
}

void orders()
{
    const auto needs = [](ClassSlot slot, KrynnOrders krynn, Game game)
    {
        return experience_for_level(slot, 2, game, krynn);
    };
    check(needs(ClassSlot::cleric, {1, 0, 0}, Game::death_knights_of_krynn) == 4000 &&
              needs(ClassSlot::cleric, {5, 0, 0}, Game::death_knights_of_krynn) == 3000,
          "A neutral deity's cleric needs less experience in Death Knights");
    check(experience_for_level(ClassSlot::monk, 4, Game::champions_of_krynn, {0, 0, 1}) ==
              18500 &&
              experience_for_level(ClassSlot::monk, 4, Game::champions_of_krynn, {0, 0, 3}) ==
                  27000,
          "A knight of the Rose needs more experience than one of the Crown");
    check(experience_for_level(ClassSlot::fighter, 2, Game::pool_of_radiance, {}) ==
              experience_for_level(ClassSlot::fighter, 2, Game::pool_of_radiance),
          "The Realms games have no orders");
    const auto cleric = levels_of(ClassSlot::cleric, 1);
    check(caster_slots(cleric, 12, 9, Game::champions_of_krynn, {1, 0, 0}).cleric[0] == 1 &&
              caster_slots(cleric, 12, 9, Game::champions_of_krynn, {5, 0, 0}).cleric[0] == 2 &&
              caster_slots(cleric, 12, 9, Game::death_knights_of_krynn, {5, 0, 0}).cleric[0] ==
                  2 &&
              caster_slots(cleric, 12, 9, Game::dark_queen_of_krynn, {1, 0, 0}).cleric[0] == 1,
          "A neutral deity's cleric starts with two first-level spells");
    const auto knight = levels_of(ClassSlot::monk, 6);
    check(caster_slots(knight, 12, 9, Game::champions_of_krynn, {0, 0, 1}).cleric[0] == 0 &&
              caster_slots(knight, 12, 9, Game::champions_of_krynn, {0, 0, 2}).cleric[0] == 1,
          "A knight of the Sword casts a cleric's spell at level 6; one of the Crown none");
    check(caster_slots(cleric, 12, 9, Game::curse_of_the_azure_bonds, {}).cleric ==
              caster_slots(cleric, 12, 9, Game::curse_of_the_azure_bonds).cleric,
          "The Realms games' slots are caster_slots'");
}

void game_rules()
{
    check(!humans_change_class(Game::pool_of_radiance) &&
              humans_change_class(Game::curse_of_the_azure_bonds) &&
              humans_change_class(Game::unlimited_adventures) &&
              !humans_change_class(Game::champions_of_krynn),
          "Humans change class from Curse on, never in Pool or on Krynn");
    check(trains_one_class_a_visit(Game::curse_of_the_azure_bonds) &&
              trains_one_class_a_visit(Game::treasures_of_the_savage_frontier) &&
              !trains_one_class_a_visit(Game::pool_of_radiance) &&
              !trains_one_class_a_visit(Game::secret_of_the_silver_blades),
          "Curse, Gateway and Treasures train one class a visit");
    check(!armor_bars_human_magic(Game::pool_of_radiance) &&
              armor_bars_human_magic(Game::curse_of_the_azure_bonds) &&
              armor_bars_human_magic(Game::pools_of_darkness) &&
              armor_bars_human_magic(Game::death_knights_of_krynn) &&
              !armor_bars_human_magic(Game::dark_queen_of_krynn) &&
              !armor_bars_human_magic(Game::unlimited_adventures),
          "Armor bars a human magic-user's spells from Curse to Death Knights");
    check(turning_undead(Game::secret_of_the_silver_blades) == TurningUndead{false, 0} &&
              turning_undead(Game::pool_of_radiance) == TurningUndead{true, 0} &&
              turning_undead(Game::champions_of_krynn) == TurningUndead{true, 0} &&
              turning_undead(Game::gateway_to_the_savage_frontier) == TurningUndead{true, 3} &&
              turning_undead(Game::death_knights_of_krynn) == TurningUndead{true, 3},
          "Secret has no turning; paladins turn from level 3 in the later games");
    check(backstab_multiple(1, Game::pool_of_radiance) == 2 &&
              backstab_multiple(4, Game::pool_of_radiance) == 2 &&
              backstab_multiple(5, Game::pool_of_radiance) == 3 &&
              backstab_multiple(9, Game::pool_of_radiance) == 4 &&
              backstab_multiple(17, Game::secret_of_the_silver_blades) == 6 &&
              backstab_multiple(17, Game::pools_of_darkness) == 5,
          "A backstab multiplies by 2 to level 4, 3 to 8, 4 from 9; by 5 at most in Pools");
    check(backstab_rules(Game::pool_of_radiance) == BackstabRules{2, false, false} &&
              backstab_rules(Game::champions_of_krynn) == BackstabRules{2, false, false} &&
              backstab_rules(Game::death_knights_of_krynn) == BackstabRules{2, false, false} &&
              backstab_rules(Game::curse_of_the_azure_bonds) == BackstabRules{4, true, false} &&
              backstab_rules(Game::gateway_to_the_savage_frontier) ==
                  BackstabRules{4, true, false} &&
              backstab_rules(Game::secret_of_the_silver_blades) == BackstabRules{4, true, true} &&
              backstab_rules(Game::pools_of_darkness) == BackstabRules{4, true, true} &&
              backstab_rules(Game::treasures_of_the_savage_frontier) ==
                  BackstabRules{4, true, true} &&
              backstab_rules(Game::dark_queen_of_krynn) == BackstabRules{4, true, true} &&
              backstab_rules(Game::unlimited_adventures) == BackstabRules{4, true, true},
          "A backstab takes 2 or 4 from the Armor Class from behind, by the game's fights");
    check(sweeps(ClassSlot::fighter, Game::pool_of_radiance) &&
              sweeps(ClassSlot::fighter, Game::dark_queen_of_krynn) &&
              sweeps(ClassSlot::fighter, Game::unlimited_adventures) &&
              !sweeps(ClassSlot::fighter, Game::pools_of_darkness) &&
              !sweeps(ClassSlot::fighter, Game::treasures_of_the_savage_frontier) &&
              !sweeps(ClassSlot::paladin, Game::curse_of_the_azure_bonds) &&
              !sweeps(ClassSlot::ranger, Game::curse_of_the_azure_bonds) &&
              !sweeps(ClassSlot::thief, Game::pool_of_radiance) &&
              sweeps(ClassSlot::monk, Game::champions_of_krynn) &&
              sweeps(ClassSlot::ranger, Game::champions_of_krynn) &&
              !sweeps(ClassSlot::monk, Game::death_knights_of_krynn) &&
              !sweeps(ClassSlot::ranger, Game::death_knights_of_krynn),
          "A fighter sweeps but in Pools of Darkness and Treasures; in Champions a knight and a ranger too");
    check(paladin_cures_a_week(1, Game::curse_of_the_azure_bonds) == 1 &&
              paladin_cures_a_week(5, Game::curse_of_the_azure_bonds) == 1 &&
              paladin_cures_a_week(6, Game::curse_of_the_azure_bonds) == 2 &&
              paladin_cures_a_week(11, Game::pools_of_darkness) == 3 &&
              paladin_cures_a_week(4, Game::unlimited_adventures) == 1 &&
              paladin_cures_a_week(5, Game::unlimited_adventures) == 2,
          "A paladin cures disease once a week for each 5 levels begun; the kit from each 5 reached");
}

rules::CharacterDraft draft(std::string race, std::string character_class)
{
    rules::CharacterDraft d;
    d.race = std::move(race);
    d.gender = "male";
    d.character_class = std::move(character_class);
    return d;
}

void new_characters()
{
    const auto facts = [](Game game, std::string race, std::string character_class)
    {
        return new_character_facts(*character_rules(default_aging, game),
                                   draft(std::move(race), std::move(character_class)));
    };
    const auto at = [](ClassSlot slot)
    {
        return static_cast<std::size_t>(slot);
    };
    const auto pool = facts(Game::pool_of_radiance, "human", "fighter");
    check(pool.alignments.size() == 9 && pool.levels[at(ClassSlot::fighter)] == Range{1, 1} &&
              pool.levels[at(ClassSlot::cleric)] == Range{0, 0} &&
              pool.experience == Range{0, 0} && pool.platinum == Range{0, 0} &&
              pool.lowest_scores[rules::Ability::strength] == 9,
          "Pool's fighter starts at level 1 with nothing, of any alignment");
    const auto paladin = facts(Game::curse_of_the_azure_bonds, "human", "paladin");
    check(paladin.alignments == std::vector<std::string>{"lawful_good"} &&
              paladin.experience == Range{25000, 25000} && paladin.platinum == Range{300, 300} &&
              paladin.levels[at(ClassSlot::paladin)].least ==
                  starting_reach(ClassSlot::paladin, Profession::paladin,
                                 Game::curse_of_the_azure_bonds),
          "Curse's paladin is lawful good and starts with 25,000 experience");
    const auto shared = facts(Game::curse_of_the_azure_bonds, "half_elf", "fighter_thief");
    check(shared.experience == Range{12500, 12500}, "Two classes start with half each");
    const auto champion = facts(Game::champions_of_krynn, "krynn_human", "cleric");
    check(champion.experience == Range{1500, 2000},
          "A Champions cleric of a neutral alignment starts with less experience");
    const auto knights = facts(Game::death_knights_of_krynn, "krynn_human", "cleric");
    check(knights.levels[at(ClassSlot::cleric)] == Range{7, 8},
          "A Death Knights cleric starts at level 7 or 8 by its deity, not " +
              std::to_string(knights.levels[at(ClassSlot::cleric)].least) + " to " +
              std::to_string(knights.levels[at(ClassSlot::cleric)].most));
    const auto limited = facts(Game::dark_queen_of_krynn, "kender", "fighter");
    check(limited.levels[at(ClassSlot::fighter)] == Range{5, 5},
          "A race's limit holds a new character's level");
}
// The names of the spells, in their order.
std::vector<std::string> spell_names(const std::vector<int> &numbers, Game game)
{
    std::vector<std::string> names;
    for (const int number : numbers)
    {
        names.emplace_back(spell(number, game)->name);
    }
    return names;
}

void paladins()
{
    check(protected_from_evil(levels_of(ClassSlot::paladin, 1)) &&
              !protected_from_evil(levels_of(ClassSlot::fighter, 9)),
          "A paladin is protected from evil in every fight, a fighter is not");
    check(saves_better_than_fighter(ClassSlot::paladin, 20, Game::curse_of_the_azure_bonds) == 2 &&
              saves_better_than_fighter(ClassSlot::paladin, 21, Game::pools_of_darkness) == 2 &&
              saves_better_than_fighter(ClassSlot::paladin, 21, Game::unlimited_adventures) == 2,
          "A Realms paladin saves 2 better than a fighter at every level");
    check(saves_better_than_fighter(ClassSlot::paladin, 20, Game::death_knights_of_krynn) == 0 &&
              saves_better_than_fighter(ClassSlot::paladin, 20, Game::dark_queen_of_krynn) == 0,
          "A Krynn paladin saves as a fighter");
    check(saves_better_than_fighter(ClassSlot::thief, 12, Game::curse_of_the_azure_bonds) ==
              std::nullopt,
          "A thief's saves differ from a fighter's by more than one number");
}

void spell_levels_by_score()
{
    using Needs = std::vector<SpellLevelNeed>;
    const auto pools_cleric =
        spell_level_needs(ClassSlot::cleric, 30, 9, 3, Game::pools_of_darkness);
    check(pools_cleric.cleric == Needs{{6, 17}, {7, 18}} && pools_cleric.magic_user.empty(),
          "A Pools of Darkness cleric's 6th and 7th spell levels need Wisdom 17 and 18");
    const auto pools_mage =
        spell_level_needs(ClassSlot::magic_user, 30, 3, 9, Game::pools_of_darkness);
    check(pools_mage.magic_user == Needs{{6, 12}, {7, 14}, {8, 16}, {9, 18}},
          "A Pools of Darkness magic-user's 6th to 9th need Intelligence 12, 14, 16, 18");
    check(spell_level_needs(ClassSlot::magic_user, 30, 3, 9, Game::pool_of_radiance)
                  .magic_user.empty() &&
              spell_level_needs(ClassSlot::cleric, 30, 9, 3, Game::curse_of_the_azure_bonds)
                  .cleric.empty(),
          "Pool and Curse ask no score of a spell level");
    check(spell_level_needs(ClassSlot::magic_user, 18, 3, 9, Game::death_knights_of_krynn,
                            {0, 1, 0})
                  .magic_user.empty() &&
              spell_level_needs(ClassSlot::cleric, 18, 9, 3, Game::champions_of_krynn, {1, 0, 0})
                  .cleric.empty(),
          "Champions and Death Knights ask no score of a spell level");
    check(spell_level_needs(ClassSlot::cleric, 30, 9, 3, Game::dark_queen_of_krynn, {1, 0, 0})
                  .cleric == Needs{{6, 17}, {7, 18}},
          "A Dark Queen cleric's 6th and 7th spell levels need Wisdom 17 and 18");
}

void krynn_moons_and_deities()
{
    const auto champions = robe_moon(1, Game::champions_of_krynn);
    check(champions.days_a_phase == 9 && champions.raised_caster_level_from == 6 &&
              !champions.extra_spells_need_slots &&
              champions.phases == std::array<MoonPhaseEffects, 4>{{{0, -1, 0},
                                                                    {1, 0, 0},
                                                                    {2, 1, 0},
                                                                    {0, 0, 0}}},
          "Solinari: 9 days a phase; new -1 caster level, waxing 1 spell, full 2 and +1 from level 6");
    check(robe_moon(2, Game::champions_of_krynn).days_a_phase == 2, "Lunitari: 2 days a phase");
    for (const auto game : {Game::death_knights_of_krynn, Game::dark_queen_of_krynn})
    {
        const auto moon = robe_moon(2, game);
        check(moon.extra_spells_need_slots && moon.phases[0].saving_throws == -1 &&
                  moon.phases[2].saving_throws == 1 && moon.phases[1].saving_throws == 0,
              "Death Knights and Dark Queen: the new moon saves 1 worse, the full 1 better");
    }
    const auto mishakal = deity_gifts(4, Race::krynn_human);
    check(mishakal.a_day == 3 && mishakal.thac0_better == 0 &&
              spell_names(mishakal.spells, Game::dark_queen_of_krynn) ==
                  std::vector<std::string>{"Remove Curse", "Bless", "Charm Person"},
          "Mishakal grants three gifts a day");
    check(deity_gifts(3, Race::krynn_human).thac0_better == 1 &&
              deity_gifts(6, Race::krynn_human) == DeityGifts{} &&
              deity_gifts(6, Race::mountain_dwarf).thac0_better == 1 &&
              deity_gifts(6, Race::mountain_dwarf).spells.empty(),
          "Kiri-Jolith betters any cleric's THAC0, Reorx only a dwarf's, and grants nothing");
}

void starting_spells_by_title()
{
    const auto groups = [](Game game, std::string race, std::string character_class)
    {
        return starting_spells(*character_rules(default_aging, game),
                               draft(std::move(race), std::move(character_class)));
    };
    const auto numbers = [](const StartingSpells &group)
    {
        std::vector<int> spells;
        for (const auto &known : group.spells)
        {
            spells.push_back(known.number);
        }
        return spells;
    };
    const auto pool = groups(Game::pool_of_radiance, "human", "magic_user");
    check(pool.size() == 1 && pool[0].alignments.size() == 9 &&
              spell_names(numbers(pool[0]), Game::pool_of_radiance) ==
                  std::vector<std::string>{"Detect Magic", "Read Magic", "Shield", "Sleep"},
          "Pool's magic-user starts with Detect Magic, Read Magic, Shield and Sleep");
    check(groups(Game::pool_of_radiance, "human", "fighter")[0].spells.empty(),
          "A fighter knows no spell");
    const auto darkness = groups(Game::pools_of_darkness, "human", "magic_user");
    const auto disintegrate = std::ranges::find_if(
        darkness[0].spells,
        [](const StartingSpell &known)
        {
            return spell(known.number, Game::pools_of_darkness)->name == "Disintegrate";
        });
    const auto sleep = std::ranges::find_if(darkness[0].spells,
                                            [](const StartingSpell &known)
                                            {
                                                return spell(known.number,
                                                             Game::pools_of_darkness)
                                                           ->name == "Sleep";
                                            });
    check(darkness.size() == 1 && disintegrate != darkness[0].spells.end() &&
              disintegrate->least_score == 12 && sleep != darkness[0].spells.end() &&
              sleep->least_score == 9,
          "Pools of Darkness's magic-user knows Disintegrate with Intelligence 12, Sleep with 9");
    const auto treasures = groups(Game::treasures_of_the_savage_frontier, "human", "magic_user");
    check(treasures.size() == 1 && treasures[0].chosen == std::vector<int>{5, 2, 1} &&
              spell_names(numbers(treasures[0]), Game::treasures_of_the_savage_frontier) ==
                  std::vector<std::string>{"Read Magic"},
          "Treasures' magic-user knows Read Magic and chooses 5, 2 and 1 spells");
    const auto knights = groups(Game::death_knights_of_krynn, "krynn_human", "magic_user");
    check(knights.size() == 2 && knights[0].orders.robe == 1 && knights[1].orders.robe == 2 &&
              knights[0].alignments.size() == 3 && knights[1].alignments.size() == 3,
          "Death Knights' White and Red Robes start with spells of their own");
    const auto cleric = groups(Game::champions_of_krynn, "krynn_human", "cleric");
    check(cleric.size() == 1 && std::ranges::none_of(cleric[0].spells,
                                                     [](const StartingSpell &known)
                                                     {
                                                         return known.number > 500;
                                                     }),
          "A Champions cleric's known spells leave its deity's gifts out");
}

void starting_equipment()
{
    const auto items = [](Game game, std::string race, std::string character_class)
    {
        return new_character_facts(*character_rules(default_aging, game),
                                   draft(std::move(race), std::move(character_class)))
            .starting_items;
    };
    check(items(Game::pool_of_radiance, "human", "fighter").empty() &&
              items(Game::curse_of_the_azure_bonds, "human", "paladin").empty(),
          "Pool and Curse give no equipment");
    check(items(Game::pools_of_darkness, "human", "paladin") ==
              starting_items(levels_of(ClassSlot::paladin, 1), Game::pools_of_darkness) &&
              !items(Game::pools_of_darkness, "human", "paladin").empty(),
          "A Pools of Darkness paladin gets the game's warrior equipment");
    check(!items(Game::champions_of_krynn, "krynn_human", "knight").empty() &&
              items(Game::champions_of_krynn, "krynn_human", "fighter").empty(),
          "Champions equips only its knights");
}
// An item kind of the given type whose ITEMS row lets the classes of
// `bits` ready it.
ItemKind kind_of(std::uint8_t type, std::uint8_t bits, ItemPlace place)
{
    ItemKind kind;
    kind.name = "Kind " + std::to_string(type);
    kind.type = type;
    kind.base.class_restrictions = bits;
    kind.place = place;
    return kind;
}

void readying_by_class()
{
    // Curse's bits: magic-user 01h, cleric 02h, thief 04h, fighter 08h.
    const auto dagger = kind_of(8, 0x0D, ItemPlace::weapon);
    check(readies(dagger, levels_of(ClassSlot::magic_user, 1), Race::human,
                  Game::curse_of_the_azure_bonds) &&
              !readies(dagger, levels_of(ClassSlot::cleric, 1), Race::human,
                       Game::curse_of_the_azure_bonds),
          "Curse's ready check reads the item type's class bits");
    ClassLevels fighter_cleric = levels_of(ClassSlot::cleric, 1);
    fighter_cleric[static_cast<std::size_t>(ClassSlot::fighter)] = 1;
    check(readies(dagger, fighter_cleric, Race::human, Game::curse_of_the_azure_bonds),
          "A multi-class character readies what any of its classes may");
    // Death Knights: a hoopak (67) is a kender's; a magic-user's scroll (39)
    // one of its own robe's order, or a thief's from level 10.
    const auto hoopak = kind_of(67, 0xFE, ItemPlace::weapon);
    check(readies(hoopak, levels_of(ClassSlot::fighter, 1), Race::kender,
                  Game::death_knights_of_krynn) &&
              !readies(hoopak, levels_of(ClassSlot::fighter, 1), Race::krynn_human,
                       Game::death_knights_of_krynn),
          "Only a kender readies a hoopak");
    const auto scroll = kind_of(39, 0x05, ItemPlace::scroll);
    const auto mage = levels_of(ClassSlot::magic_user, 1);
    check(readies(scroll, mage, Race::krynn_human, Game::death_knights_of_krynn, 1, 1) &&
              !readies(scroll, mage, Race::krynn_human, Game::death_knights_of_krynn, 1, 2),
          "A Krynn magic-user readies only its own order's scrolls");
    check(!readies(scroll, levels_of(ClassSlot::thief, 9), Race::krynn_human,
                   Game::death_knights_of_krynn) &&
              readies(scroll, levels_of(ClassSlot::thief, 10), Race::krynn_human,
                      Game::death_knights_of_krynn) &&
              !readies(scroll, levels_of(ClassSlot::thief, 10), Race::krynn_human,
                       Game::champions_of_krynn),
          "From Death Knights on a thief of level 10 readies any order's scroll");
    check(scroll_spells(scroll, Game::death_knights_of_krynn) == SpellClass::magic_user &&
              scroll_spells(kind_of(40, 0x92, ItemPlace::scroll), Game::pools_of_darkness) ==
                  SpellClass::cleric &&
              !scroll_spells(kind_of(73, 0xFF, ItemPlace::scroll), Game::dark_queen_of_krynn),
          "A scroll holds the spells of the class its ITEMS row admits; a bundle neither");
}

void reading_scrolls()
{
    const std::array thief{ClassSlot::thief};
    const std::array mage{ClassSlot::magic_user};
    const std::array cleric{ClassSlot::cleric};
    check(scroll_reading(SpellClass::magic_user, thief, Race::human,
                         Game::curse_of_the_azure_bonds) == ScrollReading{10, 75, 0},
          "A Curse thief casts from a scroll from level 10, 75% of the time");
    check(scroll_reading(SpellClass::magic_user, thief, Race::human,
                         Game::secret_of_the_silver_blades) == ScrollReading{11, 75, 9},
          "A Secret thief needs level 11 and Intelligence 9 for a scroll's spells");
    check(scroll_reading(SpellClass::magic_user, mage, Race::krynn_human,
                         Game::dark_queen_of_krynn) == ScrollReading{1, 100, 9} &&
              scroll_reading(SpellClass::cleric, cleric, Race::krynn_human,
                             Game::champions_of_krynn) == ScrollReading{1, 100, 0},
          "Casters read their own scrolls; Dark Queen asks Intelligence 9");
    check(scroll_reading(SpellClass::magic_user, std::array{ClassSlot::fighter}, Race::human,
                         Game::pools_of_darkness) == std::nullopt &&
              scroll_reading(SpellClass::magic_user, std::array{ClassSlot::fighter}, Race::human,
                             Game::pool_of_radiance) == ScrollReading{1, 100, 0},
          "A fighter never reads a scroll from Curse on; Pool's every reader succeeds");
    auto cleric_scroll = kind_of(40, 0x92, ItemPlace::scroll);
    cleric_scroll.base.worn_location = 12;
    check(reads_unidentified_scroll(cleric_scroll, cleric, Race::human, Game::pools_of_darkness) &&
              !reads_unidentified_scroll(cleric_scroll, mage, Race::human,
                                         Game::pools_of_darkness),
          "A cleric reads a cleric scroll kept in the cleric's place unidentified");
    cleric_scroll.base.worn_location = 10;
    check(!reads_unidentified_scroll(cleric_scroll, cleric, Race::krynn_human,
                                     Game::champions_of_krynn),
          "Not where the game keeps it elsewhere");
}
} // namespace

extern void missing_native_probe_964();
int main()
{
    missing_native_probe_964();
    try
    {
        first_level_dice();
        training_dice();
        money();
        attacks();
        levels();
        orders();
        game_rules();
        new_characters();
        paladins();
        spell_levels_by_score();
        krynn_moons_and_deities();
        starting_spells_by_title();
        starting_equipment();
        readying_by_class();
        reading_scrolls();
        std::cout << "Original class facts tests passed\n";
        return EXIT_SUCCESS;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
