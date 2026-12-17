#include "opengold/original.h"
#include "opengold/original_race_facts.h"
#include "rules_module.h"
#include "test_support.h"
#include <algorithm>
#include <iostream>
#include <string>

using namespace opengold;
using namespace opengold::original;
using opengold::rules::Ability;
using opengold::test::check;

// What the creation page says of a race (original_race_facts.h) against the
// rules a character of that race then plays by.
namespace
{
constexpr std::array dnd_games{GoldBoxGame::pool_of_radiance,
                               GoldBoxGame::curse_of_the_azure_bonds,
                               GoldBoxGame::secret_of_the_silver_blades,
                               GoldBoxGame::gateway_to_the_savage_frontier,
                               GoldBoxGame::pools_of_darkness,
                               GoldBoxGame::treasures_of_the_savage_frontier,
                               GoldBoxGame::unlimited_adventures,
                               GoldBoxGame::champions_of_krynn,
                               GoldBoxGame::death_knights_of_krynn,
                               GoldBoxGame::dark_queen_of_krynn};

std::string name_of(GoldBoxGame game, std::string_view race)
{
    return std::string(game_title(game)) + ", " + std::string(race);
}

// A new character of the race in the game: the first class and alignment its
// creation allows, and a deity where its class needs one.
rules::CharacterSheet created(const rules::CharacterRules &rules, const std::string &race)
{
    rules::CharacterDraft draft;
    draft.name = "Probe";
    draft.race = race;
    draft.gender = "male";
    const auto first_allowed = [&](rules::CreationField field)
    {
        for (const auto &choice : rules.choices(field))
        {
            if (rules.allows(draft, field, choice.id))
            {
                return choice.id;
            }
        }
        return std::string();
    };
    draft.character_class = first_allowed(rules::CreationField::character_class);
    draft.alignment = first_allowed(rules::CreationField::alignment);
    draft.background = first_allowed(rules::CreationField::background);
    draft.alignment = first_allowed(rules::CreationField::alignment);
    RandomState random{7};
    rules.roll_in_place(draft, random);
    return rules.evaluate(draft, rules::NameRequirement::required);
}

template <class Check> void for_every_race(Check &&check_race)
{
    for (const auto game : dnd_games)
    {
        const auto rules = character_rules(default_aging, game);
        for (const auto &choice : rules->choices(rules::CreationField::race))
        {
            const auto race = race_of_choice(choice.id);
            check(race.has_value(), "Every offered race has facts: " + choice.id);
            check_race(game, *race, choice.id, *rules);
        }
    }
}

void a_dwarf_in_pool_of_radiance()
{
    const auto facts = race_facts(Race::dwarf, GoldBoxGame::pool_of_radiance, Aging::original);
    check(facts.adjustments[Ability::constitution] == 1 &&
              facts.adjustments[Ability::charisma] == -1 &&
              facts.adjustments[Ability::strength] == 0,
          "A dwarf adds 1 to Constitution and takes 1 from Charisma");
    check(facts.limits.minimum[Ability::strength] == 8 &&
              facts.limits.maximum[Ability::strength] == 18 &&
              facts.limits.exceptional_strength_maximum == 100 &&
              facts.limits.maximum[Ability::dexterity] == 17 &&
              facts.limits.minimum[Ability::constitution] == 12,
          "A dwarf's limits are the male's");
    check(facts.professions == std::vector{Profession::fighter, Profession::thief,
                                           Profession::fighter_thief},
          "A dwarf is a fighter, a thief or both");
    check(facts.level_limits.size() == 2 && facts.level_limits[0].slot == ClassSlot::fighter &&
              facts.level_limits[0].ability == Ability::strength &&
              facts.level_limits[0].steps ==
                  std::vector<LevelLimitStep>{{8, 7}, {17, 8}, {18, std::nullopt}} &&
              facts.level_limits[1].slot == ClassSlot::thief && facts.level_limits[1].steps.empty(),
          "A dwarf fighter stops at 7, at 8 with Strength 17, nowhere with 18; a thief nowhere");
    check(facts.starting_ages.size() == 3 && facts.starting_ages[0].dice.youngest() == 45 &&
              facts.starting_ages[0].dice.oldest() == 60 &&
              facts.starting_ages[2].dice.youngest() == 60 &&
              facts.starting_ages[2].dice.oldest() == 60,
          "A dwarf fighter starts at 45 to 60, a fighter/thief at 60");
    check(facts.thief && facts.thief_adjustments == std::array{0, 10, 15, 0, 0, 0, -10, -5},
          "A dwarf thief's adjustments");
    const std::array<int, 5> at_12{3, 0, 3, 0, 3}, at_14{4, 0, 4, 0, 4}, at_18{5, 0, 5, 0, 5};
    check(facts.constitution_saves.size() == 3 && facts.constitution_saves[0].from == 12 &&
              facts.constitution_saves[0].to == 13 &&
              facts.constitution_saves[0].roll_bonus == at_12 &&
              facts.constitution_saves[1].to == 17 &&
              facts.constitution_saves[1].roll_bonus == at_14 &&
              facts.constitution_saves[2].to == 19 &&
              facts.constitution_saves[2].roll_bonus == at_18 &&
              facts.constitution_saves[2].needed_raise == 0,
          "A dwarf's Constitution saves against poison, wands and spells");
    check(facts.strikes_dwarf_foes && facts.giants_miss && !facts.strikes_gnome_foes &&
              !facts.bugbears_miss && !facts.large_in_fights && facts.sleep_charm_resistance == 0 &&
              facts.raising == Raising::any && !facts.changes_class,
          "A dwarf's fights");
}

void other_races_and_games()
{
    const auto of = [](Race race, GoldBoxGame game)
    {
        return race_facts(race, game, Aging::original);
    };
    const auto elf = of(Race::elf, GoldBoxGame::pool_of_radiance);
    check(elf.sleep_charm_resistance == 90 && elf.sword_and_bow_bonus == 1 &&
              elf.spared_by_ghouls && elf.raising == Raising::temple_only && elf.large_in_fights &&
              elf.too_large_for_charm_and_hold,
          "An elf in Pool of Radiance");
    const auto secret_elf = of(Race::elf, GoldBoxGame::secret_of_the_silver_blades);
    check(secret_elf.large_in_fights && !secret_elf.too_large_for_charm_and_hold &&
              !secret_elf.spared_by_ghouls,
          "Secret charms and holds a tall character, and has no ghouls that spare elves");
    check(!of(Race::elf, GoldBoxGame::pools_of_darkness).large_in_fights,
          "Pools of Darkness stands everyone on one square");
    check(of(Race::elf, GoldBoxGame::unlimited_adventures).raising == Raising::never,
          "Nothing raises an elf in Unlimited Adventures");
    check(of(Race::half_elf, GoldBoxGame::curse_of_the_azure_bonds).sleep_charm_resistance == 30,
          "A half-elf resists sleep and charm 30 times in 100");
    const auto gnome = of(Race::gnome, GoldBoxGame::pool_of_radiance);
    check(gnome.strikes_gnome_foes && gnome.bugbears_miss && gnome.giants_miss &&
              gnome.constitution_saves.back().roll_bonus == std::array{0, 0, 5, 0, 5},
          "A gnome's Constitution saves against wands and spells, not poison");
    check(!of(Race::gnome, GoldBoxGame::secret_of_the_silver_blades).giants_miss,
          "Secret's gnome has no defense against giants");
    check(of(Race::halfling, GoldBoxGame::secret_of_the_silver_blades)
                  .constitution_saves.back()
                  .roll_bonus == std::array{0, 0, 5, 0, 5},
          "Secret gives no one the save against poison");
    const auto human = of(Race::human, GoldBoxGame::curse_of_the_azure_bonds);
    check(human.changes_class && human.armor_bars_magic && human.mummy_fear_save_bonus == 2 &&
              human.level_limits.size() == 6,
          "A human in Curse");
    const auto pool_human = of(Race::human, GoldBoxGame::pool_of_radiance);
    check(!pool_human.changes_class && !pool_human.armor_bars_magic,
          "Pool of Radiance has no change of class");
    const auto curse_elf = of(Race::elf, GoldBoxGame::curse_of_the_azure_bonds);
    const auto mage = std::ranges::find(curse_elf.level_limits, ClassSlot::magic_user,
                                        &ClassLevelLimit::slot);
    check(mage != curse_elf.level_limits.end() && mage->ability == Ability::intelligence &&
              mage->steps == std::vector<LevelLimitStep>{{8, 9}, {17, 10}, {18, 11}},
          "Curse limits an elf's magic-user by Intelligence");
    check(of(Race::half_elf, GoldBoxGame::gateway_to_the_savage_frontier)
                  .starting_ages[4]
                  .dice.oldest() == 50,
          "Gateway's half-elf ranger starts at 29 to 50");
}

void krynn_races()
{
    for (const auto game : {GoldBoxGame::champions_of_krynn, GoldBoxGame::death_knights_of_krynn,
                            GoldBoxGame::dark_queen_of_krynn})
    {
        const auto kender = race_facts(Race::kender, game, Aging::original);
        check(kender.fearless && kender.taunts && kender.hoopak_bonus == 2 &&
                  !kender.large_in_fights,
              "A kender is fearless, taunts and strikes true with a hoopak");
        // The roll's bonus against paralysis, poison and death magic is what
        // the number needed rises by, to a Constitution of 18.
        for (const auto &saves : kender.constitution_saves)
        {
            check(saves.to > 18 || (saves.roll_bonus[0] == saves.needed_raise &&
                                    saves.roll_bonus[2] == saves.roll_bonus[0] &&
                                    saves.roll_bonus[4] == saves.roll_bonus[0]),
                  "A kender's Constitution bonus and the number it raises");
        }
        const auto dwarf = race_facts(Race::hill_dwarf, game, Aging::original);
        check(dwarf.favored_by_reorx && dwarf.strikes_dwarf_foes && dwarf.giants_miss,
              "A Krynn dwarf");
        // The page's deity against the creation rules' own answer.
        const auto rules = character_rules(default_aging, game);
        for (const auto &[race, id] : {std::pair{Race::hill_dwarf, "hill_dwarf"},
                                       std::pair{Race::mountain_dwarf, "mountain_dwarf"},
                                       std::pair{Race::krynn_human, "krynn_human"},
                                       std::pair{Race::kender, "kender"}})
        {
            rules::CharacterDraft cleric;
            cleric.race = id;
            cleric.gender = "male";
            cleric.character_class = "cleric";
            if (!rules->allows(cleric, rules::CreationField::character_class, "cleric"))
            {
                check(!race_facts(race, game, Aging::original).serves_reorx_alone,
                      "A race without clerics names no deity");
                continue;
            }
            bool reorx = false, another = false;
            for (const auto &deity : rules->choices(rules::CreationField::background))
            {
                if (rules->allows(cleric, rules::CreationField::background, deity.id))
                {
                    (deity.id == "reorx" ? reorx : another) = true;
                }
            }
            check(race_facts(race, game, Aging::original).serves_reorx_alone ==
                      (reorx && !another),
                  std::string("Only a dwarf cleric is held to Reorx: ") + id);
        }
        const auto elf = race_facts(Race::silvanesti_elf, game, Aging::original);
        check(elf.sleep_charm_resistance == 90 && elf.sword_and_bow_bonus == 1 &&
                  elf.raising == (game == GoldBoxGame::champions_of_krynn ? Raising::not_by_temple
                                                                         : Raising::never),
              "A Silvanesti elf");
        check(race_facts(Race::krynn_human, game, Aging::original).needed_raise_for_each_class ==
                  (game == GoldBoxGame::dark_queen_of_krynn),
              "Dark Queen raises the number once for each class");
    }
    const auto knight =
        race_facts(Race::krynn_human, GoldBoxGame::dark_queen_of_krynn, Aging::original);
    const auto limit =
        std::ranges::find(knight.level_limits, Profession::knight, &ClassLevelLimit::profession);
    check(limit != knight.level_limits.end() && limit->sword_knight == 18 &&
              limit->rose_knight == 40,
          "Dark Queen's knight rises by its order");
}

// The fight's own character of each race has the effects, and stands as
// tall as, the facts say.
void facts_match_the_fight()
{
    for_every_race(
        [](GoldBoxGame game, Race race, const std::string &id, const rules::CharacterRules &rules)
        {
            const auto facts = race_facts(race, game, default_aging);
            const auto fighter = character_combatant(created(rules, id));
            const auto has = [&](int code)
            {
                return std::ranges::find(fighter.effects, code, &Effect::code) !=
                       fighter.effects.end();
            };
            const auto where = name_of(game, id);
            check(has(26) == facts.strikes_dwarf_foes && has(18) == facts.strikes_gnome_foes &&
                      has(47) == facts.giants_miss && has(48) == facts.bugbears_miss,
                  "Foes and giants: " + where);
            check((has(107) ? 90 : has(124) ? 30 : 0) == facts.sleep_charm_resistance,
                  "Sleep and charm: " + where);
            check(has(492) == facts.fearless, "Fearless: " + where);
            check(fighter.large == facts.large_in_fights, "Size: " + where);
            const bool saves = std::ranges::any_of(facts.constitution_saves,
                                                   [](const ConstitutionSaves &at)
                                                   {
                                                       return at.roll_bonus != std::array<int, 5>{};
                                                   });
            check((has(90) || has(97) || has(494)) == saves, "Constitution saves: " + where);
            check(fighter.movement == 12 || fighter.movement > 0, "Movement: " + where);
        });
}

// A limit follows one ability at most, and the steps give it at every score.
void level_limits_cover_every_score()
{
    for_every_race(
        [](GoldBoxGame game, Race race, const std::string &id, const rules::CharacterRules &)
        {
            const auto facts = race_facts(race, game, default_aging);
            for (const auto &limit : facts.level_limits)
            {
                if (game == GoldBoxGame::dark_queen_of_krynn)
                {
                    continue; // Its limits read no score.
                }
                const auto said = [&](const rules::AbilityArray<int> &scores)
                {
                    std::optional<int> level;
                    for (const auto &step : limit.steps)
                    {
                        if (!limit.ability || scores[*limit.ability] >= step.from_score)
                        {
                            level = step.level;
                        }
                    }
                    return level;
                };
                auto scores = facts.limits.maximum;
                for (int strength = facts.limits.minimum[Ability::strength];
                     strength <= facts.limits.maximum[Ability::strength]; ++strength)
                {
                    for (int intelligence = facts.limits.minimum[Ability::intelligence];
                         intelligence <= facts.limits.maximum[Ability::intelligence];
                         ++intelligence)
                    {
                        scores[Ability::strength] = strength;
                        scores[Ability::intelligence] = intelligence;
                        check(racial_level_limit(race, limit.slot, scores, game) == said(scores),
                              "Level limit: " + name_of(game, id));
                    }
                }
            }
        });
}

void ages()
{
    for_every_race(
        [](GoldBoxGame game, Race race, const std::string &id, const rules::CharacterRules &)
        {
            const auto where = name_of(game, id);
            const auto facts = race_facts(race, game, Aging::add);
            check(facts.starting_ages.size() == facts.professions.size(), "An age for each class");
            RandomState random{11};
            for (const auto &[profession, dice] : facts.starting_ages)
            {
                for (int roll = 0; roll < 200; ++roll)
                {
                    const int age = starting_age(race, profession, random, game);
                    check(age >= dice.youngest() && age <= dice.oldest(),
                          "A starting age within its dice: " + where);
                }
            }
            check(facts.age_stages.size() == 5 && facts.age_stages.front().from_age == 1,
                  "Five age groups: " + where);
            for (const auto &stage : facts.age_stages)
            {
                check(age_changes(Aging::add, race, stage.from_age) == stage.changes &&
                          (stage.from_age == 1 ||
                           age_changes(Aging::add, race, stage.from_age - 1) != stage.changes),
                      "An age group starts where the scores change: " + where);
            }
            const auto off = race_facts(race, game, Aging::off);
            check(off.age_stages.size() == 1 &&
                      off.age_stages.front().changes == rules::AbilityArray<int>{},
                  "With aging off, age changes nothing: " + where);
        });
}

void choices_name_their_races()
{
    check(race_of_choice("half_elf") == Race::half_elf && !race_of_choice("orc") &&
              profession_label(Profession::fighter_thief) == "Fighter/Thief",
          "Creation's ids and labels");
}
} // namespace

int main()
{
    try
    {
        a_dwarf_in_pool_of_radiance();
        other_races_and_games();
        krynn_races();
        facts_match_the_fight();
        level_limits_cover_every_score();
        ages();
        choices_name_their_races();
    }
    catch (const std::exception &failure)
    {
        std::cerr << failure.what() << '\n';
        return 1;
    }
    std::cout << "Race facts tests passed\n";
    return 0;
}
