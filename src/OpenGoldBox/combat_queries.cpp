#include "combat_queries.h"

#include "opengold/original_game.h"
#include <algorithm>

namespace presentation
{
using opengold::rules::CombatantView;
using opengold::rules::EntityId;
using opengold::rules::Side;
using opengold::rules::Snapshot;

const CombatantView *combatant_of(const Snapshot &snapshot, EntityId id)
{
    const auto found = std::ranges::find(snapshot.combatants, id, &CombatantView::id);
    return found == snapshot.combatants.end() ? nullptr : &*found;
}

bool pool_of_radiance_downed_enemy(const Snapshot &state, const CombatantView &actor)
{
    return actor.side == Side::opposition && !actor.conscious && actor.hit_points <= 0 &&
           state.identity.module == opengold::original::identity().module &&
           opengold::original::game_of(state.identity) == opengold::GoldBoxGame::pool_of_radiance;
}

bool original_downed_member(const Snapshot &state, const CombatantView &actor)
{
    return actor.side == Side::party && !actor.conscious && actor.hit_points <= 0 &&
           state.identity.module == opengold::original::identity().module;
}

bool has_fallen(const Snapshot &before, const CombatantView &previous, const Snapshot &after,
                const CombatantView &actor)
{
    if (pool_of_radiance_downed_enemy(after, actor))
    {
        return !pool_of_radiance_downed_enemy(before, previous);
    }

    return (actor.dead && !previous.dead) ||
           (original_downed_member(after, actor) && !original_downed_member(before, previous));
}

bool fell_during(const Snapshot &before, const Snapshot &after)
{
    return std::ranges::any_of(after.combatants,
                               [&](const CombatantView &actor)
                               {
                                   const auto *previous = combatant_of(before, actor.id);
                                   return previous && has_fallen(before, *previous, after, actor);
                               });
}
} // namespace presentation
