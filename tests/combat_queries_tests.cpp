#include "../src/OpenGoldBox/combat_queries.h"
#include "opengold/original_game.h"
#include "opengold/srd5.h"
#include "test_support.h"
#include <exception>
#include <iostream>
#include <utility>
#include <vector>

using namespace opengold::rules;

namespace
{
using opengold::GoldBoxGame;
using opengold::test::check;

CombatantView standing(EntityId id, Side side)
{
    CombatantView value;
    value.id = id;
    value.side = side;
    value.hit_points = 8;
    value.conscious = true;
    return value;
}

CombatantView downed(CombatantView value)
{
    value.hit_points = 0;
    value.conscious = false;
    return value;
}

CombatantView slain(CombatantView value)
{
    value = downed(value);
    value.dead = true;
    return value;
}

Snapshot fight(const Identity &identity, std::vector<CombatantView> combatants = {})
{
    Snapshot snapshot;
    snapshot.identity = identity;
    snapshot.combatants = std::move(combatants);
    return snapshot;
}

// Functions rather than namespace-scope objects, so that the rules libraries
// are asked only once main() is running and can report a failure.
Identity radiance()
{
    return opengold::original::identity(GoldBoxGame::pool_of_radiance);
}

Identity curse()
{
    return opengold::original::identity(GoldBoxGame::curse_of_the_azure_bonds);
}

Identity srd()
{
    return opengold::srd5::character_rules()->identity();
}

bool fell(const Identity &identity, const CombatantView &before, const CombatantView &after)
{
    return presentation::has_fallen(fight(identity), before, fight(identity), after);
}

void finding_creatures()
{
    const std::vector<CombatantView> creatures{standing(3, Side::party),
                                               standing(7, Side::opposition)};
    const auto snapshot = fight(srd(), creatures);
    check(presentation::combatant_of(snapshot, 7) == &snapshot.combatants[1],
          "A creature is found by its id");
    check(!presentation::combatant_of(snapshot, 4), "An unknown id finds no creature");
}

void downed_enemies()
{
    const auto enemy = standing(1, Side::opposition);
    const auto member = standing(2, Side::party);
    const auto is_downed_enemy = [](const Identity &identity, const CombatantView &actor)
    {
        return presentation::pool_of_radiance_downed_enemy(fight(identity), actor);
    };

    check(is_downed_enemy(radiance(), downed(enemy)), "Pool of Radiance downs an enemy");
    check(!is_downed_enemy(radiance(), enemy), "A standing enemy is not down");
    check(!is_downed_enemy(radiance(), downed(member)), "A party member is not a downed enemy");
    check(!is_downed_enemy(curse(), downed(enemy)), "Only Pool of Radiance shows downed enemies");
    check(!is_downed_enemy(srd(), downed(enemy)), "The SRD rules have no downed enemies");
}

void downed_members()
{
    const auto member = standing(2, Side::party);
    const auto is_downed_member = [](const Identity &identity, const CombatantView &actor)
    {
        return presentation::original_downed_member(fight(identity), actor);
    };

    check(is_downed_member(radiance(), downed(member)), "A Pool of Radiance member goes down");
    check(is_downed_member(curse(), downed(member)), "So does a member in a later game");
    check(is_downed_member(curse(), slain(member)), "A slain member counts as down");
    check(!is_downed_member(radiance(), member), "A standing member is not down");
    check(!is_downed_member(radiance(), downed(standing(1, Side::opposition))),
          "An enemy is not a downed member");
    check(!is_downed_member(srd(), downed(member)), "The SRD rules have no downed members");
}

void falling()
{
    const auto enemy = standing(1, Side::opposition);
    const auto member = standing(2, Side::party);

    check(fell(radiance(), enemy, downed(enemy)), "A Pool of Radiance enemy falls when downed");
    check(!fell(radiance(), downed(enemy), downed(enemy)), "It does not fall twice");
    check(!fell(radiance(), downed(enemy), slain(enemy)), "Dying on the ground is not a new fall");

    check(!fell(curse(), enemy, downed(enemy)), "A later game's enemy falls only by dying");
    check(fell(curse(), downed(enemy), slain(enemy)), "A later game's enemy falls as it dies");

    check(fell(radiance(), member, downed(member)), "An original party member falls when downed");
    check(!fell(radiance(), downed(member), downed(member)), "A member does not fall twice");
    check(fell(radiance(), downed(member), slain(member)), "A downed member who dies falls again");

    check(!fell(srd(), member, downed(member)), "An SRD member who is only unconscious stays up");
    check(fell(srd(), member, slain(member)), "Death is a fall under the SRD rules");
    check(!fell(srd(), slain(member), slain(member)), "The dead do not fall again");
}

void falling_between_snapshots()
{
    const auto enemy = standing(1, Side::opposition);
    const auto member = standing(2, Side::party);
    const std::vector<CombatantView> at_first{member, enemy};
    const std::vector<CombatantView> enemy_slain{member, slain(enemy)};
    const std::vector<CombatantView> stranger_slain{slain(standing(9, Side::opposition))};
    const auto before = fight(srd(), at_first);

    check(presentation::fell_during(before, fight(srd(), enemy_slain)),
          "One death among the creatures is a fall");
    check(!presentation::fell_during(before, before), "Nothing falls in an unchanged fight");
    check(!presentation::fell_during(before, fight(srd(), stranger_slain)),
          "A creature absent from the earlier snapshot did not fall");
}
} // namespace

int main()
{
    try
    {
        finding_creatures();
        downed_enemies();
        downed_members();
        falling();
        falling_between_snapshots();
        std::cout << "Combat query checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
