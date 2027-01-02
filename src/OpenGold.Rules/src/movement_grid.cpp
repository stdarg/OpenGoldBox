#include "opengold/movement_grid.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <queue>
#include <span>
#include <stdexcept>
#include <utility>

namespace opengold::rules
{

namespace
{
constexpr int unreachable = std::numeric_limits<int>::max();
}

void validate_battlefield(const Battlefield &board)
{
    if (board.width < 2 || board.height < 2 || board.width > 64 || board.height > 64 ||
        board.terrain.size() != static_cast<std::size_t>(board.width * board.height) ||
        std::any_of(board.terrain.begin(), board.terrain.end(),
                    [](auto tile)
                    {
                        return tile > Terrain::cover;
                    }) ||
        (!board.plants.empty() && board.plants.size() != board.terrain.size()) ||
        board.clearance.size() != board.blocking.size() ||
        (!board.blocking.empty() && board.blocking.size() != board.terrain.size()) ||
        (!board.move_cost.empty() && board.move_cost.size() != board.terrain.size()) ||
        std::ranges::find(board.move_cost, 0) != board.move_cost.end())
    {
        throw std::runtime_error("Invalid battlefield");
    }
}

SharedBattlefield::SharedBattlefield(Battlefield board)
{
    validate_battlefield(board);
    board_ = std::make_shared<const Battlefield>(std::move(board));
}

MovementGrid::MovementGrid(SharedBattlefield board, Cell origin,
                           std::span<const Occupant> occupants, bool crawling, bool flying,
                           bool incorporeal, Footprint footprint, StepCosts costs,
                           StepRules step_rules)
    : board_(std::move(board)), origin_(origin), crawling_(crawling), flying_(flying),
      incorporeal_(incorporeal), footprint_(footprint), costs_(costs), step_rules_(step_rules)
{
    if (footprint_.width < 1 || footprint_.height < 1 || blocks_movement(board_->at(origin_)))
    {
        throw std::runtime_error("Invalid movement origin");
    }
    if (costs_.straight < 1 || costs_.diagonal < 1 || costs_.difficult_factor < 1 ||
        costs_.overgrown_factor < 1 || costs_.crawling_extra < 0)
    {
        throw std::runtime_error("Invalid step costs");
    }
    occupancy_.resize(board_->terrain.size(), Occupancy::empty);
    held_.resize(board_->terrain.size());
    for (const auto &occupant : occupants)
    {
        for (int dy = 0; dy < occupant.footprint.height; ++dy)
        {
            for (int dx = 0; dx < occupant.footprint.width; ++dx)
            {
                const Cell square{occupant.cell.x + dx, occupant.cell.y + dy};
                if (!board_->contains(square))
                {
                    throw std::runtime_error("Invalid occupant cell");
                }
                if (!occupant.downed)
                {
                    held_[index(square)] = true;
                }
                auto &entry = occupancy_[index(square)];
                // Apply the strongest restriction when several creatures overlap:
                // a conscious enemy blocks; an incapacitated enemy adds difficult terrain.
                const auto candidate = occupant.hostile ? (occupant.incapacitated || incorporeal_
                                                               ? Occupancy::incapacitated_enemy
                                                               : Occupancy::enemy)
                                                        : Occupancy::ally;
                entry = std::max(entry, candidate);
            }
        }
    }
}

int MovementGrid::index(Cell cell) const
{
    return cell.y * board_->width + cell.x;
}

bool MovementGrid::can_stop_at(Cell destination) const
{
    if (destination == origin_)
    {
        return false;
    }
    for (int dy = 0; dy < footprint_.height; ++dy)
    {
        for (int dx = 0; dx < footprint_.width; ++dx)
        {
            const Cell square{destination.x + dx, destination.y + dy};
            if (blocks_movement(board_->at(square)) || held_[index(square)])
            {
                return false;
            }
        }
    }
    return true;
}

std::optional<int> MovementGrid::step_cost(Cell from, Cell to) const
{
    const auto price = step_price(from, to);
    if (!price)
    {
        return std::nullopt;
    }
    return price->charge;
}

// The dearest square sets what the step needs: a large creature is slowed
// when any of its squares is. The SRD rules charge that too; the original
// charges its anchor square's cost.
std::optional<StepPrice> MovementGrid::step_price(Cell from, Cell to) const
{
    int need = 0, anchor = 0;
    for (int dy = 0; dy < footprint_.height; ++dy)
    {
        for (int dx = 0; dx < footprint_.width; ++dx)
        {
            const auto square =
                square_step_cost({from.x + dx, from.y + dy}, {to.x + dx, to.y + dy});
            if (!square)
            {
                return std::nullopt;
            }
            need = std::max(need, *square);
            anchor = dx == 0 && dy == 0 ? *square : anchor;
        }
    }
    return StepPrice{need, step_rules_ == StepRules::original ? anchor : need};
}

std::optional<int> MovementGrid::square_step_cost(Cell from, Cell to) const
{
    if (!board_->contains(from) || !board_->contains(to))
    {
        return std::nullopt;
    }
    if (!incorporeal_ && (blocks_movement(board_->at(from)) || blocks_movement(board_->at(to))))
    {
        return std::nullopt;
    }
    const int dx = std::abs(to.x - from.x), dy = std::abs(to.y - from.y);
    if (std::max(dx, dy) != 1)
    {
        return std::nullopt;
    }
    if (dx && dy && !incorporeal_ && step_rules_ == StepRules::standard &&
        (blocks_movement(board_->at({from.x, to.y})) ||
         blocks_movement(board_->at({to.x, from.y}))))
    {
        return std::nullopt;
    }
    const auto occupant = occupancy_[index(to)];
    if (occupant == Occupancy::enemy)
    {
        return std::nullopt;
    }
    const auto ground = board_->at(to);
    const bool difficult = (!flying_ && ground == Terrain::difficult) ||
                           occupant == Occupancy::incapacitated_enemy || blocks_movement(ground);
    const int base = dx && dy ? costs_.diagonal : costs_.straight;
    int factor = !flying_ && ground == Terrain::overgrown ? costs_.overgrown_factor
                 : difficult                              ? costs_.difficult_factor
                                                          : 1;
    if (step_rules_ == StepRules::original && !flying_ && !board_->move_cost.empty() &&
        !blocks_movement(ground))
    {
        factor = std::max(factor, static_cast<int>(board_->move_cost[index(to)]));
    }
    return base * factor + (crawling_ ? costs_.crawling_extra : 0);
}

ReachableCells MovementGrid::reachable(int budget, Walk walk) const
{
    if (budget < 0)
    {
        throw std::runtime_error("Negative movement budget");
    }

    ReachableCells result;
    result.width_ = board_->width;
    result.height_ = board_->height;
    result.origin_ = index(origin_);
    result.costs_.assign(board_->terrain.size(), unreachable);
    result.previous_.assign(board_->terrain.size(), -1);

    // Dijkstra: the cheapest queued cell is final when removed. Every edge
    // costs more than 0, so a route through a more expensive cell cannot improve it.
    // Equal costs use the row-major cell index, preserving deterministic paths
    // (and therefore which opportunity attacks occur along those paths).
    using QueueItem = std::pair<int, int>;
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<>> queue;
    result.costs_[result.origin_] = 0;
    queue.push({0, result.origin_});

    while (!queue.empty())
    {
        const auto [spent, current_index] = queue.top();
        queue.pop();

        if (spent != result.costs_[current_index])
        {
            continue; // Superseded route.
        }

        const Cell current{current_index % board_->width, current_index / board_->width};

        for (int dy = -1; dy <= 1; ++dy)
        {
            for (int dx = -1; dx <= 1; ++dx)
            {
                const Cell next{current.x + dx, current.y + dy};

                if (!board_->contains(next))
                {
                    continue;
                }

                // No step charges less than its base cost, so a cell already
                // that cheap needs no price: most neighbors are such cells.
                const int next_index = index(next);

                if (result.costs_[next_index] <=
                    spent + (dx && dy ? costs_.diagonal : costs_.straight))
                {
                    continue;
                }

                const auto step = step_price(current, next);

                if (!step || step->need > budget - spent ||
                    (walk == Walk::stopping && !can_stop_at(next)))
                {
                    continue;
                }

                const int total = spent + step->charge;

                if (total >= result.costs_[next_index])
                {
                    continue;
                }

                result.costs_[next_index] = total;
                result.previous_[next_index] = current_index;
                queue.push({total, next_index});
            }
        }
    }

    // Only a reached cell is ever asked whether a move may end there.
    result.destinations_.assign(board_->terrain.size(), false);

    for (std::size_t cell = 0; cell < result.costs_.size(); ++cell)
    {
        if (result.costs_[cell] != unreachable)
        {
            const int at = static_cast<int>(cell);
            result.destinations_[cell] = can_stop_at({at % board_->width, at / board_->width});
        }
    }

    return result;
}

std::optional<int> ReachableCells::cost_to(Cell destination) const
{
    if (destination.x < 0 || destination.y < 0 || destination.x >= width_ ||
        destination.y >= height_)
    {
        return std::nullopt;
    }
    const auto index = destination.y * width_ + destination.x;
    if (!destinations_[index] || costs_[index] == unreachable)
    {
        return std::nullopt;
    }
    return costs_[index];
}

std::vector<Cell> ReachableCells::path_to(Cell destination) const
{
    if (!cost_to(destination))
    {
        return {};
    }
    std::vector<Cell> path;
    // Each predecessor has strictly lower cost, so this chain cannot cycle.
    for (int at = destination.y * width_ + destination.x; at != origin_; at = previous_[at])
    {
        path.push_back({at % width_, at / width_});
    }
    std::reverse(path.begin(), path.end());
    return path;
}
} // namespace opengold::rules
