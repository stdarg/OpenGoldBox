#include "opengold/minimap_landmarks.h"
#include <algorithm>
#include <array>
#include <initializer_list>
#include <set>
#include <utility>

namespace opengold
{
namespace
{
struct TavernTile
{
    unsigned x, y;
    bool marker{true};
};

constexpr TavernTile copper_cup[]{{10, 8}, {9, 8, false}, {11, 8, false}, {9, 9, false}};
constexpr TavernTile lantern_and_cask[]{{8, 9}, {8, 8, false}};
constexpr TavernTile sailors_table[]{{14, 10}, {15, 10}};
constexpr TavernTile crooked_oar[]{{15, 12}, {15, 13}, {15, 14}};

struct TavernRoom
{
    const char *name;
    std::span<const TavernTile> tiles;
};

constexpr TavernRoom taverns[]{{"The Copper Cup", copper_cup},
                               {"The Lantern and Cask", lantern_and_cask},
                               {"The Sailor's Table", sailors_table},
                               {"The Crooked Oar", crooked_oar}};

struct HallRoom
{
    unsigned x, y;
    TrainingHall hall;
    const char *name;
};

// The rooms where the training script (ECL3.DAX, record 11) offers training:
// events 12, 13, 16 and 17 of GEO3:0.
constexpr auto hall_rooms = std::to_array<HallRoom>({
    {5, 0, TrainingHall::clerics, "Clerics' Hall"},
    {7, 0, TrainingHall::magic_users, "Magic-Users' Hall"},
    {8, 0, TrainingHall::fighters, "Fighters' Hall"},
    {9, 0, TrainingHall::thieves, "Thieves' Hall"},
});

Landmark training_halls(const LandmarkServices &services)
{
    Landmark shared{LandmarkCategory::training, "Training Halls", {}};
    for (const auto &room : hall_rooms)
    {
        // Two halls can train one class, as Pool of Radiance's Fighters' and
        // Clerics' halls both train its Paladins: the shared list names it once.
        for (auto &klass : services.classes_trained(room.hall))
        {
            if (std::ranges::find(shared.classes_trained, klass) == shared.classes_trained.end())
            {
                shared.classes_trained.push_back(std::move(klass));
            }
        }
    }
    return shared;
}

// The harbor master's passages (ECL3.DAX, record 0, at 9C5Ch).
std::vector<std::string> boat_destinations(const LandmarkServices &services)
{
    if (!services.sokal_keep_free)
    {
        return {"Sokal Keep"};
    }
    return {"Sokal Keep", "the east", "the west", "the north side of the bay"};
}
} // namespace

bool in_new_phlan_tavern(unsigned area, unsigned x, unsigned y)
{
    return area == 0 &&
           std::ranges::any_of(taverns,
                               [x, y](const TavernRoom &room)
                               {
                                   return std::ranges::any_of(room.tiles,
                                                              [x, y](const TavernTile &tile)
                                                              {
                                                                  return x == tile.x && y == tile.y;
                                                              });
                               });
}

std::vector<std::optional<Landmark>>
minimap_landmarks(unsigned area, const por::GeoMap &map, const por::MapKnowledge &visited,
                  const por::MapKnowledge &seen, std::span<const ShopSite> shops,
                  std::span<const TempleSite> temples, const LandmarkServices &services)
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
    // Pool of Radiance identifies each area by a unique map record across disks.
    for (const auto &site : shops)
    {
        if (site.record == area)
        {
            for (const auto &[x, y] : site.markers)
            {
                Landmark place{shop, site.name, site.shopkeeper};
                place.shop_type = site.type;
                put(x, y, place);
            }
        }
    }
    for (const auto &site : temples)
    {
        if (site.record == area)
        {
            for (const auto &[x, y] : site.markers)
            {
                put(x, y, {temple, site.name, {}, false});
            }
        }
    }
    if (area != 0)
    {
        for (std::size_t i = 0; i < tiles.size(); ++i)
        {
            if (!visited.test(i))
            {
                tiles[i].reset();
                continue;
            }
            if (area == 20)
            {
                // GEO2:20, events 8 (fortune-teller) and 3 (Ohlo's audience).
                const auto event = map.cells[i].event_number();
                if (event == 8)
                {
                    tiles[i] = Landmark{fortune_teller, "Fortune-teller", {}, true};
                }
                else if (event == 3)
                {
                    tiles[i] = Landmark{ohlo, "Ohlo", {}, true};
                }
            }
        }
        return tiles;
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
    // GEO3:0 event 5 is the guarded bishop's office. Its visit discloses the
    // temple on the map even when the party declines to speak to the bishop.
    mark({temple, "Bishop's Office", {}, true}, {{10, 5}});
    auto halls = training_halls(services);
    halls.entrance = true;
    mark(halls, {{6, 1}, {6, 2}});
    for (const auto &room : hall_rooms)
    {
        Landmark hall{training, room.name, {}};
        hall.classes_trained = services.classes_trained(room.hall);
        put(room.x, room.y, hall);
    }
    Landmark docks{travel, "Passenger Docks", {}, true};
    docks.destinations = boat_destinations(services);
    mark(docks, {{11, 1}, {11, 2}});
    Landmark gate{travel, "West Gate", {}, true};
    gate.destinations = {"Slums"};
    mark(gate, {{0, 4}});
    mark({inn, "The Wayfarer's Rest", {}, false}, {{4, 12}, {4, 13}});
    mark({inn, "The Open Lantern", {}, false}, {{6, 12}, {6, 13}});
    mark({inn, "The Westward Inn", {}, false}, {{0, 14}, {1, 14}, {2, 14}});
    for (const auto &room : taverns)
    {
        for (const auto &tile : room.tiles)
        {
            put(tile.x, tile.y, {tavern, room.name, {}, false, tile.marker});
        }
    }

    // Fill the non-trigger floor cells inside the walls and doors of GEO3:0.
    // Keep these separate from service triggers. The gate and the outer dock
    // marker open onto streets, and the inn shares its footprint with a secret
    // shop, so a flood fill from all triggers would mislabel parts of town.
    struct RoomFloor
    {
        unsigned marker_x, marker_y, x, y;
    };

    static constexpr auto room_floors = std::to_array<RoomFloor>({
        {4, 4, 4, 5},   {4, 4, 4, 6}, // City Hall
        {6, 1, 6, 0},   {6, 1, 7, 1},   {6, 1, 8, 1},   {6, 1, 9, 1},
        {6, 1, 7, 2},   {6, 1, 8, 2},   {6, 1, 9, 2},   // Training Halls' shared rooms
        {11, 1, 12, 1},                                 // Passenger Docks
        {11, 3, 9, 4},  {11, 3, 10, 4}, {11, 3, 11, 4}, // Temple of Tyr
        {8, 6, 9, 6},   {8, 6, 10, 6},  {1, 1, 2, 1},   {1, 1, 1, 2}, // Temple of Sune
        {0, 12, 0, 13}, {0, 12, 1, 13}, {0, 12, 2, 13},               // Temple of Tempus
    });
    std::set<std::string> discovered;
    for (std::size_t i = 0; i < tiles.size(); ++i)
    {
        if (tiles[i] && tiles[i]->show_symbol && visited.test(i))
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
