#include "opengold/minimap_landmarks.h"
#include <array>
#include <initializer_list>
#include <set>
#include <utility>

namespace opengold
{
std::vector<std::optional<Landmark>> minimap_landmarks(unsigned area, const por::GeoMap &map,
                                                       const por::MapKnowledge &visited,
                                                       const por::MapKnowledge &seen,
                                                       std::span<const ShopSite> shops,
                                                       std::span<const TempleSite> temples)
{
    std::vector<std::optional<Landmark>> tiles(map.cells.size());
    const auto put = [&](unsigned x, unsigned y, const Landmark &landmark)
    {
        if (x < map.width && y < map.height)
        {
            tiles[y * map.width + x] = landmark;
        }
    };
    using enum LandmarkCategory;
    if (area == 8 || area == 11)
    {
        const auto place = area == 8 ? Landmark{civic, "City Hall", {}, false}
                                     : Landmark{training, "Training Halls", {}, false};
        for (unsigned y = 0; y < map.height; ++y)
        {
            for (unsigned x = 0; x < map.width; ++x)
            {
                const auto offset = y * map.width + x;
                if (visited.test(offset) || (visited.any() && seen.test(offset)))
                {
                    put(x, y, place);
                    tiles[offset]->show_symbol = visited.test(offset);
                }
            }
        }
        return tiles;
    }
    if (area != 0)
    {
        return tiles;
    }

    for (const auto &site : shops)
    {
        if (site.archive == "GEO3.DAX" && site.record == 0)
        {
            for (const auto &[x, y] : site.markers)
            {
                put(x, y, {shop, site.name, site.shopkeeper, false});
            }
        }
    }
    for (const auto &site : temples)
    {
        if (site.archive == "GEO3.DAX" && site.record == 0)
        {
            for (const auto &[x, y] : site.markers)
            {
                put(x, y, {temple, site.name, {}, false});
            }
        }
    }

    // The other services in GEO3:0 use common scripts. Group the cells
    // by the actual rooms in the map rather than by shared event IDs.
    const auto mark =
        [&](const Landmark &place, std::initializer_list<std::pair<unsigned, unsigned>> room)
    {
        for (const auto &[x, y] : room)
        {
            put(x, y, place);
        }
    };
    mark({civic, "City Hall", {}, true}, {{4, 4}});
    mark({training, "Training Halls", {}, true}, {{6, 1}, {6, 2}});
    mark({travel, "Passenger Docks", {}, true}, {{11, 1}, {11, 2}});
    mark({travel, "West Gate", {}, true}, {{0, 4}});
    mark({inn, "The Wayfarer's Rest", {}, false}, {{4, 12}, {4, 13}});
    mark({inn, "The Open Lantern", {}, false}, {{6, 12}, {6, 13}});
    mark({inn, "The Westward Inn", {}, false}, {{0, 14}, {1, 14}, {2, 14}});
    mark({tavern, "The Copper Cup", {}, false}, {{10, 8}});
    mark({tavern, "The Lantern and Cask", {}, false}, {{8, 9}});
    mark({tavern, "The Sailor's Table", {}, false}, {{14, 10}, {15, 10}});
    mark({tavern, "The Crooked Oar", {}, false}, {{15, 12}, {15, 13}, {15, 14}});

    // Fill the non-trigger floor cells inside the walls and doors of GEO3:0.
    // Keep these separate from service triggers. The gate and the outer dock
    // marker open onto streets, and the inn shares its footprint with a secret
    // shop, so a flood fill from all triggers would mislabel parts of town.
    struct RoomFloor
    {
        unsigned marker_x, marker_y, x, y;
    };

    static constexpr auto room_floors = std::to_array<RoomFloor>({
        {4, 4, 4, 5},
        {4, 4, 4, 6},   // City Hall
        {6, 1, 6, 0},   // Training Halls
        {11, 1, 12, 1}, // Passenger Docks
        {10, 8, 9, 8},
        {10, 8, 11, 8},
        {10, 8, 9, 9}, // The Copper Cup
        {8, 9, 8, 8},  // The Lantern and Cask
        {11, 3, 9, 4},
        {11, 3, 10, 4},
        {11, 3, 11, 4}, // Temple of Tyr
        {8, 6, 9, 6},
        {8, 6, 10, 6},
        {1, 1, 2, 1},
        {1, 1, 1, 2}, // Temple of Sune
        {0, 12, 0, 13},
        {0, 12, 1, 13},
        {0, 12, 2, 13}, // Temple of Tempus
    });
    std::set<std::string> discovered;
    for (std::size_t i = 0; i < tiles.size(); ++i)
    {
        if (tiles[i] && visited.test(i))
        {
            discovered.insert(tiles[i]->name);
        }
    }
    for (const auto &floor : room_floors)
    {
        if (floor.marker_x >= map.width || floor.marker_y >= map.height || floor.x >= map.width ||
            floor.y >= map.height)
        {
            continue;
        }
        const auto &marker = tiles[floor.marker_y * map.width + floor.marker_x];
        auto &entry = tiles[floor.y * map.width + floor.x];
        if (marker && !entry)
        {
            entry = *marker;
            entry->entrance = false;
            entry->show_symbol = false;
        }
    }
    for (std::size_t i = 0; i < tiles.size(); ++i)
    {
        auto &entry = tiles[i];
        if (!entry)
        {
            continue;
        }
        const bool visited_cell = visited.test(i);
        // Visiting an entrance discloses the building, but another entrance's
        // marker still requires a visit of its own.
        if ((!visited_cell && (!seen.test(i) || entry->entrance)) ||
            !discovered.contains(entry->name))
        {
            entry.reset();
        }
        else if (!visited_cell)
        {
            entry->show_symbol = false;
        }
    }
    return tiles;
}
} // namespace opengold
