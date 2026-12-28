#ifndef OPENGOLD_SRD5_CHARACTER_DEFINITION_H
#define OPENGOLD_SRD5_CHARACTER_DEFINITION_H
#include "definition.h"
#include "character_class.h"
#include "opengold/character_rules.h"
#include "opengold/rules.h"
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// How a Definition is made: a character's from its profile, cached by profile
// and equipment, and a monster's as a fight fields it.
namespace opengold::srd5::detail
{
using rules::FeatureGrant;

// The Manual of Bodily Health (MAGIC-3): each one read adds this grant, from
// this source, and 2 to Constitution and its maximum.
inline constexpr std::string_view bodily_health = "boon:bodily_health";

// A spell a Wizard copied from a scroll (MAGIC-6): "boon:scroll:fireball".
inline constexpr std::string_view copied_spell = "boon:scroll:";

inline constexpr std::string_view manual_source = "item:manual_of_bodily_health";

// The grants a class, species, background or feat gives, without a Manual's.
[[nodiscard]] std::vector<FeatureGrant> without_manuals(std::vector<FeatureGrant> grants);

// The starting class's whole die at level 1, then each level's class's
// average (SRD 5.2.1 pp. 23 and 25, MULTI-1), with Constitution's history, a
// Dwarf's Toughness and Draconic Resilience's 1 per Sorcerer level from 3.
[[nodiscard]] int maximum_hit_points(const detail::ClassHistory &history, bool dwarf,
                                     std::span<const int> modifiers);

// Module-owned character recipe. Original item IDs never enter this layer.
// `equipment_override` replaces the profile's own equipment when given. Each
// profile and equipment is parsed once and its definition kept.
[[nodiscard]] Definition
character_definition(std::string_view bytes,
                     std::optional<std::span<const std::string>> equipment_override = std::nullopt);

// A monster as the difficulty made it (DIFF-2).
[[nodiscard]] Definition strengthened(Definition d, const rules::Participant &who);

// A creature holding the weapons its art shows (#274): their dice, damage
// types, enchantment and range in place of its stat block's, with the stat
// block's own attack and damage bonuses. Reach stays 5 feet (MELEE-1).
[[nodiscard]] Definition wielding(Definition d, std::string_view melee_key,
                                  std::string_view ranged_key);

// A monster as a fight fields it: its stat line, the weapons it holds and
// what the difficulty does to it.
[[nodiscard]] Definition fielded(const Content &content, const rules::Participant &who);

// A character's statistics after taking off its shield: the same equipment
// without it.
[[nodiscard]] Definition without_shield(std::string_view profile, const Definition &d);

// A monster's statistics after taking off its shield, which gives +2 Armor Class.
[[nodiscard]] Definition monster_without_shield(Definition d);

// What the computer weighs a melee weapon by, over its attacks a turn.
[[nodiscard]] int melee_rating(const Definition &d);

[[nodiscard]] bool wears_shield(const Definition &d);

} // namespace opengold::srd5::detail
#endif
