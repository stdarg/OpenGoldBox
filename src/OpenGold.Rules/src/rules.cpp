#include "opengold/area_geometry.h"
#include "opengold/character_rules.h"
#include "opengold/item_key.h"
#include <cmath>
#include <cstdlib>
#include <limits>

namespace opengold::rules
{
std::vector<Message> opening_opposition(std::span<const std::string> enemy_types)
{
    std::map<std::string, unsigned> counts;
    for (const auto &type : enemy_types)
    {
        ++counts[type];
    }
    std::vector<Message> messages;
    for (const auto &[type, count] : counts)
    {
        messages.push_back(
            {"Opposition: {count} × {name}", {{"count", std::to_string(count)}, {"name", type}}});
    }
    return messages;
}

std::vector<Cell> squares_of(Cell anchor, Footprint footprint)
{
    std::vector<Cell> squares;
    for (int dy = 0; dy < footprint.height; ++dy)
    {
        for (int dx = 0; dx < footprint.width; ++dx)
        {
            squares.push_back({anchor.x + dx, anchor.y + dy});
        }
    }
    return squares;
}

GridPoint square_midpoint(Cell cell)
{
    return {cell.x + 0.5, cell.y + 0.5};
}

namespace
{
std::optional<WallImpact> wall_impact(const Battlefield &board, GridPoint from, GridPoint to,
                                      WallGeometry geometry, std::optional<Cell> aim = std::nullopt)
{
    Cell current{static_cast<int>(std::floor(from.x)), static_cast<int>(std::floor(from.y))};
    const auto index = [&](Cell cell)
    {
        return static_cast<std::size_t>(cell.y) * static_cast<std::size_t>(board.width) +
               static_cast<std::size_t>(cell.x);
    };
    const bool use_heights = geometry == WallGeometry::original_heights && !board.blocking.empty();
    const auto eye =
        use_heights && board.contains(current) && index(current) < board.clearance.size()
            ? board.clearance[index(current)]
            : 0;
    const auto blocked = [&](Cell cell)
    {
        if (aim == cell)
        {
            return false;
        }
        return use_heights && board.contains(cell) && index(cell) < board.blocking.size()
                   ? board.blocking[index(cell)] > eye
                   : board.at(cell) == Terrain::obstacle;
    };
    if (blocked(current))
    {
        return WallImpact{from, current};
    }
    const double dx = to.x - from.x, dy = to.y - from.y;
    const int step_x = dx > 0 ? 1 : -1, step_y = dy > 0 ? 1 : -1;
    constexpr double inf = std::numeric_limits<double>::infinity();
    for (;;)
    {
        const double tx = dx == 0 ? inf : (current.x + (step_x > 0) - from.x) / dx;
        const double ty = dy == 0 ? inf : (current.y + (step_y > 0) - from.y) / dy;
        const double contact = std::min(tx, ty);
        if (contact > 1.0)
        {
            return std::nullopt;
        }
        constexpr double corner_tolerance = 1e-10;
        const bool crosses_x = tx <= ty + corner_tolerance;
        const bool crosses_y = ty <= tx + corner_tolerance;
        const Cell next_x{current.x + step_x, current.y};
        const Cell next_y{current.x, current.y + step_y};
        const Cell next{crosses_x ? next_x.x : current.x, crosses_y ? next_y.y : current.y};
        // At a corner the segment touches both side cells.
        if ((crosses_x && blocked(next_x)) || (crosses_y && blocked(next_y)) || blocked(next))
        {
            return WallImpact{{from.x + dx * contact, from.y + dy * contact}, current};
        }
        current = next;
    }
}

} // namespace

std::optional<WallImpact> first_wall(const Battlefield &board, GridPoint from, GridPoint to,
                                     WallGeometry geometry)
{
    return wall_impact(board, from, to, geometry);
}

bool clear_area_line(const Battlefield &board, Cell from, Cell to, Cell aim)
{
    return !wall_impact(board, square_midpoint(from), square_midpoint(to),
                        WallGeometry::opaque_terrain, aim);
}

bool has_line_of_sight(const Battlefield &board, Cell from, Cell to)
{
    return !first_wall(board, square_midpoint(from), square_midpoint(to));
}

CharacterSheet EquipmentRules::sheet_as_worn(const CharacterSheet &sheet,
                                             std::span<const std::string>) const
{
    return sheet;
}

CharacterSheet EquipmentRules::spell_target_as_worn(const CharacterSheet &sheet,
                                             std::span<const std::string>) const
{
    return sheet;
}

bool EquipmentRules::cursed_item(std::string_view item) const
{
    return parse_item_key(item).power == ItemPower::cursed;
}

} // namespace opengold::rules
