#include "opengold/loot_knapsack.h"
#include <algorithm>
#include <cassert>
#include <numeric>
#include <tuple>
#include <utility>

namespace opengold
{
namespace
{
struct Score
{
    std::uint64_t gold{};
    std::size_t eligible{};
    std::size_t count{};

    auto rank(std::size_t total) const
    {
        return std::tuple{gold, count == total, eligible, count};
    }

    Score with(const LootCandidate &item, bool matches) const
    {
        return {gold + item.sale_value, eligible + matches, count + 1};
    }
};

class LootSearch
{
  public:
    LootSearch(std::span<const LootCandidate> items, std::span<const LootCarrier> carriers,
               bool eligible_only, const LootPacking *packing, const std::atomic_bool *stop)
        : items_(items), remaining_(carriers.begin(), carriers.end()), order_(items.size()),
          remaining_restrictions_(items.size() + 1), remaining_value_(items.size() + 1),
          strict_(eligible_only), packing_(packing), stop_(stop)
    {
        assert(carriers.size() <= 8);
        std::iota(order_.begin(), order_.end(), std::size_t{});
        if (!packing_)
        {
            // An item that fits no eligible pack now cannot fit after any pickup.
            // Keep it in items_ so the score still measures the whole loot pile.
            std::erase_if(
                order_,
                [&](std::size_t index)
                {
                    const auto &item = items_[index];
                    for (std::size_t carrier = 0; carrier < remaining_.size(); ++carrier)
                    {
                        const auto &space = remaining_[carrier];
                        if (space.pack_slots && item.weight <= space.weight &&
                            (!strict_ || !item.class_restricted || eligible(item, carrier)))
                        {
                            return false;
                        }
                    }
                    return true;
                });
        }
        std::ranges::stable_sort(order_,
                                 [items](auto left, auto right)
                                 {
                                     const auto &a = items[left], &b = items[right];
                                     if ((a.weight == 0) != (b.weight == 0))
                                     {
                                         return a.weight == 0;
                                     }
                                     const auto av = std::uint64_t{a.sale_value} * b.weight;
                                     const auto bv = std::uint64_t{b.sale_value} * a.weight;
                                     return av > bv;
                                 });
        for (auto i = order_.size(); i > 0; --i)
        {
            remaining_restrictions_[i - 1] =
                remaining_restrictions_[i] + items_[order_[i - 1]].class_restricted;
            remaining_value_[i - 1] = remaining_value_[i] + items_[order_[i - 1]].sale_value;
        }
    }

    std::vector<LootPlacement> solve()
    {
        if (stop_requested())
        {
            return {};
        }
        if (!packing_ && prove_relaxed_optimum())
        {
            return std::move(assignment_);
        }
        search(0, {});
        if (stop_requested())
        {
            return {};
        }
        return std::move(best_);
    }

  private:
    // Select the optimum for a shared weight limit first. If those exact
    // items can be assigned to real carriers with every eligible match the
    // relaxation assumed, the relaxed upper bound proves the assignment.
    // Limit the cost of this shortcut and fall back to the exact search.
    bool prove_relaxed_optimum()
    {
        std::vector<std::uint8_t> recipients(items_.size());
        std::uint64_t item_weight = 0, capacity = 0;
        unsigned weight_unit = 0;
        for (const auto &space : remaining_)
        {
            capacity += space.pack_slots ? space.weight : 0;
        }
        for (std::size_t index = 0; index < items_.size(); ++index)
        {
            const auto &item = items_[index];
            std::uint8_t fits = 0;
            for (std::size_t carrier = 0; carrier < remaining_.size(); ++carrier)
            {
                const auto &space = remaining_[carrier];
                if (space.pack_slots && item.weight <= space.weight)
                {
                    fits = static_cast<std::uint8_t>(fits | (1U << carrier));
                }
            }
            const auto eligible_fits = static_cast<std::uint8_t>(fits & item.eligible);
            recipients[index] =
                item.class_restricted && (strict_ || eligible_fits) ? eligible_fits : fits;
            if (recipients[index])
            {
                item_weight += item.weight;
                weight_unit = std::gcd(weight_unit, item.weight);
            }
        }
        // Items in these records usually weigh whole pounds or tenths of a
        // pound. Only exact multiples of their common unit are attainable.
        weight_unit = std::max(weight_unit, 1U);
        const auto width = std::min(item_weight, capacity) / weight_unit + 1;
        if (width > 1'000'000 / (items_.size() + 1))
        {
            return false;
        }
        // Each row is the best possible score using its suffix of the item
        // list. A separate row prevents selecting the same item twice.
        const auto stride = static_cast<std::size_t>(width);
        std::vector<Score> table(stride * (items_.size() + 1));
        const auto matches = [&](std::size_t item)
        {
            return items_[item].class_restricted && (recipients[item] & items_[item].eligible);
        };
        for (auto row = items_.size(); row > 0; --row)
        {
            if (stop_requested())
            {
                return false;
            }
            const auto index = row - 1;
            const auto &item = items_[index];
            const auto scaled = item.weight / weight_unit;
            for (std::size_t weight = 0; weight < stride; ++weight)
            {
                const auto suffix = row * stride;
                auto score = table[suffix + weight];
                if (recipients[index] && scaled <= weight)
                {
                    const auto taken = table[suffix + weight - scaled].with(item, matches(index));
                    if (taken.rank(items_.size()) > score.rank(items_.size()))
                    {
                        score = taken;
                    }
                }
                table[suffix - stride + weight] = score;
            }
        }

        std::vector<std::size_t> selected;
        auto weight = stride - 1;
        for (std::size_t index = 0; index < items_.size(); ++index)
        {
            const auto &item = items_[index];
            const auto scaled = item.weight / weight_unit;
            if (recipients[index] && scaled <= weight &&
                table[(index + 1) * stride + weight - scaled]
                        .with(item, matches(index))
                        .rank(items_.size()) == table[index * stride + weight].rank(items_.size()))
            {
                selected.push_back(index);
                weight -= scaled;
            }
        }
        std::ranges::stable_sort(selected,
                                 [this](auto left, auto right)
                                 {
                                     return items_[left].weight > items_[right].weight;
                                 });
        unsigned probes = 20'000;
        return fit_selected(selected, recipients, 0, probes);
    }

    bool fit_selected(const std::vector<std::size_t> &selected,
                      const std::vector<std::uint8_t> &recipients, std::size_t next,
                      unsigned &probes)
    {
        if (next == selected.size())
        {
            return true;
        }
        if (!probes || stop_requested())
        {
            return false;
        }
        --probes;
        const auto index = selected[next];
        const auto &item = items_[index];
        for (std::size_t carrier = 0; carrier < remaining_.size(); ++carrier)
        {
            auto &space = remaining_[carrier];
            if (!(recipients[index] & (1U << carrier)) || !space.pack_slots ||
                item.weight > space.weight)
            {
                continue;
            }
            space.weight -= item.weight;
            --space.pack_slots;
            assignment_.push_back({index, carrier});
            const bool fits = fit_selected(selected, recipients, next + 1, probes);
            space.weight += item.weight;
            ++space.pack_slots;
            if (fits)
            {
                return true;
            }
            assignment_.pop_back();
        }
        return false;
    }

    // Relax the separate bins to one shared pool and allow the last item to be
    // fractional. This can only raise the value of what remains attainable.
    std::uint64_t upper_value(std::size_t next) const
    {
        if (packing_)
        {
            // Merging entries can change the actual weight and records used.
            return remaining_value_[next];
        }
        std::uint64_t weight = 0, bound = 0;
        for (const auto &carrier : remaining_)
        {
            if (carrier.pack_slots)
            {
                weight += carrier.weight;
            }
        }
        for (std::size_t n = next; n < order_.size(); ++n)
        {
            const auto &item = items_[order_[n]];
            if (item.weight > weight)
            {
                return bound + weight * item.sale_value / item.weight;
            }
            weight -= item.weight;
            bound += item.sale_value;
        }
        return bound;
    }

    bool eligible(const LootCandidate &item, std::size_t carrier) const
    {
        return item.eligible & (1U << carrier);
    }

    // Equal remaining space and identical class restrictions make two
    // recipients interchangeable for the rest of the search.
    bool interchangeable(std::size_t first, std::size_t other, std::size_t next) const
    {
        if (packing_ || remaining_[first].weight != remaining_[other].weight ||
            remaining_[first].pack_slots != remaining_[other].pack_slots)
        {
            return false;
        }
        return std::ranges::none_of(std::span{order_}.subspan(next),
                                    [&](std::size_t index)
                                    {
                                        const auto &item = items_[index];
                                        return item.class_restricted &&
                                               eligible(item, first) != eligible(item, other);
                                    });
    }

    void search(std::size_t next, Score score)
    {
        if (stop_requested())
        {
            return;
        }
        if (score.rank(items_.size()) > best_score_.rank(items_.size()))
        {
            best_score_ = score;
            best_ = assignment_;
        }
        const auto remaining_count = order_.size() - next;
        // Optimistically every remaining restricted item can find a user.
        const Score bound{score.gold + upper_value(next),
                          score.eligible + remaining_restrictions_[next],
                          score.count + remaining_count};
        if (next == order_.size() || bound.rank(items_.size()) <= best_score_.rank(items_.size()))
        {
            return;
        }
        const auto item_index = order_[next];
        const auto &item = items_[item_index];
        for (std::size_t carrier = 0; carrier < remaining_.size(); ++carrier)
        {
            if (stop_requested())
            {
                return;
            }
            auto &space = remaining_[carrier];
            const bool match = !item.class_restricted || eligible(item, carrier);
            if ((!match && strict_) ||
                (!packing_ && (item.weight > space.weight || space.pack_slots == 0)))
            {
                continue;
            }
            bool symmetric = false;
            for (std::size_t earlier = 0; earlier < carrier; ++earlier)
            {
                symmetric = symmetric || interchangeable(carrier, earlier, next);
            }
            const LootPlacement placement{item_index, carrier};
            if (symmetric || (packing_ && !packing_->place(placement)))
            {
                continue;
            }
            assignment_.push_back(placement);
            if (!packing_)
            {
                space.weight -= item.weight;
                --space.pack_slots;
            }
            search(next + 1, {score.gold + item.sale_value,
                              score.eligible + (match && item.class_restricted), score.count + 1});
            if (packing_)
            {
                packing_->undo();
            }
            else
            {
                ++space.pack_slots;
                space.weight += item.weight;
            }
            assignment_.pop_back();
        }
        search(next + 1, score);
    }

    bool stop_requested() const noexcept
    {
        return stop_ && stop_->load(std::memory_order_relaxed);
    }

    std::span<const LootCandidate> items_;
    std::vector<LootCarrier> remaining_;
    std::vector<std::size_t> order_;
    std::vector<LootPlacement> best_, assignment_;
    std::vector<std::size_t> remaining_restrictions_;
    std::vector<std::uint64_t> remaining_value_;
    Score best_score_{};
    bool strict_;
    const LootPacking *packing_;
    const std::atomic_bool *stop_;
};
} // namespace

std::vector<LootPlacement> assign_loot(std::span<const LootCandidate> items,
                                       std::span<const LootCarrier> carriers, bool eligible_only,
                                       const LootPacking *packing, const std::atomic_bool *stop)
{
    return LootSearch(items, carriers, eligible_only, packing, stop).solve();
}
} // namespace opengold
