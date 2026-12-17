#ifndef OPENGOLD_ORIGINAL_RACE_FACTS_H
#define OPENGOLD_ORIGINAL_RACE_FACTS_H
#include "opengold/original_rules.h"
#include <array>
#include <optional>
#include <string_view>
#include <vector>

// What a race gives a character under a game's original rules, for the
// creation page to show. Every fact is read from the tables and functions the
// game plays by, so the page cannot say what the game does not do.
namespace opengold::original
{
// The highest level the race lets a class reach from an ability score up;
// none where the race sets no limit from that score.
struct LevelLimitStep
{
    int from_score{};
    std::optional<int> level;

    bool operator==(const LevelLimitStep &) const = default;
};

// A class the race may hold, alone or with others, and the race's limit on
// its level.
struct ClassLevelLimit
{
    // The class alone, as creation names it.
    Profession profession{};
    ClassSlot slot{};
    // Empty when the race does not limit the class at any score. One step
    // when the limit is the same for every score; more when `ability` raises
    // it, the first from the race's lowest score.
    std::vector<LevelLimitStep> steps;
    std::optional<rules::Ability> ability;
    // The Dark Queen of Krynn's knight: the limit as a Knight of the Crown
    // (steps), of the Sword and of the Rose.
    std::optional<int> sword_knight, rose_knight;
};

struct ProfessionAge
{
    Profession profession{};
    StartingAgeDice dice;
};

// What Constitution does to the saving throws of a character with scores
// `from` to `to`: what it adds to each roll (in Save order), and what it adds
// to the number needed against paralysis, poison and death magic, which the
// Krynn games raise.
struct ConstitutionSaves
{
    int from{}, to{};
    std::array<int, 5> roll_bonus{};
    int needed_raise{};
};

// What every ability has gained or lost by age from `from_age` on.
struct AgeStage
{
    int from_age{};
    rules::AbilityArray<int> changes;
};

// How a game's temples and spells treat a dead character of the race.
enum class Raising
{
    // As anyone's.
    any,
    // The Raise Dead and Resurrection spells cannot bring it back; a temple can.
    temple_only,
    // A temple cannot bring it back.
    not_by_temple,
    // Neither a temple nor the spells can.
    never
};

struct RaceFacts
{
    rules::AbilityArray<int> adjustments;
    // A male's, the higher limits where the original's differ by gender.
    AbilityLimits limits;
    // The professions creation offers the race, in its menu's order.
    std::vector<Profession> professions;
    // One for each class among them, in ClassSlot order.
    std::vector<ClassLevelLimit> level_limits;
    // One for each profession.
    std::vector<ProfessionAge> starting_ages;
    // Whether a thief is among the classes, and what the race adds to each
    // thief skill (ThiefSkill order).
    bool thief{};
    std::array<int, 8> thief_adjustments{};

    // Over the race's range of Constitution, lowest first.
    std::vector<ConstitutionSaves> constitution_saves;
    // The Dark Queen of Krynn raises the number needed once for each class.
    bool needed_raise_for_each_class{};
    // The chance in percent that sleep and charm do not take the character.
    int sleep_charm_resistance{};
    bool fearless{};
    // What a human adds to the saving throw against a mummy's fear.
    int mummy_fear_save_bonus{};
    // A ghoul's touch does not paralyze the character.
    bool spared_by_ghouls{};

    // 1 better to hit the monsters the game marks as a dwarf's or a gnome's
    // foes; giants, and bugbears and gnolls, 4 worse to hit the character.
    bool strikes_dwarf_foes{}, strikes_gnome_foes{}, giants_miss{}, bugbears_miss{};
    // What the race adds to hit with a long sword, a short sword or a bow.
    int sword_and_bow_bonus{};
    // A kender's: what it adds to hit with a hoopak, which only it readies,
    // and its taunt.
    int hoopak_bonus{};
    bool taunts{};
    // A dwarf cleric of Reorx hits 1 better.
    bool favored_by_reorx{};
    // Reorx is the only deity creation lets the race's clerics serve.
    bool serves_reorx_alone{};
    // A fight stands the character two squares tall, so it is a large
    // creature there: weapons strike it with their dice for large creatures.
    bool large_in_fights{};
    // Charm Person and Hold Person do not take a large character.
    bool too_large_for_charm_and_hold{};
    // In body armor it cannot cast a magic-user's spells in a fight.
    bool armor_bars_magic{};
    // It may change to another class once (a human's dual class).
    bool changes_class{};
    Raising raising{Raising::any};

    Aging aging{};
    // From age 1 on; one stage with no changes when age changes nothing.
    std::vector<AgeStage> age_stages;
};

[[nodiscard]] RaceFacts race_facts(Race race, GoldBoxGame game, Aging aging);

// The race a creation choice's id names ("half_elf"), and a profession's name
// as creation lists it ("Fighter/Thief").
[[nodiscard]] std::optional<Race> race_of_choice(std::string_view id);
[[nodiscard]] std::string_view profession_label(Profession profession);
} // namespace opengold::original
#endif
