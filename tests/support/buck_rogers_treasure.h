#ifndef OPENGOLD_TESTS_BUCK_ROGERS_TREASURE_H
#define OPENGOLD_TESTS_BUCK_ROGERS_TREASURE_H

#include "opengold/rolf_tour.h"
#include "../test_support.h"
#include <algorithm>

namespace opengold::test
{
// A campaign route that chose Exit can abandon its remaining booty or credits.
inline bool confirm_buck_treasure_exit(por::RolfTourSession &session)
{
    const auto &screen = session.snapshot();
    if (screen.phase != por::TourPhase::awaiting_continue ||
        (screen.dialogue != "There is still booty left. Go back and claim it?" &&
         screen.dialogue != "You left money in the shop. Go back and get it?"))
    {
        return false;
    }
    const auto no = std::ranges::find(screen.choices, "No");
    check(no != screen.choices.end() &&
              session.choose(screen.continue_ticket,
                             static_cast<std::size_t>(no - screen.choices.begin())),
          "Leave what the party chose to abandon");
    return true;
}
} // namespace opengold::test
#endif
