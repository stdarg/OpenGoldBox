#ifndef OPENGOLD_BUCK_ROGERS_TERRAIN_H
#define OPENGOLD_BUCK_ROGERS_TERRAIN_H
#include "opengold/rules.h"

namespace opengold::original
{
// What a kind of combat terrain is (types.pas TCombatTerrain): the movement
// it costs (255 none can pay), whether it blocks a line of fire (1) or gives
// cover (2), its blast transition, and the tile slot it is drawn from.
struct CombatTerrain
{
    std::uint8_t cost{}, line_class{}, blast_result{}, tile{};
};

inline constexpr unsigned combat_terrain_kinds = 154;
[[nodiscard]] CombatTerrain combat_terrain(unsigned kind);

// The rules' ground for a kind of combat terrain (pathing.pas WalkLine): a
// line class 1 kind is a wall; any other kind costing 255 stops feet, not
// shots; line class 2 is cover. What a step onto it costs is its own cost
// (the arena's Battlefield::move_cost), whatever its line class.
[[nodiscard]] rules::Terrain combat_ground(unsigned kind);

} // namespace opengold::original
#endif
