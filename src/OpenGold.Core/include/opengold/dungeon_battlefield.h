#ifndef OPENGOLD_DUNGEON_BATTLEFIELD_H
#define OPENGOLD_DUNGEON_BATTLEFIELD_H
#include "opengold/geo_map.h"
#include "opengold/gold_box_game.h"
#include "opengold/rules.h"
#include <array>
#include <cstdint>
#include <functional>

namespace opengold::por
{
struct DungeonBattlefield
{
    rules::Battlefield geometry;
    // Zero-based DUNGCOM tile IDs; artwork is loaded from the user's files.
    std::vector<std::uint8_t> tiles;
    // Which sides (north, east, south, west) of the exploration squares the
    // arena shows are solid walls, as [row + 2][column + 6] from the party's
    // square. A doorway is not solid. A crowded group spills into a
    // neighbouring square only through a side that is not; hand-built fields
    // leave every side open, as the original's wilderness does.
    std::array<std::array<std::array<bool, 4>, 13>, 5> walled{};
    // Wilderness terrain variants may share an art frame. Preserve actual open ground.
    std::vector<bool> summoning_ground;
};

// The GEO event byte test by which a title roughens the floor of an enclosed
// square in its dungeon fights (combatst.pas, DecorateCell).
enum class RoughFloorEvent : std::uint8_t
{
    none,        // No rough floor: Pool of Radiance and the other titles.
    bit_40h,     // Curse, Secret, Champions and Death Knights: bit 40h set.
    exactly_80h, // Gateway to the Savage Frontier: the byte is 80h.
};

// One of the original's terrains as its terrain table has it: the tile that
// draws it, what a step onto it costs, and how high it lifts the eye.
struct RoughTerrain
{
    std::uint8_t tile{}, move_cost{1}, clearance{1};
};

// How a dungeon fight roughens its floor. On each enclosed square whose event
// passes the test, each of six middle spots still plain floor becomes the
// original's terrain 26 on 1 to 5 of a d10, and each plain floor square
// beside it terrain 27 on 1 to 9.
struct RoughFloor
{
    RoughFloorEvent event{RoughFloorEvent::none};
    // A square off the 16 x 16 map reads the event of the square at the far
    // edge (GetMapEvent), unless the running script is one the title exempts.
    bool off_map_events_wrap{};
    std::function<int(int count, int sides)> roll;
    // Terrain 26 and 27 in the title's table: Curse's, Gateway's and
    // Champions', the defaults; Death Knights' tiles 38 and 39; Secret's
    // tiles 25 and 26, both costing a plain step.
    RoughTerrain rough{34, 2, 2}, rough_edge{35, 1, 1};
};

// A title's rough floor for a fight while `script` runs: none underwater in
// Gateway, which skips the decoration there.
[[nodiscard]] RoughFloor rough_floor(GoldBoxGame game, unsigned script, bool underwater,
                                     std::function<int(int count, int sides)> roll);

// PC 1.3 dungeon geometry from the current, potentially script-modified GEO,
// with the title's rough floor. A field with rough floor carries each square's
// movement cost and heights for sight from the original's terrain table.
// Creature placement is intentionally separate.
[[nodiscard]] DungeonBattlefield dungeon_battlefield(const GeoMap &map, unsigned x, unsigned y,
                                                     const RoughFloor &rough = {});

// What the field makes of an edge between two exploration squares: a wall or
// a doorway on either side wins (their bits 1 and 3).
enum class FieldEdge : unsigned
{
    open = 0,
    wall = 1,
    doorway = 3
};

// Whose tile layout a field follows: the DAX games' or Unlimited Adventures'
// kit's, which draws one corner piece of its own.
enum class FieldLayout : std::uint8_t
{
    dax,
    kit,
};

// The edge on side `direction` (0 north to 3 west) of the square `column`
// and `row` squares from the party's, both squares' sides combined.
using FieldEdges = std::function<FieldEdge(int column, int row, unsigned direction)>;

// Unlimited Adventures' dungeon field (cmbsetup.c, dungeon_map): the same
// 50 x 25 layout of DUNGCOM tiles as the DAX games' from the edges around the
// party's square; no square is open to the sky.
[[nodiscard]] DungeonBattlefield kit_dungeon_battlefield(const FieldEdges &edges);
} // namespace opengold::por
#endif
