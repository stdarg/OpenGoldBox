#include "combat_grid.h"
#include "test_support.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>
#include <vector>

using namespace opengold::rules;
using namespace opengold::srd5::detail;

namespace
{
using opengold::test::check;
using opengold::test::rejects;

// Makes a separately validated board, so each call gets its own board identity.
[[nodiscard]] opengold::rules::SharedBattlefield on_board(const opengold::rules::Battlefield &board)
{
    return opengold::rules::SharedBattlefield{board};
}

// Independent, deliberately slow graph oracle: inspect every pair of cells,
// then relax all edges repeatedly (Bellman-Ford), without a priority queue.
int reference_step(const Battlefield &board, const std::vector<int> &occupants, Cell from, Cell to)
{
    if (board.at(from) == Terrain::obstacle || board.at(to) == Terrain::obstacle || from == to)
    {
        return -1;
    }
    if (std::abs(from.x - to.x) > 1 || std::abs(from.y - to.y) > 1)
    {
        return -1;
    }
    if (from.x != to.x && from.y != to.y &&
        (board.at({from.x, to.y}) == Terrain::obstacle ||
         board.at({to.x, from.y}) == Terrain::obstacle))
    {
        return -1;
    }
    const int occupant = occupants[to.y * board.width + to.x];
    if (occupant == 2)
    {
        return -1;
    }
    return board.at(to) == Terrain::difficult || occupant == 3 ? 10 : 5;
}

std::vector<int> reference_costs(const Battlefield &board, const std::vector<int> &occupants,
                                 Cell origin)
{
    const int count = board.width * board.height;
    std::vector<int> costs(count, 100000);
    costs[origin.y * board.width + origin.x] = 0;
    for (int pass = 1; pass < count; ++pass)
    {
        for (int from = 0; from < count; ++from)
        {
            for (int to = 0; to < count; ++to)
            {
                const int edge =
                    reference_step(board, occupants, {from % board.width, from / board.width},
                                   {to % board.width, to / board.width});
                if (edge >= 0)
                {
                    costs[to] = std::min(costs[to], costs[from] + edge);
                }
            }
        }
    }
    return costs;
}

void compare_routes(const Battlefield &board, const std::vector<int> &occupants, Cell origin)
{
    std::vector<Occupant> actors;
    for (int i = 0; i < static_cast<int>(occupants.size()); ++i)
    {
        if (occupants[i])
        {
            actors.push_back(
                {{i % board.width, i / board.width}, occupants[i] >= 2, occupants[i] == 3});
        }
    }
    const MovementGrid grid(on_board(board), origin, actors);
    const auto expected = reference_costs(board, occupants, origin);
    for (const int budget : {0, 5, 9, 10, 15, 20, 30, std::numeric_limits<int>::max()})
    {
        const auto reachable = grid.reachable(budget);
        for (int i = 0; i < static_cast<int>(occupants.size()); ++i)
        {
            const Cell destination{i % board.width, i / board.width};
            const bool legal = destination != origin && !occupants[i] && expected[i] != 100000 &&
                               expected[i] <= budget;
            const auto cost = reachable.cost_to(destination);
            check(cost.has_value() == legal, "Reachability disagrees with reference graph");
            const auto path = reachable.path_to(destination);
            if (!legal)
            {
                check(path.empty(), "Illegal destination returned a path");
                continue;
            }
            check(*cost == expected[i], "Route is not minimum cost");
            check(!path.empty() && path.back() == destination, "Wrong path destination");
            Cell current = origin;
            int spent = 0;
            std::set<Cell> visited{origin};
            for (const auto next : path)
            {
                check(visited.insert(next).second, "Predecessor chain contains a cycle");
                const int step = reference_step(board, occupants, current, next);
                check(step > 0, "Path contains an illegal step");
                spent += step;
                current = next;
            }
            check(spent == *cost, "Path and advertised movement cost disagree");
        }
    }
}

void exhaustive_movement()
{
    // Every assignment of floor/wall/difficult/ally/enemy/unconscious enemy to the five cells
    // other than the origin: 6^5 = 7,776 boards, including disconnected maps.
    for (unsigned pattern = 0; pattern < 7776; ++pattern)
    {
        Battlefield board{3, 2, std::vector<Terrain>(6)};
        std::vector<int> occupants(6);
        auto remaining = pattern;
        for (int cell = 1; cell < 6; ++cell)
        {
            const auto kind = remaining % 6;
            remaining /= 6;
            if (kind <= 2)
            {
                board.terrain[cell] = static_cast<Terrain>(kind);
            }
            else
            {
                occupants[cell] = kind - 2;
            }
        }
        compare_routes(board, occupants, {0, 0});
    }
    // All 3^8 terrain patterns around a central origin exercise corners and
    // routes in all eight directions, independently of occupancy fixtures.
    for (unsigned pattern = 0; pattern < 6561; ++pattern)
    {
        Battlefield board{3, 3, std::vector<Terrain>(9)};
        auto remaining = pattern;
        for (int cell = 0; cell < 9; ++cell)
        {
            if (cell == 4)
            {
                continue;
            }
            board.terrain[cell] = static_cast<Terrain>(remaining % 3);
            remaining /= 3;
        }
        compare_routes(board, std::vector<int>(9), {1, 1});
    }
}

// Geometric oracle: intersect the center-to-center segment with each closed
// wall rectangle. This uses no cell traversal or boundary-crossing counters.
bool touches_wall(Cell from, Cell to, Cell wall)
{
    long double first = 0, last = 1;
    const int starts[]{2 * from.x + 1, 2 * from.y + 1};
    const int deltas[]{2 * (to.x - from.x), 2 * (to.y - from.y)};
    const int lows[]{2 * wall.x, 2 * wall.y};
    for (int axis = 0; axis < 2; ++axis)
    {
        if (deltas[axis] == 0)
        {
            if (starts[axis] < lows[axis] || starts[axis] > lows[axis] + 2)
            {
                return false;
            }
            continue;
        }
        const auto a = static_cast<long double>(lows[axis] - starts[axis]) / deltas[axis];
        const auto b = static_cast<long double>(lows[axis] + 2 - starts[axis]) / deltas[axis];
        first = std::max(first, std::min(a, b));
        last = std::min(last, std::max(a, b));
    }
    return first <= last + 1e-12L;
}

void exhaustive_sight()
{
    for (unsigned walls = 0; walls < 512; ++walls)
    {
        Battlefield board{3, 3, std::vector<Terrain>(9)};
        for (int i = 0; i < 9; ++i)
        {
            board.terrain[i] = (walls >> i) & 1 ? Terrain::obstacle : Terrain::open;
        }
        for (int a = 0; a < 9; ++a)
        {
            for (int b = 0; b < 9; ++b)
            {
                const Cell from{a % 3, a / 3}, to{b % 3, b / 3};
                bool clear = true;
                for (int wall = 0; wall < 9; ++wall)
                {
                    if (board.terrain[wall] == Terrain::obstacle &&
                        touches_wall(from, to, {wall % 3, wall / 3}))
                    {
                        clear = false;
                    }
                }
                check(has_line_of_sight(board, from, to) == clear,
                      "Sight disagrees with segment/rectangle oracle");
                check(has_line_of_sight(board, from, to) == has_line_of_sight(board, to, from),
                      "Sight is not symmetric");
            }
        }
    }
}

void allied_transit()
{
    Battlefield corridor{7, 2, std::vector<Terrain>(14, Terrain::obstacle)};
    for (int x = 0; x < 7; ++x)
    {
        corridor.terrain[x] = Terrain::open;
    }
    const std::vector<Occupant> allies{{{1, 0}, false}, {{2, 0}, false}};
    MovementGrid grid(on_board(corridor), {0, 0}, allies);
    check(grid.reachable(15).path_to({3, 0}) == std::vector<Cell>{{1, 0}, {2, 0}, {3, 0}},
          "A corridor route crosses successive allies at normal movement cost");
    check(grid.reachable(15).cost_to({3, 0}) == 15 && !grid.reachable(10).cost_to({3, 0}),
          "Only a fully affordable route to a free stopping point is offered");
    check(!grid.reachable(30).cost_to({1, 0}) && !grid.reachable(30).cost_to({2, 0}),
          "Allies remain transit cells, never destinations");
    check(!grid.reachable(60, Walk::stopping).cost_to({3, 0}),
          "A walker that stops on every square cannot cross an ally");
    const std::vector<Occupant> downed_ally{{{1, 0}, false, true, true}};
    grid = MovementGrid(on_board(corridor), {0, 0}, downed_ally);
    check(grid.reachable(15, Walk::stopping).path_to({3, 0}) ==
                  std::vector<Cell>{{1, 0}, {2, 0}, {3, 0}} &&
              !grid.reachable(14, Walk::stopping).cost_to({3, 0}),
          "It crosses a downed ally, whose square it may stop on, within the same budget");
    grid = MovementGrid(on_board(corridor), {0, 0}, allies);
    corridor.terrain[1] = Terrain::difficult;
    grid = MovementGrid(on_board(corridor), {0, 0}, allies);
    check(grid.reachable(20).cost_to({3, 0}) == 20 && !grid.reachable(19).cost_to({3, 0}),
          "Difficult ground under an ally adds its normal five-foot surcharge once");
    auto hostile = allies;
    hostile[1].hostile = true;
    grid = MovementGrid(on_board(corridor), {0, 0}, hostile);
    check(!grid.reachable(60).cost_to({3, 0}), "A hostile creature still blocks the corridor");
    hostile[1].incapacitated = true;
    grid = MovementGrid(on_board(corridor), {0, 0}, hostile);
    check(grid.reachable(25).cost_to({3, 0}) == 25 && !grid.reachable(24).cost_to({3, 0}),
          "Unconscious hostile square adds difficult terrain to the route");
    corridor.terrain[2] = Terrain::difficult;
    grid = MovementGrid(on_board(corridor), {0, 0}, hostile);
    check(grid.reachable(25).cost_to({3, 0}) == 25,
          "Enemy occupancy and difficult ground do not stack");
    check(!grid.can_stop_at({2, 0}), "Unconscious enemy still occupies its square");
    auto overlapping = hostile;
    overlapping.push_back({{2, 0}, true, false});
    grid = MovementGrid(on_board(corridor), {0, 0}, overlapping);
    check(!grid.reachable(60).cost_to({3, 0}),
          "Conscious enemy wins over overlapping incapacitated enemy");
    corridor.terrain[1] = Terrain::obstacle;
    grid = MovementGrid(on_board(corridor), {0, 0}, allies);
    check(!grid.reachable(60).cost_to({3, 0}), "Allied occupancy cannot bypass a wall");
}

// A shared board is the same as another only when they are one board, so that
// an answer kept for one stands for the other.
void shared_boards()
{
    const Battlefield board{3, 3, std::vector<Terrain>(9)};
    const SharedBattlefield shared{board};
    const auto copy = shared;
    check(&copy.get() == &shared.get() && copy == shared, "A copy reads the same squares");
    check(shared != SharedBattlefield{board}, "An equal board made apart is another board");

    rejects<std::logic_error>(
        [&]
        {
            (void)SharedBattlefield{}.get();
        });

    rejects<std::logic_error>(
        [&]
        {
            const SharedBattlefield unread;
            (void)MovementGrid(unread, {0, 0}, {});
        });

    auto invalid = board;
    invalid.terrain.pop_back();

    rejects<std::runtime_error>(
        [&]
        {
            (void)SharedBattlefield{invalid};
        });
}

// The original rules count half-moves: 2 a straight step and 3 a diagonal
// one, times the ground's cost (docs/CAMPAIGN-GUIDE.md).
void original_step_costs()
{
    Battlefield board{5, 5, std::vector<Terrain>(25, Terrain::open)};
    board.terrain[2 * 5 + 2] = Terrain::difficult;
    const StepCosts half_moves{2, 3, 2, 4, 0};
    const MovementGrid grid(on_board(board), {0, 0}, {}, false, false, false, {}, half_moves);
    const auto reach = grid.reachable(12);
    check(reach.cost_to({1, 0}) == 2 && reach.cost_to({1, 1}) == 3,
          "A straight step costs 2 and a diagonal 3");
    check(reach.cost_to({3, 3}) == 10,
          "Around the difficult square: two diagonal and two straight steps");
    check(reach.cost_to({2, 2}) == 3 + 6, "Difficult ground doubles the step into it");
    check(!reach.cost_to({4, 4}), "Twelve half-moves do not reach the far corner");
    rejects(
        [&]
        {
            static_cast<void>(MovementGrid(on_board(board), {0, 0}, {}, false, false, false, {},
                                           {0, 3, 2, 4, 0}));
        },
        "A step must cost something");
}

// The original games' terrain tables give each square its own movement
// cost (cbtacts.pas CombatMoveCreature): under the original rules a step onto
// it costs that many times a plain step's 2 or 3 half-moves, whatever its
// terrain; the SRD rules leave the costs alone.
void original_move_costs()
{
    Battlefield board{6, 3, std::vector<Terrain>(18, Terrain::open)};
    board.move_cost.assign(18, 1);
    for (int cost = 2; cost <= 4; ++cost)
    {
        board.move_cost[static_cast<std::size_t>(6 + cost)] = static_cast<std::uint8_t>(cost);
    }
    board.terrain[6 + 1] = Terrain::cover;
    const StepCosts half_moves{2, 3, 2, 4, 0};
    const MovementGrid grid(on_board(board), {0, 1}, {}, false, false, false, {}, half_moves,
                            StepRules::original);
    check(grid.step_cost({0, 1}, {1, 1}) == 2, "Cover costing 1 is a plain step");
    check(grid.step_cost({1, 1}, {2, 1}) == 4 && grid.step_cost({2, 1}, {3, 1}) == 6 &&
              grid.step_cost({3, 1}, {4, 1}) == 8,
          "Ground costing 2, 3 or 4 takes 2, 3 or 4 times a straight step's 2 half-moves");
    check(grid.step_cost({1, 0}, {2, 1}) == 6 && grid.step_cost({3, 0}, {4, 1}) == 12,
          "and that many times a diagonal step's 3");
    check(grid.reachable(13).cost_to({5, 1}) == 2 + 3 + 2 + 2 + 3,
          "The cheapest way goes round the dear squares");
    const MovementGrid srd(on_board(board), {0, 1}, {}, false, false, false, {}, half_moves);
    check(srd.step_cost({3, 1}, {4, 1}) == 2, "The SRD rules ignore the costs");
    board.move_cost.pop_back();
    rejects(
        [&]
        {
            static_cast<void>(MovementGrid(on_board(board), {0, 1}, {}));
        },
        "A cost for every square, or none");
    board.move_cost.push_back(0);
    rejects(
        [&]
        {
            static_cast<void>(MovementGrid(on_board(board), {0, 1}, {}));
        },
        "No square costs nothing");
}

// The original looks only at the squares a step lands on (cbtmap.pas
// ProbeDirection), so a diagonal step may pass a wall's corner; the SRD rules
// do not let it.
void original_corners()
{
    Battlefield board{3, 3, std::vector<Terrain>(9, Terrain::open)};
    board.terrain[1] = Terrain::obstacle;
    board.terrain[3] = Terrain::obstacle;
    const StepCosts half_moves{2, 3, 2, 4, 0};
    const MovementGrid original(on_board(board), {0, 0}, {}, false, false, false, {}, half_moves,
                                StepRules::original);
    check(original.step_cost({0, 0}, {1, 1}) == 3, "The original steps between two walls");
    const MovementGrid srd(on_board(board), {0, 0}, {}, false, false, false, {}, half_moves);
    check(!srd.step_cost({0, 0}, {1, 1}), "The SRD rules do not");
}

// A creature larger than one square takes a step its dearest square can pay
// for, but pays for its anchor (top-left) square only (cbtmap.pas
// ProbeDirection, cbtacts.pas CombatMoveCreature).
void original_large_steps()
{
    Battlefield board{4, 4, std::vector<Terrain>(16, Terrain::open)};
    board.move_cost.assign(16, 1);
    board.move_cost[2 * 4 + 1] = 4;
    const StepCosts half_moves{2, 3, 2, 4, 0};
    const Footprint tall{1, 2};
    const MovementGrid grid(on_board(board), {1, 0}, {}, false, false, false, tall, half_moves,
                            StepRules::original);
    check(grid.step_price({1, 0}, {1, 1}) == StepPrice{8, 2},
          "Stepping its lower square onto ground costing 4 needs 8 half-moves and spends 2");
    check(!grid.reachable(7).cost_to({1, 1}) && grid.reachable(8).cost_to({1, 1}) == 2,
          "It goes only with the 8 half-moves left, and keeps 6 of them");
    const MovementGrid srd(on_board(board), {1, 0}, {}, false, false, false, tall, half_moves);
    check(srd.step_price({1, 0}, {1, 1}) == StepPrice{2, 2}, "The SRD rules ignore the costs");
}

// Buck Rogers' impassable ground stops feet as an obstacle does, but sight
// crosses it (docs/PROJECT-REFERENCE.md).
void impassable_ground()
{
    for (const auto ground : {Terrain::impassable, Terrain::impassable_cover})
    {
        Battlefield board{5, 3, std::vector<Terrain>(15, Terrain::open)};
        board.terrain[1 * 5 + 2] = ground;
        const MovementGrid grid(on_board(board), {1, 1}, {});
        check(!grid.step_cost({1, 1}, {2, 1}) && !grid.can_stop_at({2, 1}),
              "No one steps onto impassable ground");
        check(!grid.step_cost({1, 1}, {2, 0}) && !grid.step_cost({2, 0}, {3, 1}),
              "Nor cuts its corner");
        check(has_line_of_sight(board, {0, 1}, {4, 1}), "Sight crosses impassable ground");
    }
}

// A creature filling two squares one above the other (FOOT-1) moves both
// together: every square must be open, the dearest square sets the cost, and
// it stops only where both squares are free.
void tall_footprint()
{
    Battlefield board{5, 5, std::vector<Terrain>(25, Terrain::open)};
    const Footprint tall{1, 2};
    MovementGrid grid(on_board(board), {0, 0}, {}, false, false, false, tall);
    check(grid.step_cost({0, 0}, {1, 0}) == 5 && !grid.step_cost({0, 0}, {0, 4}),
          "Each step moves both squares one square");
    check(!grid.can_stop_at({0, 4}) && grid.can_stop_at({0, 3}),
          "The lower square cannot leave the field");
    board.terrain[2 * 5 + 1] = Terrain::difficult;
    grid = MovementGrid(on_board(board), {0, 0}, {}, false, false, false, tall);
    check(grid.step_cost({0, 0}, {1, 1}) == 10 && grid.step_cost({0, 0}, {1, 0}) == 5,
          "Difficult ground under either square slows the step");
    board.terrain[2 * 5 + 1] = Terrain::obstacle;
    grid = MovementGrid(on_board(board), {0, 0}, {}, false, false, false, tall);
    check(!grid.step_cost({0, 0}, {1, 1}) && !grid.can_stop_at({1, 1}),
          "An obstacle under the lower square shuts the step");
    check(!grid.step_cost({0, 1}, {1, 0}),
          "The lower square cannot cut the obstacle's corner on a diagonal");
    board.terrain[2 * 5 + 1] = Terrain::open;
    const std::vector<Occupant> enemy{{{2, 3}, true}};
    grid = MovementGrid(on_board(board), {2, 0}, enemy, false, false, false, tall);
    check(!grid.step_cost({2, 1}, {2, 2}) && grid.reachable(30).cost_to({2, 1}) == 5,
          "An enemy below stops the lower square");
    const std::vector<Occupant> ally{{{3, 1}, false, false, false, tall}};
    grid = MovementGrid(on_board(board), {2, 0}, ally);
    check(!grid.can_stop_at({3, 2}) && !grid.can_stop_at({3, 1}) && grid.can_stop_at({3, 3}) &&
              grid.step_cost({2, 1}, {3, 2}) == 5,
          "An occupant fills both of its squares, which an ally may cross");
}

void boundaries_and_ties()
{
    Battlefield board{3, 3, std::vector<Terrain>(9)};
    board.terrain[4] = Terrain::obstacle;
    MovementGrid grid(on_board(board), {0, 1}, {});
    check(grid.reachable(20).path_to({2, 1}) == std::vector<Cell>{{0, 0}, {1, 0}, {2, 0}, {2, 1}},
          "Equal-cost detours must keep their row-major tie order");
    check(!grid.can_stop_at({-1, 0}) && !grid.can_stop_at({3, 0}),
          "Outside destinations are rejected");
    check(!grid.reachable(20).cost_to({3, 0}), "Outside path query is rejected");
    check(!grid.step_cost({0, 1}, {0, 1}) && !grid.step_cost({0, 1}, {2, 1}),
          "Movement requires a single step");
    check(!has_line_of_sight(board, {std::numeric_limits<int>::min(), 0}, {0, 0}),
          "Outside sight endpoint rejected");
    rejects<std::runtime_error>(
        [&]
        {
            (void)grid.reachable(-1);
        });
    rejects<std::runtime_error>(
        [&]
        {
            (void)MovementGrid(on_board(board), {1, 1}, {});
        });
    auto invalid = board;
    invalid.terrain.pop_back();
    rejects<std::runtime_error>(
        [&]
        {
            (void)MovementGrid(on_board(invalid), {0, 0}, {});
        });
    invalid = board;
    invalid.width = std::numeric_limits<int>::max();
    rejects<std::runtime_error>(
        [&]
        {
            (void)MovementGrid(on_board(invalid), {0, 0}, {});
        });
    invalid = board;
    invalid.terrain[0] = static_cast<Terrain>(7);
    rejects<std::runtime_error>(
        [&]
        {
            (void)MovementGrid(on_board(invalid), {0, 0}, {});
        });
    invalid = board;
    invalid.plants.assign(2, true);
    rejects<std::runtime_error>(
        [&]
        {
            (void)MovementGrid(on_board(invalid), {0, 0}, {});
        });

    // Plant Growth's Overgrowth: 4 feet of movement for each foot.
    auto overgrown = board;
    overgrown.terrain[4] = Terrain::overgrown;
    check(MovementGrid(on_board(overgrown), {0, 1}, {}).step_cost({0, 1}, {1, 1}) == 20,
          "An overgrown square costs 20 feet");

    board.terrain[4] = Terrain::difficult;
    const std::vector<Occupant> ally{{{1, 1}, false}};
    grid = MovementGrid(on_board(board), {0, 1}, ally);
    check(grid.step_cost({0, 1}, {1, 1}) == 10,
          "Allied space retains difficult terrain cost without an occupancy surcharge");
    check(!grid.can_stop_at({1, 1}), "Ally cannot be a destination");
    const std::vector<Occupant> surrounded{{{0, 0}, false}, {{1, 0}, false}, {{2, 0}, false},
                                           {{0, 1}, false}, {{2, 1}, false}, {{0, 2}, false},
                                           {{1, 2}, false}, {{2, 2}, false}};
    const Battlefield small{3, 3, std::vector<Terrain>(9)};
    const MovementGrid trapped(on_board(small), {1, 1}, surrounded);

    for (int y = 0; y < 3; ++y)
    {
        for (int x = 0; x < 3; ++x)
        {
            check(!trapped.reachable(30).cost_to({x, y}),
                  "Surrounded character has no highlighted moves");
        }
    }
    // Search results and grids own their data; later caller mutations cannot
    // change either a previously computed path or a pending search's geometry.
    const auto reachable = grid.reachable(15);
    board.terrain.assign(9, Terrain::obstacle);
    check(reachable.cost_to({2, 1}) == 10 && grid.reachable(15).cost_to({2, 1}) == 10,
          "Grid snapshots retain independent value ownership");
}
} // namespace

void projectile_wall_contacts()
{
    Battlefield board{.width = 5, .height = 4, .terrain = std::vector<Terrain>(20)};
    board.terrain[1 * board.width + 3] = Terrain::obstacle;
    board.terrain[1 * board.width + 2] = Terrain::impassable_cover;
    auto impact = first_wall(board, {0.5, 1.5}, {4.65, 1.5});
    check(impact && impact->point.x == 3 && impact->point.y == 1.5 &&
              impact->last_open == Cell{2, 1},
          "Non-opaque cover does not stop a flight before the wall");
    impact = first_wall(board, {1.5, 1.5}, {4.5, 4.5});
    check(impact && impact->point.x == 4 && impact->point.y == 4,
          "A ray ends where it reaches the battlefield boundary");
    impact = first_wall(board, {2.5, 1.5}, {3.5, 2.5});
    check(impact && impact->point.x == 3 && impact->point.y == 2 && impact->last_open == Cell{2, 1},
          "The side of a corner still blocks a diagonal projectile");
    check(!first_wall(board, {1, 0.5}, {2.5, 0.75}), "A clear shot reaches its aim");
}

int main()
{
    try
    {
        shared_boards();
        allied_transit();
        tall_footprint();
        impassable_ground();
        original_step_costs();
        original_move_costs();
        original_corners();
        original_large_steps();
        boundaries_and_ties();
        exhaustive_movement();
        exhaustive_sight();
        projectile_wall_contacts();
        std::cout
            << "Combat grid: 9,686 exhaustive movement layouts and 41,472 sight cases passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
