#ifndef OPENGOLD_MINIMAP_LANDMARKS_H
#define OPENGOLD_MINIMAP_LANDMARKS_H

#include "opengold/exploration_view.h"
#include "opengold/shop_data.h"
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace opengold
{
enum class LandmarkCategory
{
    shop,
    temple,
    civic,
    inn,
    tavern,
    training,
    travel
};

struct Landmark
{
    LandmarkCategory category;
    std::string name;
    std::string proprietor;
    bool entrance{};
    bool show_symbol{true};
    bool operator==(const Landmark &) const = default;
};

// Discovered New Phlan landmarks and their revealed interior squares.
// Map knowledge already belongs to the campaign save.
[[nodiscard]] std::vector<std::optional<Landmark>>
minimap_landmarks(unsigned area, const por::GeoMap &map, const por::MapKnowledge &visited,
                  const por::MapKnowledge &seen, std::span<const ShopSite> shops,
                  std::span<const TempleSite> temples);
} // namespace opengold

#endif
