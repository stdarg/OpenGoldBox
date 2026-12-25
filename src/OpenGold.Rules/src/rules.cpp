#include "opengold/rules.h"
#include "opengold/character_rules.h"
#include "opengold/item_key.h"
#include <cstdlib>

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

bool has_line_of_sight(const Battlefield &board, Cell from, Cell to)
{
    if (board.at(from) == Terrain::obstacle || board.at(to) == Terrain::obstacle)
    {
        return false;
    }
    const int columns = std::abs(to.x - from.x), rows = std::abs(to.y - from.y);
    const int step_x = to.x > from.x ? 1 : -1, step_y = to.y > from.y ? 1 : -1;
    int crossed_x = 0, crossed_y = 0;
    Cell current = from;
    while (crossed_x < columns || crossed_y < rows)
    {
        // Compare the next vertical and horizontal boundary crossings without
        // division. Cell centers are half a cell from their first boundary:
        // t_x = (1 + 2*crossed_x)/(2*columns), similarly for t_y.
        // Cross multiplication also handles horizontal/vertical rays (a zero
        // denominator means that boundary is never crossed).
        const int order = (1 + 2 * crossed_x) * rows - (1 + 2 * crossed_y) * columns;
        if (order == 0)
        {
            // Exact corner contact touches both side cells as well as the
            // diagonal cell. Checking all three prevents sight through walls.
            if (board.at({current.x + step_x, current.y}) == Terrain::obstacle ||
                board.at({current.x, current.y + step_y}) == Terrain::obstacle)
            {
                return false;
            }
            current.x += step_x;
            current.y += step_y;
            ++crossed_x;
            ++crossed_y;
        }
        else if (order < 0)
        {
            current.x += step_x;
            ++crossed_x;
        }
        else
        {
            current.y += step_y;
            ++crossed_y;
        }
        if (board.at(current) == Terrain::obstacle)
        {
            return false;
        }
    }
    return true;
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
