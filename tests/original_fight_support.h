#pragma once

// Drives a fight under the original rules by its combatants' names: the tests
// give every command, the monsters' too, and name who acts and at whom.
#include "opengold/rules.h"
#include "test_support.h"

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace opengold::test
{

// A copy, so that it outlives the snapshot it was read from.
[[nodiscard]] inline rules::CombatantView view_of(const rules::Snapshot &state,
                                                  std::string_view name)
{
    const auto found = std::ranges::find(state.combatants, name, &rules::CombatantView::name);
    check(found != state.combatants.end(), std::string(name) + " is in the fight");
    return *found;
}

[[nodiscard]] inline rules::CombatantView view_of(const rules::CombatSession &session,
                                                  std::string_view name)
{
    return view_of(session.snapshot(), name);
}

[[nodiscard]] inline std::string actor_name(const rules::CombatSession &session)
{
    const auto state = session.snapshot();
    const auto found = std::ranges::find(state.combatants, state.actor, &rules::CombatantView::id);
    return found != state.combatants.end() ? found->name : std::string{};
}

// The legal command of this verb, at this target or destination when given.
// A target given must be in the fight, so that a misspelt name cannot pass a
// check that nothing is offered at it.
[[nodiscard]] inline std::optional<rules::Command>
offered(const rules::CombatSession &session, std::string_view verb, std::string_view target = {},
        std::optional<rules::Cell> destination = {})
{
    const auto target_id =
        target.empty() ? rules::EntityId{} : view_of(session.snapshot(), target).id;

    for (const auto &command : session.legal_commands())
    {
        if (command.verb == verb && (target.empty() || command.target == target_id) &&
            (!destination || command.destination == *destination))
        {
            return command;
        }
    }

    return std::nullopt;
}

// That command, which must be legal.
[[nodiscard]] inline rules::Command order(const rules::CombatSession &session,
                                          std::string_view verb, std::string_view target = {},
                                          std::optional<rules::Cell> destination = {})
{
    const auto command = offered(session, verb, target, destination);
    check(command.has_value(), actor_name(session) + " is offered " + std::string(verb) +
                                   (target.empty() ? "" : " at " + std::string(target)));
    return *command;
}

// Each creature does what the policy gives it until the condition holds.
inline void play_until(rules::CombatSession &session,
                       const std::function<rules::Command(const std::string &actor)> &policy,
                       const std::function<bool()> &done, unsigned steps = 400)
{
    for (unsigned step = 0;
         step < steps && !done() && session.snapshot().outcome == rules::Outcome::ongoing; ++step)
    {
        check(session.submit(policy(actor_name(session))), "Every chosen command is legal");
    }
}

// The named creature's turn, the others ending theirs until it comes.
inline void until_turn_of(rules::CombatSession &session, std::string_view name)
{
    const auto end_the_turn = [&](const std::string &)
    {
        return order(session, "end");
    };

    const auto comes_up = [&]
    {
        return actor_name(session) == name;
    };

    play_until(session, end_the_turn, comes_up);
    check(actor_name(session) == name, std::string(name) + " gets a turn");
}

} // namespace opengold::test
