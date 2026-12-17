#include "opengold/original_race_facts.h"
#include "champions_rules.h"
#include "combat_session.h"
#include "dark_queen_rules.h"
#include "opengold/original_combat.h"
#include "opengold/original_game.h"
#include "rules_module.h"
#include <algorithm>

namespace opengold::original
{
namespace
{
using rules::Ability;

// The effects a fight reads a race's benefits from (rules_module.cpp,
// innate_race_effects; combat_session_impl.h).
constexpr int gnome_attack = 18, dwarf_attack = 26, giant_defense = 47, bugbear_defense = 48,
              sleep_charm_mostly = 107, sleep_charm_partly = 124, fearless = 492;
// The fight's race codes (fight_race_code).
constexpr int elf_code = 2, human_code = 7;

[[nodiscard]] bool has_class(Profession profession, ClassSlot slot)
{
    const auto classes = classes_of(profession);
    return std::ranges::find(classes, slot) != classes.end();
}

// The profession that is the class alone, a Krynn knight for the slot its
// levels take.
[[nodiscard]] std::optional<Profession> single_class(ClassSlot slot,
                                                    std::span<const Profession> offered)
{
    static constexpr std::array alone{Profession::cleric,     Profession::druid,  Profession::fighter,
                               Profession::paladin,    Profession::ranger, Profession::magic_user,
                               Profession::thief,      Profession::knight, Profession::monk};
    // The race's own first, so the knight names the slot where knights are offered.
    for (const auto profession : offered)
    {
        const auto classes = classes_of(profession);
        if (classes.size() == 1 && classes.front() == slot)
        {
            return profession;
        }
    }
    for (const auto profession : alone)
    {
        if (classes_of(profession).front() == slot)
        {
            return profession;
        }
    }
    return std::nullopt;
}

// The race's limit as training enforces it (rules_module.cpp, ready_classes):
// The Dark Queen of Krynn's by its knight's order too.
[[nodiscard]] std::optional<int> level_limit(Race race, ClassSlot slot,
                                             const rules::AbilityArray<int> &scores,
                                             GoldBoxGame game, int knight_order)
{
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        return dark_queen_level_limit(race, slot, {0, 0, knight_order});
    }
    return racial_level_limit(race, slot, scores, game);
}

[[nodiscard]] ClassLevelLimit class_level_limit(Race race, ClassSlot slot, Profession profession,
                                                const AbilityLimits &limits, GoldBoxGame game)
{
    ClassLevelLimit result{.profession = profession, .slot = slot};
    const bool knight = profession == Profession::knight;
    const auto at = [&](Ability ability, int score)
    {
        auto scores = limits.minimum;
        scores[ability] = score;
        return level_limit(race, slot, scores, game, knight ? 1 : 0);
    };
    for (const auto ability : {Ability::strength, Ability::intelligence})
    {
        std::vector<LevelLimitStep> steps;
        for (int score = limits.minimum[ability]; score <= limits.maximum[ability]; ++score)
        {
            const auto level = at(ability, score);
            if (steps.empty() || steps.back().level != level)
            {
                steps.push_back({score, level});
            }
        }
        if (steps.size() > 1)
        {
            result.steps = std::move(steps);
            result.ability = ability;
            break;
        }
        if (!steps.empty() && steps.front().level)
        {
            result.steps = std::move(steps);
        }
    }
    if (knight && game == GoldBoxGame::dark_queen_of_krynn)
    {
        result.sword_knight = dark_queen_level_limit(race, slot, {0, 0, 2});
        result.rose_knight = dark_queen_level_limit(race, slot, {0, 0, 3});
    }
    return result;
}

[[nodiscard]] std::vector<ConstitutionSaves> constitution_saves(Race race,
                                                                const AbilityLimits &limits,
                                                                std::span<const int> effects,
                                                                GoldBoxGame game)
{
    Combatant saver;
    for (const int code : effects)
    {
        saver.effects.push_back({code, 0, 255, false});
    }
    std::vector<ConstitutionSaves> saves;
    for (int score = limits.minimum[Ability::constitution];
         score <= limits.maximum[Ability::constitution]; ++score)
    {
        saver.constitution = score;
        ConstitutionSaves at{.from = score, .to = score};
        for (std::size_t save = 0; save < at.roll_bonus.size(); ++save)
        {
            at.roll_bonus[save] =
                detail::saving_throw_modifier(saver, static_cast<int>(save), 0, 0, game);
        }
        at.needed_raise = krynn_game(game) ? krynn_constitution_save_raise(race, score) : 0;
        if (!saves.empty() && saves.back().roll_bonus == at.roll_bonus &&
            saves.back().needed_raise == at.needed_raise)
        {
            saves.back().to = score;
        }
        else
        {
            saves.push_back(at);
        }
    }
    return saves;
}

[[nodiscard]] std::vector<AgeStage> age_stages(Aging aging, Race race)
{
    // Past the oldest age any race's last age group starts at.
    constexpr int oldest = 2000;
    std::vector<AgeStage> stages;
    for (int age = 1; age <= oldest; ++age)
    {
        const auto changes = age_changes(aging, race, age);
        if (stages.empty() || stages.back().changes != changes)
        {
            stages.push_back({age, changes});
        }
    }
    return stages;
}

// Whether a human of the game may change class (changes_class).
[[nodiscard]] bool may_change_class(Race race, GoldBoxGame game)
{
    rules::CharacterSheet sheet;
    sheet.identity = identity(game);
    sheet.original.emplace();
    sheet.original->race = static_cast<int>(race);
    return changes_class(sheet);
}

// rules_module.cpp: check_camp_target refuses the raising spells an elf (in
// Death Knights and Dark Queen a Silvanesti or Qualinesti one), and
// temple_service_helps a temple's Raise Dead a Silvanesti or Qualinesti elf
// in the Krynn games and any raising an elf in Unlimited Adventures.
[[nodiscard]] Raising raising_of(Race race, GoldBoxGame game)
{
    const bool krynn_elf = race == Race::silvanesti_elf || race == Race::qualinesti_elf;
    if (krynn_elf && krynn_game(game))
    {
        return game == GoldBoxGame::champions_of_krynn ? Raising::not_by_temple : Raising::never;
    }
    if (race != Race::elf)
    {
        return Raising::any;
    }
    return game == GoldBoxGame::unlimited_adventures ? Raising::never : Raising::temple_only;
}
} // namespace

RaceFacts race_facts(Race race, GoldBoxGame game, Aging aging)
{
    RaceFacts facts;
    facts.adjustments = racial_adjustments(race);
    facts.limits = ability_limits(race, Gender::male, game);
    const auto offered = professions_for(race, game);
    facts.professions.assign(offered.begin(), offered.end());
    for (std::size_t at = 0; at < class_slot_count; ++at)
    {
        const auto slot = static_cast<ClassSlot>(at);
        const bool held = std::ranges::any_of(offered,
                                              [slot](Profession profession)
                                              {
                                                  return has_class(profession, slot);
                                              });
        if (const auto alone = single_class(slot, offered); held && alone)
        {
            facts.level_limits.push_back(class_level_limit(race, slot, *alone, facts.limits, game));
        }
    }
    for (const auto profession : offered)
    {
        facts.starting_ages.push_back({profession, starting_age_dice(race, profession, game)});
    }
    facts.thief = std::ranges::any_of(offered,
                                      [](Profession profession)
                                      {
                                          return has_class(profession, ClassSlot::thief);
                                      });
    facts.thief_adjustments = thief_race_adjustments_of(race);

    const int code = fight_race_code(race, game);
    const auto effects = innate_race_effects(code, game);
    const auto has = [&effects](int effect)
    {
        return std::ranges::find(effects, effect) != effects.end();
    };
    facts.constitution_saves = constitution_saves(race, facts.limits, effects, game);
    facts.needed_raise_for_each_class = game == GoldBoxGame::dark_queen_of_krynn;
    facts.sleep_charm_resistance = has(sleep_charm_mostly) ? 90 : has(sleep_charm_partly) ? 30 : 0;
    facts.fearless = has(fearless);
    // combat_session.cpp, the mummy's fear: +2 for a human.
    facts.mummy_fear_save_bonus = code == human_code ? 2 : 0;
    // Pool of Radiance's ghouls, the Krynn games' and the kit's spare an elf;
    // Gateway's only by an option, and the other games have none that do
    // (docs/CAMPAIGN-GUIDE.md, ghouls_spare_elves).
    facts.spared_by_ghouls =
        code == elf_code && (game == GoldBoxGame::pool_of_radiance || krynn_game(game) ||
                             game == GoldBoxGame::unlimited_adventures);
    facts.strikes_dwarf_foes = has(dwarf_attack);
    facts.strikes_gnome_foes = has(gnome_attack);
    facts.giants_miss = has(giant_defense);
    facts.bugbears_miss = has(bugbear_defense);
    // combatant.cpp, the readied weapon: an elf's bow or sword (elf_weapon),
    // and a kender's hoopak in the Krynn games.
    facts.sword_and_bow_bonus = code == elf_code ? 1 : 0;
    const bool kender = race == Race::kender && krynn_game(game);
    facts.hoopak_bonus = kender ? 2 : 0;
    facts.taunts = kender;
    // champions_rules.cpp, favor_thac0_by_deity.
    facts.favored_by_reorx =
        krynn_game(game) && (race == Race::mountain_dwarf || race == Race::hill_dwarf);
    // character_rules.cpp, allows: a Krynn dwarf's deity is Reorx.
    facts.serves_reorx_alone =
        facts.favored_by_reorx && std::ranges::any_of(offered,
                                                      [](Profession profession)
                                                      {
                                                          return has_class(profession,
                                                                           ClassSlot::cleric);
                                                      });
    facts.large_in_fights = stands_two_squares_tall(race, game);
    // combat_session.cpp: Charm Person and Hold Person pass a large creature
    // in Pool of Radiance, Curse, Gateway and Unlimited Adventures; Secret
    // judges by race and flags instead.
    facts.too_large_for_charm_and_hold =
        facts.large_in_fights && game != GoldBoxGame::secret_of_the_silver_blades;
    // combat_session.cpp, armor_bars_spell, in the games of class_bound_magic.
    facts.armor_bars_magic =
        code == human_code &&
        (game == GoldBoxGame::curse_of_the_azure_bonds ||
         game == GoldBoxGame::gateway_to_the_savage_frontier ||
         game == GoldBoxGame::secret_of_the_silver_blades ||
         game == GoldBoxGame::pools_of_darkness ||
         game == GoldBoxGame::treasures_of_the_savage_frontier ||
         game == GoldBoxGame::champions_of_krynn || game == GoldBoxGame::death_knights_of_krynn);
    facts.changes_class = may_change_class(race, game);
    facts.raising = raising_of(race, game);
    facts.aging = aging;
    facts.age_stages = age_stages(aging, race);
    return facts;
}
} // namespace opengold::original
