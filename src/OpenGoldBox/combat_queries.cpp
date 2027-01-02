#include "combat_queries.h"

#include "command_verbs.h"
#include "message_id.h"
#include "opengold/original_game.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>

namespace presentation
{
using opengold::rules::Cell;
using opengold::rules::CombatantView;
using opengold::rules::Command;
using opengold::rules::EntityId;
using opengold::rules::Side;
using opengold::rules::Snapshot;

namespace
{
// The step off the battlefield, which flees the fight, as in the original.
ArrowKeyStep flight_step(std::span<const Command> offered, Cell destination)
{
    const auto flee = std::ranges::find_if(offered,
                                           [&](const Command &command)
                                           {
                                               return command.verb == "flee" &&
                                                      command.destination == destination;
                                           });

    if (flee != offered.end())
    {
        return {.command = &*flee};
    }

    return {
        .refusal = N_(
            "You cannot run off the battlefield now: an enemy is faster, you have no movement left, or you must stay.")};
}

// The step into an enemy's square, which attacks it.
ArrowKeyStep attack_step(std::span<const Command> offered, const CombatantView &mover,
                         EntityId enemy)
{
    const auto attack = std::ranges::find_if(offered,
                                             [&](const Command &command)
                                             {
                                                 return command.verb == "melee" &&
                                                        command.actor == mover.id &&
                                                        command.target == enemy;
                                             });

    if (attack != offered.end())
    {
        return {.command = &*attack};
    }

    return {.refusal = mover.action ? N_("That enemy cannot be attacked from this square.")
                                    : N_("This character has already used their action.")};
}

// Whether the screen shows a creature in the square.
bool shows_creature_at(const Snapshot &state, Cell cell, bool block_downed_monsters)
{
    return std::ranges::any_of(
        state.combatants,
        [&](const CombatantView &actor)
        {
            return !actor.dead && !hides_downed_monster(state, actor, block_downed_monsters) &&
                   opengold::rules::covers(actor.cell, actor.footprint, cell);
        });
}

// Whether the creature `command` targets fills the square.
bool targets_square(const Snapshot &state, const Command &command, Cell cell)
{
    const auto *target = combatant_of(state, command.target);
    return target && opengold::rules::covers(target->cell, target->footprint, cell);
}

// Whether a click on an ally may select that member in `mode`.
bool may_select_by_click(const Snapshot &state, std::string_view mode)
{
    // These modes always target.
    static constexpr std::array<std::string_view, 12> targeting_modes{
        "stabilize",         "aim",
        "bandage",           "lay_on_hands",
        "lay_on_hands_cure", "lay_on_hands_restore",
        "chill_touch",       "poison_spray",
        "sacred_flame",      "shocking_grasp",
        "eldritch_blast",    "ray_of_frost"};

    return !state.free_movement && !state.effect_targeting && !aims_square(mode) &&
           std::ranges::find(targeting_modes, mode) == targeting_modes.end();
}

// A click that walks into an enemy attacks it with the weapon in hand.
SquareClick click_on_enemy(std::span<const Command> offered, const CombatantView &current,
                           EntityId enemy)
{
    const auto attack = std::ranges::find_if(offered,
                                             [&](const Command &command)
                                             {
                                                 return command.equipped_attack &&
                                                        command.actor == current.id &&
                                                        command.target == enemy;
                                             });

    if (attack != offered.end())
    {
        return {.kind = SquareClick::Kind::give, .command = &*attack};
    }

    return {.kind = SquareClick::Kind::refuse,
            .refusal = current.action ? N_("Enemy out of range or blocked for the equipped weapon.")
                                      : N_("This character has already used their action.")};
}

// A click that aims the chosen command at a square or at a creature.
SquareClick click_with_command(const Snapshot &state, std::span<const Command> offered,
                               const ClickContext &context, Cell cell)
{
    for (const auto &command : offered)
    {
        if (command.verb != context.mode || !context.uses_chosen_item(command))
        {
            continue;
        }

        const bool aimed_at_square = command.verb == "move" || command.verb == "effect_push" ||
                                     aims_square(command.verb) ||
                                     (command.verb == "aim" && !command.target);

        if (aimed_at_square && command.destination == cell)
        {
            if (command.verb != "move")
            {
                return {.kind = SquareClick::Kind::give, .command = &command};
            }

            return {.kind = context.may_walk ? SquareClick::Kind::show_route
                                             : SquareClick::Kind::taken};
        }

        if (command.target && command.verb != "effect_push" && targets_square(state, command, cell))
        {
            return {.kind = SquareClick::Kind::give, .command = &command};
        }
    }

    return {.kind = SquareClick::Kind::refuse,
            .refusal =
                N_("That square is not a legal destination or target for the selected action.")};
}
} // namespace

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

bool hides_downed_monster(const Snapshot &state, const CombatantView &actor,
                          bool block_downed_monsters)
{
    return !block_downed_monsters && pool_of_radiance_downed_enemy(state, actor);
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

ArrowKeyStep arrow_key_step(const Snapshot &state, std::span<const Command> offered,
                            EntityId selected, Cell direction, bool block_downed_monsters)
{
    if (state.outcome != opengold::rules::Outcome::ongoing)
    {
        return {};
    }

    if (state.reaction_pending)
    {
        return {.refusal =
                    N_("Resolve the opportunity attack or decline the reaction before moving.")};
    }

    if (state.actor != selected)
    {
        return {.refusal = N_("It is not the selected character's turn.")};
    }

    const auto *mover = combatant_of(state, selected);

    if (!mover || mover->side != Side::party)
    {
        return {};
    }

    const Cell destination{mover->cell.x + direction.x, mover->cell.y + direction.y};

    if (!state.battlefield.contains(destination))
    {
        return flight_step(offered, destination);
    }

    const auto enemy = std::ranges::find_if(
        state.combatants,
        [&](const CombatantView &actor)
        {
            // A downed body does not stop a step into its square in any game,
            // whether or not the screen still shows it.
            const bool passable_body =
                !block_downed_monsters && !actor.conscious && actor.hit_points <= 0;
            return actor.side != mover->side && !actor.dead && !passable_body &&
                   opengold::rules::covers(actor.cell, actor.footprint, destination);
        });

    if (enemy != state.combatants.end())
    {
        return attack_step(offered, *mover, enemy->id);
    }

    const auto move = std::ranges::find_if(offered,
                                           [&](const Command &command)
                                           {
                                               return command.verb == "move" &&
                                                      command.actor == selected &&
                                                      command.destination == destination;
                                           });

    if (move != offered.end())
    {
        return {.command = &*move};
    }

    if (shows_creature_at(state, destination, block_downed_monsters))
    {
        return {.refusal = N_("That square is occupied.")};
    }

    if (opengold::rules::blocks_movement(state.battlefield.at(destination)))
    {
        return {.refusal = N_("That square is blocked by terrain.")};
    }

    return {.refusal =
                N_("That square is out of movement range. End the turn or use Dash if available.")};
}

std::vector<Cell> offered_squares(std::span<const Command> offered, std::string_view mode)
{
    std::vector<Cell> cells;

    if (!aims_square(mode))
    {
        return cells;
    }

    for (const auto &command : offered)
    {
        if (command.verb == mode)
        {
            cells.push_back(command.destination);
        }
    }

    return cells;
}

const Command *square_command(std::span<const Command> offered, std::string_view mode, Cell cell)
{
    if (!aims_square(mode))
    {
        return nullptr;
    }

    const auto found =
        std::ranges::find_if(offered,
                             [&](const Command &command)
                             {
                                 return command.verb == mode && command.destination == cell;
                             });

    return found == offered.end() ? nullptr : &*found;
}

std::optional<Cell> first_square_cell(const Snapshot &state, std::span<const Cell> cells,
                                      std::string_view mode)
{
    if (cells.empty())
    {
        return std::nullopt;
    }

    const auto *actor = combatant_of(state, state.actor);

    if (!actor)
    {
        return cells.front();
    }

    const auto distance_from_actor = [&](Cell cell)
    {
        return std::max(std::abs(cell.x - actor->cell.x), std::abs(cell.y - actor->cell.y));
    };

    std::optional<Cell> nearest;
    int nearest_distance = std::numeric_limits<int>::max();

    for (const auto &enemy : state.combatants)
    {
        if (mode != "launch" || enemy.side == actor->side || enemy.dead || enemy.fled ||
            std::ranges::find(cells, enemy.cell) == cells.end())
        {
            continue;
        }

        if (const int distance = distance_from_actor(enemy.cell); distance < nearest_distance)
        {
            nearest = enemy.cell;
            nearest_distance = distance;
        }
    }

    return nearest ? *nearest : *std::ranges::min_element(cells, {}, distance_from_actor);
}

Cell next_square_cell(std::span<const Cell> cells, const opengold::rules::Battlefield &board,
                      Cell from, Cell direction)
{
    for (Cell at{from.x + direction.x, from.y + direction.y}; board.contains(at);
         at = {at.x + direction.x, at.y + direction.y})
    {
        if (std::ranges::find(cells, at) != cells.end())
        {
            return at;
        }
    }

    return from;
}

const Command *offered_command(std::span<const Command> offered, std::string_view verb)
{
    const auto found = std::ranges::find(offered, verb, &Command::verb);

    return found == offered.end() ? nullptr : &*found;
}

SquareClick square_click(const Snapshot &state, std::span<const Command> offered,
                         const ClickContext &context, Cell cell)
{
    // A click on an ally that the chosen command cannot target selects it.
    const bool command_targets_clicked =
        std::ranges::any_of(offered,
                            [&](const Command &command)
                            {
                                return command.verb == context.mode && command.target &&
                                       targets_square(state, command, cell);
                            });

    if (!command_targets_clicked && may_select_by_click(state, context.mode))
    {
        for (const auto &actor : state.combatants)
        {
            if (actor.side == Side::party && !actor.dead && !actor.fled &&
                opengold::rules::covers(actor.cell, actor.footprint, cell))
            {
                return {.kind = SquareClick::Kind::select, .member = actor.id};
            }
        }
    }

    const auto *current = combatant_of(state, state.actor);

    if (!current || current->side != Side::party || context.selected != state.actor)
    {
        return {};
    }

    // A fallen foe can share a legal movement square. Allow walking over it.
    if (context.mode == "move" && context.targeting)
    {
        const auto enemy = std::ranges::find_if(
            state.combatants,
            [&](const CombatantView &actor)
            {
                return actor.side != current->side && actor.hit_points > 0 && !actor.dead &&
                       !actor.fled && !actor.surrendered && !actor.banished &&
                       opengold::rules::covers(actor.cell, actor.footprint, cell);
            });

        if (enemy != state.combatants.end())
        {
            return click_on_enemy(offered, *current, enemy->id);
        }
    }

    return click_with_command(state, offered, context, cell);
}
} // namespace presentation
