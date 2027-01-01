#include "compass_keys.h"
#include "opengold/tour_snapshot.h"

#include <array>
#include <cstddef>

namespace presentation
{
using godot::Key;

std::optional<Compass> compass_direction(Key key)
{
    switch (key)
    {
    case Key::KEY_UP:
    case Key::KEY_KP_8:
        return Compass::north;
    case Key::KEY_PAGEUP:
    case Key::KEY_KP_9:
        return Compass::northeast;
    case Key::KEY_RIGHT:
    case Key::KEY_KP_6:
        return Compass::east;
    case Key::KEY_PAGEDOWN:
    case Key::KEY_KP_3:
        return Compass::southeast;
    case Key::KEY_DOWN:
    case Key::KEY_KP_2:
        return Compass::south;
    case Key::KEY_KP_1:
        return Compass::southwest;
    case Key::KEY_LEFT:
    case Key::KEY_KP_4:
        return Compass::west;
    case Key::KEY_KP_7:
        return Compass::northwest;
    default:
        return std::nullopt;
    }
}

std::optional<Compass> travel_direction(Key key)
{
    switch (key)
    {
    case Key::KEY_HOME:
        return Compass::northwest;
    case Key::KEY_END:
        return Compass::southwest;
    default:
        return compass_direction(key);
    }
}

std::optional<Compass> combat_direction(Key key, bool shift)
{
    if (shift)
    {
        switch (key)
        {
        case Key::KEY_UP:
            return Compass::northeast;
        case Key::KEY_RIGHT:
            return Compass::southeast;
        case Key::KEY_DOWN:
            return Compass::southwest;
        case Key::KEY_LEFT:
            return Compass::northwest;
        default:
            break;
        }
    }

    switch (key)
    {
    case Key::KEY_INSERT:
        return Compass::northwest;
    case Key::KEY_DELETE:
        return Compass::southwest;
    default:
        return compass_direction(key);
    }
}

opengold::rules::Cell compass_step(Compass direction)
{
    // In Compass's order.
    static constexpr std::array<opengold::rules::Cell, 8> steps{
        {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}}};
    return steps[static_cast<std::size_t>(direction)];
}

opengold::por::ExplorationCommand step_command(Compass direction)
{
    using opengold::por::ExplorationCommand;
    // In Compass's order.
    static constexpr std::array<ExplorationCommand, 8> steps{
        ExplorationCommand::north,     ExplorationCommand::northeast, ExplorationCommand::east,
        ExplorationCommand::southeast, ExplorationCommand::south,     ExplorationCommand::southwest,
        ExplorationCommand::west,      ExplorationCommand::northwest};
    return steps[static_cast<std::size_t>(direction)];
}
} // namespace presentation
