#include "opengold/minimap_landmarks.h"
#include "test_support.h"
#include <algorithm>
#include <filesystem>
#include <iostream>

using namespace opengold;

namespace
{
using opengold::test::check;

void landmarks_respect_discovery()
{
    const auto catalog = load_shop_data(std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/shops");
    const por::GeoMap map;
    por::MapKnowledge visited, seen;
    const auto cell = [](unsigned x, unsigned y)
    {
        return y * 16 + x;
    };
    const auto landmarks = [&](unsigned area)
    {
        return minimap_landmarks(area, map, visited, seen, catalog.shops, catalog.temples);
    };
    check(std::ranges::none_of(landmarks(0),
                               [](const auto &tile)
                               {
                                   return tile.has_value();
                               }),
          "An undiscovered map shows no names or categories");

    visited.set(cell(9, 13));
    visited.set(cell(8, 12));
    auto found = landmarks(0);
    const auto primary = found[cell(9, 13)];
    check(primary && primary->category == LandmarkCategory::shop &&
              primary->name == "Tessic Arms" && primary->proprietor == "Ilvaran Tessic",
          "The visited armory tile has its stable name and known proprietor");
    check(!found[cell(8, 13)] && !found[cell(8, 12)],
          "Discovering one entrance does not expose another entrance or tint a neighboring room");
    visited.set(cell(8, 13));
    found = landmarks(0);
    check(found[cell(8, 13)] == primary, "Two visited entrances to one shop use the same entry");

    seen.set(cell(9, 4));
    seen.set(cell(9, 5));
    check(!landmarks(0)[cell(9, 4)],
          "A room seen through its doorway does not disclose its service");
    visited.set(cell(8, 4));
    found = landmarks(0);
    const auto &temple_floor = found[cell(9, 4)];
    check(temple_floor && temple_floor->name == "Temple of Tyr" && !temple_floor->show_symbol &&
              !temple_floor->entrance,
          "The visited temple reveals a floor tile without a trigger or duplicated marker");
    check(!found[cell(10, 4)] && !found[cell(9, 5)],
          "Unknown temple tiles and the adjacent street are not highlighted");

    visited.set();
    found = landmarks(0);
    check(found[cell(11, 3)]->category == LandmarkCategory::temple &&
              found[cell(11, 3)]->name == "Temple of Tyr" &&
              found[cell(4, 4)]->category == LandmarkCategory::civic &&
              found[cell(6, 1)]->category == LandmarkCategory::training &&
              found[cell(0, 4)]->category == LandmarkCategory::travel,
          "Temple, civic, training and travel categories use their own tiles");
    check(found[cell(4, 12)]->category == LandmarkCategory::inn &&
              found[cell(4, 13)] == found[cell(4, 12)] &&
              found[cell(6, 12)]->name != found[cell(4, 12)]->name &&
              found[cell(15, 14)]->category == LandmarkCategory::tavern,
          "Taverns and inns have separate categories, with rooms grouped within each location");
    check(!landmarks(20)[cell(9, 13)] &&
              landmarks(8)[cell(9, 13)]->category == LandmarkCategory::civic &&
              landmarks(11)[cell(9, 13)]->category == LandmarkCategory::training,
          "Changing districts does not carry New Phlan landmarks into the new map");
}
} // namespace

int main()
{
    try
    {
        landmarks_respect_discovery();
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
