#ifndef OPENGOLDBOX_COMMAND_VERBS_H
#define OPENGOLDBOX_COMMAND_VERBS_H

#include "opengold/rules.h"
#include <array>
#include <string_view>

// What a command's verb says about where the combat screen offers it.
namespace presentation
{
// The reactions React answers besides an opportunity attack.
inline constexpr std::array<std::string_view, 11> prompted_reactions{
    "shield",        "deflect",          "redirect",       "rebuke",
    "giant_boon",    "stones_endurance", "storms_thunder", "retaliate",
    "uncanny_dodge", "superior_defense", "counterspell"};

[[nodiscard]] bool is_prompted_reaction(const opengold::rules::Command &command);

// Whether the command is offered with the items. Gear verbs from older
// profiles can lack a persistent inventory ID, so the verb decides for them.
[[nodiscard]] bool is_inventory_action(const opengold::rules::Command &command);

// Whether the command finishes a spell already being cast.
[[nodiscard]] bool is_spell_follow_up(const opengold::rules::Command &command);

// The Buck Rogers commands aimed at a square of the field: a launch or
// throw, and a landing from a jetpack's flight.
[[nodiscard]] bool aims_square(std::string_view verb);
} // namespace presentation

#endif
