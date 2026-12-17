#ifndef OPENGOLD_ORIGINAL_RULES_MODULE_H
#define OPENGOLD_ORIGINAL_RULES_MODULE_H
#include "opengold/character_rules.h"
#include "opengold/original_combat.h"
#include "opengold/rules.h"

#include <span>
#include <vector>

// What rules_module.cpp shares with the module's other translation units
// (camp_magic.cpp, check_dice.cpp): a character's numbers under the original
// rules.
namespace opengold::original
{
// A sheet's original numbers, which only a character made under the original
// rules has.
[[nodiscard]] const rules::CharacterSheet::Original &
original_numbers(const rules::CharacterSheet &sheet);

// The character as a fight fields it, readying `carried`.
[[nodiscard]] Combatant character_combatant(const rules::CharacterSheet &sheet,
                                            std::span<const CarriedItem> carried = {},
                                            CombatantBreakdown *breakdown = nullptr);

// The effects a character's race gives it in every fight, by the fight's race
// code (1 dwarf, 2 elf, 3 gnome, 4 half-elf, 5 halfling, 7 human; the Krynn
// races count as these, a kender as a halfling), in the order a fight keeps
// them.
[[nodiscard]] std::vector<int> innate_race_effects(int race, GoldBoxGame game);

// Whether a fight stands a character of the race two squares tall, which
// makes it a large creature there.
[[nodiscard]] bool stands_two_squares_tall(Race race, GoldBoxGame game);

// The sheet as the character's readied items make it (viewchar.pas,
// ToggleItemEffect): its scores (abilities_with_items), its thief skills,
// its magic-user slots, and only the memorized magic-user spells it has
// slots for.
[[nodiscard]] rules::CharacterSheet worn_sheet(const rules::CharacterSheet &sheet,
                                               std::span<const CarriedItem> carried);
} // namespace opengold::original
#endif
