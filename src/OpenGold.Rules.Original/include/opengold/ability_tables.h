#ifndef OPENGOLD_ABILITY_TABLES_H
#define OPENGOLD_ABILITY_TABLES_H
#include <array>
#include <optional>

// The AD&D 1st edition ability tables a character sheet lists that the Gold
// Box games never read: the Players Handbook's columns, as OSRIC 2.2 (2013,
// chapter I) restates them. The columns the games do read stay with the rules
// that use them (strength_to_hit_bonus, dexterity_armor_class_bonus,
// constitution_hit_point_adjustments, por::reaction_score). Each returns
// nothing for a score its table has no row for; the tables run from 3 to 19,
// and Strength to 18/00.
namespace opengold::original
{
// Strength's feats: the chance in six to force a stuck door open ("1-3"
// is 3) and the chance in percent to bend bars or lift a gate.
struct StrengthFeats
{
    int open_doors{}, bend_bars_percent{};
    bool operator==(const StrengthFeats &) const = default;
};

[[nodiscard]] std::optional<StrengthFeats> strength_feats(int strength,
                                                          int exceptional_strength) noexcept;

// How many languages Intelligence lets a character learn beyond its own.
[[nodiscard]] std::optional<int> additional_languages(int intelligence) noexcept;

// What Intelligence lets a magic-user learn: the chance in percent to know
// each spell it studies, and the fewest and most spells it can know of each
// level. The table starts at 9, the magic-user's minimum.
struct SpellLearning
{
    int know_percent{}, minimum{}, maximum{};
    bool operator==(const SpellLearning &) const = default;
};

[[nodiscard]] std::optional<SpellLearning> spell_learning(int intelligence) noexcept;

// What Wisdom adds to saving throws against magic that attacks the mind.
[[nodiscard]] std::optional<int> magic_defense_adjustment(int wisdom) noexcept;

// A cleric's bonus spells for Wisdom, of spell levels 1 to 4: 13 gives one of
// the first level, 18 two, two, one and one. realms_spell_slots gives the same
// slots, at the spell levels a cleric already casts.
[[nodiscard]] std::array<int, 4> wisdom_bonus_spells(int wisdom) noexcept;

// A cleric's chance in percent that a spell fails for its Wisdom: none from
// 13. The Players Handbook's chances at 9 to 12 could not be checked against
// the book (OSRIC gives 15, 10, 5 and 1), so they are left out: nothing for
// 9 to 12, as for a score below a cleric's minimum of 9.
[[nodiscard]] std::optional<int> spell_failure_percent(int wisdom) noexcept;

// Constitution's chances in percent to survive a system shock, such as a
// polymorph, and to be raised from the dead.
struct Survival
{
    int system_shock_percent{}, resurrection_percent{};
    bool operator==(const Survival &) const = default;
};

[[nodiscard]] std::optional<Survival> constitution_survival(int constitution) noexcept;

// Charisma's following: the most henchmen a character may have and what it
// adds to their loyalty, in percent.
struct Following
{
    int henchmen{}, loyalty_percent{};
    bool operator==(const Following &) const = default;
};

[[nodiscard]] std::optional<Following> charisma_following(int charisma) noexcept;
} // namespace opengold::original
#endif
