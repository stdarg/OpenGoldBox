#pragma once

#include "opengold/buck_rogers_combat.h"
#include "opengold/combat_demo.h"

#include <algorithm>
#include <cstdlib>

namespace opengold::test
{
inline std::optional<opengold::rules::Command>
grenade_route_order(const opengold::rules::Snapshot &state,
                    const std::vector<opengold::rules::Command> &offered, int projectile = 6,
                    int maximum_damage = 20)
{
    std::optional<opengold::rules::Command> best;
    int score = 0;
    const auto radius = original::projectile(projectile).radius;
    for (const auto &order : offered)
    {
        if (order.verb != "launch")
        {
            continue;
        }
        int hits = 0;
        bool safe = true;
        for (const auto &unit : state.combatants)
        {
            if (unit.dead || unit.fled || !unit.conscious)
            {
                continue; // Native ground_launch reaches only able combatants.
            }
            const int dx = std::abs(unit.cell.x - order.destination.x),
                      dy = std::abs(unit.cell.y - order.destination.y);
            if (!original::within_blast(2 * std::max(dx, dy) + std::min(dx, dy), radius))
            {
                continue;
            }
            if (unit.side == opengold::rules::Side::party)
            {
                if (unit.hit_points <= 0 || projectile == 5 || projectile == 12 ||
                    (!opengold::is_ally(unit.id) && unit.hit_points <= maximum_damage))
                {
                    safe = false;
                    break;
                }
                hits -= 2 * std::min(unit.hit_points, 22);
            }
            else if (unit.hit_points > 0)
            {
                if (projectile == 12 && unit.status == "helpless")
                {
                    continue;
                }
                const auto record = original::buck_rogers_record_of(unit.persistent.resources);
                if (projectile == 5 && record &&
                    (record->creature.armor_flags & original::armor_bit::goggles))
                {
                    continue;
                }
                hits += std::min(unit.hit_points, 22);
            }
        }
        if (safe && hits > score)
        {
            score = hits;
            best = order;
        }
    }
    return best;
}
} // namespace opengold::test
