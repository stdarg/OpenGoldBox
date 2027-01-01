#ifndef OPENGOLDBOX_COMPASS_KEYS_H
#define OPENGOLDBOX_COMPASS_KEYS_H

#include "opengold/rules.h"
#include <godot_cpp/classes/global_constants.hpp>
#include <optional>

namespace opengold::por
{
enum class ExplorationCommand;
}

// Which way a key points on a map (docs/KEY-BINDINGS.md).
namespace presentation
{
enum class Compass
{
    north,
    northeast,
    east,
    southeast,
    south,
    southwest,
    west,
    northwest
};

// The keys every map reads alike: the arrows, the keypad, Page Up, and Page Down.
[[nodiscard]] std::optional<Compass> compass_direction(godot::Key key);

// The wilderness and the solar map, where Home and End take the western corners.
[[nodiscard]] std::optional<Compass> travel_direction(godot::Key key);

// Tactical combat, where Insert and Delete take the western corners and Shift
// turns an arrow an eighth of a circle clockwise.
[[nodiscard]] std::optional<Compass> combat_direction(godot::Key key, bool shift);

// One square that way, with north up the screen.
[[nodiscard]] opengold::rules::Cell compass_step(Compass direction);

// The step that way on the wilderness map and on the solar map.
[[nodiscard]] opengold::por::ExplorationCommand step_command(Compass direction);
} // namespace presentation

#endif
