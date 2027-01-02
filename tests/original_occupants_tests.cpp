// Which creatures a movement search goes around, worked out without a fight
// (occupants_for).
#include "combat_session_impl.h"
#include "test_support.h"

#include <exception>
#include <iostream>
#include <string>
#include <vector>

namespace
{

using opengold::GoldBoxGame;
using opengold::original::detail::Condition;
using opengold::original::detail::Fighter;
using opengold::original::detail::occupants_for;
using opengold::original::detail::Side;
using opengold::rules::Occupant;
using opengold::test::check;

[[nodiscard]] Fighter fighter(unsigned id, Side side, Condition condition = Condition::okay)
{
    Fighter made;
    made.id = id;
    made.side = side;
    made.condition = condition;
    made.cell = {static_cast<int>(id), 1};
    return made;
}

[[nodiscard]] std::vector<Occupant> seen_by_the_first(const std::vector<Fighter> &fighters,
                                                      GoldBoxGame game, bool block = false)
{
    return occupants_for(fighters, fighters.front(), game, block);
}

void the_mover_and_those_out_of_the_fight_are_left_off()
{
    const std::vector<Fighter> fighters{
        fighter(1, Side::party),
        fighter(2, Side::opposition, Condition::dead),
        fighter(3, Side::opposition, Condition::fled),
        fighter(4, Side::opposition, Condition::surrendered),
        fighter(5, Side::party, Condition::gone),
        fighter(6, Side::party, Condition::stoned),
    };

    check(seen_by_the_first(fighters, GoldBoxGame::pool_of_radiance).empty(),
          "Nobody is in the way");
}

void the_mover_s_side_says_who_is_hostile()
{
    const std::vector<Fighter> fighters{
        fighter(1, Side::opposition),
        fighter(2, Side::opposition),
        fighter(3, Side::party),
        fighter(4, Side::party, Condition::unconscious),
    };

    const std::vector<Occupant> expected{{{2, 1}, false, false, false, {}},
                                         {{3, 1}, true, false, false, {}},
                                         {{4, 1}, true, true, true, {}}};

    check(seen_by_the_first(fighters, GoldBoxGame::pool_of_radiance) == expected,
          "A monster's own side is friendly and a downed character can be passed over");
}

void downed_monsters_depend_on_the_game_and_the_option()
{
    const std::vector<Fighter> fighters{fighter(1, Side::party),
                                        fighter(2, Side::opposition, Condition::dying)};
    const auto pool = GoldBoxGame::pool_of_radiance;
    const auto curse = GoldBoxGame::curse_of_the_azure_bonds;

    const std::vector<Occupant> passable{{{2, 1}, true, true, true, {}}};
    const std::vector<Occupant> standing{{{2, 1}, true, false, false, {}}};

    check(seen_by_the_first(fighters, pool).empty(), "Pool of Radiance clears its square");
    check(seen_by_the_first(fighters, curse) == passable,
          "A later game keeps it, as a creature that can be stopped on");

    for (const auto game : {pool, curse})
    {
        check(seen_by_the_first(fighters, game, true) == standing,
              "Blocking makes it a standing enemy in either game");
    }
}

void a_large_creature_keeps_its_size()
{
    std::vector<Fighter> fighters{fighter(1, Side::party), fighter(2, Side::opposition)};
    fighters.back().footprint = {2, 2};

    const std::vector<Occupant> expected{{{2, 1}, true, false, false, {2, 2}}};

    check(seen_by_the_first(fighters, GoldBoxGame::pool_of_radiance) == expected,
          "It is in the way of every square it fills");
}

} // namespace

int main()
{
    try
    {
        the_mover_and_those_out_of_the_fight_are_left_off();
        the_mover_s_side_says_who_is_hostile();
        downed_monsters_depend_on_the_game_and_the_option();
        a_large_creature_keeps_its_size();
        std::cout << "Movement occupant checks passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
