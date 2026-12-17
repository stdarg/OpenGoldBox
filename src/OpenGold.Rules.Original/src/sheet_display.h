#ifndef OPENGOLD_ORIGINAL_SHEET_DISPLAY_H
#define OPENGOLD_ORIGINAL_SHEET_DISPLAY_H
#include "opengold/original_combat.h"
#include "opengold/rules.h"
#include "opengold/sheet_display.h"

#include <array>
#include <optional>
#include <span>
#include <string>
#include <vector>

// A character's numbers under the original rules as its sheet explains them
// (rules::SheetDisplayRules), each read from the fight's own working: the
// combatant a fight fields (character_combatant), its saving throw modifier
// and the sheet its readied items make (worn_sheet). `carried` is the gear
// readied.
namespace opengold::original
{
[[nodiscard]] rules::ArmorClassParts sheet_armor_class_parts(const rules::CharacterSheet &sheet,
                                                             std::span<const CarriedItem> carried);
[[nodiscard]] rules::AttackDisplay sheet_attack(const rules::CharacterSheet &sheet,
                                                std::span<const CarriedItem> carried);
[[nodiscard]] int sheet_movement(const rules::CharacterSheet &sheet,
                                 std::span<const CarriedItem> carried,
                                 const rules::VitalState &state);
[[nodiscard]] std::array<rules::SavingThrowDisplay, 5>
sheet_saving_throws(const rules::CharacterSheet &sheet, std::span<const CarriedItem> carried,
                    const rules::VitalState &state);
[[nodiscard]] std::optional<rules::ThiefSkillDisplay>
sheet_thief_skills(const rules::CharacterSheet &sheet, std::span<const CarriedItem> carried);
[[nodiscard]] std::vector<rules::SpellListDisplay>
sheet_spell_lists(const rules::CharacterSheet &sheet, std::span<const CarriedItem> carried,
                  std::span<const std::string> memorized);
} // namespace opengold::original
#endif
