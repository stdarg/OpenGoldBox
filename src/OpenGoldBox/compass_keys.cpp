#include "compass_keys.h"
#include "opengold/tour_snapshot.h"

#include <stdexcept>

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

// The two switches below have no default, so that the compiler names a
// direction one of them leaves out.
opengold::rules::Cell compass_step(Compass direction)
{
    switch (direction)
    {
    case Compass::north:
        return {0, -1};
    case Compass::northeast:
        return {1, -1};
    case Compass::east:
        return {1, 0};
    case Compass::southeast:
        return {1, 1};
    case Compass::south:
        return {0, 1};
    case Compass::southwest:
        return {-1, 1};
    case Compass::west:
        return {-1, 0};
    case Compass::northwest:
        return {-1, -1};
    }

    throw std::logic_error("A compass has eight directions");
}

opengold::por::ExplorationCommand step_command(Compass direction)
{
    using opengold::por::ExplorationCommand;

    switch (direction)
    {
    case Compass::north:
        return ExplorationCommand::north;
    case Compass::northeast:
        return ExplorationCommand::northeast;
    case Compass::east:
        return ExplorationCommand::east;
    case Compass::southeast:
        return ExplorationCommand::southeast;
    case Compass::south:
        return ExplorationCommand::south;
    case Compass::southwest:
        return ExplorationCommand::southwest;
    case Compass::west:
        return ExplorationCommand::west;
    case Compass::northwest:
        return ExplorationCommand::northwest;
    }

    throw std::logic_error("A compass has eight directions");
}
} // namespace presentation
