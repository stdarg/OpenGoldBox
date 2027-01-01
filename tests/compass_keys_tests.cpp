#include "compass_keys.h"
#include "opengold/tour_snapshot.h"
#include "test_support.h"
#include <array>
#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <utility>

namespace
{
using godot::Key;
using opengold::por::ExplorationCommand;
using opengold::rules::Cell;
using opengold::test::check;
using presentation::combat_direction;
using presentation::Compass;
using presentation::compass_direction;
using presentation::travel_direction;

std::string key_name(Key key)
{
    return "Key " + std::to_string(static_cast<long long>(key));
}

void shared_keys()
{
    const std::array<std::pair<Key, Compass>, 14> keys{{{Key::KEY_UP, Compass::north},
                                                        {Key::KEY_KP_8, Compass::north},
                                                        {Key::KEY_PAGEUP, Compass::northeast},
                                                        {Key::KEY_KP_9, Compass::northeast},
                                                        {Key::KEY_RIGHT, Compass::east},
                                                        {Key::KEY_KP_6, Compass::east},
                                                        {Key::KEY_PAGEDOWN, Compass::southeast},
                                                        {Key::KEY_KP_3, Compass::southeast},
                                                        {Key::KEY_DOWN, Compass::south},
                                                        {Key::KEY_KP_2, Compass::south},
                                                        {Key::KEY_KP_1, Compass::southwest},
                                                        {Key::KEY_LEFT, Compass::west},
                                                        {Key::KEY_KP_4, Compass::west},
                                                        {Key::KEY_KP_7, Compass::northwest}}};

    for (const auto &[key, expected] : keys)
    {
        check(compass_direction(key) == expected, key_name(key) + " points its way");
        check(travel_direction(key) == expected, key_name(key) + " does so when travelling");
        check(combat_direction(key, false) == expected, key_name(key) + " does so in combat");
    }

    for (const auto key : {Key::KEY_KP_5, Key::KEY_ENTER, Key::KEY_A, Key::KEY_NONE})
    {
        check(!compass_direction(key) && !travel_direction(key) && !combat_direction(key, true),
              key_name(key) + " points nowhere");
    }
}

void western_corners()
{
    check(travel_direction(Key::KEY_HOME) == Compass::northwest, "Home travels northwest");
    check(travel_direction(Key::KEY_END) == Compass::southwest, "End travels southwest");
    check(!combat_direction(Key::KEY_HOME, false) && !combat_direction(Key::KEY_END, false),
          "Home and End do not move in combat");
    check(combat_direction(Key::KEY_INSERT, false) == Compass::northwest,
          "Insert moves northwest in combat");
    check(combat_direction(Key::KEY_DELETE, false) == Compass::southwest,
          "Delete moves southwest in combat");
    check(!travel_direction(Key::KEY_INSERT) && !travel_direction(Key::KEY_DELETE),
          "Insert and Delete do not travel");
}

void shifted_keys()
{
    check(combat_direction(Key::KEY_UP, true) == Compass::northeast, "Shift+Up is northeast");
    check(combat_direction(Key::KEY_RIGHT, true) == Compass::southeast, "Shift+Right is southeast");
    check(combat_direction(Key::KEY_DOWN, true) == Compass::southwest, "Shift+Down is southwest");
    check(combat_direction(Key::KEY_LEFT, true) == Compass::northwest, "Shift+Left is northwest");
    check(combat_direction(Key::KEY_KP_8, true) == Compass::north, "Shift leaves the keypad alone");
    check(combat_direction(Key::KEY_INSERT, true) == Compass::northwest,
          "Shift leaves Insert alone");
}

void steps()
{
    const std::array<std::pair<Compass, Cell>, 8> expected{{{Compass::north, {0, -1}},
                                                            {Compass::northeast, {1, -1}},
                                                            {Compass::east, {1, 0}},
                                                            {Compass::southeast, {1, 1}},
                                                            {Compass::south, {0, 1}},
                                                            {Compass::southwest, {-1, 1}},
                                                            {Compass::west, {-1, 0}},
                                                            {Compass::northwest, {-1, -1}}}};

    for (const auto &[direction, step] : expected)
    {
        check(presentation::compass_step(direction) == step,
              "Direction " + std::to_string(static_cast<int>(direction)) + " steps one square");
    }
}

void step_commands()
{
    const std::array<std::pair<Compass, ExplorationCommand>, 8> expected{
        {{Compass::north, ExplorationCommand::north},
         {Compass::northeast, ExplorationCommand::northeast},
         {Compass::east, ExplorationCommand::east},
         {Compass::southeast, ExplorationCommand::southeast},
         {Compass::south, ExplorationCommand::south},
         {Compass::southwest, ExplorationCommand::southwest},
         {Compass::west, ExplorationCommand::west},
         {Compass::northwest, ExplorationCommand::northwest}}};

    for (const auto &[direction, command] : expected)
    {
        check(presentation::step_command(direction) == command,
              "Direction " + std::to_string(static_cast<int>(direction)) + " has its own step");
    }
}
} // namespace

int main()
{
    try
    {
        shared_keys();
        western_corners();
        shifted_keys();
        steps();
        step_commands();
        std::cout << "Compass key checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
