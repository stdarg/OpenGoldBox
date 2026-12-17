#ifndef OPENGOLD_ENCOUNTER_FORMATION_H
#define OPENGOLD_ENCOUNTER_FORMATION_H
#include "opengold/dungeon_battlefield.h"
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace opengold::por
{
// Starting squares in campaign order: party members, then enemies. Empty where
// the original engine found no room for that combatant.
struct EncounterFormation
{
    std::vector<std::optional<rules::Cell>> party, enemies;
};

// Where the original engine stood each side when a scripted fight began
// (PLACE-1 in docs/SRD-CONTENT-REFERENCE.md): two groups facing each other, the
// enemies `distance` exploration squares (0 to 2) ahead of a party facing
// `facing`. A group that does not fit its square spills behind it, then
// beside it, never around the other side. Each enemy fills its footprint's
// squares, its start the top-left one, and takes the first place where all
// of them are open and free (FOOT-1).
[[nodiscard]] EncounterFormation encounter_formation(const DungeonBattlefield &field,
                                                     MapDirection facing, unsigned distance,
                                                     std::size_t party_size,
                                                     std::span<const rules::Footprint> enemies);
// The same with each enemy in the group of its quarter: `distance` squares
// from the party that way (at least one beside or behind it), facing the
// party (Unlimited Adventures' starting quarters, cmbsetup.c's place_all).
[[nodiscard]] EncounterFormation encounter_formation(const DungeonBattlefield &field,
                                                     MapDirection facing, unsigned distance,
                                                     std::size_t party_size,
                                                     std::span<const rules::Footprint> enemies,
                                                     std::span<const MapDirection> quarters);
// The quarter of each of `count` enemies when they come from the sides in
// `sides` (bit 0 north, 1 east, 2 south, 3 west): dealt one an enemy in turn,
// from the east round to the north. Empty when `sides` names none, the
// enemies then standing ahead of the party (Pools of Darkness's and
// Treasures' SETUP MONSTER, combatst.pas, PlaceAllCreatures; the kit's
// cmbsetup.c, place_all).
[[nodiscard]] std::vector<MapDirection> dealt_quarters(unsigned sides, std::size_t count);
// The same with `enemy_count` enemies of one square each.
[[nodiscard]] EncounterFormation encounter_formation(const DungeonBattlefield &field,
                                                     MapDirection facing, unsigned distance,
                                                     std::size_t party_size,
                                                     std::size_t enemy_count);
} // namespace opengold::por
#endif
