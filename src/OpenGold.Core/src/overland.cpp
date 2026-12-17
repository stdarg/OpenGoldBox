#include "opengold/overland.h"
#include <algorithm>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <utility>

namespace opengold::por
{
namespace
{
// START.EXE's data segment holds the wilderness at fixed offsets; its start
// is found from the landmark table, whose first entry is the Silver Dragon's
// pass at (10,9) and the Outpost of Zhentil Keep at (3,32).
constexpr std::size_t landmark_offset = 0x0C36, squares_offset = 0x3648, window_offset = 0x3C78,
                      combat_tile_offset = 0x2744;
constexpr std::size_t combat_tile_count = 0x42;
// Gateway's terrains, numbered from 1.
constexpr std::size_t gateway_terrain_count = 65;
// The valley's healing: its two lists of tiles, the colors both remaps start
// from, and what each turns them into.
constexpr std::size_t healing_tiles_offset = 0x0900, healing_from_offset = 0x091D;
constexpr std::array<std::size_t, 2> healing_tile_counts{11, 18};

std::uint16_t word_at(std::span<const std::uint8_t> image, std::size_t at)
{
    return static_cast<std::uint16_t>(image[at] | image[at + 1] << 8);
}

bool in(std::uint8_t tile, std::initializer_list<std::pair<int, int>> ranges)
{
    return std::any_of(ranges.begin(), ranges.end(),
                       [&](const auto &range)
                       {
                           return tile >= range.first && tile <= range.second;
                       });
}

// The original's classification of the overland tile under a fight, as bits
// its battlefield generator reads: 2, 4, 40h and 80h thin or thicken the ground
// cover, 4, 8, 40h and 80h the trees, 10h and 20h bring a road or ridge.
unsigned terrain_flags(std::uint8_t t)
{
    if (in(t, {{0x00, 0x02}, {0x28, 0x29}, {0x4F, 0x56}, {0x5B, 0x5C}, {0x2B, 0x2B}, {0xF1, 0xF1}}))
    {
        return 0x01;
    }
    if (in(t, {{0xA8, 0xB1}}))
    {
        return 0x21;
    }
    if (in(t, {{0xB9, 0xB9}, {0xBC, 0xC0}}))
    {
        return 0x11;
    }
    if (in(t, {{0x03, 0x04}, {0x06, 0x09}, {0x13, 0x15}, {0x17, 0x19}}))
    {
        return 0x03;
    }
    if (in(t, {{0x07, 0x07}, {0x0A, 0x12}, {0x16, 0x16}, {0x1A, 0x24}, {0xC9, 0xD0}}))
    {
        return 0x02;
    }
    if (in(t, {{0xD1, 0xD5}}))
    {
        return 0x12;
    }
    if (in(t, {{0x25, 0x25},
               {0x39, 0x39},
               {0x40, 0x40},
               {0x9A, 0x9E},
               {0xA4, 0xA5},
               {0xB4, 0xB4},
               {0xF3, 0xF3},
               {0xEF, 0xF0},
               {0xFA, 0xFA},
               {0xFC, 0xFC}}))
    {
        return 0x04;
    }
    if (in(t, {{0x27, 0x2C}, {0x99, 0x99}, {0x9F, 0x9F}}))
    {
        return 0x05;
    }
    if (in(t, {{0x2D, 0x2E}, {0x33, 0x38}, {0x43, 0x4D}, {0x5D, 0x61}}))
    {
        return 0x44;
    }
    if (in(t, {{0xB5, 0xB8}, {0xBA, 0xBA}, {0xC1, 0xC8}}))
    {
        return 0x14;
    }
    if (in(t, {{0x2F, 0x32}, {0x62, 0x65}, {0xF2, 0xF2}}))
    {
        return 0x40;
    }
    if (t == 0x26)
    {
        return 0x41;
    }
    if (in(t, {{0xB2, 0xB3}}))
    {
        return 0x60;
    }
    if (in(t, {{0x3A, 0x3C}, {0x41, 0x42}}))
    {
        return 0x48;
    }
    if (in(t, {{0x3D, 0x3F},
               {0x79, 0x7C},
               {0x87, 0x89},
               {0x8B, 0x8B},
               {0x8D, 0x8D},
               {0x90, 0x93},
               {0x95, 0x95},
               {0x97, 0x98},
               {0xA0, 0xA2},
               {0xA6, 0xA7},
               {0xD6, 0xD8},
               {0xEE, 0xEE}}))
    {
        return 0x08;
    }
    if (in(t, {{0x57, 0x5A}, {0xA3, 0xA3}, {0xE0, 0xE0}}))
    {
        return 0x88;
    }
    if (in(t, {{0x7C, 0x7D}, {0x8A, 0x8A}, {0x8C, 0x8C}, {0x8E, 0x8F}, {0x94, 0x94}, {0x96, 0x96}}))
    {
        return 0x09;
    }
    if (in(t, {{0x7E, 0x85}, {0xE5, 0xE7}}))
    {
        return 0x28;
    }
    if (in(t, {{0xD9, 0xDF}}))
    {
        return 0x18;
    }
    if (in(t, {{0x4E, 0x4E}, {0xF5, 0xF5}, {0xE8, 0xE9}}))
    {
        return 0x20;
    }
    if (in(t, {{0x6D, 0x6D}, {0xF4, 0xF6}}))
    {
        return 0x80;
    }
    if (in(t, {{0x6E, 0x71}, {0x73, 0x78}}))
    {
        return 0x81;
    }
    if (in(t, {{0x66, 0x6C}, {0x72, 0x72}}))
    {
        return 0x90;
    }
    if (in(t, {{0xE1, 0xE4}, {0xEA, 0xED}}))
    {
        return 0xA0;
    }
    return 0;
}

constexpr int field_columns = 50, field_rows = 25;
constexpr std::uint8_t ground = 0x17, road = 0x32, ridge = 0x33, boulder = 0x34;
constexpr std::uint8_t floor_frame = 0x16;
// Gateway's ford across its river, two terrains one above the other.
constexpr std::uint8_t ford = 64;
// Death Knights fills its field with terrain 69, drawn with WILDCOM frame 37,
// where the other games use terrain 23 on frame 22 (its combatst.pas
// BuildWildernessArena).
constexpr std::uint8_t death_knights_ground = 69, death_knights_floor_frame = 37;
constexpr std::size_t death_knights_terrain_count = 69;
// Death Knights' river terrains: a bank (the two after it are the west bank's
// water edge), open water (the two after it its east edge, impassable too),
// and a ford's west end (the two after it its middle) and east end.
constexpr std::uint8_t river_bank = 52, open_water = 55, ford_west = 58, ford_east = 61;
constexpr int last_column = field_columns - 1;

// A two-square tree's dice: the die rolled for its blocking top square and the
// terrain before that die's first result, then the same for its trunk below.
struct TreeDice
{
    int top_sides{}, before_top{}, trunk_sides{}, before_trunk{};
};

// Gateway's and Death Knights' PlaceTrees roll a d5 for each square (terrains
// 32 to 36 above 37 to 41); Champions' rolls a d6 for the top (32 to 37) and a
// d4 for the trunk (38 to 41), the bands its terrain table blocks and opens.
constexpr TreeDice gateway_tree_dice{5, 31, 5, 36}, champions_tree_dice{6, 31, 4, 37};

class FieldBuilder
{
  public:
    FieldBuilder(std::span<const OverlandWorld::CombatTile> tiles,
                 const std::function<int(int, int)> &roll, std::uint8_t open_ground = ground,
                 std::uint8_t open_frame = floor_frame)
        : tiles_(tiles), roll_(roll), open_ground_(open_ground), open_frame_(open_frame),
          grid_(field_columns * field_rows, open_ground)
    {
    }

    std::uint8_t &at(int row, int column)
    {
        return grid_.at(static_cast<std::size_t>(row * field_columns + column));
    }

    [[nodiscard]] bool floor(int row, int column) const
    {
        const auto tile = grid_.at(static_cast<std::size_t>(row * field_columns + column));
        return tile < tiles_.size() && tiles_[tile].frame == open_frame_;
    }

    [[nodiscard]] int roll(int count, int sides) const
    {
        return roll_(count, sides);
    }

    // A road across the field, a ridge on rougher ground, with boulders. A
    // boulder on the road brings one in the next row too: the original counts
    // them, and an odd count places another. With none on the road, a pair
    // stands beside it.
    void road_or_ridge(unsigned flags)
    {
        const int chance = flags & 0x10 ? 75 : flags & 0x20 ? 35 : 0;
        if (roll(1, 100) > chance)
        {
            return;
        }
        int column = 34 - roll(5, 4);
        while ((column + 2) % 7 > 0)
        {
            --column;
        }
        const int start = column;
        int placed = 0;
        // As in the original, the road runs while its column is at most 49;
        // there its ridge falls on the next row's first square.
        for (int row = 0; row < field_rows && column < field_columns; ++row, ++column)
        {
            square(row * field_columns + column) = road;
            square(row * field_columns + column + 1) = ridge;
            if (roll(1, 20) == 1 || placed % 2 == 1)
            {
                boulders(row, column);
                ++placed;
            }
        }
        if (placed == 0)
        {
            const int row = 16 - roll(1, 9);
            boulders(row, start + row);
            boulders(row + 1, start + row + 1);
        }
    }

    void boulders(int row, int column)
    {
        square(row * field_columns + column) = boulder;
        square(row * field_columns + column + 1) = boulder + 1;
    }

    // A square by its index, row by row: a road's ridge at column 49 falls on
    // the next row, as in the original.
    std::uint8_t &square(int index)
    {
        return grid_.at(static_cast<std::size_t>(index));
    }

    // Trees, thicker in forest, none on bare ground; a small tree's crown fills
    // the square above it. The original walks the field column by column,
    // which decides where each roll falls (the DOS probe's wilderness field
    // check).
    void trees(unsigned flags)
    {
        int density = 1;
        density = flags & 0x04 ? 3 : density;
        density = flags & 0x40 ? 4 : density;
        density = flags & 0x08 ? 7 : density;
        density = flags & 0x80 ? 0 : density;
        for (int column = 0; column < field_columns; ++column)
        {
            for (int row = 1; row < field_rows; ++row)
            {
                if (!floor(row, column) || !floor(row - 1, column) || roll(1, 100) > density)
                {
                    continue;
                }
                const int sized = roll(1, 10);
                int size = sized < 9 ? (sized + 1) / 2 : roll(1, 2) + 4;
                if (flags & 0x40)
                {
                    size = roll(1, 3) + 3;
                }
                at(row, column) = static_cast<std::uint8_t>(size + 0x23);
                if (size < 5)
                {
                    at(row - 1, column) = static_cast<std::uint8_t>(size + 0x1F);
                }
            }
        }
    }

    // Bushes, rocks and grass, by thresholds the terrain shifts.
    void ground_cover(unsigned flags)
    {
        int a = 0, b = 0x0F, c = 0x28, e = 0;
        if (flags & 0x02)
        {
            b = 0x2D;
            c = 0x0A;
        }
        if (flags & 0x04)
        {
            b = 0x19;
        }
        if (flags & 0x40)
        {
            c = 5;
            e = 0x1E;
        }
        if (flags & 0x80)
        {
            a = 0x0F;
            c = 0x19;
            b = 0x0A;
        }
        // Column by column, as the original walks it.
        for (int column = 0; column < field_columns; ++column)
        {
            for (int row = 0; row < field_rows; ++row)
            {
                if (!floor(row, column))
                {
                    continue;
                }
                const int r = roll(1, 255);
                if (r <= a)
                {
                    const int small = roll(1, 4);
                    if (small == 4 && row > 0 && floor(row - 1, column))
                    {
                        at(row - 1, column) = 0x41;
                        at(row, column) = 0x40;
                    }
                    else if (small < 4)
                    {
                        at(row, column) = static_cast<std::uint8_t>(0x3C + small);
                    }
                }
                else if (r <= a + 6)
                {
                    at(row, column) = static_cast<std::uint8_t>(0x36 + roll(1, 3));
                }
                else if (r <= a + b + 6)
                {
                    at(row, column) = static_cast<std::uint8_t>(0x29 + roll(1, 4));
                }
                else if (r <= a + b + e + 6)
                {
                    at(row, column) = static_cast<std::uint8_t>(0x39 + (roll(1, 10) - 1) / 3);
                }
                else if (r <= a + b + e + c + 6)
                {
                    int kind = roll(1, 4);
                    if (kind == 4 && !(flags & 0x40))
                    {
                        kind = roll(1, 3);
                    }
                    at(row, column) = static_cast<std::uint8_t>(0x2D + kind);
                }
            }
        }
    }

    // Gateway's river (its PlaceRiver): down the field from a column near
    // the middle, drifting a column a row, on rough ground by chance, with a
    // ford one row in twenty.
    void river(unsigned classes)
    {
        int chance = 0;
        chance = classes & 0x20 ? 35 : chance;
        chance = classes & 0x10 ? 75 : chance;
        if (roll(1, 100) > chance)
        {
            return;
        }
        int column = 34 - roll(5, 4);
        while ((column + 2) % 7 > 0)
        {
            --column;
        }
        for (int row = 0; row < field_rows && column < field_columns; ++row, ++column)
        {
            at(row, column) = static_cast<std::uint8_t>(roll(1, 2) + 59);
            if (column + 1 < field_columns)
            {
                at(row, column + 1) = static_cast<std::uint8_t>(roll(1, 2) + 61);
            }
            if (roll(1, 20) == 1 && column + 1 < field_columns)
            {
                at(row, column + 1) = ford;
                if (row + 1 < field_rows)
                {
                    at(row + 1, column + 1) = ford + 1;
                }
            }
        }
    }

    // Gateway's trees (its PlaceTrees), one or two squares tall on grass,
    // none on bare ground.
    void gateway_trees(unsigned classes, const TreeDice &dice)
    {
        if (classes & 0x80)
        {
            return;
        }
        int density = 10;
        density -= classes & 0x02 ? 5 : 0;
        density -= classes & 0x04 ? 2 : 0;
        density += classes & 0x40 ? 5 : 0;
        density += classes & 0x08 ? 10 : 0;
        plant_trees(density, dice);
    }

    // Death Knights' trees: Gateway's, at a chance in a hundred its own class
    // bits set (its combatst.pas PlaceTrees).
    void death_knights_trees(unsigned classes)
    {
        if (classes & 0x80)
        {
            return;
        }
        int chance = 5;
        chance -= classes & 0x02 ? 3 : 0;
        chance -= classes & 0x04 ? 3 : 0;
        chance += classes & 0x40 ? 2 : 0;
        chance += classes & 0x08 ? 5 : 0;
        plant_trees(chance < 0 ? 1 : chance, gateway_tree_dice);
    }

    // On a square of open ground below another, `chance` in a hundred times a
    // tree: one square tall when a second roll is in `chance` too, else two.
    // The field is walked column by column.
    void plant_trees(int chance, const TreeDice &dice)
    {
        for (int column = 0; column < field_columns; ++column)
        {
            for (int row = 1; row < field_rows; ++row)
            {
                if (!floor(row, column) || !floor(row - 1, column) || chance < roll(1, 100))
                {
                    continue;
                }
                if (chance >= roll(1, 100))
                {
                    at(row, column) = static_cast<std::uint8_t>(roll(1, 2) + 41);
                }
                else
                {
                    at(row - 1, column) =
                        static_cast<std::uint8_t>(roll(1, dice.top_sides) + dice.before_top);
                    at(row, column) =
                        static_cast<std::uint8_t>(roll(1, dice.trunk_sides) + dice.before_trunk);
                }
            }
        }
    }

    // Death Knights' river (its PlaceRiver), laid only when the script asks
    // for one: from a column near the middle, drifting a column a row, a bank,
    // the water between its edges and the far bank, with a ford across the
    // water likelier each row since the last.
    void death_knights_river()
    {
        int column = 34 - roll(5, 4);
        while ((column + 2) % 7 > 0)
        {
            --column;
        }
        int ford_chance = 1;
        for (int row = 0; row < field_rows && column < field_columns; ++row, ++column)
        {
            at(row, column) = river_bank;
            if (column < last_column && roll(1, 20) <= ford_chance)
            {
                death_knights_ford(row, column + 1);
                ford_chance = 1;
            }
            else if (column < last_column)
            {
                ++ford_chance;
                death_knights_water(row, column + 1);
            }
            if (column + 4 < last_column)
            {
                at(row, column + 5) = river_bank;
            }
        }
    }

    // A row of Death Knights' river from `column` east: the west bank's edge,
    // two squares of open water and the east edge, as far as the field goes.
    void death_knights_water(int row, int column)
    {
        at(row, column) = static_cast<std::uint8_t>(roll(1, 2) + river_bank);
        if (column < last_column)
        {
            at(row, column + 1) = open_water;
        }
        if (column + 1 < last_column)
        {
            at(row, column + 2) = open_water;
        }
        if (column + 2 < last_column)
        {
            at(row, column + 3) = static_cast<std::uint8_t>(roll(1, 2) + open_water);
        }
    }

    // Death Knights' ford across the same squares: its west end, two middle
    // squares and its east end.
    void death_knights_ford(int row, int column)
    {
        at(row, column) = ford_west;
        if (column < last_column)
        {
            at(row, column + 1) = static_cast<std::uint8_t>(roll(1, 2) + ford_west);
        }
        if (column + 1 < last_column)
        {
            at(row, column + 2) = static_cast<std::uint8_t>(roll(1, 2) + ford_west);
        }
        if (column + 2 < last_column)
        {
            at(row, column + 3) = ford_east;
        }
    }

    // Gateway's scattered features (its ScatterFeatures): on each grass square
    // one of five kinds or none, with chances the ground's weight picks.
    void scatter(unsigned classes)
    {
        const auto chances = scatter_chances(classes);
        if (!chances)
        {
            return;
        }
        // Each kind's terrains: the one before its first, and how many.
        static constexpr std::array<std::pair<int, int>, 5> kinds{
            {{57, 2}, {47, 2}, {43, 4}, {54, 3}, {49, 4}}};
        for (int column = 0; column < field_columns; ++column)
        {
            for (int row = 0; row < field_rows; ++row)
            {
                if (!floor(row, column))
                {
                    continue;
                }
                const int r = roll(1, 100);
                int bound = 0;
                for (std::size_t kind = 0; kind < kinds.size(); ++kind)
                {
                    bound += (*chances)[kind];
                    if (r <= bound)
                    {
                        const auto [before_first, variants] = kinds[kind];
                        at(row, column) =
                            static_cast<std::uint8_t>(roll(1, variants) + before_first);
                        break;
                    }
                }
            }
        }
    }

    // Death Knights' scattered features (its ScatterFeatures): Gateway's
    // chances of scree, brush, tall stones, grass and stones over its own
    // terrains. As in the original, the tall stones' band is one in a hundred
    // wide whatever their chance, which widens the grass's instead.
    void death_knights_scatter(unsigned classes)
    {
        const auto chances = scatter_chances(classes);
        if (!chances)
        {
            return;
        }
        const auto [scree, brush, tall_stones, grass, stones] = *chances;
        for (int column = 0; column < field_columns; ++column)
        {
            for (int row = 0; row < field_rows; ++row)
            {
                if (!floor(row, column))
                {
                    continue;
                }
                const int r = roll(1, 100);
                if (r <= scree)
                {
                    at(row, column) = static_cast<std::uint8_t>(roll(1, 2) + 49);
                }
                else if (r <= scree + brush)
                {
                    at(row, column) = 44;
                }
                else if (r <= scree + brush + 1)
                {
                    at(row, column) = static_cast<std::uint8_t>(roll(1, 5) + 44);
                }
                else if (r <= scree + brush + tall_stones + grass)
                {
                    at(row, column) = 68;
                }
                else if (r <= scree + brush + tall_stones + grass + stones)
                {
                    at(row, column) = static_cast<std::uint8_t>(roll(1, 6) + 61);
                }
            }
        }
    }

    // The chances, in percent, of the five kinds of scattered feature, by the
    // band a weight the ground's class bits shift falls in; none past them.
    [[nodiscard]] static std::optional<std::array<int, 5>> scatter_chances(unsigned classes)
    {
        int weight = 50;
        weight += classes & 0x10 ? 10 : 0;
        weight += classes & 0x20 ? 30 : 0;
        weight += classes & 0x40 ? 20 : 0;
        weight -= classes & 0x04 ? 10 : 0;
        weight -= classes & 0x02 ? 20 : 0;
        weight -= classes & 0x80 ? 50 : 0;
        if (weight >= -30 && weight <= 9)
        {
            return std::array{0, 0, 0, 30, 15};
        }
        if (weight >= 10 && weight <= 29)
        {
            return std::array{0, 1, 5, 20, 10};
        }
        if (weight >= 30 && weight <= 69)
        {
            return std::array{0, 2, 5, 10, 5};
        }
        if (weight >= 70 && weight <= 89)
        {
            return std::array{10, 2, 10, 10, 1};
        }
        if (weight >= 90 && weight <= 110)
        {
            return std::array{15, 5, 15, 10, 1};
        }
        return std::nullopt;
    }

    // Rare floor variants.
    void debris()
    {
        // Column by column, as the original walks it.
        for (int column = 0; column < field_columns; ++column)
        {
            for (int row = 0; row < field_rows; ++row)
            {
                if (!floor(row, column))
                {
                    continue;
                }
                const int r = roll(1, 100);
                if (r == 98)
                {
                    at(row, column) = 0x1A;
                }
                else if (r == 99)
                {
                    at(row, column) = 0x1B;
                }
                // The original also asks here that the running script is not
                // number 10, which never grows a wilderness field.
                else if (r == 100 && roll(1, 100) == 1)
                {
                    at(row, column) = roll(1, 10) <= 6 ? 0x1C : 0x1D;
                }
            }
        }
    }

    [[nodiscard]] DungeonBattlefield field() const
    {
        DungeonBattlefield result{
            {field_columns, field_rows, std::vector<rules::Terrain>(grid_.size()),
             std::vector<bool>(grid_.size(), true), std::vector<std::uint8_t>(grid_.size()),
             std::vector<std::uint8_t>(grid_.size()), std::vector<std::uint8_t>(grid_.size())},
            std::vector<std::uint8_t>(grid_.size())};
        for (std::size_t n = 0; n < grid_.size(); ++n)
        {
            result.summoning_ground.push_back(grid_[n] == open_ground_);
            const auto &tile = tiles_[grid_[n]];
            result.tiles[n] = tile.frame;
            result.geometry.terrain[n] =
                tile.cost == 255 ? rules::Terrain::obstacle : rules::Terrain::open;
            result.geometry.clearance[n] = tile.clearance;
            result.geometry.blocking[n] = tile.blocking;
            // What a step onto it costs, as every game after Pool of Radiance
            // charges it (Curse's cbtacts.pas CombatMoveCreature); Pool's
            // tiles cost 1 or 255. The original rules charge it while the
            // game's Original movement option is on (docs/CAMPAIGN-GUIDE.md).
            result.geometry.move_cost[n] = tile.cost;
        }
        return result;
    }

  private:
    std::span<const OverlandWorld::CombatTile> tiles_;
    const std::function<int(int, int)> &roll_;
    std::uint8_t open_ground_, open_frame_;
    std::vector<std::uint8_t> grid_;
};
} // namespace

std::optional<OverlandWorld> read_overland_world(std::span<const std::uint8_t> image)
{
    // The landmark table's first two entries, as little-endian words.
    static constexpr std::array<std::uint8_t, 12> signature{10, 0, 9, 0, 240, 0, 3, 0, 32, 0, 2, 0};
    const auto found = std::search(image.begin(), image.end(), signature.begin(), signature.end());
    const auto at = static_cast<std::size_t>(found - image.begin());
    if (found == image.end() || at < landmark_offset ||
        at - landmark_offset + squares_offset + OverlandWorld::columns * OverlandWorld::rows >
            image.size())
    {
        return std::nullopt;
    }
    const auto data = at - landmark_offset;
    OverlandWorld world;
    world.squares.assign(
        image.begin() + static_cast<std::ptrdiff_t>(data + squares_offset),
        image.begin() + static_cast<std::ptrdiff_t>(data + squares_offset +
                                                    OverlandWorld::columns * OverlandWorld::rows));
    for (std::size_t k = 0; k < world.landmarks.size(); ++k)
    {
        const auto entry = data + landmark_offset + k * 6;
        world.landmarks[k] = {word_at(image, entry), word_at(image, entry + 2),
                              word_at(image, entry + 4)};
    }
    for (std::size_t mode = 0; mode < world.window_start.size(); ++mode)
    {
        world.window_start[mode] = image[data + window_offset + mode];
    }
    for (std::size_t tile = 0; tile < combat_tile_count; ++tile)
    {
        const auto entry = data + combat_tile_offset + tile * 4;
        world.combat_tiles.push_back(
            {image[entry], image[entry + 3], image[entry + 1], image[entry + 2]});
    }
    if (world.window_start != std::array<unsigned, 3>{0, 13, 26})
    {
        return std::nullopt;
    }
    // Read only when the remaps start from every color in order, as the
    // release this engine reads has them; another layout heals nothing.
    auto tiles_at = data + healing_tiles_offset;
    const auto from_at = data + healing_from_offset;
    if (from_at + 48 <= image.size())
    {
        std::array<std::uint8_t, 16> from{};
        std::copy_n(image.begin() + static_cast<std::ptrdiff_t>(from_at), 16, from.begin());
        bool in_order = true;
        for (std::size_t color = 0; color < from.size(); ++color)
        {
            in_order = in_order && from[color] == color;
        }
        for (std::size_t list = 0; in_order && list < healing_tile_counts.size(); ++list)
        {
            OverlandWorld::Recolor recolor;
            recolor.tiles.assign(
                image.begin() + static_cast<std::ptrdiff_t>(tiles_at),
                image.begin() + static_cast<std::ptrdiff_t>(tiles_at + healing_tile_counts[list]));
            tiles_at += healing_tile_counts[list];
            recolor.from = from;
            std::copy_n(image.begin() + static_cast<std::ptrdiff_t>(from_at + 16 * (list + 1)), 16,
                        recolor.to.begin());
            world.healing.push_back(std::move(recolor));
        }
    }
    return world;
}

std::vector<Image> healed_overland_tiles(const OverlandWorld &world, std::vector<Image> tiles)
{
    // A pixel's EGA color: transparent pixels are color 0, as the tiles
    // decode it.
    const auto color_of = [](const std::uint8_t *pixel) -> std::optional<std::uint8_t>
    {
        if (pixel[3] == 0)
        {
            return std::uint8_t{0};
        }
        for (std::uint8_t color = 1; color < 16; ++color)
        {
            const auto rgb = ega_rgb(color);
            if (std::equal(rgb.begin(), rgb.end(), pixel))
            {
                return color;
            }
        }
        return std::nullopt;
    };
    for (const auto &recolor : world.healing)
    {
        for (const auto tile : recolor.tiles)
        {
            if (tile >= tiles.size())
            {
                continue;
            }
            auto &rgba = tiles[tile].rgba;
            for (std::size_t at = 0; at + 4 <= rgba.size(); at += 4)
            {
                const auto color = color_of(&rgba[at]);
                if (!color || recolor.from[*color] == recolor.to[*color])
                {
                    continue;
                }
                const auto to = recolor.to[*color];
                const auto rgb = ega_rgb(to);
                std::copy(rgb.begin(), rgb.end(), rgba.begin() + static_cast<std::ptrdiff_t>(at));
                rgba[at + 3] = to == 0 ? 0 : 255;
            }
        }
    }
    return tiles;
}

OverlandPassage overland_passage(std::uint8_t t) noexcept
{
    if (in(t, {{0x4E, 0x4E},
               {0x7E, 0x80},
               {0x82, 0x84},
               {0xA8, 0xAC},
               {0xAE, 0xB3},
               {0xBC, 0xBC},
               {0xDD, 0xDE},
               {0xE1, 0xE9},
               {0xF5, 0xF5}}))
    {
        return OverlandPassage::closed;
    }
    return in(t, {{0x66, 0x6C}, {0x72, 0x72}}) ? OverlandPassage::river : OverlandPassage::open;
}

Image render_symbol_map(const GeoMap &map, std::span<const WallTile> symbols,
                        std::span<const WallTile> marks, unsigned x, unsigned y,
                        MapDirection facing)
{
    constexpr unsigned squares = 11, size = 8, light_magenta = 13;
    // The window's first square, from 0 to 5, keeps it on the 16 by 16 map.
    const auto first = [](unsigned at)
    {
        return std::clamp<int>(static_cast<int>(at) - 5, 0, 5);
    };
    const auto left = static_cast<unsigned>(first(x)), top = static_cast<unsigned>(first(y));
    Image result;
    result.width = result.height = squares * size;
    result.rgba.assign(static_cast<std::size_t>(result.width) * result.height * 4, 0);
    const auto draw = [&](const WallTile *tile, unsigned column, unsigned row, bool masked)
    {
        for (unsigned pixel = 0; tile && pixel < tile->size(); ++pixel)
        {
            const auto color = (*tile)[pixel];
            if (masked && color == light_magenta)
            {
                continue;
            }
            const auto rgb = ega_rgb(color);
            const auto target =
                ((row * size + pixel / size) * result.width + column * size + pixel % size) * 4;
            std::copy(rgb.begin(), rgb.end(), result.rgba.begin() + target);
            result.rgba[target + 3] = 255;
        }
    };
    const auto at = [](std::span<const WallTile> set, std::size_t index) -> const WallTile *
    {
        return index < set.size() ? &set[index] : nullptr;
    };
    constexpr std::size_t loaded_symbols = 210;
    for (unsigned row = 0; row < squares; ++row)
    {
        for (unsigned column = 0; column < squares; ++column)
        {
            const auto &cell = map.at(left + column, top + row);
            const std::size_t symbol = static_cast<std::size_t>(cell.walls[0] << 4) | cell.walls[1];
            draw(symbol < loaded_symbols ? at(symbols, symbol) : at(marks, symbol - loaded_symbols),
                 column, row, false);
        }
    }
    draw(at(marks, index(facing)), x - left, y - top, true);
    return result;
}

Image render_overland_window(const OverlandWorld &world, std::span<const Image> tiles,
                             const Image &party_icon, const OverlandView &view)
{
    constexpr unsigned span = 5, size = 24;
    const unsigned left = std::clamp<int>(static_cast<int>(view.world_x) - 2, 0,
                                          OverlandWorld::columns - span),
                   top = std::clamp<int>(static_cast<int>(view.world_y) - 2, 0,
                                         OverlandWorld::rows - span);
    Image result;
    result.width = result.height = span * size;
    result.rgba.assign(static_cast<std::size_t>(result.width) * result.height * 4, 0);
    const auto blit = [&](const Image &art, unsigned column, unsigned row, bool mirrored)
    {
        for (unsigned y = 0; y < std::min<unsigned>(art.height, size); ++y)
        {
            for (unsigned x = 0; x < std::min<unsigned>(art.width, size); ++x)
            {
                const auto source = (y * art.width + (mirrored ? art.width - 1 - x : x)) * 4;
                if (art.rgba[source + 3] == 0)
                {
                    continue;
                }
                const auto target = ((row * size + y) * result.width + column * size + x) * 4;
                std::copy_n(art.rgba.begin() + source, 4, result.rgba.begin() + target);
            }
        }
    };
    for (unsigned row = 0; row < span; ++row)
    {
        for (unsigned column = 0; column < span; ++column)
        {
            const unsigned x = left + column, y = top + row;
            unsigned tile = world.at(x, y);
            for (unsigned k = 0; k < world.landmarks.size(); ++k)
            {
                const auto &mark = world.landmarks[k];
                if (mark.x == x && mark.y == y && view.landmark_shown && view.landmark_shown(k + 1))
                {
                    tile = mark.tile;
                }
            }
            if (tile >= 1 && tile - 1 < tiles.size())
            {
                blit(tiles[tile - 1], column, row, false);
            }
        }
    }
    // The party faces left when heading west.
    blit(party_icon, view.world_x - left, view.world_y - top,
         view.direction >= 5 && view.direction <= 7);
    return result;
}

DungeonBattlefield wilderness_battlefield(const OverlandWorld &world, std::uint8_t tile,
                                          const std::function<int(int, int)> &roll)
{
    return wilderness_battlefield(world.combat_tiles, terrain_flags(tile), roll);
}

DungeonBattlefield wilderness_battlefield(std::span<const OverlandWorld::CombatTile> tiles,
                                          unsigned flags, const std::function<int(int, int)> &roll)
{
    if (tiles.size() < combat_tile_count)
    {
        throw std::invalid_argument("The wilderness has no combat terrain table");
    }
    FieldBuilder builder(tiles, roll);
    builder.road_or_ridge(flags);
    builder.trees(flags);
    builder.ground_cover(flags);
    builder.debris();
    return builder.field();
}

DungeonBattlefield gateway_wilderness_battlefield(std::span<const OverlandWorld::CombatTile> tiles,
                                                  unsigned terrain_class,
                                                  const std::function<int(int, int)> &roll)
{
    if (tiles.size() < gateway_terrain_count + 1)
    {
        throw std::invalid_argument("Gateway's wilderness has no combat terrain table");
    }
    FieldBuilder builder(tiles, roll);
    builder.river(terrain_class);
    builder.gateway_trees(terrain_class, gateway_tree_dice);
    builder.scatter(terrain_class);
    return builder.field();
}

DungeonBattlefield
champions_wilderness_battlefield(std::span<const OverlandWorld::CombatTile> tiles,
                                 unsigned terrain_class, const std::function<int(int, int)> &roll)
{
    if (tiles.size() < gateway_terrain_count + 1)
    {
        throw std::invalid_argument("Champions' wilderness has no combat terrain table");
    }
    FieldBuilder builder(tiles, roll);
    builder.river(terrain_class);
    builder.gateway_trees(terrain_class, champions_tree_dice);
    builder.scatter(terrain_class);
    return builder.field();
}

DungeonBattlefield
wide_river_wilderness_battlefield(std::span<const OverlandWorld::CombatTile> tiles,
                                  unsigned terrain_class, bool river,
                                  const std::function<int(int, int)> &roll)
{
    if (tiles.size() < death_knights_terrain_count + 1)
    {
        throw std::invalid_argument("The wilderness has no combat terrain table to 69");
    }
    FieldBuilder builder(tiles, roll, death_knights_ground, death_knights_floor_frame);
    if (river)
    {
        builder.death_knights_river();
    }
    builder.death_knights_trees(terrain_class);
    builder.death_knights_scatter(terrain_class);
    return builder.field();
}

std::optional<GatewayWilderness> gateway_wilderness(std::span<const std::uint8_t> image)
{
    // The release this engine reads keeps its terrain table (terrains 1 to 65:
    // movement cost, clearance, blocking, combat tile) and the 32 grounds' classes at
    // fixed places in its unpacked GAME.EXE, where terrain 1 is a wall (255,
    // tile 0), grass costs 1 on tile 22, and the last ground is bare (80h).
    constexpr std::size_t tile_offset = 0x7E20, class_offset = 0x509C, class_count = 32;
    constexpr std::size_t grass_entry = tile_offset + (ground - 1) * 4;
    if (image.size() < tile_offset + gateway_terrain_count * 4 ||
        image.size() < class_offset + class_count || image[tile_offset] != 255 ||
        image[tile_offset + 3] != 0 || image[grass_entry] != 1 ||
        image[grass_entry + 3] != floor_frame || image[class_offset + class_count - 1] != 0x80)
    {
        return std::nullopt;
    }
    GatewayWilderness wilderness;
    // Terrain 0 is none: a wall, which the field never holds.
    wilderness.combat_tiles.push_back({255, 0, 0, 2});
    for (std::size_t terrain = 0; terrain < gateway_terrain_count; ++terrain)
    {
        const auto entry = tile_offset + terrain * 4;
        wilderness.combat_tiles.push_back(
            {image[entry], image[entry + 3], image[entry + 1], image[entry + 2]});
    }
    wilderness.terrain_classes.assign(image.begin() + static_cast<std::ptrdiff_t>(class_offset),
                                      image.begin() +
                                          static_cast<std::ptrdiff_t>(class_offset + class_count));
    return wilderness;
}

std::optional<CurseWilderness> curse_wilderness(std::span<const std::uint8_t> image)
{
    // Curse's START.EXE (the release this engine reads) keeps its battlefield
    // tiles and its places' terrain in its data segment, where the first tile
    // is open ground (cost 1, frame 0) and the next a tree (cost 255).
    constexpr std::size_t tile_offset = 0xD284, place_offset = 0xAF34, place_count = 33;
    if (image.size() < tile_offset + combat_tile_count * 4 ||
        image.size() < place_offset + place_count || image[tile_offset] != 1 ||
        image[tile_offset + 3] != 0 || image[tile_offset + 4] != 255)
    {
        return std::nullopt;
    }
    CurseWilderness wilderness;
    for (std::size_t tile = 0; tile < combat_tile_count; ++tile)
    {
        const auto entry = tile_offset + tile * 4;
        wilderness.combat_tiles.push_back(
            {image[entry], image[entry + 3], image[entry + 1], image[entry + 2]});
    }
    wilderness.place_flags.assign(image.begin() + static_cast<std::ptrdiff_t>(place_offset),
                                  image.begin() +
                                      static_cast<std::ptrdiff_t>(place_offset + place_count));
    return wilderness;
}

namespace
{
// The Krynn games' terrain table (its first `terrain_count` terrains) and
// terrain classes. GDConsts' first five terrain records and the complete
// terrain-class table identify the data without executing START.EXE or fixing
// its load address.
std::optional<GatewayWilderness> krynn_wilderness(std::span<const std::uint8_t> image,
                                                  std::size_t terrain_count)
{
    static constexpr std::array<std::uint8_t, 20> first_tiles{255, 1, 2,   0, 255, 1, 2, 1, 255, 1,
                                                              2,   2, 255, 1, 2,   3, 1, 1, 0,   4};
    static constexpr std::array<std::uint8_t, 32> classes{0,  24,  17, 21, 1, 1,  96, 20, 8,  1,  0,
                                                          33, 113, 9,  6,  4, 1,  9,  9,  8,  89, 0,
                                                          17, 17,  0,  0,  1, 17, 0,  0,  32, 32};
    const auto tiles =
        std::search(image.begin(), image.end(), first_tiles.begin(), first_tiles.end());
    const auto terrain = std::search(image.begin(), image.end(), classes.begin(), classes.end());
    if (tiles == image.end() || terrain == image.end() ||
        static_cast<std::size_t>(image.end() - tiles) < terrain_count * 4)
    {
        return std::nullopt;
    }
    GatewayWilderness result;
    result.combat_tiles.push_back({255, 0, 0, 2});
    for (std::size_t at = 0; at < terrain_count; ++at)
    {
        const auto entry = tiles + static_cast<std::ptrdiff_t>(4 * at);
        // Terrain IDs and art frames are separate: a corpse reuses RANDCOM
        // frame 34, while trees reuse WILDCOM frames 0..5.
        if (entry[3] >= 40 || entry[1] > 2 || entry[2] > 2 ||
            (entry[0] != 1 && entry[0] != 2 && entry[0] != 4 && entry[0] != 255))
        {
            return std::nullopt;
        }
        result.combat_tiles.push_back({entry[0], entry[3], entry[1], entry[2]});
    }
    result.terrain_classes.assign(terrain, terrain + classes.size());
    return result;
}
} // namespace

std::optional<GatewayWilderness> champions_wilderness(std::span<const std::uint8_t> image)
{
    return krynn_wilderness(image, gateway_terrain_count);
}

std::optional<GatewayWilderness> death_knights_wilderness(std::span<const std::uint8_t> image)
{
    // Death Knights' table runs on to terrain 69, its open ground.
    return krynn_wilderness(image, death_knights_terrain_count);
}

std::optional<GatewayWilderness> treasures_wilderness(std::span<const std::uint8_t> image)
{
    // Treasures' GAME.EXE lays out its own terrains as Death Knights' START.EXE
    // does, to terrain 69, its open ground on WILDCOM frame 37, with the same
    // ground classes.
    auto wilderness = krynn_wilderness(image, death_knights_terrain_count);
    if (!wilderness || wilderness->combat_tiles[death_knights_ground].cost != 1 ||
        wilderness->combat_tiles[death_knights_ground].frame != death_knights_floor_frame)
    {
        return std::nullopt;
    }
    return wilderness;
}
} // namespace opengold::por
