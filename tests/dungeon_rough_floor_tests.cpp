// Curse of the Azure Bonds', Gateway to the Savage Frontier's and Champions
// of Krynn's rough dungeon floor (#892), as each title's combatst.pas
// DecorateCell lays it: on the squares their GEO maps flag, with set dice, and
// in a fight under the original rules, where it costs 2 to enter and lifts
// the eye of one standing on it over a wall.
#include "opengold/campaign_party.h"
#include "opengold/campaign_session.h"
#include "opengold/character_creator.h"
#include "opengold/dungeon_battlefield.h"
#include "opengold/map_catalog.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "opengold/vga_picture.h"
#include "installed_games.h"
#include "original_creation_support.h"
#include "test_support.h"
#include "tour_access.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{
using namespace opengold;
using por::DungeonBattlefield;
using por::GeoMap;
using rules::Cell;
using test::check;

constexpr std::uint8_t floor_tile = 22, rough_tile = 34, rough_edge_tile = 35;

// Set numbers in turn, then one that roughens nothing; it counts the rolls.
class Dice
{
  public:
    explicit Dice(std::deque<int> set = {}, int otherwise = 10)
        : set_(std::move(set)), otherwise_(otherwise)
    {
    }

    int operator()(int count, int sides)
    {
        check(count == 1 && sides == 10, "Rough floor rolls one d10 at a time");
        ++rolls_;
        if (set_.empty())
        {
            return otherwise_;
        }
        const int value = set_.front();
        set_.pop_front();
        return value;
    }

    [[nodiscard]] int rolls() const noexcept
    {
        return rolls_;
    }

  private:
    std::deque<int> set_;
    int otherwise_;
    int rolls_{};
};

// The field around the party's square as `game` lays it while `script` runs.
DungeonBattlefield field_of(const GeoMap &map, Cell party, GoldBoxGame game, Dice &dice,
                            unsigned script = 1, bool underwater = false)
{
    return por::dungeon_battlefield(map, static_cast<unsigned>(party.x),
                                    static_cast<unsigned>(party.y),
                                    por::rough_floor(game, script, underwater,
                                                     [&dice](int count, int sides)
                                                     {
                                                         return dice(count, sides);
                                                     }));
}

std::uint8_t tile(const DungeonBattlefield &field, Cell cell)
{
    return field.tiles.at(static_cast<std::size_t>(cell.y * field.geometry.width + cell.x));
}

std::set<Cell> squares_showing(const DungeonBattlefield &field, std::uint8_t shown)
{
    std::set<Cell> found;
    for (int y = 0; y < field.geometry.height; ++y)
    {
        for (int x = 0; x < field.geometry.width; ++x)
        {
            if (tile(field, {x, y}) == shown)
            {
                found.insert({x, y});
            }
        }
    }
    return found;
}

bool shows_rough_floor(const DungeonBattlefield &field)
{
    return std::ranges::any_of(field.tiles,
                               [](std::uint8_t shown)
                               {
                                   return shown == rough_tile || shown == rough_edge_tile;
                               });
}

// A map record from the title's own files, or nothing when they are not here.
std::optional<GeoMap> shipped_map(GoldBoxGame game, std::uint8_t record)
{
    const auto folder = test::installed_game_folder(game);
    if (folder.empty())
    {
        std::cout << game_title(game) << "'s files are not here; its maps are not checked.\n";
        return std::nullopt;
    }
    return por::MapCatalog::load(folder).find({"GEO2.DAX", record})->get();
}

// The map with every event byte cleared but the one square's, so only that
// square's block can roughen.
GeoMap only_event_at(GeoMap map, Cell kept, std::optional<std::uint8_t> event = {})
{
    const auto kept_index = static_cast<std::size_t>(kept.y * 16 + kept.x);
    for (std::size_t index = 0; index < map.cells.size(); ++index)
    {
        if (index != kept_index)
        {
            map.cells[index].event_raw = 0;
        }
    }
    if (event)
    {
        map.cells[kept_index].event_raw = *event;
    }
    return map;
}

// The issue's example squares, zero-based, and what each block shows when
// every d10 rolls 1: the party's square's block starts at column 21, row 10,
// and its six middle spots (two across, three down, skewed a column east a
// row down) leave three on squares the next block has not yet drawn.
struct Example
{
    GoldBoxGame game;
    std::uint8_t record;
    Cell square;
    int rolls;
    std::set<Cell> edge;
};

const std::vector<Example> &examples()
{
    static const std::vector<Example> all{
        // A wall to the north: no floor above the first spot.
        {GoldBoxGame::curse_of_the_azure_bonds,
         4,
         {7, 8},
         6,
         {{24, 12}, {26, 12}, {25, 13}, {26, 14}}},
        // Walls east and south: open floor all round the first spot.
        {GoldBoxGame::gateway_to_the_savage_frontier,
         1,
         {1, 1},
         7,
         {{25, 11}, {24, 12}, {26, 12}, {25, 13}, {26, 14}}},
        // Walls north and west: the west wall runs diagonally beside both spots.
        {GoldBoxGame::champions_of_krynn, 64, {11, 8}, 3, {{26, 12}}},
    };
    return all;
}

// Each title's example square roughens alone, as its DecorateCell does, the
// rest of the field as it was.
void the_example_squares_roughen()
{
    const std::set<Cell> rough{{25, 12}, {26, 13}};
    for (const auto &example : examples())
    {
        const auto map = shipped_map(example.game, example.record);
        if (!map)
        {
            continue;
        }
        const std::string title(game_title(example.game));
        const auto event = map->at(static_cast<unsigned>(example.square.x),
                                   static_cast<unsigned>(example.square.y))
                               .event_raw;
        const bool flagged = example.game == GoldBoxGame::gateway_to_the_savage_frontier
                                 ? event == 0x80
                                 : (event & 0x40) != 0;
        check(flagged, title + ": the example square's event byte calls for rough floor");
        const auto alone = only_event_at(*map, example.square);
        Dice failing, rolling_ones({}, 1);
        const auto plain = field_of(alone, example.square, example.game, failing);
        const auto roughened = field_of(alone, example.square, example.game, rolling_ones);
        check(failing.rolls() == 3, title + ": only the three spots its block has drawn roll");
        check(rolling_ones.rolls() == example.rolls,
              title + ": each plain floor square beside a rough spot rolls too");
        check(squares_showing(roughened, rough_tile) == rough,
              title + ": the first two spots show terrain 26's tile 34; the third is by then "
                      "terrain 27");
        check(squares_showing(roughened, rough_edge_tile) == example.edge,
              title + ": the plain floor beside them shows terrain 27's tile 35");
        check(!shows_rough_floor(plain), title + ": with no roll of 5 or under, no rough floor");
        for (const auto &changed : rough)
        {
            check(tile(plain, changed) == floor_tile, title + ": rough floor lies on plain floor");
        }
        auto unchanged = roughened.tiles;
        for (int y = 0; y < 25; ++y)
        {
            for (int x = 0; x < 50; ++x)
            {
                if (rough.contains({x, y}) || example.edge.contains({x, y}))
                {
                    unchanged[static_cast<std::size_t>(y * 50 + x)] = tile(plain, {x, y});
                }
            }
        }
        check(unchanged == plain.tiles, title + ": nothing else on the field changes");
    }
}

// A d10 of 5 roughens a spot and 6 does not; 9 roughens a square beside it
// and 10 does not. A spot already terrain 27 rolls no more.
void the_dice_decide_each_square()
{
    const auto &curse = examples().front();
    const auto map = shipped_map(curse.game, curse.record);
    if (!map)
    {
        return;
    }
    Dice dice({6, 5, 10, 9, 10, 6});
    const auto field = field_of(only_event_at(*map, curse.square), curse.square, curse.game, dice);
    check(dice.rolls() == 6, "Two spots fail, one succeeds and its three plain neighbours roll");
    check(squares_showing(field, rough_tile) == std::set<Cell>{{26, 13}},
          "Only the spot that rolled 5 is rough");
    check(squares_showing(field, rough_edge_tile) == std::set<Cell>{{26, 14}},
          "Only the neighbour that rolled 9 is terrain 27");
}

// Curse and Champions roughen a square whose event byte has bit 40h; Gateway
// one whose byte is 80h exactly.
void the_event_byte_decides()
{
    for (const auto &example : examples())
    {
        const auto map = shipped_map(example.game, example.record);
        if (!map)
        {
            continue;
        }
        const std::string title(game_title(example.game));
        const bool gateway = example.game == GoldBoxGame::gateway_to_the_savage_frontier;
        for (const std::uint8_t event : std::array<std::uint8_t, 4>{0x40, 0x80, 0xC0, 0x00})
        {
            Dice dice;
            (void)field_of(only_event_at(*map, example.square, event), example.square, example.game,
                           dice);
            const bool roughens = gateway ? event == 0x80 : (event & 0x40) != 0;
            check((dice.rolls() > 0) == roughens,
                  title + ": event byte " + std::to_string(event) +
                      (roughens ? " roughens the floor" : " leaves the floor plain"));
        }
    }
}

// On Curse's map a square whose event lacks bit 40h, and a flagged square
// with a doorway, keep their plain floor though every d10 rolls 1.
void unflagged_squares_and_doorways_stay_plain()
{
    const auto &curse = examples().front();
    const auto map = shipped_map(curse.game, curse.record);
    if (!map)
    {
        return;
    }
    const auto &unflagged = map->at(6, 8);
    check((unflagged.event_raw & 0x40) == 0 && unflagged.walls[0] && unflagged.doors[0] == 0,
          "Curse's (6,8) is walled to the north and unflagged");
    const auto &doorway = map->at(5, 9);
    check((doorway.event_raw & 0x40) != 0 && doorway.walls[3] && doorway.doors[3] != 0,
          "Curse's (5,9) is flagged and has a doorway to the west");
    Dice rolling_ones({}, 1);
    const auto field = field_of(*map, curse.square, curse.game, rolling_ones);
    check(tile(field, {25, 12}) == rough_tile, "The party's flagged square roughens");
    for (const auto spot : {Cell{19, 12}, Cell{20, 12}, Cell{20, 13}})
    {
        check(tile(field, spot) == floor_tile, "The unflagged square's spots stay plain");
    }
    for (const auto spot : {Cell{18, 17}, Cell{19, 17}, Cell{19, 18}})
    {
        check(tile(field, spot) == floor_tile, "The doorway's spots stay plain");
    }
}

// A made-up map: the party's square flagged with the walls given, the rest
// open and unflagged.
GeoMap walled_square(std::array<std::uint8_t, 4> walls, std::array<std::uint8_t, 4> doors = {})
{
    GeoMap map;
    auto &square = map.cells[8 * 16 + 8];
    square.walls = walls;
    square.doors = doors;
    square.event_raw = 0x40;
    return map;
}

// A square is enclosed with a wall, no doorway, and no two opposite walls
// unless all four are walls.
void only_enclosed_squares_roughen()
{
    const struct
    {
        std::array<std::uint8_t, 4> walls, doors;
        bool roughens;
        const char *what;
    } cases[]{
        {{0, 0, 0, 0}, {}, false, "An open square stays plain"},
        {{1, 0, 0, 0}, {}, true, "A square walled on one side roughens"},
        {{1, 1, 0, 0}, {}, true, "A corner roughens"},
        {{1, 0, 1, 0}, {}, false, "A corridor between two walls stays plain"},
        {{0, 1, 0, 1}, {}, false, "A corridor running north stays plain"},
        {{1, 1, 1, 0}, {}, false, "A dead end stays plain"},
        {{1, 1, 1, 1}, {}, true, "A square walled all round roughens"},
        {{1, 1, 0, 0}, {0, 2, 0, 0}, false, "A corner with a doorway stays plain"},
    };

    for (const auto &each : cases)
    {
        Dice dice;
        (void)field_of(walled_square(each.walls, each.doors), {8, 8},
                       GoldBoxGame::curse_of_the_azure_bonds, dice);
        check((dice.rolls() > 0) == each.roughens, each.what);
    }
}

// Gateway skips the decoration underwater; off the map each title reads the
// square at the far edge unless the running script is one it exempts.
void underwater_and_off_the_map()
{
    const auto &gateway = examples()[1];
    const auto map = shipped_map(gateway.game, gateway.record);
    if (map)
    {
        Dice dice({}, 1);
        const auto underwater = field_of(*map, gateway.square, gateway.game, dice, 1, true);
        check(dice.rolls() == 0 && !shows_rough_floor(underwater) &&
                  underwater.geometry.move_cost.empty(),
              "Gateway lays no rough floor underwater");
        // The party stands on row 1, so the field's top five rows are the
        // row above the map, walled all round, with row 15's events.
        const auto top_rows_rough = [&](unsigned script)
        {
            Dice rolling_ones({}, 1);
            const auto field = field_of(*map, gateway.square, gateway.game, rolling_ones, script);
            const auto rough = squares_showing(field, rough_tile);
            return std::ranges::any_of(rough,
                                       [](Cell cell)
                                       {
                                           return cell.y < 5;
                                       });
        };
        check(top_rows_rough(1), "Off the map Gateway reads row 15's events");
        check(!top_rows_rough(0), "With no script running it reads none there");
    }
    check(!por::rough_floor(GoldBoxGame::curse_of_the_azure_bonds, 10, false, {})
                  .off_map_events_wrap &&
              por::rough_floor(GoldBoxGame::curse_of_the_azure_bonds, 11, false, {})
                  .off_map_events_wrap,
          "Curse's script 10 reads no event off the map");
    check(!por::rough_floor(GoldBoxGame::champions_of_krynn, 80, false, {}).off_map_events_wrap &&
              por::rough_floor(GoldBoxGame::champions_of_krynn, 10, false, {}).off_map_events_wrap,
          "Champions' script 80 reads no event off the map");
    check(por::rough_floor(GoldBoxGame::pool_of_radiance, 1, false, {}).event ==
                  por::RoughFloorEvent::none &&
              por::rough_floor(GoldBoxGame::champions_of_krynn, 1, true, {}).event ==
                  por::RoughFloorEvent::bit_40h,
          "Pool of Radiance has no rough floor; only Gateway minds being underwater");
}

// The field carries the terrain table: rough floor costs 2 and stands the eye
// 2 high, a wall costs 255 and stands 2 high, other floor 1. A title without
// rough floor leaves the costs to the terrain.
void the_field_carries_the_terrain_table()
{
    Dice rolling_ones({}, 1);
    const auto field = field_of(walled_square({1, 0, 0, 0}), {8, 8},
                                GoldBoxGame::curse_of_the_azure_bonds, rolling_ones);
    const auto at = [&](Cell cell)
    {
        const auto index = static_cast<std::size_t>(cell.y * 50 + cell.x);
        const auto &board = field.geometry;
        return std::array<int, 3>{board.move_cost.at(index), board.clearance.at(index),
                                  board.blocking.at(index)};
    };
    check(at({25, 12}) == std::array{2, 2, 0}, "Terrain 26 costs 2 and has clearance 2");
    check(at({26, 12}) == std::array{1, 1, 0}, "Terrain 27 costs 1 and has clearance 1");
    check(at({23, 12}) == std::array{1, 1, 0}, "Plain floor costs 1 and has clearance 1");
    check(at({24, 10}) == std::array{255, 1, 2}, "A wall costs 255 and blocks at 2");
    Dice unused;
    const auto pool =
        field_of(walled_square({1, 0, 0, 0}), {8, 8}, GoldBoxGame::pool_of_radiance, unused);
    check(pool.geometry.move_cost.empty() && pool.geometry.clearance.empty() && unused.rolls() == 0,
          "Pool of Radiance's dungeon field is as it was");
}

struct Placed
{
    std::string name;
    rules::Side side;
    Cell cell;
    original::Combatant numbers;
};

original::Combatant creature(int hit_points)
{
    original::Combatant numbers;
    numbers.hit_points = numbers.max_hit_points = hit_points;
    numbers.attacks[0] = {2, 1, 2, 0};
    return numbers;
}

original::Combatant archer()
{
    auto numbers = creature(50);
    original::Missile bow;
    bow.range = 7;
    bow.rate_per_two_rounds = 4;
    bow.loaded = true;
    bow.quantity = 10;
    numbers.missile = bow;
    return numbers;
}

// A fight on the field under the title's original rules. Each title's rules
// module outlives every fight.
std::unique_ptr<rules::CombatSession>
fight_on(const DungeonBattlefield &field, const std::vector<Placed> &placed,
         GoldBoxGame game = GoldBoxGame::curse_of_the_azure_bonds)
{
    static std::map<GoldBoxGame, std::unique_ptr<rules::RulesModule>> modules;
    auto &module = modules[game];
    if (!module)
    {
        original::Content content;
        content.game = game;
        module = original::rules_module(std::move(content));
    }
    rules::Encounter encounter;
    encounter.battlefield = field.geometry;
    rules::EntityId id = 1;
    for (const auto &each : placed)
    {
        rules::Participant participant;
        participant.id = id++;
        participant.name = each.name;
        participant.definition = each.side == rules::Side::party ? "member" : "monster";
        participant.side = each.side;
        participant.cell = each.cell;
        participant.character_profile = each.numbers.encode();
        encounter.participants.push_back(std::move(participant));
    }
    return module->create(std::move(encounter), 7);
}

const rules::CombatantView &view_of(const rules::Snapshot &state, std::string_view name)
{
    return *std::ranges::find_if(state.combatants,
                                 [name](const rules::CombatantView &view)
                                 {
                                     return view.name == name;
                                 });
}

std::optional<rules::Command> offered(const rules::CombatSession &session, std::string_view verb,
                                      std::optional<Cell> destination = {})
{
    for (const auto &command : session.legal_commands())
    {
        if (command.verb == verb && (!destination || command.destination == *destination))
        {
            return command;
        }
    }
    return std::nullopt;
}

// The others end their turns until the named creature's comes.
void until_turn_of(rules::CombatSession &session, std::string_view name)
{
    for (int turn = 0; turn < 20; ++turn)
    {
        const auto state = session.snapshot();
        if (view_of(state, name).id == state.actor)
        {
            return;
        }
        const auto end = offered(session, "end");
        check(end && session.submit(*end), "The others end their turns");
    }
    check(false, std::string(name) + "'s turn comes");
}

// What each step costs the walker, in feet, along the way from `start`.
std::vector<int> step_costs(const DungeonBattlefield &field, Cell start,
                            const std::vector<Cell> &steps,
                            GoldBoxGame game = GoldBoxGame::curse_of_the_azure_bonds)
{
    const auto session = fight_on(field,
                                  {{"Walker", rules::Side::party, start, creature(50)},
                                   {"Kobold", rules::Side::opposition, {45, 22}, creature(50)}},
                                  game);
    until_turn_of(*session, "Walker");
    std::vector<int> costs;
    for (const auto step : steps)
    {
        const int before = view_of(session->snapshot(), "Walker").movement_feet;
        const auto move = offered(*session, "move", step);
        check(move && session->submit(*move), "The walker steps on");
        costs.push_back(before - view_of(session->snapshot(), "Walker").movement_feet);
    }
    return costs;
}

bool shoots_from(const DungeonBattlefield &field, Cell archer_at, Cell target,
                 GoldBoxGame game = GoldBoxGame::curse_of_the_azure_bonds)
{
    const auto session = fight_on(field,
                                  {{"Archer", rules::Side::party, archer_at, archer()},
                                   {"Ogre", rules::Side::opposition, target, creature(1000)}},
                                  game);
    until_turn_of(*session, "Archer");
    return offered(*session, "ranged").has_value();
}

// Death Knights' and Secret's rough floor (their combatst.pas, DecorateCell
// and BuildDungeonArena): Curse's gates and dice, drawn with their own tiles
// from their own terrain tables (gdconsts.pas), terrain 26 costing 2 with
// clearance 2 in Death Knights and a plain step in Secret.
struct LaterTitle
{
    GoldBoxGame game;
    std::uint8_t record;
    Cell square;
    std::uint8_t rough, rough_edge;
    int rough_cost;
};

const std::vector<LaterTitle> &later_titles()
{
    static const std::vector<LaterTitle> all{
        // Flagged (event DCh), a wall to the east with a door in it.
        {GoldBoxGame::death_knights_of_krynn, 50, {12, 8}, 38, 39, 2},
        // Flagged (event C0h), walls north and west, a door in the west.
        {GoldBoxGame::secret_of_the_silver_blades, 48, {10, 2}, 25, 26, 1},
    };
    return all;
}

// The square and its neighbours with their door bytes cleared, so the doors
// beside the square become plain walls.
GeoMap without_doors_around(GeoMap map, Cell square)
{
    for (const auto cell : {square, Cell{square.x, square.y - 1}, Cell{square.x + 1, square.y},
                            Cell{square.x, square.y + 1}, Cell{square.x - 1, square.y}})
    {
        if (cell.x >= 0 && cell.y >= 0 && cell.x < 16 && cell.y < 16)
        {
            map.cells[static_cast<std::size_t>(cell.y * 16 + cell.x)].doors = {};
        }
    }
    return map;
}

// The field with the title's rough floor tiles shown as Curse's.
std::vector<std::uint8_t> as_curse_shows(std::vector<std::uint8_t> tiles, const LaterTitle &title)
{
    for (auto &shown : tiles)
    {
        shown = shown == title.rough        ? rough_tile
                : shown == title.rough_edge ? rough_edge_tile
                                            : shown;
    }
    return tiles;
}

// In the shipped maps every square flagged for rough floor has a door in its
// walls, so it stays plain; with the doors made walls it roughens as Curse's
// would, in the title's tiles, and both dice bounds hold.
void later_titles_roughen_like_curse()
{
    for (const auto &title : later_titles())
    {
        const auto map = shipped_map(title.game, title.record);
        if (!map)
        {
            continue;
        }
        const std::string name(game_title(title.game));
        const auto &square =
            map->at(static_cast<unsigned>(title.square.x), static_cast<unsigned>(title.square.y));
        check((square.event_raw & 0x40) != 0 && std::ranges::any_of(square.doors,
                                                                    [](std::uint8_t door)
                                                                    {
                                                                        return door != 0;
                                                                    }),
              name + ": the example square is flagged and has a door");
        const auto alone = only_event_at(*map, title.square);
        Dice shipped_dice({}, 1);
        const auto shipped = field_of(alone, title.square, title.game, shipped_dice);
        check(shipped_dice.rolls() == 0 && squares_showing(shipped, title.rough).empty(),
              name + ": a square with a doorway keeps its plain floor");

        const auto walled = without_doors_around(alone, title.square);
        Dice rolling_ones({}, 1), curse_ones({}, 1), failing;
        const auto roughened = field_of(walled, title.square, title.game, rolling_ones);
        const auto as_curse =
            field_of(walled, title.square, GoldBoxGame::curse_of_the_azure_bonds, curse_ones);
        const auto plain = field_of(walled, title.square, title.game, failing);
        check(squares_showing(roughened, title.rough) == std::set<Cell>{{25, 12}, {26, 13}},
              name + ": with walls for doors the first two spots show terrain 26");
        check(!squares_showing(roughened, title.rough_edge).empty(),
              name + ": the plain floor beside them shows terrain 27");
        check(as_curse_shows(roughened.tiles, title) == as_curse.tiles &&
                  rolling_ones.rolls() == curse_ones.rolls(),
              name + ": its rough floor lies where Curse's would, with as many rolls");
        check(failing.rolls() == 3 && squares_showing(plain, title.rough).empty() &&
                  squares_showing(plain, title.rough_edge).empty(),
              name + ": with no roll of 5 or under, no rough floor");

        // The second spot's neighbours roll north, east, south and west; the
        // next block's floor covers the east one.
        Dice bounds({6, 5, 9, 10, 10, 10});
        const auto bounded = field_of(walled, title.square, title.game, bounds);

        check(squares_showing(bounded, title.rough) == std::set<Cell>{{26, 13}} &&
                  squares_showing(bounded, title.rough_edge) == std::set<Cell>{{26, 12}},
              name + ": 5 roughens a spot and 6 does not; 9 roughens beside it and 10 does not");

        for (const std::uint8_t event : std::array<std::uint8_t, 4>{0x40, 0x80, 0xC0, 0x00})
        {
            Dice dice;
            (void)field_of(only_event_at(walled, title.square, event), title.square, title.game,
                           dice);
            check((dice.rolls() > 0) == ((event & 0x40) != 0),
                  name + ": event byte " + std::to_string(event) + " decides by bit 40h");
        }
    }
    for (const auto game :
         {GoldBoxGame::death_knights_of_krynn, GoldBoxGame::secret_of_the_silver_blades})
    {
        check(!por::rough_floor(game, 80, false, {}).off_map_events_wrap &&
                  !por::rough_floor(game, 0, false, {}).off_map_events_wrap &&
                  por::rough_floor(game, 10, false, {}).off_map_events_wrap,
              std::string(game_title(game)) + ": scripts 0 and 80 read no event off the map");
    }
}

// Terrain 26 costs what each title's table says through an original-rules
// fight; an unflagged square's floor costs a plain step.
void later_titles_rough_floor_in_a_fight()
{
    auto map = walled_square({1, 0, 0, 0});
    map.cells[8 * 16 + 9].walls = {1, 0, 0, 0};
    for (const auto &title : later_titles())
    {
        const std::string name(game_title(title.game));
        Dice rolling_ones({}, 1);
        const auto field = field_of(map, {8, 8}, title.game, rolling_ones);
        check(tile(field, {25, 12}) == title.rough && tile(field, {24, 12}) == title.rough_edge &&
                  tile(field, {31, 12}) == floor_tile,
              name + ": the flagged square roughens; the unflagged one does not");
        check(step_costs(field, {23, 12}, {{24, 12}, {25, 12}}, title.game) ==
                  std::vector{5, 5 * title.rough_cost},
              name + ": terrain 27 costs a plain step, terrain 26 its table's cost");
        check(step_costs(field, {30, 12}, {{31, 12}}, title.game) == std::vector{5},
              name + ": the unflagged square's floor costs a plain step");
        check(shoots_from(field, {26, 13}, {26, 7}, title.game) == (title.rough_cost == 2),
              name + ": from terrain 26 the archer sees over the wall only with clearance 2");
    }
}

// An archive of the title's files, its name in any case.
std::vector<std::uint8_t> archive_bytes(const std::filesystem::path &folder, std::string name)
{
    for (const auto &file : std::filesystem::directory_iterator(folder))
    {
        auto found = file.path().filename().string();
        std::ranges::transform(found, found.begin(),
                               [](unsigned char c)
                               {
                                   return static_cast<char>(std::toupper(c));
                               });
        if (found == name)
        {
            std::ifstream input(file.path(), std::ios::binary);
            return {std::istreambuf_iterator<char>(input), {}};
        }
    }
    throw std::runtime_error(name + " is missing");
}

// The first `count` tiles of a DUNGCOM record as the title's original
// draws them: EGA icons, or a 256-color strip in the colors it sets.
std::vector<Image> dungcom_tiles(std::span<const std::uint8_t> archive, std::uint8_t record,
                                 std::size_t count, bool vga)
{
    std::vector<Image> tiles;
    if (vga)
    {
        const auto picture = decode_vga_picture(*decode_dax_record(archive, record));
        const auto colors = vga_color_table(picture->palette);
        for (std::size_t frame = 0; frame < count; ++frame)
        {
            tiles.push_back(vga_rgba(picture->frames.at(frame), colors));
        }
        return tiles;
    }
    for (std::size_t frame = 0; frame < count; ++frame)
    {
        tiles.push_back(
            decode_ega_combat_icon(archive, record, static_cast<std::uint8_t>(frame)).image);
    }
    return tiles;
}

bool same_pixels(const std::vector<Image> &first, const std::vector<Image> &second)
{
    return std::ranges::equal(first, second,
                              [](const Image &one, const Image &other)
                              {
                                  return one.width == other.width && one.height == other.height &&
                                         one.rgba == other.rgba;
                              });
}

// Each later title's indoor fights draw the tiles its LoadCombatTileSet loads
// (combatst.pas): DUNGCOM record 1's in the EGA titles, with RANDCOM's first
// two frames drawing Curse's, Gateway's and Champions' rough floor; the
// record of the area's first wall set in Pools of Darkness and, while its
// scripts name none in cell 52h, Treasures. Every tile a field lays has its
// art, but Death Knights' rough floor, whose slots it never loads.
void each_title_draws_its_indoor_tiles()
{
    const struct
    {
        GoldBoxGame game;
        std::size_t tiles;
    } titles[]{
        {GoldBoxGame::curse_of_the_azure_bonds, 40},
        {GoldBoxGame::gateway_to_the_savage_frontier, 40},
        {GoldBoxGame::champions_of_krynn, 40},
        {GoldBoxGame::death_knights_of_krynn, 25},
        {GoldBoxGame::secret_of_the_silver_blades, 30},
        {GoldBoxGame::pools_of_darkness, 25},
        {GoldBoxGame::treasures_of_the_savage_frontier, 25},
    };

    for (const auto &title : titles)
    {
        const auto folder = test::installed_game_folder(title.game);
        const std::string name(game_title(title.game));
        if (folder.empty())
        {
            std::cout << name << "'s files are not here; its indoor tiles are not checked.\n";
            continue;
        }
        const auto session = load_campaign(folder, title.game);
        const auto dungcom = archive_bytes(folder, "DUNGCOM.DAX");
        const auto &town = *session.resources();
        const bool vga = title.game == GoldBoxGame::pools_of_darkness ||
                         title.game == GoldBoxGame::treasures_of_the_savage_frontier;
        const bool randcom = title.tiles == 40;
        unsigned drawn = 0;
        for (const auto &[id, district] : town.districts)
        {
            const auto &art = district->terrain_art;
            if (vga && art.empty())
            {
                continue;
            }
            ++drawn;
            check(art.size() == title.tiles, name + ": a district has its indoor tiles");
            const auto record = static_cast<std::uint8_t>(vga ? district->pieces[0] : 1);
            const auto from_dungcom = static_cast<std::ptrdiff_t>(
                title.game == GoldBoxGame::secret_of_the_silver_blades ? 30 : 25);
            const std::vector<Image> drawn_from(art.begin(), art.begin() + from_dungcom);
            check(same_pixels(drawn_from, dungcom_tiles(dungcom, record, drawn_from.size(), vga)),
                  name + ": its walls and floor are DUNGCOM record " + std::to_string(record) +
                      "'s");
            if (randcom)
            {
                check(art[34].rgba == town.wilderness_art.at(34).rgba &&
                          art[35].rgba == town.wilderness_art.at(35).rgba,
                      name + ": RANDCOM's first two frames draw the rough floor");
            }
            Dice rolling_ones({}, 1);
            const auto field = por::dungeon_battlefield(
                *district->map, 8, 8, por::rough_floor(title.game, 1, false, rolling_ones));
            const auto rough = por::rough_floor(title.game, 1, false, {});
            check(std::ranges::all_of(field.tiles,
                                      [&](std::uint8_t shown)
                                      {
                                          const bool unloaded =
                                              title.game == GoldBoxGame::death_knights_of_krynn &&
                                              (shown == rough.rough.tile ||
                                               shown == rough.rough_edge.tile);
                                          return unloaded || shown < art.size();
                                      }),
                  name + ": every tile its field lays has art");
        }
        check(drawn > 0, name + ": its areas draw their indoor fights");
    }
}

// A fighter's party in Treasures, made under its original rules, that has
// played its opening; none without Treasures' files.
struct TreasuresParty
{
    por::RolfTourSession session;
    std::shared_ptr<CampaignParty> party;
    MemberId fighter{};
};

// Plays the script on until the party may move or a fight stops it, taking
// the first choice of each menu (ATTACK before FLEE) and leaving any treasure.
void settle(por::RolfTourSession &session)
{
    for (int step = 0; step < 400 && !session.can_leave(); ++step)
    {
        const auto &shown = session.snapshot();
        if (shown.phase == por::TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (shown.phase == por::TourPhase::awaiting_continue)
        {
            check(session.choose(shown.continue_ticket, 0), "The words go on");
        }
        else if (shown.phase == por::TourPhase::treasure)
        {
            check(session.leave_treasure(shown.continue_ticket), "The party leaves the pile");
        }
        else
        {
            return;
        }
    }
}

std::optional<TreasuresParty> treasures_party()
{
    const auto game = GoldBoxGame::treasures_of_the_savage_frontier;
    const auto folder = test::installed_game_folder(game);
    if (folder.empty())
    {
        return std::nullopt;
    }

    TreasuresParty town{load_campaign(folder, game), nullptr, {}};
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    town.party = std::make_shared<CampaignParty>(
        original::rules_module(load_original_content(folder, game)), creation);
    CharacterCreator creator(creation, 80);
    creator.select(rules::CreationField::race, "human");
    creator.select(rules::CreationField::character_class, "fighter");
    creator.name("Fighter");
    test::walk_original_creation(creator);
    town.fighter = town.party->add_pc(creator.create_character());
    town.session.campaign_party(town.party);
    settle(town.session);
    check(town.session.can_leave(), "Treasures' opening ends with the party free to move");
    return town;
}

// The tiles of the fight under way, which the party then wins.
std::vector<Image> win_fight(TreasuresParty &town, const std::string &what)
{
    auto &session = town.session;
    (void)session.start_encounter();
    check(session.snapshot().phase == por::TourPhase::combat && session.pending_encounter(),
          what + " starts: " + session.snapshot().diagnostic);
    auto tiles = session.pending_encounter()->terrain_art;

    rules::Snapshot won;
    won.identity = town.party->identity();
    won.outcome = rules::Outcome::victory;
    rules::CombatantView fighter;
    fighter.id = town.fighter;
    fighter.side = rules::Side::party;
    fighter.hit_points = town.party->member(town.fighter).vitals.hit_points;
    fighter.persistent = town.party->member(town.fighter).vitals;
    won.combatants.push_back(fighter);
    for (const auto &enemy : session.pending_encounter()->enemies)
    {
        rules::CombatantView fallen;
        fallen.id = enemy.id;
        fallen.side = rules::Side::opposition;
        fallen.dead = true;
        won.combatants.push_back(fallen);
    }
    check(session.resolve_combat(won), "The party wins " + what);
    settle(session);
    check(session.can_leave(), what + "'s script ends: " + session.snapshot().dialogue);
    return tiles;
}

// The tiles of the fight `script` starts from `address`.
std::vector<Image> fight_tiles(TreasuresParty &town, unsigned script, std::uint32_t address,
                               const std::string &what)
{
    test::TourAccess::run_from(town.session, script, address);
    settle(town.session);
    return win_fight(town, what);
}

// Treasures' fights indoors draw the DUNGCOM record their script names in cell
// 52h (combatst.pas LoadCombatTileSet reads game state 51h, combatWallSet;
// the script memory counts from 1), read as each fight begins: map 27's
// fights draw record 2 once a square of its script switches to it and 4 when
// another switches back. An area whose first wall set DUNGCOM lacks (map 16)
// draws the record its script names too.
void treasures_fights_draw_the_tiles_their_script_names()
{
    auto town = treasures_party();
    if (!town)
    {
        std::cout << "Treasures' files are not here; its fights' tiles are not checked.\n";
        return;
    }

    const auto dungcom = archive_bytes(
        test::installed_game_folder(GoldBoxGame::treasures_of_the_savage_frontier), "DUNGCOM.DAX");
    const auto record = [&dungcom](std::uint8_t id)
    {
        return dungcom_tiles(dungcom, id, 25, true);
    };
    const auto draws =
        [&](const std::vector<Image> &tiles, std::uint8_t id, const std::string &what)
    {
        check(tiles.size() == 25 && same_pixels(tiles, record(id)),
              what + " draws DUNGCOM record " + std::to_string(id));
    };
    constexpr por::EclAddress combat_tile_set{0x52};
    auto &session = town->session;

    test::TourAccess::enter(session, 18, {1, 1, por::MapDirection::north});
    settle(session);
    check(session.script_variable(combat_tile_set) == 4, "Map 18's entry names record 4");
    const std::string shapes = "Map 18's fight with the formless shapes";
    draws(fight_tiles(*town, 18, 0x818E, shapes), 4, shapes);

    test::TourAccess::enter(session, 16, {1, 1, por::MapDirection::north});
    settle(session);
    check(session.resources()->districts.at(16)->terrain_art.empty(),
          "DUNGCOM has no record of map 16's first wall set");
    const std::string tower = "Map 16's fight as the party steps into the old tower";
    draws(win_fight(*town, tower), 7, tower);

    test::TourAccess::enter(session, 27, {1, 1, por::MapDirection::north});
    settle(session);
    const std::string ogres = "Map 27's fight with the ogres";
    draws(fight_tiles(*town, 27, 0x8210, ogres), 4, ogres + ", as the party enters");
    test::TourAccess::run_from(session, 27, 0x82F4);
    settle(session);
    check(session.script_variable(combat_tile_set) == 2, "A square of map 27 names record 2");
    draws(fight_tiles(*town, 27, 0x8210, ogres), 2, ogres + ", past that square");
    test::TourAccess::run_from(session, 27, 0x8306);
    settle(session);
    draws(fight_tiles(*town, 27, 0x8210, ogres), 4, ogres + ", back past the other square");
}

original::Combatant lightning_caster()
{
    auto numbers = creature(30);
    numbers.level = 5;
    numbers.class_levels[static_cast<std::size_t>(original::ClassSlot::magic_user)] = 5;
    numbers.spells = {51};
    return numbers;
}

// One who never saves.
original::Combatant victim()
{
    auto numbers = creature(100);
    numbers.saving_throws = {21, 21, 21, 21, 21};
    return numbers;
}

// Whether a Lightning Bolt the mage at `mage_at` aims at the creature at `aim`
// reaches the one at `beyond`.
bool bolt_reaches(const DungeonBattlefield &field, Cell mage_at, Cell aim, Cell beyond)
{
    const auto session = fight_on(field, {{"Mage", rules::Side::party, mage_at, lightning_caster()},
                                          {"Aim", rules::Side::opposition, aim, victim()},
                                          {"Beyond", rules::Side::opposition, beyond, victim()}});
    until_turn_of(*session, "Mage");
    const auto commands = session->legal_commands();
    const auto cast = std::ranges::find_if(commands,
                                           [](const rules::Command &command)
                                           {
                                               return command.verb == "cast" && command.item == 51;
                                           });
    check(cast != commands.end() && session->submit(*cast), "The mage casts Lightning Bolt");
    until_turn_of(*session, "Mage");
    const auto aimed = offered(*session, "aim", aim);
    check(aimed && session->submit(*aimed), "The bolt is aimed");
    const auto state = session->snapshot();
    check(view_of(state, "Aim").hit_points < 100, "The bolt strikes its aim");
    return view_of(state, "Beyond").hit_points < 100;
}

// Curse's bolt (magic.pas, LightningPath) ends a leg on rough floor, ground
// costing more than a plain step, and runs on from there: the leg pays only
// its own ground, so the bolt reaches as far across terrain 26 as across
// plain floor, 7 squares past its aim.
void a_bolt_crosses_rough_floor()
{
    Dice rolling_ones({}, 1), failing;
    const auto rough = field_of(walled_square({1, 0, 0, 0}), {8, 8},
                                GoldBoxGame::curse_of_the_azure_bonds, rolling_ones);
    const auto plain = field_of(walled_square({1, 0, 0, 0}), {8, 8},
                                GoldBoxGame::curse_of_the_azure_bonds, failing);
    check(tile(rough, {25, 12}) == rough_tile && tile(plain, {25, 12}) == floor_tile,
          "The bolt's way crosses terrain 26 on one field, plain floor on the other");
    for (const auto *field : {&rough, &plain})
    {
        check(bolt_reaches(*field, {19, 12}, {21, 12}, {28, 12}),
              "The bolt reaches a creature 7 squares past its aim");
        check(!bolt_reaches(*field, {19, 12}, {21, 12}, {29, 12}), "but not 8 squares past");
    }
}

// In a fight under the original rules a step onto terrain 26 costs twice a
// plain step, and one standing on it sees over a wall 2 high. The floor of
// an unflagged square and of a flagged square with a doorway costs 1.
void rough_floor_in_an_original_fight()
{
    auto map = walled_square({1, 0, 0, 0});
    map.cells[8 * 16 + 9].walls = {1, 0, 0, 0};
    map.cells[8 * 16 + 7].walls = {1, 0, 0, 0};
    map.cells[8 * 16 + 7].doors = {1, 0, 0, 0};
    map.cells[8 * 16 + 7].event_raw = 0x40;
    Dice rolling_ones({}, 1);
    const auto field = field_of(map, {8, 8}, GoldBoxGame::curse_of_the_azure_bonds, rolling_ones);
    check(tile(field, {24, 12}) == rough_edge_tile && tile(field, {25, 12}) == rough_tile &&
              tile(field, {31, 12}) == floor_tile && tile(field, {19, 12}) == floor_tile,
          "The party's square roughens; the unflagged and doorway squares do not");
    check(step_costs(field, {23, 12}, {{24, 12}, {25, 12}}) == std::vector{5, 10},
          "Terrain 27 costs a plain step, terrain 26 two");
    check(step_costs(field, {30, 12}, {{31, 12}}) == std::vector{5},
          "The unflagged square's floor costs a plain step");
    check(step_costs(field, {18, 12}, {{19, 12}}) == std::vector{5},
          "The doorway square's floor costs a plain step");
    check(shoots_from(field, {26, 13}, {26, 7}),
          "From terrain 26 the archer sees over the wall to the north");
    check(!shoots_from(field, {24, 13}, {24, 7}), "From plain floor the wall blocks the shot");
}
} // namespace

int main()
{
    try
    {
        the_example_squares_roughen();
        the_dice_decide_each_square();
        the_event_byte_decides();
        unflagged_squares_and_doorways_stay_plain();
        only_enclosed_squares_roughen();
        underwater_and_off_the_map();
        the_field_carries_the_terrain_table();
        rough_floor_in_an_original_fight();
        a_bolt_crosses_rough_floor();
        later_titles_roughen_like_curse();
        later_titles_rough_floor_in_a_fight();
        each_title_draws_its_indoor_tiles();
        treasures_fights_draw_the_tiles_their_script_names();
        std::cout << "Dungeon rough floor: Curse's, Gateway's, Champions', Death Knights' and "
                     "Secret's rough floor, its gates, dice, terrain table and an original-rules "
                     "fight on it passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
