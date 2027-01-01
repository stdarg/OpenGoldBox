#include "combat_queries.h"
#include "opengold/original_game.h"
#include "opengold/srd5.h"
#include "test_support.h"
#include <exception>
#include <iostream>
#include <span>
#include <string_view>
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

// A 3 by 3 fight on a member's turn: the member in the middle of the left edge
// and `others` wherever they stand.
Snapshot turn_of_a_member(std::vector<CombatantView> others = {})
{
    auto member = standing(1, Side::party);
    member.cell = {0, 1};
    member.action = true;
    others.insert(others.begin(), member);

    auto snapshot = fight(radiance(), std::move(others));
    snapshot.actor = 1;
    snapshot.battlefield.width = 3;
    snapshot.battlefield.height = 3;
    snapshot.battlefield.terrain.assign(9, Terrain::open);

    return snapshot;
}

CombatantView at(CombatantView value, Cell cell)
{
    value.cell = cell;
    return value;
}

Command command(const char *verb, Cell destination, EntityId target = 0)
{
    Command value;
    value.actor = 1;
    value.target = target;
    value.verb = verb;
    value.destination = destination;

    return value;
}

constexpr Cell east{1, 0};
constexpr Cell west{-1, 0};
constexpr Cell beside{1, 1};
constexpr Cell off_the_edge{-1, 1};

void check_refused(const presentation::ArrowKeyStep &step, std::string_view start,
                   const char *message)
{
    check(!step.command && step.refusal && std::string_view(step.refusal).starts_with(start),
          message);
}

void check_does_nothing(const presentation::ArrowKeyStep &step, const char *message)
{
    check(!step.command && !step.refusal, message);
}

void arrow_keys_that_cannot_step()
{
    auto state = turn_of_a_member();
    const std::vector<Command> offered{command("move", beside)};

    check_refused(presentation::arrow_key_step(state, offered, 2, east, false),
                  "It is not the selected", "Only the creature whose turn it is moves");

    state.reaction_pending = true;
    check_refused(presentation::arrow_key_step(state, offered, 1, east, false),
                  "Resolve the opportunity", "A pending reaction comes first");

    state.reaction_pending = false;
    state.combatants.front().side = Side::opposition;
    check_does_nothing(presentation::arrow_key_step(state, offered, 1, east, false),
                       "An arrow key moves only a party member");

    state.combatants.front().side = Side::party;
    state.outcome = Outcome::victory;
    check_does_nothing(presentation::arrow_key_step(state, offered, 1, east, false),
                       "Nothing moves once the fight is over");
}

void arrow_keys_that_move_or_flee()
{
    const auto state = turn_of_a_member();
    const std::vector<Command> offered{command("move", beside), command("flee", off_the_edge)};

    check(presentation::arrow_key_step(state, offered, 1, east, false).command == &offered[0],
          "An arrow key takes the offered move");
    check(presentation::arrow_key_step(state, offered, 1, west, false).command == &offered[1],
          "A step off the battlefield flees");
    check_refused(presentation::arrow_key_step(state, {}, 1, west, false), "You cannot run off",
                  "Flight is refused when it is not offered");
    check_refused(presentation::arrow_key_step(state, {}, 1, east, false),
                  "That square is out of movement range", "An unoffered open square is too far");

    auto walled = state;
    walled.battlefield.terrain[4] = Terrain::obstacle;
    check_refused(presentation::arrow_key_step(walled, {}, 1, east, false),
                  "That square is blocked by terrain", "Terrain is named when it blocks");
}

void arrow_keys_into_creatures()
{
    const auto enemy = at(standing(2, Side::opposition), beside);
    const auto ally = at(standing(3, Side::party), beside);
    const std::vector<Command> offered{command("melee", beside, 2)};

    const std::vector<CombatantView> foes{enemy};
    auto state = turn_of_a_member(foes);
    check(presentation::arrow_key_step(state, offered, 1, east, false).command == &offered[0],
          "A step into an enemy attacks it");
    check_refused(presentation::arrow_key_step(state, {}, 1, east, false),
                  "That enemy cannot be attacked", "An enemy out of the weapon's way is refused");

    state.combatants.front().action = false;
    check_refused(presentation::arrow_key_step(state, {}, 1, east, false),
                  "This character has already used", "A spent action is named");

    const std::vector<CombatantView> friends{ally};
    const auto crowded = turn_of_a_member(friends);
    check_refused(presentation::arrow_key_step(crowded, {}, 1, east, false),
                  "That square is occupied", "No step ends on an ally");

    const std::vector<CombatantView> corpse{slain(enemy)};
    const auto remains = turn_of_a_member(corpse);
    check_refused(presentation::arrow_key_step(remains, {}, 1, east, false),
                  "That square is out of movement range", "A slain enemy fills no square");

    const std::vector<CombatantView> fallen{downed(enemy)};
    const auto body = turn_of_a_member(fallen);
    check_refused(presentation::arrow_key_step(body, {}, 1, east, false),
                  "That square is out of movement range", "A downed monster is stepped over");
    check(presentation::arrow_key_step(body, offered, 1, east, true).command == &offered[0],
          "A downed monster that blocks is attacked");
}

void offered_squares_of_a_command()
{
    const std::vector<Command> offered{command("launch", {2, 0}), command("move", {1, 1}),
                                       command("launch", {2, 2}), command("land", {0, 0})};
    const std::vector<Cell> launches{{2, 0}, {2, 2}};
    check(presentation::offered_squares(offered, "launch") == launches,
          "A launch's squares are those it is offered at");
    check(presentation::offered_squares(offered, "move").empty(),
          "A move is not aimed with the keyboard's square");
    check(presentation::square_command(offered, "launch", {2, 2}) == &offered[2],
          "The command aimed at the square is found");
    check(!presentation::square_command(offered, "launch", {0, 0}),
          "Another command's square is not this one's");
    check(!presentation::square_command(offered, "move", {1, 1}),
          "No square command for a command not aimed at a square");
}

void starting_the_square()
{
    // The member stands at (0, 1). The first square holds nobody, so a start on
    // it cannot pass for a choice.
    const std::vector<CombatantView> enemies{at(standing(2, Side::opposition), {2, 2}),
                                             at(standing(3, Side::opposition), {2, 1}),
                                             at(standing(4, Side::opposition), {1, 1})};
    auto state = turn_of_a_member(enemies);
    const std::vector<Cell> cells{{2, 0}, {2, 2}, {2, 1}, {0, 2}};

    const auto starts_at = [&](std::string_view mode, Cell expected)
    {
        return presentation::first_square_cell(state, cells, mode) == expected;
    };

    check(starts_at("launch", {2, 2}), "A launch starts on an enemy it can reach");
    // The later of the two enemies in the snapshot is now the nearer.
    state.combatants[2].cell = {1, 2};
    const std::vector<Cell> two_enemies{{2, 2}, {1, 2}};
    check(presentation::first_square_cell(state, two_enemies, "launch") == Cell{1, 2},
          "The nearer enemy is chosen");
    check(starts_at("land", {0, 2}), "A landing starts on the nearest square");
    state.combatants[2].cell = {2, 1};
    state.combatants[1].dead = true;
    state.combatants[2].fled = true;
    check(starts_at("launch", {0, 2}), "The dead and the fled are not aimed at");
    check(!presentation::first_square_cell(state, {}, "launch"), "No squares, no start");
    state.actor = 9;
    check(starts_at("launch", {2, 0}), "With nobody to act, the first square serves");
}

void stepping_the_square()
{
    const auto state = turn_of_a_member();
    const std::vector<Cell> cells{{0, 0}, {2, 0}, {2, 2}};

    const auto step = [&](Cell from, Cell direction)
    {
        return presentation::next_square_cell(cells, state.battlefield, from, direction);
    };

    check(step({0, 0}, {1, 0}) == Cell{2, 0}, "An arrow passes over squares not offered");
    check(step({2, 0}, {0, 1}) == Cell{2, 2}, "An arrow steps down to the next offered square");
    check(step({2, 0}, {1, 0}) == Cell{2, 0}, "The square stays at the edge");
    check(step({0, 0}, {0, 1}) == Cell{0, 0}, "The square stays with nothing that way");
}

using Click = presentation::SquareClick::Kind;

presentation::ClickContext choosing(std::string_view mode)
{
    return {.selected = 1,
            .mode = mode,
            .targeting = true,
            .may_walk = true,
            .uses_chosen_item = [](const Command &chosen)
            {
                return chosen.item == 0;
            }};
}

void clicks_that_select()
{
    const std::vector<CombatantView> allies{at(standing(3, Side::party), {1, 1})};
    auto state = turn_of_a_member(allies);
    const std::vector<Command> offered{command("move", {2, 2}), command("bless", {0, 0}, 3)};

    const auto click = [&](std::string_view mode)
    {
        return presentation::square_click(state, offered, choosing(mode), {1, 1});
    };

    check(click("move").kind == Click::select && click("move").member == 3,
          "A click on an ally selects it");
    check(click("bless").kind == Click::give && click("bless").command == &offered[1],
          "A command that can target the ally is given instead");
    check(click("bandage").kind == Click::refuse, "A mode that always targets selects nobody");
    check(click("launch").kind == Click::refuse, "Aiming at a square selects nobody");
    state.free_movement = FreeMovement{};
    check(click("move").kind == Click::refuse, "Nobody is selected during a free movement");
}

void clicks_that_walk_or_attack()
{
    const std::vector<CombatantView> enemies{at(standing(2, Side::opposition), {1, 1})};
    auto state = turn_of_a_member(enemies);
    auto swing = command("melee", {1, 1}, 2);
    swing.equipped_attack = true;
    const std::vector<Command> offered{command("move", {2, 2}), swing};

    const auto click =
        [&](const presentation::ClickContext &context, Cell cell, std::span<const Command> commands)
    {
        return presentation::square_click(state, commands, context, cell);
    };

    auto moving = choosing("move");
    check(click(moving, {2, 2}, offered).kind == Click::show_route, "A square shows its route");
    check(click(moving, {1, 1}, offered).command == &offered[1], "A click on an enemy attacks");
    check(std::string_view(click(moving, {1, 1}, {}).refusal).starts_with("Enemy out of range"),
          "An enemy out of the weapon's way is refused");
    state.combatants.front().action = false;
    check(std::string_view(click(moving, {1, 1}, {}).refusal).starts_with("This character has"),
          "A spent action is named");
    check(click(moving, {0, 2}, offered).kind == Click::refuse, "An unoffered square is refused");

    moving.may_walk = false;
    check(click(moving, {2, 2}, offered).kind == Click::taken,
          "No route is shown while the party may not walk");

    moving.selected = 9;
    check(click(moving, {2, 2}, offered).kind == Click::nothing,
          "Only the selected member's own turn takes a command");
}

void clicks_that_aim()
{
    const std::vector<CombatantView> enemies{at(standing(2, Side::opposition), {1, 1})};
    const auto state = turn_of_a_member(enemies);
    auto other_item = command("launch", {2, 2});
    other_item.item = 7;
    const std::vector<Command> offered{other_item, command("launch", {2, 2}),
                                       command("ranged", {0, 0}, 2)};

    const auto click = [&](std::string_view mode, Cell cell)
    {
        return presentation::square_click(state, offered, choosing(mode), cell);
    };

    check(click("launch", {2, 2}).command == &offered[1], "The chosen item's command is given");
    check(click("ranged", {1, 1}).command == &offered[2], "A click on the target gives it");
    check(click("ranged", {2, 2}).kind == Click::refuse, "Another square is refused");
}

void finding_an_offered_verb()
{
    const std::vector<Command> offered{command("move", {1, 1}), command("melee", {0, 0}, 2),
                                       command("move", {2, 2})};

    check(presentation::offered_command(offered, "move") == &offered[0],
          "The first command of the verb is the one");
    check(presentation::offered_command(offered, "melee") == &offered[1], "A later verb is found");
    check(!presentation::offered_command(offered, "land"), "A verb not offered has no command");
    check(!presentation::offered_command({}, "move"), "Nothing offered, nothing found");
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
        arrow_keys_that_cannot_step();
        arrow_keys_that_move_or_flee();
        arrow_keys_into_creatures();
        offered_squares_of_a_command();
        starting_the_square();
        stepping_the_square();
        clicks_that_select();
        clicks_that_walk_or_attack();
        clicks_that_aim();
        finding_an_offered_verb();
        std::cout << "Combat query checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
