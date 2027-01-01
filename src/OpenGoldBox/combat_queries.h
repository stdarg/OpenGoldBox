#ifndef OPENGOLDBOX_COMBAT_QUERIES_H
#define OPENGOLDBOX_COMBAT_QUERIES_H

#include "opengold/rules.h"

// Questions the combat screen asks of the rules' snapshots, kept apart from
// Godot so that they can be tested by themselves.
namespace presentation
{
// The creature with this id, or nullptr when the snapshot has none.
[[nodiscard]] const opengold::rules::CombatantView *
combatant_of(const opengold::rules::Snapshot &snapshot, opengold::rules::EntityId id);

// An enemy lying unconscious at 0 Hit Points in a Pool of Radiance fight. It has
// fallen at once, and the screen takes it off the field unless downed monsters
// block. Other games' enemies fall only when they die.
[[nodiscard]] bool pool_of_radiance_downed_enemy(const opengold::rules::Snapshot &state,
                                                 const opengold::rules::CombatantView &actor);

// A party member brought down under the original rules, alive or not: the
// original flashes its skull over whoever falls (cbtmap.pas, CreatureDowned).
[[nodiscard]] bool original_downed_member(const opengold::rules::Snapshot &state,
                                          const opengold::rules::CombatantView &actor);

// Whether the creature fell between `previous`, its view in `before`, and
// `actor`, its view in `after`.
[[nodiscard]] bool has_fallen(const opengold::rules::Snapshot &before,
                              const opengold::rules::CombatantView &previous,
                              const opengold::rules::Snapshot &after,
                              const opengold::rules::CombatantView &actor);

// Whether any creature in both snapshots fell between them.
[[nodiscard]] bool fell_during(const opengold::rules::Snapshot &before,
                               const opengold::rules::Snapshot &after);
} // namespace presentation

#endif
