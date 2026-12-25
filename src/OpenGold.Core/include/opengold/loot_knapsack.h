#ifndef OPENGOLD_LOOT_KNAPSACK_H
#define OPENGOLD_LOOT_KNAPSACK_H

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

namespace opengold
{
struct LootCarrier
{
    unsigned weight;
    unsigned pack_slots;
};

struct LootCandidate
{
    unsigned weight;
    unsigned sale_value;
    // One bit per carrier. Unknown restrictions do not set class_restricted.
    std::uint8_t eligible;
    bool class_restricted;
};

struct LootPlacement
{
    std::size_t item;
    std::size_t carrier;
};

// Native packs that combine stacks use their normal pickup logic against a
// copy of the pack. Undo one successful placement on each backtrack.
struct LootPacking
{
    std::function<bool(LootPlacement)> place;
    std::function<void()> undo;
};

// Pickups in executable order. The default packs use additive weight and
// record limits. A custom pack tests admission against its own rules.
// The optional cancellation flag must outlive the search.
[[nodiscard]] std::vector<LootPlacement> assign_loot(std::span<const LootCandidate> items,
                                                     std::span<const LootCarrier> carriers,
                                                     bool eligible_only,
                                                     const LootPacking *packing = nullptr,
                                                     const std::atomic_bool *stop = nullptr);
} // namespace opengold

#endif
