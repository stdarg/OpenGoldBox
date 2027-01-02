#include "opengold/rolf_tour.h"
#include "area_loading.h"
#include "dark_queen_campaign.h"
#include "host_services.h"
#include "script_damage.h"
#include "script_money.h"
#include "opengold/original_spells.h"
#include "opengold/krynn_calendar.h"
#include "opengold/original_game.h"
#include "opengold/original_rules.h"
#include "opengold/original_combat.h"
#include "opengold/directions.h"
#include "opengold/diagnostic_log.h"
#include "opengold/creature_art.h"
#include "opengold/script_secrets.h"
#include "opengold/random_treasure.h"
#include "opengold/ecl_party_host.h"
#include "opengold/encounter_formation.h"
#include "opengold/scroll_key.h"
#include "opengold/authored_items.h"
#include "opengold/companions.h"
#include "opengold/game_traits.h"
#include <utility>
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <vector>

// RolfTourSession's play of a campaign's scripts: the host's answers to them and
// the party's steps. rolf_tour.cpp has its loading, settings and snapshot, and
// campaign_save.cpp its saving.
// Map of this file, top to bottom:
//   areas and clock    change_area, configure_town, synchronize_clock
//   character cells    script_member_slot, character_reply, read_character: what
//                      a script reads and writes of a member
//   steps and events   move_party, begin_event, enter_script, finish_event
//   recall, teleport   recall, teleport_target, teleport
//   the player's input choose, input
//   script commands    handle_town_host, a case for each host command by opcode
//   doors              DoorHost: locked doors, secret doors, entrances
// Services a command opens (shops, temples, camp, treasure) are in host_*.cpp;
// the 256-color games' commands in vga_host.cpp, the Buck Rogers games' in
// buck_rogers_host.cpp.
namespace opengold::por
{
using namespace host_services;

namespace
{
// Match the authored sites where the script has accepted the party's stay.
// PROGRAM 9 elsewhere can be a camp, quest scene or forced rest. Gateway
// tells the party the room is ready in a print instruction and then exits.
bool is_inn_offer(GoldBoxGame game, unsigned script, unsigned address)
{
    using Site = std::pair<unsigned, unsigned>;
    const Site site{script, address};
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance:
        return site == Site{0, 0xA1AD};
    case GoldBoxGame::curse_of_the_azure_bonds:
        return site == Site{80, 0x879B} || site == Site{81, 0x85DB} || site == Site{32, 0x96B0};
    case GoldBoxGame::pools_of_darkness:
        return site == Site{27, 0x80D4};
    case GoldBoxGame::gateway_to_the_savage_frontier:
    {
        static constexpr std::array inns{Site{1, 0x896F},  Site{3, 0x8873},  Site{5, 0x8794},
                                         Site{6, 0x8DE3},  Site{7, 0x841A},  Site{8, 0x85C6},
                                         Site{10, 0x873F}, Site{14, 0x8468}, Site{15, 0x8542},
                                         Site{16, 0x8A51}};
        return std::ranges::find(inns, site) != inns.end();
    }
    case GoldBoxGame::treasures_of_the_savage_frontier:
    {
        static constexpr std::array inns{Site{16, 0x8D09}, Site{18, 0x8925}, Site{19, 0x82B8},
                                         Site{20, 0x8B30}, Site{21, 0x916E}, Site{23, 0x84F7},
                                         Site{24, 0x89DD}, Site{25, 0x847F}, Site{26, 0x8E9D},
                                         Site{27, 0x8F80}, Site{28, 0x8E3A}, Site{29, 0x8937},
                                         Site{30, 0x88DC}, Site{31, 0x8D82}, Site{32, 0x8CE3},
                                         Site{33, 0x9396}, Site{35, 0x881D}, Site{39, 0x8D96}};
        return std::ranges::find(inns, site) != inns.end();
    }
    case GoldBoxGame::champions_of_krynn:
        return site == Site{17, 0x876E};
    case GoldBoxGame::dark_queen_of_krynn:
        return site == Site{4, 0x8605} || site == Site{5, 0x9D83} || site == Site{18, 0x8A9C} ||
               site == Site{59, 0x9EA4};
    default:
        return false;
    }
}
} // namespace

void RolfTourSession::offer_inn_rest(unsigned address)
{
    if (!campaign_ || !is_inn_offer(game(), current_script_, address))
    {
        return;
    }
    snapshot_.inn_rest_offered = true;
    service_exit_ = service_entrance();
    if (game() == GoldBoxGame::treasures_of_the_savage_frontier &&
        (current_script_ == 25 || current_script_ == 29))
    {
        // Longsaddle's market tests hour >= 6 at 8973. Port Llast's
        // food market uses the day flag set at 81C9–81DD.
        snapshot_.inn_shop_open_minute = 6 * 60;
    }
}

// The 256-color engine's PLAY SOUND, a host command only there
// (docs/PROJECT-REFERENCE.md, Scripts).
constexpr std::uint8_t vga_play_sound_command = 0x2C;
// The three commands Treasures of the Savage Frontier adds
// (docs/PROJECT-REFERENCE.md, Scripts).
constexpr std::uint8_t treasures_load_wall_sets_command = 0x42,
                       treasures_find_named_item_command = 0x43,
                       treasures_take_named_item_command = 0x44;

const PhlanResources &RolfTourSession::area_resources() const
{
    if (game() == GoldBoxGame::dark_queen_of_krynn)
    {
        return *town_;
    }
    // Krynn's wilderness and outposts retain the previous dungeon map, but
    // their encounters, treasure and combat art come from disk 1.
    if ((game() == GoldBoxGame::champions_of_krynn ||
         game() == GoldBoxGame::death_knights_of_krynn) &&
        (current_script_ == 16 || current_script_ == 17))
    {
        return *town_;
    }
    return current_area_ ? *town_->districts.at(current_area_) : *town_;
}

void RolfTourSession::change_area(unsigned id)
{
    if (id == current_area_)
    {
        return;
    }
    const auto &resource = id ? *town_->districts.at(id) : *town_;
    if (!resource.map)
    {
        throw EclError("District map is missing");
    }
    // A gate's script writes the party's square in the new area before it
    // changes areas, so that square was marked in the old area's map memory.
    // It stays there only if the party had been there before this event.
    if (event_checkpoint_ && event_checkpoint_->area == current_area_ &&
        snapshot_.pose.x < map_.width && snapshot_.pose.y < map_.height)
    {
        const auto arrival = snapshot_.pose.y * map_.width + snapshot_.pose.x;
        snapshot_.visited[arrival] = event_checkpoint_->snapshot.visited[arrival];
        snapshot_.seen[arrival] = event_checkpoint_->snapshot.seen[arrival];
    }
    visited_areas_[current_area_] = snapshot_.visited;
    seen_areas_[current_area_] = snapshot_.seen;
    plaza_group_rolled_ = false;
    current_area_ = id;
    snapshot_.area_id = id;
    map_ = *resource.map;
    // Curse's walls are what its scripts loaded last (LOAD PIECES), whatever the map.
    if (game() == GoldBoxGame::pool_of_radiance || game() == GoldBoxGame::dark_queen_of_krynn ||
        wall_art_.appearances.empty())
    {
        wall_art_ = resource.wall_art.get();
    }
    doors_.apply_map_state(*this);
    snapshot_.visited = visited_areas_[id];
    snapshot_.seen = seen_areas_[id];
    picture_.reset();
    ++snapshot_.picture_revision;
    snapshot_.sprite_frame = -1;
    ++snapshot_.revision;
}

// The script commands the party answers; Curse adds DUMP (62) and DESTROY
// ITEMS (64), Secret AWARD EXPERIENCE (65), which Gateway keeps (eclvm.pas
// EclAwardExperience).
void RolfTourSession::enable_party_commands()
{
    if (is_buck_rogers(game()))
    {
        buck_rogers_.enable_buck_rogers_party_commands(*this);
        return;
    }
    const bool later = later_ecl_commands(game());
    for (const std::uint8_t op :
         std::initializer_list<std::uint8_t>{11, 29, 30, 34, 35, 41, 46, 52, 54, 59})
    {
        // The 256-color engine's 1Dh, 22h, 23h and 29h are commands the machine
        // runs itself (WAIT KEY, YES NO, CLEAR AND EXIT, unused).
        if (later && (op == 29 || op == 34 || op == 35 || op == 41))
        {
            continue;
        }
        machine_.enable_host(op);
    }
    if (game() != GoldBoxGame::pool_of_radiance)
    {
        machine_.enable_host(62);
        machine_.enable_host(64);
    }
    if (game() == GoldBoxGame::secret_of_the_silver_blades ||
        game() == GoldBoxGame::gateway_to_the_savage_frontier || later ||
        game() == GoldBoxGame::champions_of_krynn)
    {
        machine_.enable_host(65);
    }
    if (game() == GoldBoxGame::dark_queen_of_krynn ||
        game() == GoldBoxGame::curse_of_the_azure_bonds || game() == GoldBoxGame::pools_of_darkness)
    {
        machine_.enable_host(63);
    }
}

void RolfTourSession::bind_campaign_party(std::shared_ptr<opengold::CampaignParty> party)
{
    campaign_ = std::move(party);
}

void RolfTourSession::campaign_party(std::shared_ptr<opengold::CampaignParty> party)
{
    bind_campaign_party(std::move(party));
    restart();
    // A Champions save's bank, brought with its characters, is the new
    // game's vault's steel.
    if (campaign_ && game() == GoldBoxGame::death_knights_of_krynn)
    {
        vault_service_.start_with_steel(campaign_->take_banked_steel());
    }
}

void RolfTourSession::attach_restored_party(std::shared_ptr<opengold::CampaignParty> party)
{
    bind_campaign_party(std::move(party));
    // The decoder set the party's capabilities before restoring a suspended
    // combat request. The VM cannot be reconfigured while it waits for loot.
    if (campaign_ && !treasure_service_.post_combat_loot())
    {
        enable_party_commands();
    }
}

namespace
{

// GEO door code 2. The original engine answers it with "Locked." and Bash/Pick/
// Knock/Exit; code 3 (wizard locked) needs magic or exceptional AD&D Strength.
constexpr std::uint8_t locked_door = 2, wizard_locked_door = 3;
// Authored SRD conversion of the original Strength-table bash: a Medium (DC 15)
// Strength (Athletics) check. A wizard-locked door takes DC 35, the user's
// choice (PODOL-1), which the original rules roll on BashDoor's barred
// column; Knock always opens either.
constexpr int locked_door_difficulty = 15, wizard_locked_difficulty = 35;
// Secret's play level, which its scripts read for the odds of a rest being
// interrupted and of fleeing (zone 0's difficulty word, types.pas). A new game
// starts at Veteran, 2 (gameinit.pas): the original's own play, which the
// original rules play (ORIGINAL-RULES.md, Decisions).
constexpr EclAddress secret_play_level{0x4CF4};
constexpr std::uint16_t secret_veteran_level = 2;
// Pools of Darkness's Limbo, whose REST (PROGRAM 9) rests a night without the
// camp the original opens (handle_town_host).
constexpr unsigned darkness_limbo_script = 18;
// The price level a Secret or Curse shop's script sets (zone 1's price mode,
// types.pas).
constexpr EclAddress shop_price_level{0x7F6D};

[[nodiscard]] constexpr bool lock(std::uint8_t door) noexcept
{
    return door == locked_door || door == wizard_locked_door;
}

struct Edge
{
    unsigned x{}, y{};
    MapDirection side{};
    unsigned next_x{}, next_y{};
    MapDirection other{};
};

Edge edge_ahead(const GeoMap &map, PartyPose pose)
{
    const int x = static_cast<int>(pose.x) + step_x(pose.facing),
              y = static_cast<int>(pose.y) + step_y(pose.facing);
    return {pose.x, pose.y, pose.facing, map.wrapped_x(x), map.wrapped_y(y), reversed(pose.facing)};
}

// Each map square owns the east and south edge, including edges that wrap.
constexpr std::uint64_t door_edges_per_area = 2 * GeoMap::max_cells;

void unlock_edge(GeoMap &map, const Edge &edge)
{
    const auto unlock = [](std::uint8_t &door)
    {
        if (lock(door))
        {
            door = 1;
        }
    };
    unlock(map.cells[edge.y * map.width + edge.x].doors[index(edge.side)]);
    unlock(map.cells[edge.next_y * map.width + edge.next_x].doors[index(edge.other)]);
}

std::uint64_t door_edge_key(unsigned area, const GeoMap &map, const Edge &edge)
{
    const bool reverse = edge.side == MapDirection::north || edge.side == MapDirection::west;
    const auto side = reverse ? edge.other : edge.side;
    const auto x = reverse ? edge.next_x : edge.x;
    const auto y = reverse ? edge.next_y : edge.y;
    return area * door_edges_per_area + 2 * (y * map.width + x) +
           static_cast<unsigned>(side == MapDirection::south);
}

// The Pyramid's poisoned rivers open once its sorcerer is beaten.
constexpr EclAddress pyramid_valley_healed{0x4AA2};

// The cells of a Curse member's record that its scripts read beyond Pool of
// Radiance's, by their offsets (eclmenu.pas, SpecialReadZ1): its class, its
// thief skills from 0xA5 (picking pockets first), its magic-user level, and
// its status: 1 when it can act, 80h when it is dead, unconscious or stone.
std::vector<std::pair<std::uint16_t, std::uint16_t>> curse_record_cells(const PartyMember &member)
{
    const auto &numbers = *member.character.sheet().original;
    constexpr std::size_t magic_user_slot = 5;
    std::vector<std::pair<std::uint16_t, std::uint16_t>> cells{
        {std::uint16_t{0x73}, static_cast<std::uint16_t>(numbers.profession)},
        {std::uint16_t{0xC9},
         static_cast<std::uint16_t>(original::active_class_levels(numbers)[magic_user_slot])}};
    for (std::size_t skill = 0; skill < numbers.thief_skills.size(); ++skill)
    {
        cells.emplace_back(static_cast<std::uint16_t>(0xA5 + skill),
                           static_cast<std::uint16_t>(std::max(numbers.thief_skills[skill], 0)));
    }
    const auto &vitals = member.vitals;
    const bool can_act =
        !vitals.dead && vitals.hit_points > 0 && vitals.description != original::stoned_description;
    constexpr std::uint16_t able = 1, disabled = 0x80;
    cells.emplace_back(std::uint16_t{0x100}, can_act ? able : disabled);
    return cells;
}

// The cells of a Gateway member's record that its scripts read beyond Pool
// of Radiance's (eclmenu.pas, SpecialReadZ1): Curse's, with every class
// level from C9h, in the order magic-user, cleric, thief, fighter, monk,
// druid, paladin, ranger (gdconsts.pas, gbClassMap), a human's earlier
// class's levels added while they count again. The Kraken cell's grating
// gives a thief, CBh, 4 more to climb (ECL2:2 0x879F); each map's search
// for secret passages rolls Find/Remove Traps, A7h (ECL2:1 0x9C25); and a
// fallen companion, 100h at 80h, leaves (Krevish, ECL2:1 0x9D5F).
std::vector<std::pair<std::uint16_t, std::uint16_t>> gateway_record_cells(const PartyMember &member)
{
    using original::ClassSlot;
    static constexpr std::array record_order{
        ClassSlot::magic_user, ClassSlot::cleric, ClassSlot::thief,   ClassSlot::fighter,
        ClassSlot::monk,       ClassSlot::druid,  ClassSlot::paladin, ClassSlot::ranger};
    constexpr std::uint16_t first_class_level = 0xC9;
    auto cells = curse_record_cells(member);
    const auto levels = original::active_class_levels(*member.character.sheet().original);
    for (std::size_t at = 0; at < record_order.size(); ++at)
    {
        cells.emplace_back(
            static_cast<std::uint16_t>(first_class_level + at),
            static_cast<std::uint16_t>(levels[static_cast<std::size_t>(record_order[at])]));
    }
    return cells;
}

// What the camp says when its rest is over: under rules that rest any
// length, how long the party rested.
std::string rest_complete_line(const RestResult &rested, bool any_length)
{
    if (any_length && rested.kind == RestKind::long_rest)
    {
        constexpr std::uint64_t day = 24 * 60, hour = 60;
        return "The party rests " + std::to_string(rested.duration_minutes / day) + " days, " +
               std::to_string(rested.duration_minutes % day / hour) + " hours and " +
               std::to_string(rested.duration_minutes % hour) + " minutes.";
    }
    return rested.kind == RestKind::short_rest
               ? "Short rest complete: one hour passed; eligible members can spend Hit Dice."
               : "Long rest complete: eight hours passed; eligible members recovered HP and "
                 "supported resources.";
}

// The letters of a line of rune glyphs ending at a zero byte. Elvish runes
// take two glyph tiles a letter, A at tile 0x40 and S on from 0x67; dwarvish
// runes one tile a letter, A at 0x79 (the Pyramid's NOKNOK, Valjevo's RHODIA).
std::string rune_text(const EclMachine &machine, EclAddress address)
{
    constexpr std::uint16_t dwarvish_a = 0x79;
    std::string text;
    for (unsigned n = 0; n < 64;)
    {
        const auto glyph =
            machine.variable(EclAddress{static_cast<std::uint16_t>(address.location + n)});
        if (!glyph)
        {
            return text;
        }
        if (glyph >= dwarvish_a && glyph < dwarvish_a + 26)
        {
            text += static_cast<char>('A' + (glyph - dwarvish_a));
            ++n;
            continue;
        }
        // Two glyphs a letter: A to Q from 40h, and R to Z from 65h. R's place
        // is that of the giants' password in ECL5:4, which the script's own
        // comparison spells out; no scroll uses the three glyphs between.
        constexpr std::uint16_t rune_a = 0x40, after_q = 0x62, rune_r = 0x65, last_rune = 0x76;
        if (glyph < rune_a || (glyph >= after_q && glyph < rune_r) || glyph > last_rune)
        {
            throw EclError("Unknown rune glyph " + std::to_string(glyph));
        }
        text += glyph >= rune_r ? static_cast<char>('R' + (glyph - rune_r) / 2)
                                : static_cast<char>('A' + (glyph - rune_a) / 2);
        n += 2;
    }
    throw EclError("Unterminated rune text");
}

} // namespace

unsigned open_squares_ahead(const GeoMap &map, PartyPose pose)
{
    unsigned squares = 0;
    while (squares < 2 && !map.at(pose.x, pose.y).walls[index(pose.facing)])
    {
        ++squares;
        const auto ahead = edge_ahead(map, pose);
        pose.x = ahead.next_x;
        pose.y = ahead.next_y;
    }
    return squares;
}

void RolfTourSession::configure_town()
{
    // Campaign flags, area-local flags, host registers and scratch strings have
    // explicit lifetimes. These are logical VM cells, never native addresses.
    // The Cadorna Textile House's well searches 0x4900-0x497F for a falling
    // charm on the climber (ECL4:2 0xACF5); no script writes there, so it
    // finds none.
    // Each cell where the campaign's game keeps it (game_address): the
    // 256-color engine keeps its named cells apart, not in runs.
    const auto bind_range = [this](std::uint16_t first, std::uint16_t last)
    {
        for (auto a = first; a <= last; ++a)
        {
            machine_.bind_variable(game_cell(EclAddress{a}), 0);
        }
    };
    const bool pool_of_radiance = game() == GoldBoxGame::pool_of_radiance;
    // Curse's scripts keep their state anywhere in the game's zone (a
    // marauders' ambush marks 4DCBh); Pool of Radiance's use its first half.
    bind_range(0x4900, pool_of_radiance ? 0x4AFF : 0x4CFF);
    bind_range(0x6B00, 0x6C1C);
    bind_range(0x6DA8, 0x6EFF);
    bind_range(0x9800, 0x98FF);
    // The 256-color engine's own memory: its game cells and the current
    // character's record (docs/PROJECT-REFERENCE.md, Script memory).
    if (vga_engine(game()))
    {
        constexpr std::uint16_t first_cell = 0x0001, last_cell = 0x0800;
        for (auto a = first_cell; a <= last_cell; ++a)
        {
            machine_.bind_variable(EclAddress{a}, 0);
        }
    }
    machine_.bind_variable(game_cell(EclAddress{0xB8}), 0);
    machine_.bind_variable(game_cell(EclAddress{0xB9}), 0);
    if (game() == GoldBoxGame::secret_of_the_silver_blades)
    {
        machine_.bind_variable(secret_play_level, secret_veteran_level);
    }
    machine_.bind_variable(game_cell(ecl_clock_hour), 12);
    machine_.bind_variable(game_cell(ecl_clock_day), 1);
    if (game() == GoldBoxGame::dark_queen_of_krynn)
    {
        machine_.bind_variable(EclAddress{0x34}, 7);
        machine_.bind_variable(EclAddress{0x35}, 13);
        machine_.bind_variable(EclAddress{0x22}, 1);
        machine_.bind_variable(EclAddress{0x27}, 3);
        for (std::uint16_t moon = 0x1FA; moon <= 0x1FC; ++moon)
        {
            machine_.bind_variable(EclAddress{moon}, 2);
        }
    }
    if (game() == GoldBoxGame::champions_of_krynn)
    {
        // GameInit's original starting wilderness square.
        machine_.bind_variable(game_cell(ecl_overland_x), 7);
        machine_.bind_variable(game_cell(ecl_overland_y), 13);
    }
    if (game() == GoldBoxGame::death_knights_of_krynn)
    {
        // The original reads 4CF8h as 1 (eclmenu.pas, ReadGbvm), so Gargath's
        // bank keeps items as well as money ("on some systems", its manual):
        // its keeper opens the vault, not the scripts' bank of 100 steel lots
        // (ECL1:35 801Dh).
        machine_.bind_variable(EclAddress{0x4CF8}, 1);
    }
    // The disk the opening script came from: New Phlan's 3 in Pool of Radiance.
    machine_.bind_variable(game_cell(ecl_script_bank),
                           pool_of_radiance ? 3 : static_cast<std::uint16_t>(town_->bank));
    machine_.bind_variable(game_cell(ecl_party_size), 1);
    // The view's wall and ceiling/floor colour selectors (the reconstructions'
    // WriteGbvm), which Kuto's Well's setup writes when its plaza or catacombs
    // load; stored for the script, with no effect yet. Secret's disk 3 scripts
    // also write C05Ah, which its original ignores.
    machine_.bind_variable(game_cell(EclAddress{0xC059}), 0);
    machine_.bind_variable(game_cell(EclAddress{0xC05A}), 0);
    machine_.bind_variable(game_cell(EclAddress{0xC05F}), 0);
    // Gateway's scripts also name the party's facing 3B2h (its ReadGbvm and
    // WriteGbvm).
    if (game() == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        machine_.alias_cell(EclAddress{0x3B2}, game_cell(ecl_party_facing));
    }
    if (game() == GoldBoxGame::champions_of_krynn || game() == GoldBoxGame::death_knights_of_krynn)
    {
        // Both addresses read the native eight-way facing (eclmenu.pas,
        // ReadGbvm). The shipped wilderness pre-step reads 4BEAh.
        machine_.alias_cell(EclAddress{0x4BEA}, ecl_overland_direction);
    }
    for (const auto address : {ecl_overland_direction, ecl_overland_target_x, ecl_overland_target_y,
                               ecl_overland_terrain, ecl_overland_tile})
    {
        machine_.bind_variable(game_cell(address), 0);
    }
    if (campaign_)
    {
        selected_character_ = campaign_->state().selected_slot;
    }
    for (const auto &w : character_reply(selected_character_).writes)
    {
        machine_.bind_variable(w.address, w.value);
    }
    for (const std::uint8_t op :
         std::initializer_list<std::uint8_t>{10, 28, 32, 33, 36, 39, 40, 50, 55, 56, 57, 60})
    {
        // The Buck Rogers games' 3Ch does nothing and never ends (no script
        // reaches it); their own commands are enabled with the party's.
        if (op == 60 && is_buck_rogers(game()))
        {
            continue;
        }
        machine_.enable_host(op);
    }
    if (later_ecl_commands(game()))
    {
        machine_.enable_host(vga_play_sound_command);
    }
    if (vga_engine(game()))
    {
        // Address 0 lies outside the 256-color engine's script memory: it
        // reads 0 and keeps nothing (its GbvmZone), as Kalistes' Temple's OR
        // that stores to it after the inner chamber's fight needs (ECL1:72,
        // 988Bh).
        machine_.ignore_cells(EclAddress{0}, EclAddress{0});
    }
    if (game() == GoldBoxGame::treasures_of_the_savage_frontier)
    {
        for (const auto op : {treasures_load_wall_sets_command, treasures_find_named_item_command,
                              treasures_take_named_item_command})
        {
            machine_.enable_host(op);
        }
    }
    // When the Pyramid falls the Central Wilderness's script patches the
    // original's colours of 36 wilderness tiles in two buffers (ECL7:26
    // 0xAD54); the art here keeps them (PYRAMID-1).
    if (pool_of_radiance)
    {
        machine_.ignore_cells(EclAddress{0xD000}, EclAddress{0xD7FF});
        machine_.ignore_cells(EclAddress{0x6300}, EclAddress{0x6AFF});
    }
    if (campaign_)
    {
        enable_party_commands();
    }
    if (is_buck_rogers(game()))
    {
        buck_rogers_.configure_buck_rogers(*this);
    }
    synchronize_clock();
}

void RolfTourSession::synchronize_clock()
{
    if (adopt_script_clock())
    {
        for (const auto &w : character_reply(selected_character_).writes)
        {
            machine_.bind_variable(w.address, w.value);
        }
    }
    for (const auto &w : clock_reply().writes)
    {
        machine_.bind_variable(w.address, w.value);
    }
}

// Time can change a member by itself: a Mummy's curse takes its hit points as a
// day ends. The record a script reads must follow, or reading it back would look
// like the script healing that member past the lowered maximum.
void RolfTourSession::pass_time(std::chrono::milliseconds elapsed)
{
    campaign_->advance_time(elapsed);
    for (const auto &w : character_reply(selected_character_).writes)
    {
        machine_.bind_variable(w.address, w.value);
    }
}

bool RolfTourSession::wait_for(std::chrono::hours duration)
{
    if (!campaign_ || !can_leave() || campaign_->in_combat() || duration.count() < 1 ||
        duration.count() > max_exploration_wait_hours)
    {
        return false;
    }
    pass_time(duration);
    synchronize_clock();
    ++snapshot_.revision;
    return true;
}

// A script may set the clock: the nomads' feast lasts until hour 18 (ECL7:17
// 0xA980). Time moves on to the next such hour and minute, as in the original,
// whose clock those cells are.
// True when the clock moved, so the caller must refresh the record a script reads.
bool RolfTourSession::adopt_script_clock()
{
    bool scripted_clock = false;
    const auto hour = game_cell(ecl_clock_hour), tens = game_cell(ecl_clock_minute_tens),
               ones = game_cell(ecl_clock_minute_ones);
    for (const auto clock_cell : {hour, tens, ones})
    {
        scripted_clock = machine_.consume_script_write(game_cell(clock_cell)) || scripted_clock;
    }
    if (!scripted_clock || !campaign_)
    {
        return false;
    }
    const std::uint64_t scripted =
        machine_.variable(hour) * 60U + machine_.variable(tens) * 10U + machine_.variable(ones);
    if (scripted >= 1440)
    {
        throw EclError("Invalid script clock");
    }
    const auto now = clock_minute_of_day(campaign_->state().time_minutes);
    read_character();
    campaign_->advance_time(std::chrono::minutes{(scripted + 1440 - now) % 1440});
    return true;
}

GameClock RolfTourSession::game_clock() const
{
    if (!campaign_)
    {
        return {};
    }
    const auto minutes = campaign_->state().time_minutes;
    const auto minute_of_day = clock_minute_of_day(minutes);
    const auto days = minutes / 1440 + (minutes % 1440 + 720) / 1440;
    return {static_cast<unsigned>((days / 360) % 256), static_cast<unsigned>((days / 30) % 12 + 1),
            static_cast<unsigned>(days % 30 + 1), static_cast<unsigned>(minute_of_day / 60),
            static_cast<unsigned>(minute_of_day % 60)};
}

std::string RolfTourSession::adventure_time(AdventureClockFormat format) const
{
    if (!campaign_ || campaign_->identity().module != "opengold.original" ||
        is_buck_rogers(game()) || game() == GoldBoxGame::unlimited_adventures)
    {
        return {};
    }
    const bool native = game() == GoldBoxGame::dark_queen_of_krynn;
    if (game() != GoldBoxGame::pool_of_radiance &&
        game() != GoldBoxGame::gateway_to_the_savage_frontier &&
        (native ? vga_area_map() : machine_.variable(game_cell(ecl_in_3d_area)) == 0))
    {
        return {};
    }
    const auto clock = game_clock();
    return format_adventure_clock(clock.hour, clock.minute, format, game());
}

std::string format_adventure_clock(unsigned hour, unsigned minute, AdventureClockFormat format,
                                   GoldBoxGame game)
{
    const auto two_digits = [](unsigned n)
    {
        return (n < 10 ? "0" : "") + std::to_string(n);
    };
    if (format == AdventureClockFormat::twelve_hour ||
        (format == AdventureClockFormat::original && game == GoldBoxGame::dark_queen_of_krynn))
    {
        const unsigned hour12 = hour % 12;
        return std::to_string(hour12 == 0 ? 12 : hour12) + ":" + two_digits(minute) +
               (hour < 12 ? " AM" : " PM");
    }
    return two_digits(hour) + ":" + two_digits(minute);
}

std::optional<std::array<int, 3>> RolfTourSession::moon_phases() const
{
    if (!campaign_ || !krynn_game(game()))
    {
        return std::nullopt;
    }
    return original::krynn_moons(original::krynn_calendar_day(campaign_->state().time_minutes))
        .phases;
}

EclHostReply RolfTourSession::clock_reply() const
{
    EclHostReply reply;
    if (!campaign_)
    {
        return reply;
    }
    const auto clock = game_clock();
    reply.writes = {
        {game_cell(ecl_clock_minute_ones), static_cast<std::uint16_t>(clock.minute % 10)},
        {game_cell(ecl_clock_minute_tens), static_cast<std::uint16_t>(clock.minute / 10)},
        {game_cell(ecl_clock_hour), static_cast<std::uint16_t>(clock.hour)},
        {game_cell(ecl_clock_day), static_cast<std::uint16_t>(clock.day)},
        {game_cell(ecl_clock_month), static_cast<std::uint16_t>(clock.month)},
        {game_cell(ecl_clock_year), static_cast<std::uint16_t>(clock.year)}};
    if (krynn_game(game()))
    {
        const auto moons =
            original::krynn_moons(original::krynn_calendar_day(campaign_->state().time_minutes));
        const unsigned first_phase = game() == GoldBoxGame::dark_queen_of_krynn ? 0x1FA : 0x4CF9;
        for (unsigned i = 0; i < moons.phases.size(); ++i)
        {
            reply.writes.push_back({EclAddress{static_cast<std::uint16_t>(first_phase + i)},
                                    static_cast<std::uint16_t>(moons.phases[i])});
            reply.writes.push_back({EclAddress{static_cast<std::uint16_t>(first_phase + 3 + i)},
                                    static_cast<std::uint16_t>(moons.counters[i])});
        }
    }
    return reply;
}

void RolfTourSession::add_secret_record(PartySlot slot, EclHostReply &reply) const
{
    const auto id = campaign_->state().slots[slot.index];
    if (!id || !campaign_->member(id).character.sheet().original)
    {
        return;
    }
    const auto at = [&reply, this](std::uint16_t offset) -> std::uint16_t &
    {
        const auto address = game_cell(
            EclAddress(static_cast<std::uint16_t>(ecl_character_record.location + offset)));
        return std::ranges::find(reply.writes, address, &EclMemoryWrite::address)->value;
    };
    // The cells of the current character Secret's scripts read beyond
    // Pool of Radiance's (its SpecialReadZ1): the Charisma a parley rolls
    // against (the mines' WHO SPEAKS?, ECL2:49 8F83h), the maximum Hit Points
    // Derf heals to after the staff (ECL2:52 8B3Bh) and the ranger's level the
    // crevasses' trail asks for (ECL3:80 9A8Dh).
    const auto &sheet = campaign_->member(id).character.sheet();
    at(0x19) = static_cast<std::uint16_t>(campaign_->reaction_charisma(id));
    at(0x76) = static_cast<std::uint16_t>(campaign_->hit_point_maximum(id));
    at(0xD0) = static_cast<std::uint16_t>(
        sheet.original->class_levels.at(static_cast<std::size_t>(original::ClassSlot::ranger)));
    // Its save against spells, Pool of Radiance's fifth save cell, which the
    // Dungeon's illusions (ECL2:64 9B8Eh, 65 9CCBh, 66 9C4Dh) and ECL1:34
    // 9D0Eh beat with a roll of 0 to 20 to see through them. The original
    // never fills it, so its first member up always saw through
    // (DEVIATIONS.md).
    at(0x9E) = static_cast<std::uint16_t>(
        original::saving_throw(sheet.original->saving_throws, original::Save::spell));
    // Its eight thief skills, from Pick Pockets at 7CA5h: Find/Remove Traps,
    // 7CA7h, is what the trapped chests, the trapdoor and the castle's traps
    // roll against.
    for (std::size_t skill = 0; skill < sheet.original->thief_skills.size(); ++skill)
    {
        at(static_cast<std::uint16_t>(0xA5 + skill)) =
            static_cast<std::uint16_t>(std::max(sheet.original->thief_skills[skill], 0));
    }
    // Its status by the original's numbers: okay 1, dead 3, unconscious 5
    // and turned to stone 7 (0 is a slot with no one), so an illusion's test
    // of okay (1) tells a fallen member apart.
    constexpr std::uint16_t okay = 1, dead = 3, unconscious = 5, stone = 7;
    const auto &vitals = campaign_->member(id).vitals;
    at(0x100) = vitals.dead                                                                 ? dead
                : campaign_->temple_service_helps(id, rules::TempleService::stone_to_flesh) ? stone
                : vitals.hit_points == 0 ? unconscious
                                         : okay;
}

// Every game's LOAD CHARACTER walks its party list that many links from the
// head (eclvm.pas EclLoadCharacter, Dark Queen's cmd_load_char), so a
// script's number counts the members in order, whatever positions are free.
PartySlot RolfTourSession::script_member_slot(unsigned index) const
{
    if (!campaign_)
    {
        return PartySlot{index};
    }
    const auto &slots = campaign_->state().slots;
    unsigned listed = 0;
    for (unsigned place = 0; place < slots.size(); ++place)
    {
        if (!slots[place])
        {
            continue;
        }
        if (listed == index)
        {
            return PartySlot{place};
        }
        ++listed;
    }
    return PartySlot{ecl_scanned_slots};
}

unsigned RolfTourSession::script_member_index(PartySlot slot) const
{
    if (!campaign_)
    {
        return slot.index;
    }
    const auto &slots = campaign_->state().slots;
    const auto end = slots.begin() + std::min<std::size_t>(slot.index, slots.size());
    return static_cast<unsigned>(std::count_if(slots.begin(), end,
                                               [](MemberId id)
                                               {
                                                   return id != MemberId{};
                                               }));
}

// Secret's throne room on mine level 6 (ECL2:50) frees Vala as soon as the
// Lizard King's fight is won: the original's script never asks for the Ring
// of Tyr, Derf's gift (4C85h at 1), though its words have the ring open her
// cage. Without the ring the king's fight ends as a plain fight does
// (898Ch), and once he is beaten (his treasure, 8671h, taken) a return
// without the ring is pushed back by the cage's force in the tomb's words
// (8FE3h), and a return with it frees her (868Eh). DEVIATIONS.md.
std::optional<std::uint32_t> RolfTourSession::vala_cage_detour(const EclRequest &request) const
{
    constexpr unsigned mines_script = 50, mines_bank = 2;
    constexpr std::uint32_t room_staged = 0x8578, king_treasure = 0x8671;
    constexpr std::uint32_t plain_fight = 0x898C, pushed_back = 0x8FE3, cage_opens = 0x868E;
    constexpr EclAddress ring_of_tyr{0x4C85};
    if (game() != GoldBoxGame::secret_of_the_silver_blades || !campaign_ || !current_area_ ||
        current_script_ != mines_script || area_resources().bank != mines_bank ||
        !request.instruction)
    {
        return std::nullopt;
    }
    const bool ring = machine_.variable(ring_of_tyr) == 1;
    if (request.instruction->address == king_treasure)
    {
        return ring ? std::nullopt : std::optional{plain_fight};
    }
    if (request.instruction->address != room_staged)
    {
        return std::nullopt;
    }
    const auto &claimed = campaign_->state().claimed_rewards;
    const bool king_beaten =
        std::ranges::find(claimed, treasure_identity(king_treasure)) != claimed.end();
    if (!king_beaten)
    {
        return std::nullopt;
    }
    return ring ? cage_opens : pushed_back;
}

// New Phlan's hall hires partners out (Pool of Radiance, ECL3:11). The
// original's script names a candidate whatever the party's size, tells a
// party of eight that it is too large only once the player has accepted one
// (A0CDh), and after every hire asks whether to consider someone else
// (9F23h). A party with no room that seeks a partner is told at once that it
// is too large, in the script's own words (A0D5h), where the script would
// name a candidate (9EABh) or say that it has none (9D61h), and the hire that
// fills the party (9F1Ch) ends the hiring as declining another does (9F56h).
// DEVIATIONS.md.
std::optional<std::uint32_t> RolfTourSession::full_party_detour(const EclRequest &request) const
{
    constexpr unsigned hall_script = 11;
    constexpr std::uint32_t no_candidate = 0x9D61, candidate_named = 0x9EAB, partner_joins = 0x9F1C;
    constexpr std::uint32_t party_too_large = 0xA0D5, hiring_ends = 0x9F56;

    if (game() != GoldBoxGame::pool_of_radiance || !campaign_ || current_area_ != 0 ||
        current_script_ != hall_script || !request.instruction || campaign_->has_room_for_npc())
    {
        return std::nullopt;
    }

    switch (request.instruction->address)
    {
    case no_candidate:
    case candidate_named:
        return party_too_large;
    case partner_joins:
        return hiring_ends;
    default:
        return std::nullopt;
    }
}

EclHostReply RolfTourSession::character_reply(PartySlot slot) const
{
    // A Buck Rogers character is its record (buck_rogers_host.cpp).
    if (campaign_ && is_buck_rogers(game()))
    {
        EclHostReply reply;
        const bool failed = selected_character_.index == ecl_scanned_slots &&
                            (slot.index == ecl_scanned_slots || slot == selected_character());
        buck_rogers_.add_buck_rogers_record(*this, failed ? selected_character() : slot, reply,
                                             failed);
        reply.writes.push_back(
            {game_cell(ecl_party_size),
             static_cast<std::uint16_t>(script_member_index(PartySlot{ecl_scanned_slots}))});
        return reply;
    }
    if (campaign_)
    {
        auto reply = party_character_reply(*campaign_, slot);
        // The view's cells are Pool of Radiance's; the game keeps them elsewhere.
        for (auto &write : reply.writes)
        {
            write.address = game_cell(write.address);
        }
        const bool curse_record = game() == GoldBoxGame::curse_of_the_azure_bonds ||
                                  game() == GoldBoxGame::gateway_to_the_savage_frontier ||
                                  game() == GoldBoxGame::champions_of_krynn ||
                                  game() == GoldBoxGame::death_knights_of_krynn;
        if (curse_record && slot.index < 8)
        {
            // Curse's scripts also read the character's Intelligence and gender.
            if (const auto id = campaign_->state().slots[slot.index])
            {
                const auto &member = campaign_->member(id);
                const auto at = [&reply, this](std::uint16_t offset) -> std::uint16_t &
                {
                    const auto address = game_cell(EclAddress(
                        static_cast<std::uint16_t>(ecl_character_record.location + offset)));
                    return std::ranges::find(reply.writes, address, &EclMemoryWrite::address)
                        ->value;
                };
                at(0x15) = static_cast<std::uint16_t>(
                    member.character.sheet().scores[rules::Ability::intelligence]);
                at(0xD6) = static_cast<std::uint16_t>(
                    original::gender_from_id(member.character.creation_data().gender));
                if (game() == GoldBoxGame::curse_of_the_azure_bonds &&
                    member.character.sheet().original)
                {
                    for (const auto &[offset, value] : curse_record_cells(member))
                    {
                        at(offset) = value;
                    }
                }
                if (game() == GoldBoxGame::champions_of_krynn && member.character.sheet().original)
                {
                    const auto &sheet = member.character.sheet();
                    const auto &n = *sheet.original;
                    at(0x19) = static_cast<std::uint16_t>(campaign_->reaction_charisma(id));
                    at(0x100) = !member.vitals.dead && member.vitals.hit_points > 0 &&
                                member.vitals.description != original::stoned_description;
                    at(0x61) = static_cast<std::uint16_t>(n.knight_order);
                    at(0x72) = static_cast<std::uint16_t>(
                        original::record_race(static_cast<original::Race>(n.race), game()));
                    at(0x73) = static_cast<std::uint16_t>(
                        n.profession == static_cast<int>(original::Profession::knight)
                            ? 7
                            : n.profession);
                    at(0x76) = static_cast<std::uint16_t>(sheet.hit_points);
                    at(0x9B) = static_cast<std::uint16_t>(n.saving_throws[1]);
                    at(0xA0) = static_cast<std::uint16_t>(sheet.level);
                    at(0xC9) = static_cast<std::uint16_t>(n.class_levels[5]);
                    at(0xCC) = static_cast<std::uint16_t>(n.class_levels[2]);
                    at(0xCD) = static_cast<std::uint16_t>(n.class_levels[7]);
                    at(0xD0) = static_cast<std::uint16_t>(n.class_levels[4]);
                }
                if (game() == GoldBoxGame::death_knights_of_krynn &&
                    member.character.sheet().original)
                {
                    const auto &sheet = member.character.sheet();
                    const auto &n = *sheet.original;
                    static constexpr std::array abilities{
                        rules::Ability::strength,     rules::Ability::intelligence,
                        rules::Ability::wisdom,       rules::Ability::dexterity,
                        rules::Ability::constitution, rules::Ability::charisma};
                    for (std::size_t ability = 0; ability < abilities.size(); ++ability)
                    {
                        at(static_cast<std::uint16_t>(0x14 + ability)) =
                            static_cast<std::uint16_t>(sheet.scores[abilities[ability]]);
                        at(static_cast<std::uint16_t>(0x65 + ability)) =
                            static_cast<std::uint16_t>(sheet.base[abilities[ability]]);
                    }
                    at(0x19) = static_cast<std::uint16_t>(campaign_->reaction_charisma(id));
                    at(0x1A) = at(0x6B) = static_cast<std::uint16_t>(n.exceptional_strength);
                    at(0x71) = static_cast<std::uint16_t>(60 - n.thac0);
                    at(0x72) = static_cast<std::uint16_t>(
                        original::record_race(static_cast<original::Race>(n.race), game()));
                    at(0x74) = static_cast<std::uint16_t>(n.age);
                    at(0x76) = static_cast<std::uint16_t>(sheet.hit_points);
                    at(0xBB) = static_cast<std::uint16_t>(n.robe_order);
                    at(0xBC) = static_cast<std::uint16_t>(n.deity);
                    at(0xBD) = at(0xC1) = 0;
                    at(0xBF) = static_cast<std::uint16_t>(n.knight_order);
                    for (std::size_t save = 0; save < n.saving_throws.size(); ++save)
                    {
                        at(static_cast<std::uint16_t>(0x9A + save)) =
                            static_cast<std::uint16_t>(n.saving_throws[save]);
                    }
                    for (std::size_t skill = 0; skill < n.thief_skills.size(); ++skill)
                    {
                        at(static_cast<std::uint16_t>(0xA5 + skill)) =
                            static_cast<std::uint16_t>(n.thief_skills[skill]);
                    }
                    static constexpr std::array<std::uint16_t, 8> masks{2,   32, 8, 64,
                                                                        128, 1,  4, 16};
                    for (std::size_t cls = 0; cls < n.class_levels.size(); ++cls)
                    {
                        if (n.class_levels[cls] > 0)
                        {
                            at(0xEB) |= masks[cls];
                        }
                    }
                    const auto profile = campaign_->profile(id);
                    at(0x9F) = at(0x11A) = static_cast<std::uint16_t>(profile.movement_feet / 5);
                    at(0x10E) = static_cast<std::uint16_t>(40 + profile.melee_attack_bonus);
                    at(0x10F) = at(0x110) = static_cast<std::uint16_t>(60 - profile.armor_class);
                    const auto spells = campaign_->memorized_spells(id);
                    for (std::uint16_t spell_slot = 0; spell_slot < 74; ++spell_slot)
                    {
                        const auto number = spell_slot < spells.size()
                                                ? original::spell_number(spells[spell_slot], game())
                                                : std::nullopt;
                        at(static_cast<std::uint16_t>(0x1B + spell_slot)) =
                            number ? static_cast<std::uint16_t>(
                                         original::native_spell(*number, game()))
                                   : 0;
                    }
                }
                // Gateway's also read the Dexterity, which a climb rolls
                // against (the Kraken cell's grating, ECL2:2 0x8798).
                if (game() == GoldBoxGame::gateway_to_the_savage_frontier)
                {
                    at(0x17) = static_cast<std::uint16_t>(
                        member.character.sheet().scores[rules::Ability::dexterity]);
                    if (member.character.sheet().original)
                    {
                        for (const auto &[offset, value] : gateway_record_cells(member))
                        {
                            at(offset) = value;
                        }
                    }
                }
            }
        }
        if (game() == GoldBoxGame::secret_of_the_silver_blades && slot.index < 8)
        {
            add_secret_record(slot, reply);
        }
        // The member's place in the creature list (2B1h and 2B4h), which a
        // script keeps to load the member again after a scan.
        for (const auto place : {EclAddress{0x6DB1}, EclAddress{0x6DB4}})
        {
            std::ranges::find(reply.writes, game_cell(place), &EclMemoryWrite::address)->value =
                static_cast<std::uint16_t>(script_member_index(slot));
        }
        // The party's size, which the scripts loop over member by member
        // (Tyranthraxus's vote) and test before a companion joins.
        reply.writes.push_back(
            {game_cell(ecl_party_size),
             static_cast<std::uint16_t>(script_member_index(PartySlot{ecl_scanned_slots}))});
        // The record's allegiance byte: 0x81 for a member fighting for the
        // monsters (the original's hostile and computer-controlled), else 0.
        if (const auto id = slot.index < 8 ? campaign_->state().slots[slot.index] : MemberId{};
            id && turncoat(id))
        {
            std::ranges::find(reply.writes, game_cell(ecl_character_allegiance),
                              &EclMemoryWrite::address)
                ->value = 0x81;
        }
        if (vga_engine(game()))
        {
            vga_.add_vga_record(*this, slot, reply);
        }
        hide_status_after_failed_search(reply);
        return reply;
    }
    EclHostReply reply;
    std::array<std::uint16_t, 285> fields{};
    if (slot.index == 0)
    {
        for (std::size_t n = 0; n < party_.name.size() && n < 15; ++n)
        {
            fields[n] = party_.name[n];
        }
        fields[0x18] = 14; // Verified GBVM Constitution field; no guessed raw-record offsets.
        fields[0x100] = 1;
        fields[0x119] = static_cast<std::uint16_t>(party_.hit_points);
        for (unsigned n = 0; n < ecl_coin_addresses.size(); ++n)
        {
            fields[ecl_coin_addresses[n].location - ecl_character_record.location] =
                static_cast<std::uint16_t>(party_.wealth[n]);
        }
    }
    for (unsigned n = 0; n < fields.size(); ++n)
    {
        reply.writes.push_back(
            {game_cell(EclAddress(static_cast<std::uint16_t>(ecl_character_record.location + n))),
             fields[n]});
    }
    reply.writes.push_back({game_cell(EclAddress{0x6DB1}), static_cast<std::uint16_t>(slot.index)});
    reply.writes.push_back({game_cell(EclAddress{0x6DB4}), static_cast<std::uint16_t>(slot.index)});
    return reply;
}

// Curse and Gateway read a failed search's status as 0 once: that read
// clears it (SpecialReadZ1 100h). Secret and Champions read 0 until a member
// is loaded or WHO is asked. The other games' flag is never read.
namespace
{
bool status_read_clears_failed_search(GoldBoxGame game)
{
    return game == GoldBoxGame::curse_of_the_azure_bonds ||
           game == GoldBoxGame::gateway_to_the_savage_frontier;
}

bool status_shows_failed_search(GoldBoxGame game)
{
    return game == GoldBoxGame::secret_of_the_silver_blades ||
           game == GoldBoxGame::champions_of_krynn;
}
} // namespace

bool RolfTourSession::failed_member_search() const
{
    return status_read_clears_failed_search(game())
               ? machine_.read_replacement_pending(game_cell(ecl_character_status))
               : member_search_failed_;
}

void RolfTourSession::note_failed_member_search()
{
    if (status_shows_failed_search(game()))
    {
        member_search_failed_ = true;
    }
    else if (status_read_clears_failed_search(game()))
    {
        // The flag is the pending read: the first read gives 0, and then the
        // cell holds the current character's own status.
        arm_failed_search_read();
    }
}

void RolfTourSession::arm_failed_search_read()
{
    const auto cell = game_cell(ecl_character_status);
    machine_.cancel_read_replacement(cell);
    const auto record = character_reply(selected_character_);
    const auto status = std::ranges::find(record.writes, cell, &EclMemoryWrite::address);
    machine_.replace_after_read(cell, status == record.writes.end() ? 0 : status->value);
}

void RolfTourSession::clear_failed_member_search()
{
    member_search_failed_ = false;
    machine_.cancel_read_replacement(game_cell(ecl_character_status));
}

void RolfTourSession::hide_status_after_failed_search(EclHostReply &reply) const
{
    if (!failed_member_search())
    {
        return;
    }
    const auto status = game_cell(ecl_character_status);
    for (auto &write : reply.writes)
    {
        if (write.address == status)
        {
            write.value = 0;
        }
    }
}

bool RolfTourSession::dismissed_companion() const
{
    if (!campaign_ || selected_character_.index >= 8)
    {
        return false;
    }
    const auto id = campaign_->state().slots[selected_character_.index];
    return id && !campaign_->member(id).npc_source.empty() &&
           machine_.variable(game_cell(ecl_character_record)) == 0 &&
           machine_.variable(game_cell(ecl_character_status)) == 0;
}

std::optional<std::size_t> RolfTourSession::staged_monster_index(unsigned index) const
{
    if (game() != GoldBoxGame::pool_of_radiance || !campaign_)
    {
        return std::nullopt;
    }
    const auto party_size = script_member_index(PartySlot{ecl_scanned_slots});
    if (index < party_size || index - party_size >= encounters_.staged_enemies().size())
    {
        return std::nullopt;
    }
    return index - party_size;
}

void RolfTourSession::write_staged_monster()
{
    if (!current_staged_monster_)
    {
        return;
    }
    const auto monster = *current_staged_monster_;
    // The NPC byte's high bit hands the creature to the computer and its low
    // seven bits are half its morale (combatai.pas, CheckMorale): 0xB2 is
    // morale 100, which never breaks. A byte above 0xB2 loses 0x32 as it is
    // written (SpecialWriteZ1).
    constexpr std::uint16_t never_breaks = 0xB2;
    const auto npc_byte = game_cell(ecl_character_npc);
    bool made_unbreakable = false;
    if (machine_.consume_script_write(npc_byte))
    {
        auto written = machine_.variable(npc_byte);
        if (written > never_breaks)
        {
            written -= 0x32;
        }
        encounters_.set_staged_npc_byte(monster, static_cast<std::uint8_t>(written));
        made_unbreakable = written == never_breaks;
    }
    // Byte 0x10C set to 0x80 puts the monster on the party's side, run by
    // the computer: the nomads against the kobolds (ECL7:17 0x9A74), and the
    // Pitt's free-for-all (ECL1:18 0xAD0F), which under the SRD rules keeps
    // all its monsters the party's enemies (PODOL-1).
    constexpr std::uint16_t party_side = 0x80;
    const auto side = game_cell(ecl_character_allegiance);
    if (machine_.consume_script_write(side) && machine_.variable(side) == party_side &&
        (plays_original_records() || !made_unbreakable))
    {
        encounters_.side_with_party(monster);
    }
}

void RolfTourSession::read_character()
{
    if (campaign_ && is_buck_rogers(game()))
    {
        buck_rogers_.read_buck_rogers_character(*this);
        return;
    }
    if (campaign_)
    {
        const bool curse = game() == GoldBoxGame::curse_of_the_azure_bonds;
        // Gateway's window is Curse's (its SpecialWriteZ1).
        const bool curse_window = curse || game() == GoldBoxGame::gateway_to_the_savage_frontier;
        if (krynn_game(game()) || curse_window ||
            game() == GoldBoxGame::secret_of_the_silver_blades)
        {
            // Champions', Curse's, Gateway's and Secret's SPELL only locates
            // a prepared copy. The script's later write into its selected
            // character's spell window spends that copy, after the player
            // has actually chosen to cast it.
            const auto id = selected_character_.index < 8
                                ? campaign_->state().slots[selected_character_.index]
                                : MemberId{};
            const auto spells = id ? campaign_->memorized_spells(id) : std::vector<std::string>{};
            const bool death_knights = game() == GoldBoxGame::death_knights_of_krynn;
            // Secret's window is 7C1Bh to 7C65h (its SpecialWriteZ1).
            const bool secret = game() == GoldBoxGame::secret_of_the_silver_blades;
            const std::uint16_t start = death_knights || secret ? 0x6B1B : 0x6B20;
            const bool dark_queen = game() == GoldBoxGame::dark_queen_of_krynn;
            // Curse's window is 7C20h to 7C70h (its SpecialWriteZ1).
            const std::uint16_t count = dark_queen      ? 137
                                        : curse_window  ? 81
                                        : secret        ? 75
                                        : death_knights ? 74
                                                        : 58;
            for (std::uint16_t n = 0; n < count; ++n)
            {
                const auto address =
                    dark_queen ? EclAddress{static_cast<std::uint16_t>(0x41F + n)}
                               : game_cell(EclAddress{static_cast<std::uint16_t>(start + n)});
                if (!machine_.consume_script_write(address))
                {
                    continue;
                }
                const auto written = machine_.variable(address);
                // Native scripts mark a prepared entry used by setting
                // its high bit (the New Aurim prisoner's cure, ECL31:94A2;
                // Death Knights' charmed snakes and healed wounded, ECL1:36
                // 9CD3h and ECL2:66 8B77h).
                // ECL59's magic door can also overwrite a different entry
                // with a spent Dispel Magic byte after reusing its index.
                // Native hero_write accepts that replacement; consume the
                // overwritten entry, without adding a new available spell.
                const bool native_spent = (dark_queen || death_knights) && (written & 0x80) &&
                                          original::canonical_spell(written & 0x7F, game()) != 0;
                if (written != 0 && (!dark_queen || written != 255) && !native_spent)
                {
                    throw EclError("Unsupported prepared spell write");
                }
                if (n < spells.size() && !campaign_->cast_exploration_spell(spells[n], id))
                {
                    throw EclError("Selected character cannot spend the prepared spell");
                }
                found_spell_.reset();
            }
            if (curse)
            {
                spend_misplaced_spell(spells);
                rename_from_record();
            }
        }
        // Pool of Radiance's status 87h turns the member to stone (eclmenu.pas,
        // SpecialWriteZ1): Valjevo Castle's trap door writes it (ECL5:7 0x9CC1).
        constexpr std::uint16_t stoned_status = 0x87;
        const auto status = game_cell(ecl_character_status);
        const bool stoned = game() == GoldBoxGame::pool_of_radiance &&
                            machine_.consume_script_write(status) &&
                            machine_.variable(status) == stoned_status;
        const auto exchange = campaign_->read_character(selected_character_, machine_, game());
        if (const auto id = selected_character_.index < 8
                                ? campaign_->state().slots[selected_character_.index]
                                : MemberId{};
            stoned && id)
        {
            campaign_->turn_to_stone(id);
        }
        // A script that sets the allegiance byte to 0x81 turns the member
        // against the party (Tyranthraxus's vote, ECL5:7 0xA771); 0 or 0x80
        // turns it back.
        if (const auto id = selected_character_.index < 8
                                ? campaign_->state().slots[selected_character_.index]
                                : MemberId{})
        {
            const auto allegiance = machine_.variable(game_cell(ecl_character_allegiance));
            if (allegiance == 0x81)
            {
                encounters_.turn(id, true);
            }
            else if (allegiance == 0 || allegiance == 0x80)
            {
                encounters_.turn(id, false);
            }
        }
        if (exchange)
        {
            const auto payer = campaign_->state().slots[selected_character_.index];
            const auto &name = campaign_->member(payer).character.sheet().name;
            snapshot_.payments.push_back({name, *exchange});
        }
        return;
    }
    if (selected_character_.index != 0)
    {
        return;
    }
    for (unsigned n = 0; n < ecl_coin_addresses.size(); ++n)
    {
        party_.wealth[n] = machine_.variable(game_cell(ecl_coin_addresses[n]));
    }
    party_.hit_points = machine_.variable(game_cell(ecl_character_hit_points));
}

// The Cave of the Beholder spends the Find Traps its SPELL found by clearing
// 7C00h plus the spell's place (ECL4:34 0x87EF), in the record's name rather
// than its spells at 7C20h as the Shrine of Bane does (ECL4:33 0x8E60): a
// slip in the original, which left the spell memorized. The clearing spends
// it here (docs/CAMPAIGN-GUIDE.md, Bugs).
void RolfTourSession::spend_misplaced_spell(std::span<const std::string> spells)
{
    if (!found_spell_ || found_spell_->caster != selected_character_)
    {
        return;
    }
    const auto cleared = game_cell(EclAddress(
        static_cast<std::uint16_t>(ecl_character_record.location + found_spell_->place)));
    if (!machine_.consume_script_write(cleared) || machine_.variable(cleared) != 0 ||
        found_spell_->place >= spells.size())
    {
        return;
    }
    const auto id = campaign_->state().slots[selected_character_.index];
    if (!campaign_->cast_exploration_spell(spells[found_spell_->place], id))
    {
        throw EclError("Selected character cannot spend the prepared spell");
    }
    found_spell_.reset();
}

// A name the script writes into the selected record is the member's: Curse's
// rakshasa joins as Tirsheya, and the script finds him by that name to send
// him away after the fight (ECL6:66 0x8A1F, 0x8A8A).
void RolfTourSession::rename_from_record()
{
    constexpr std::uint16_t name_cells = 16;
    bool written = false;
    for (std::uint16_t n = 0; n < name_cells; ++n)
    {
        written = machine_.consume_script_write(game_cell(
                      EclAddress(static_cast<std::uint16_t>(ecl_character_record.location + n)))) ||
                  written;
    }
    const auto id =
        selected_character_.index < 8 ? campaign_->state().slots[selected_character_.index] : 0;
    if (!written || !id)
    {
        return;
    }
    auto name = machine_.string(game_cell(ecl_character_record));
    if (!name.empty() && name != campaign_->member(id).character.sheet().name)
    {
        campaign_->rename(id, std::move(name));
    }
}

std::uint16_t RolfTourSession::native_cell_flags(unsigned x, unsigned y) const
{
    const auto squares = std::size_t{map_.width} * map_.height;
    if (x >= map_.width || y >= map_.height || map_.raw.size() != 8 + 4 * squares)
    {
        return 0;
    }
    // Native GEO's last plane interleaves door bits with two floor bits.
    // area_cell_flags exposes the latter as world byte 3Dh; the tower uses
    // them to distinguish ordinary floors, shafts and flaming areas.
    const auto flags = map_.raw[8 + 3 * squares + y * map_.width + x];
    return static_cast<std::uint16_t>(((flags & 8) >> 2) | ((flags & 2) >> 1));
}

void RolfTourSession::bind_pose(PartyPose pose)
{
    machine_.bind_variable(game_cell(ecl_party_x), static_cast<std::uint16_t>(pose.x));
    machine_.bind_variable(game_cell(ecl_party_y), static_cast<std::uint16_t>(pose.y));
    machine_.bind_variable(game_cell(ecl_party_facing),
                           static_cast<std::uint16_t>(index(pose.facing)));
    if ((game() == GoldBoxGame::champions_of_krynn ||
         game() == GoldBoxGame::death_knights_of_krynn) &&
        !vga_area_map())
    {
        machine_.bind_variable(ecl_overland_direction,
                               static_cast<std::uint16_t>(2 * index(pose.facing)));
    }
    const auto &cell = map_.at(pose.x, pose.y);
    machine_.bind_variable(game_cell(ecl_wall_ahead), cell.walls[index(pose.facing)]);
    machine_.bind_variable(game_cell(ecl_cell_event), cell.event_raw);
    if (game() == GoldBoxGame::dark_queen_of_krynn)
    {
        machine_.bind_variable(EclAddress{0x3D}, native_cell_flags(pose.x, pose.y));
    }
    // Gateway's scripts read the barrier ahead (its RefreshCurrentMapCell): the
    // side's barrier where there is a wall or on the overland, else open (1).
    if (game() == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        constexpr EclAddress barrier_ahead{0x4CF6};
        const auto side = index(pose.facing);
        machine_.bind_variable(barrier_ahead,
                               cell.walls[side] || gateway_overland() ? cell.doors[side] : 1);
    }
    publish_pose();
}

unsigned RolfTourSession::room_ahead() const
{
    // Gateway's overland always has room for 2 (its MaxMonsterDist).
    return gateway_overland() ? 2 : open_squares_ahead(map_, snapshot_.pose);
}

bool RolfTourSession::gateway_overland() const
{
    return game() == GoldBoxGame::gateway_to_the_savage_frontier &&
           machine_.variable(game_cell(ecl_in_3d_area)) == 0;
}

void RolfTourSession::load_overland_symbols(const std::array<unsigned, 3> &banks)
{
    constexpr std::size_t slot_symbols = 70;
    WallTiles symbols(slot_symbols * banks.size());
    for (std::size_t slot = 0; slot < banks.size(); ++slot)
    {
        if (banks[slot] == detail::no_wall_bank)
        {
            continue;
        }
        const auto set = town_->symbol_sets.find(banks[slot]);
        if (set == town_->symbol_sets.end() || set->second.size() < slot_symbols)
        {
            throw EclError("Unable to load symbol set " + std::to_string(banks[slot]));
        }
        std::copy_n(set->second.begin(), slot_symbols,
                    symbols.begin() + static_cast<std::ptrdiff_t>(slot * slot_symbols));
    }
    overland_symbols_ = std::move(symbols);
    ++snapshot_.revision;
}

bool RolfTourSession::move_party(ExplorationCommand command, bool pass_lock)
{
    auto pose = snapshot_.pose;
    if (command == ExplorationCommand::turn_left)
    {
        pose.facing = turned_left(pose.facing);
    }
    else if (command == ExplorationCommand::turn_right)
    {
        pose.facing = turned_right(pose.facing);
    }
    else if (command == ExplorationCommand::turn_around)
    {
        pose.facing = reversed(pose.facing);
    }
    else if (command == ExplorationCommand::forward)
    {
        if (machine_.variable(game_cell(EclAddress{0x6DC9})) == 255)
        {
            return false;
        }
        const int x = static_cast<int>(pose.x) + step_x(pose.facing),
                  y = static_cast<int>(pose.y) + step_y(pose.facing);
        const auto wrapped_x = map_.wrapped_x(x), wrapped_y = map_.wrapped_y(y);
        const auto &a = map_.at(pose.x, pose.y);
        const auto side = pose.facing;
        // Ordinary doors are traversable. Locks retain their distinct codes.
        // Only the party's side of the edge stops a step (coab
        // TryStepForward): Stojanow Gate's passage opens southward from its
        // north side though its gates stay shut from the south.
        const auto blocked = [](unsigned wall, unsigned door)
        {
            return door > 1 || (wall && !door);
        };
        // Gateway's overland passes only an open way (barrier 1), with or
        // without a wall (its GetBarrierType).
        const bool stopped = gateway_overland()
                                 ? a.doors[index(side)] != 1
                                 : blocked(a.walls[index(side)], a.doors[index(side)]);
        // Treasures keeps the square the party stood on before every step,
        // whether or not it moves (its main loop sets savedX and savedY
        // before ResolveMovement): its overland's script, finding the party
        // still there, moves it by the square's terrain itself.
        const bool keeps_every_step = game() == GoldBoxGame::treasures_of_the_savage_frontier;
        if (stopped && !keeps_every_step && !pass_lock)
        {
            return false;
        }
        machine_.bind_variable(game_cell(EclAddress{0x49F0}), static_cast<std::uint16_t>(pose.x));
        machine_.bind_variable(game_cell(EclAddress{0x49F1}), static_cast<std::uint16_t>(pose.y));
        if (stopped && !pass_lock)
        {
            return false;
        }
        pose.x = wrapped_x;
        pose.y = wrapped_y;
        doors_.party_moved();
        ++snapshot_.footsteps;
        sound_effect_played();
    }
    if (campaign_ && command == ExplorationCommand::forward)
    {
        // The game's settings say how long a step takes; StepTimes' defaults
        // are the original's.
        pass_time(snapshot_.searching ? step_times_.searching : step_times_.step);
    }
    bind_pose(pose);
    synchronize_clock();
    return true;
}

void RolfTourSession::begin_event(EventTrigger trigger, std::optional<std::size_t> entry,
                                  std::chrono::minutes takes,
                                  std::optional<std::uint32_t> from_address)
{
    // The original refreshes the current square before accepting the next
    // command. A Treasure script may have moved the party within the map
    // without updating the event/wall cells (Leilon's farmhouse stairs).
    // Preserve the overland scripts' intentional off-map coordinates.
    if (game() == GoldBoxGame::treasures_of_the_savage_frontier &&
        machine_.variable(game_cell(ecl_party_x)) < map_.width &&
        machine_.variable(game_cell(ecl_party_y)) < map_.height)
    {
        bind_pose(snapshot_.pose);
    }
    // Set again at each event, so a game saved before the cell held it reads it
    // too.
    if (game() == GoldBoxGame::secret_of_the_silver_blades)
    {
        machine_.bind_variable(secret_play_level, secret_veteran_level);
    }
    // The Buck Rogers scripts read the difficulty level from zone 0.
    if (is_buck_rogers(game()))
    {
        // A retained-map passage can SAVE new coordinates without redrawing
        // the view (Matrix97:830Eh ->96). Refresh the actual 3D square before
        // the next command reads its wall/event; idle and restored saves keep
        // their original bytes until that command. Orbital scenes and native
        // VGA wilderness coordinates use their separate publication paths.
        const auto kind = machine_.variable(EclAddress{0x4BE6});
        if (kind == 0x10 || kind == 0x50)
        {
            const auto x = machine_.variable(game_cell(ecl_party_x));
            const auto y = machine_.variable(game_cell(ecl_party_y));
            const auto facing = machine_.variable(game_cell(ecl_party_facing));
            if (x < map_.width && y < map_.height && facing < 4)
            {
                bind_pose({x, y, static_cast<MapDirection>(facing)});
            }
        }
        // Zone2 starts at7A00h. The shared setup binds its upper half;
        // ordinary dock labels also SAVE/PRINT strings in its lower half.
        // Initialize missing cells at the first event, including after an
        // older save, while keeping existing scratch data and idle save bytes.
        for (std::uint16_t address = 0x7A00; address < 0x7B00; ++address)
        {
            try
            {
                (void)machine_.variable(EclAddress{address});
            }
            catch (const EclError &)
            {
                machine_.bind_variable(EclAddress{address}, 0);
            }
        }
        machine_.bind_variable(EclAddress{0x4BB6},
                               BuckRogersHost::buck_rogers_difficulty_level(*this));
    }
    if (const auto won = traits(game()).won_cell)
    {
        won_cell_at_event_start_ = machine_.variable(*won);
    }
    // Loot left unclaimed until the party had room is named with this event.
    snapshot_.loot_taken.clear();
    snapshot_.gear_changes.clear();
    treasure_service_.claim_loot(*this);
    synchronize_clock();
    snapshot_.payments.clear();
    snapshot_.door_checks.clear();
    snapshot_.door_opened = false;
    snapshot_.secret_door_searches.clear();
    snapshot_.exploration_rolls.clear();
    snapshot_.authored_dialogue.clear();
    snapshot_.secret_door_found = false;
    snapshot_.camp_offered = false;
    // Keep the entrance through a paid rest started by the inn dialog.
    // Opening ordinary camp services in the room does not check out.
    if (snapshot_.inn_rest_offered && (trigger != EventTrigger::camp || !inn_rest_))
    {
        service_exit_.reset();
    }
    snapshot_.inn_rest_offered = false;
    snapshot_.inn_shop_open_minute.reset();
    snapshot_.inn_rest_notice.reset();
    // Only a rest in the camp keeps the script waiting for the party to leave it.
    if (trigger != EventTrigger::camp)
    {
        script_after_camp_.reset();
    }
    snapshot_.host_dialogue.clear();
    if (diagnostic_log_enabled())
    {
        log_diagnostic(LogPriority::info, "event",
                       "script " + std::to_string(current_script_) + " begins in area " +
                           std::to_string(snapshot_.area_id) + " at " +
                           std::to_string(snapshot_.pose.x) + "," +
                           std::to_string(snapshot_.pose.y));
    }
    std::optional<opengold::PartyState> campaign;
    current_staged_monster_.reset();
    if (campaign_)
    {
        selected_character_ = campaign_->state().selected_slot;
        // A search that failed in an earlier event still reads as failed,
        // now for the member who is current (characterNotFound outlives EXIT).
        if (status_read_clears_failed_search(game()) && failed_member_search())
        {
            arm_failed_search_read();
        }
        for (const auto &w : character_reply(selected_character_).writes)
        {
            machine_.bind_variable(w.address, w.value);
        }
        campaign = campaign_->checkpoint();
    }
    event_checkpoint_ = EventCheckpoint{.machine = machine_,
                                        .party = party_,
                                        .campaign = std::move(campaign),
                                        .script = current_script_,
                                        .area = current_area_,
                                        .visited_areas = visited_areas_,
                                        .seen_areas = seen_areas_,
                                        .entrances = doors_.entrances(),
                                        .wand_traps = doors_.wand_traps(),
                                        .opened_doors = doors_.opened_doors(),
                                        .rest_checks = camp_service_.rest_checks(),
                                        .travel_mode = travel_mode_,
                                        .dark_queen_combat_set = dark_queen_combat_set_,
                                        .vault = vault_service_,
                                        .map = map_,
                                        .pending_loot = treasure_service_.pending_loot(),
                                        .snapshot = snapshot_,
                                        .selected_character = selected_character_,
                                        .member_search_failed = member_search_failed_};
    if (campaign_ && takes.count() > 0)
    {
        pass_time(takes);
        synchronize_clock();
    }
    event_stage_ = trigger == EventTrigger::step   ? EventStage::step
                   : trigger == EventTrigger::camp ? EventStage::pre_camp
                                                   : EventStage::search;
    machine_.bind_variable(game_cell(EclAddress{0x6DC9}), 0);
    encounters_.begin_event();
    member_chosen_ = false;
    bool off_map = false;
    if (trigger == EventTrigger::step && pending_movement_ && !overland())
    {
        const auto p = snapshot_.pose;
        const int x = static_cast<int>(p.x) + step_x(p.facing),
                  y = static_cast<int>(p.y) + step_y(p.facing);
        const auto &cell = map_.at(p.x, p.y);
        off_map = (x < 0 || y < 0 || x >= static_cast<int>(map_.width) ||
                   y >= static_cast<int>(map_.height)) &&
                  cell.doors[index(p.facing)] <= 1 &&
                  (!cell.walls[index(p.facing)] || cell.doors[index(p.facing)]);
    }
    machine_.bind_variable(game_cell(EclAddress{0x6DD5}), off_map ? 1 : 0);
    // The original runs Look's search with its search flag at 1, as each step
    // in Search mode reads it (coab ovr003): the scripts test only 0 and 1.
    const bool searching =
        trigger == EventTrigger::look || (trigger == EventTrigger::step && snapshot_.searching);
    machine_.bind_variable(game_cell(EclAddress{0x6DCA}), searching ? 1 : 0);
    event_searched_ = searching;
    // The spokesman's reaction score (0x6DCF), which the scripts add to reaction
    // rolls: the original's table on Charisma, read for the leader (LEADER-1).
    if (campaign_)
    {
        if (const auto speaker = campaign_->spokesman())
        {
            machine_.bind_variable(
                game_cell(EclAddress{0x6DCF}),
                static_cast<std::uint16_t>(reaction_score(campaign_->reaction_charisma(speaker))));
        }
    }
    keep_norris_loot_offered();
    show_mines_safety();
    // A camp made from Treasures' open camp menu ran its entry and told the
    // romance as the menu opened (open_camp): it goes straight on to its rest.
    camp_from_menu_ = std::exchange(camp_menu_open_, false) && trigger == EventTrigger::camp;
    snapshot_.camp_menu_open = camp_opening_ = false;
    if (camp_from_menu_)
    {
        camp_resumes_ = true;
    }
    else if (!(from_address ? machine_.start_at_for_inspection(*from_address)
                            : machine_.start(entry.value_or(static_cast<std::size_t>(trigger)))))
    {
        fail("Unable to start town script");
        return;
    }
    ++snapshot_.event_runs;
    snapshot_.phase = TourPhase::running;
    snapshot_.diagnostic.clear();
    snapshot_.choices.clear();
    ++snapshot_.revision;
}

std::optional<unsigned> RolfTourSession::sanctuary_map(const Sanctuary &place) const
{
    if (!town_ || !town_->programs.contains(place.script))
    {
        return std::nullopt;
    }
    if (game() == GoldBoxGame::pool_of_radiance)
    {
        return 0;
    }
    const auto bank = town_->script_banks.find(place.script);
    if (bank == town_->script_banks.end())
    {
        return std::nullopt;
    }
    std::optional<unsigned> result;
    for (const auto &[id, district] : town_->districts)
    {
        if (district->loaded_by(place.script))
        {
            // Curse reuses these maps for towns identified by a separate script cell.
            const bool shared_town = game() == GoldBoxGame::curse_of_the_azure_bonds &&
                                     (id == 21 || id == 53 || id == 69);
            if (result || !id || shared_town || !district->map || bank->second != district->bank ||
                place.pose.x >= district->map->width || place.pose.y >= district->map->height)
            {
                return std::nullopt;
            }
            result = id;
        }
    }
    return result;
}

void RolfTourSession::remember_temple()
{
    const Sanctuary here{current_script_, snapshot_.pose};
    if (!snapshot_.overland && sanctuary_map(here) == current_area_)
    {
        temple_square_ = here;
    }
    else
    {
        temple_square_.reset();
    }
}

void RolfTourSession::recall(opengold::MemberId caster, const std::string &action)
{
    log_player("member " + std::to_string(caster) + " casts " + action);
    if (!campaign_ || campaign_->in_combat() || !can_leave())
    {
        throw std::runtime_error("Word of Recall needs a quiet moment outside events");
    }
    if (action != "word_of_recall" && !action.starts_with("word_of_recall_"))
    {
        throw std::runtime_error("Not a Word of Recall");
    }
    const bool at_temple = temple_square_ && sanctuary_map(*temple_square_) == current_area_ &&
                           temple_square_->script == current_script_ &&
                           temple_square_->pose == snapshot_.pose;
    const auto destination = sanctuary_ ? sanctuary_map(*sanctuary_) : std::nullopt;
    if (!at_temple && !destination)
    {
        throw std::runtime_error(
            game() == GoldBoxGame::pool_of_radiance
                ? "No sanctuary is prepared: cast Word of Recall in a temple of New Phlan first."
                : "Cast Word of Recall at a temple with a known return route first.");
    }
    campaign_->use_camp_action(caster, caster, action);
    if (at_temple)
    {
        sanctuary_ = temple_square_;
        snapshot_.dialogue = "This temple is now the party's sanctuary for Word of Recall.";
        ++snapshot_.revision;
        return;
    }
    snapshot_.dialogue = "Word of Recall takes the party back to its sanctuary.";
    if (*destination == current_area_ && current_script_ == sanctuary_->script)
    {
        bind_pose(sanctuary_->pose);
        return;
    }
    if (game() != GoldBoxGame::pool_of_radiance)
    {
        const TeleportArrival arrival{*destination, sanctuary_->pose};
        if (current_script_ == sanctuary_->script)
        {
            arrive(arrival);
            update_travel_mode();
        }
        else
        {
            enter_script(sanctuary_->script, arrival);
        }
        return;
    }
    // From a district: the town's script takes over, as when the party walks
    // back through a gate, and its entry runs on the sanctuary's square.
    const auto program = town_->programs.find(sanctuary_->script);
    if (program == town_->programs.end())
    {
        throw std::runtime_error("The sanctuary's town script is missing");
    }
    machine_.switch_program(program->second);
    machine_.bind_variable(game_cell(EclAddress{0x49F2}),
                           static_cast<std::uint16_t>(current_script_));
    machine_.bind_variable(game_cell(ecl_script_bank), 3);
    current_script_ = sanctuary_->script;
    snapshot_.script_id = current_script_;
    change_area(0);
    bind_pose(sanctuary_->pose);
    begin_event(EventTrigger::step, 4);
    event_stage_ = EventStage::area_entry;
}

std::optional<TeleportArrival> RolfTourSession::teleport_target(unsigned map) const
{
    if (!town_ || (map && !town_->districts.contains(map)))
    {
        return std::nullopt;
    }
    const auto saved = visited_areas_.find(map);
    if (map != current_area_ && saved == visited_areas_.end())
    {
        return std::nullopt;
    }
    const auto &visited = map == current_area_ ? snapshot_.visited : saved->second;
    const auto &district = map ? *town_->districts.at(map) : *town_;
    const auto script = map ? district.script : 0U;
    if (!visited.any() || !district.map || !town_->programs.contains(script))
    {
        return std::nullopt;
    }
    const auto &geo = *district.map;
    if (game() == GoldBoxGame::pool_of_radiance)
    {
        const auto *spot = teleport_spot(map);
        if (spot && spot->x < geo.width && spot->y < geo.height)
        {
            return TeleportArrival{map, {spot->x, spot->y, MapDirection::north}};
        }
        return std::nullopt;
    }
    // Withhold wilderness placeholders and shared controllers. Visited bits
    // name a map, not which of several scripts or wall sets to restore.
    if (!map || !district.shared_with.empty() || sanctuary_map({script, {}}) != map ||
        !geo.valid_geometry())
    {
        return std::nullopt;
    }
    for (unsigned n = 0; n < geo.width * geo.height; ++n)
    {
        const auto &cell = geo.cells[n];
        if (!visited.test(n) || cell.event_raw)
        {
            continue;
        }
        // Face an open, two-way exit, never a door or an edge of the map.
        for (unsigned side = 0; side < 4; ++side)
        {
            const auto facing = *map_direction(side);
            const int x = static_cast<int>(n % geo.width) + step_x(facing);
            const int y = static_cast<int>(n / geo.width) + step_y(facing);
            if (x < 0 || y < 0 || x >= static_cast<int>(geo.width) ||
                y >= static_cast<int>(geo.height) || cell.walls[side] || cell.doors[side])
            {
                continue;
            }
            const auto &next = geo.at(static_cast<unsigned>(x), static_cast<unsigned>(y));
            const auto back = (side + 2) % 4;
            if (!next.walls[back] && !next.doors[back])
            {
                return TeleportArrival{map, {n % geo.width, n / geo.width, facing}};
            }
        }
    }
    return std::nullopt;
}

std::vector<unsigned> RolfTourSession::teleport_destinations() const
{
    std::vector<unsigned> maps;
    if (!town_)
    {
        return maps;
    }
    if (game() == GoldBoxGame::pool_of_radiance)
    {
        for (const auto &spot : teleport_spots)
        {
            if (teleport_target(spot.map))
            {
                maps.push_back(spot.map);
            }
        }
    }
    else
    {
        for (const auto &[map, district] : town_->districts)
        {
            if (teleport_target(map))
            {
                maps.push_back(map);
            }
        }
    }
    return maps;
}

void RolfTourSession::teleport(opengold::MemberId caster, const std::string &action, unsigned map)
{
    log_player("member " + std::to_string(caster) + " casts " + action + " to map " +
               std::to_string(map));
    if (action != "teleport" && !action.starts_with("teleport_"))
    {
        throw std::runtime_error("Not a Teleport");
    }
    if (!campaign_ || campaign_->in_combat() || !can_leave())
    {
        throw std::runtime_error("Teleport needs a quiet moment outside events");
    }
    const auto target = teleport_target(map);
    if (!target)
    {
        throw std::runtime_error("Teleport goes only to a place the party has been.");
    }
    const auto &arrival = *target;
    const unsigned script = map ? town_->districts.at(map)->script : 0;
    campaign_->use_camp_action(caster, caster, action);
    snapshot_.dialogue = "Teleport takes the party away.";
    if (script == current_script_)
    {
        arrive(arrival);
        update_travel_mode();
        return;
    }
    enter_script(script, arrival);
}

void RolfTourSession::keep_norris_loot_offered()
{
    constexpr unsigned kutos_well_script = 29, kutos_well_bank = 8;
    constexpr EclAddress loot_offered{0x4A0F}, norris_reward{0x4AA6};
    constexpr std::uint16_t offered = 250, reward_due = 254, loot_treasure = 0x9FE8;
    if (game() != GoldBoxGame::pool_of_radiance || !campaign_ || !current_area_ ||
        current_script_ != kutos_well_script || area_resources().bank != kutos_well_bank ||
        machine_.variable(loot_offered) != 0 || machine_.variable(norris_reward) < reward_due)
    {
        return;
    }
    const auto loot = treasure_identity(loot_treasure);
    if (std::ranges::find(campaign_->state().claimed_rewards, loot) !=
            campaign_->state().claimed_rewards.end() ||
        treasure_service_.awaits(loot))
    {
        return;
    }
    machine_.bind_variable(loot_offered, offered);
}

void RolfTourSession::show_mines_safety()
{
    if (game() != GoldBoxGame::secret_of_the_silver_blades)
    {
        return;
    }
    constexpr std::uint16_t soul_freed = 1, mayor_thanked = 255;
    const auto soul = machine_.variable(secret_soul_cell);
    const bool safe = soul == soul_freed || (mines_stay_safe_ && soul == mayor_thanked);
    machine_.bind_variable(secret_mines_safe, safe ? 1 : 0);
}

void RolfTourSession::enter_script(unsigned script, const TeleportArrival &arrival)
{
    // Another script's map: its script takes over and its entry runs, as when
    // the party walks in, and then the party stands on the spot.
    const auto program = town_->programs.find(script);
    if (program == town_->programs.end())
    {
        throw std::runtime_error("The map's script is missing");
    }
    const auto bank = town_->script_banks.find(script);
    machine_.switch_program(program->second);
    machine_.bind_variable(game_cell(EclAddress{0x49F2}),
                           static_cast<std::uint16_t>(current_script_));
    machine_.bind_variable(
        game_cell(ecl_script_bank),
        static_cast<std::uint16_t>(bank == town_->script_banks.end() ? 3 : bank->second));
    current_script_ = script;
    snapshot_.script_id = current_script_;
    teleport_arrival_ = arrival;
    // As NEW ECL does, Gateway's script starts in a dungeon.
    if (game() == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        machine_.bind_variable(game_cell(ecl_in_3d_area), 1);
    }
    arrive(arrival);
    begin_event(EventTrigger::step, 4);
    event_stage_ = EventStage::area_entry;
}

void RolfTourSession::arrive(const TeleportArrival &arrival)
{
    change_area(arrival.map);
    if (arrival.map)
    {
        machine_.bind_variable(game_cell(ecl_current_map), static_cast<std::uint16_t>(arrival.map));
    }
    // A wilderness script's cave or grove is a 3D area, not the wilderness map.
    if (game() == GoldBoxGame::pool_of_radiance && current_script_ >= 25 && current_script_ <= 27)
    {
        machine_.bind_variable(game_cell(ecl_in_3d_area), 1);
    }
    bind_pose(arrival.pose);
}

const std::vector<AnimationFrame> *RolfTourSession::pic_frames(unsigned id) const
{
    const auto &animations = area_resources().animations;
    const auto own = animations.find(id);
    if (own == animations.end())
    {
        return nullptr;
    }
    constexpr EclAddress recoloured{0x4E}, colors_record{0x4F};
    if (game() != GoldBoxGame::treasures_of_the_savage_frontier ||
        machine_.variable(recoloured) != id)
    {
        return &own->second;
    }
    const auto colors = town_->picture_colors.find(machine_.variable(colors_record));
    const auto record = town_->pic_records.find(id);
    if (colors == town_->picture_colors.end() || record == town_->pic_records.end())
    {
        return &own->second;
    }
    if (!recoloured_picture_ || recoloured_picture_->picture != id ||
        recoloured_picture_->colors != colors->first)
    {
        // The color record's run is laid over the picture's own colors.
        auto table = vga_color_table(record->second.palette);
        const auto &run = colors->second;
        for (std::size_t n = 0; n < run.colors.size() && run.first + n < table.size(); ++n)
        {
            table[run.first + n] = run.colors[n];
        }
        std::vector<AnimationFrame> frames;
        for (const auto &frame : record->second.frames)
        {
            frames.push_back({frame.delay, vga_rgba(frame.image, table)});
        }
        recoloured_picture_ = RecolouredPicture{id, colors->first, std::move(frames)};
    }
    return &recoloured_picture_->frames;
}

std::optional<unsigned> RolfTourSession::scene_animation_record() const
{
    if (encounters_.showing_monster_picture())
    {
        return encounters_.monster_picture_id();
    }
    // The close-up has played: the fight takes over.
    if (snapshot_.phase == TourPhase::combat)
    {
        return std::nullopt;
    }
    const auto beside_the_party =
        snapshot_.sprite_frame == 0 && machine_.variable(game_cell(EclAddress{0x6DE1})) == 255;
    const auto id = picture_           ? picture_animation_id_
                    : beside_the_party ? encounters_.monster_picture_id()
                                       : std::nullopt;
    if (!id)
    {
        return std::nullopt;
    }
    const auto &animations = area_resources().animations;
    const auto found = animations.find(*id);
    return found != animations.end() && found->second.size() > 1 ? id : std::nullopt;
}

const std::vector<AnimationFrame> *RolfTourSession::scene_animation() const
{
    if (encounters_.showing_monster_picture())
    {
        return monster_picture();
    }
    const auto record = scene_animation_record();
    return record ? pic_frames(*record) : nullptr;
}

std::optional<std::pair<unsigned, unsigned>> RolfTourSession::scene_animation_source() const
{
    const auto record = scene_animation_record();
    if (!record)
    {
        return std::nullopt;
    }
    return std::pair{area_resources().bank, *record};
}

// Curse's root area is its wilderness. Krynn's wilderness and outposts
// instead retain the previous district while running their own menus.
bool RolfTourSession::in_curse_wilderness() const
{
    return (game() != GoldBoxGame::pool_of_radiance && current_area_ == 0) ||
           ((game() == GoldBoxGame::champions_of_krynn ||
             game() == GoldBoxGame::death_knights_of_krynn) &&
            (current_script_ == 16 || current_script_ == 17));
}

bool RolfTourSession::in_champions_story_rest() const
{
    // ECL3:96 offers safe camps during the flight and in the windcaptain's
    // chamber. Its search entry resumes the story when the player leaves.
    return game() == GoldBoxGame::champions_of_krynn && current_script_ == 96 &&
           (machine_.variable(EclAddress{0x4C0A}) == 1 ||
            machine_.variable(EclAddress{0x4C07}) == 1);
}

void RolfTourSession::finish_event()
{
    if (game() == GoldBoxGame::pool_of_radiance)
    {
        for (const auto &door : script_secret_doors)
        {
            if (door.map == current_area_ && door.visible_wall &&
                machine_.consume_script_write(game_cell(EclAddress{door.flag})))
            {
                ++snapshot_.picture_revision;
            }
        }
    }
    const bool proclamation_square = game() == GoldBoxGame::pool_of_radiance &&
                                     current_area_ == 0 && current_script_ == 0 &&
                                     snapshot_.pose.x == 3 && snapshot_.pose.y == 4;
    if (event_stage_ == EventStage::search && proclamation_square)
    {
        const auto &pose = snapshot_.pose;
        machine_.bind_variable(ecl_wall_ahead, map_.at(pose.x, pose.y).walls[index(pose.facing)]);
    }
    read_character();
    // Another script may follow in this event; it must see the settled purse.
    for (const auto &w : character_reply(selected_character_).writes)
    {
        machine_.bind_variable(w.address, w.value);
    }
    publish_pose();
    if (matrix_ending_completed())
    {
        // Matrix quits here; settle its event so the complete at-win team
        // can be saved without running a new search or area-entry script.
        snapshot_.game_won = true;
        snapshot_.tour_finished = true;
        snapshot_.phase = TourPhase::completed;
        snapshot_.choices.clear();
        snapshot_.continue_ticket = 0;
        snapshot_.dialogue +=
            (snapshot_.dialogue.empty() ? "" : "\n\n") + std::string("You have won.");
        event_stage_ = EventStage::none;
        event_checkpoint_.reset();
        pending_movement_.reset();
        transition_ = false;
        ++snapshot_.revision;
        return;
    }
    // Death Knights sets 4CD0 before the final battle. Only the authored
    // council's closing address completes it. Preserve the win while the
    // area-entry search starts its own invocation and clears the trace.
    // Later visits take another branch and cannot repeat the announcement.
    if (game() == GoldBoxGame::death_knights_of_krynn && current_script_ == 48 &&
        machine_.variable(EclAddress{0x4CD0}) == 1 &&
        std::ranges::find(machine_.trace(), 0x87FFu) != machine_.trace().end())
    {
        snapshot_.game_won = true;
    }
    if (transition_)
    {
        transition_ = false;
        event_stage_ = EventStage::area_entry;
        if (!machine_.start(4))
        {
            throw EclError("Cannot enter town building script");
        }
        return;
    }
    if (event_stage_ == EventStage::step && overland())
    {
        overland_step();
        search_destination();
        return;
    }
    if (event_stage_ == EventStage::step && snapshot_.solar_map && pending_movement_)
    {
        buck_rogers_.solar_map_step(*this);
        search_destination();
        return;
    }
    if (event_stage_ == EventStage::step && vga_area_map())
    {
        if (pending_movement_)
        {
            vga_.vga_area_step(*this);
        }
        search_destination();
        return;
    }
    if (event_stage_ == EventStage::step)
    {
        if (game() == GoldBoxGame::dark_queen_of_krynn && pending_movement_)
        {
            // Native game_loop records the square after the pre-move
            // script, even when that script transferred the party or
            // blocks MoveResolve. Its post-move entry compares these cells.
            machine_.bind_variable(game_cell(EclAddress{0x49F0}),
                                   static_cast<std::uint16_t>(snapshot_.pose.x));
            machine_.bind_variable(game_cell(EclAddress{0x49F1}),
                                   static_cast<std::uint16_t>(snapshot_.pose.y));
        }
        // A step entry run with no move (Treasures' after a cast) searches
        // where the party stands.
        const bool moved = pending_movement_ && move_party(*pending_movement_);
        if (pending_movement_ && !moved)
        {
            if (doors_.locked_door_ahead(*this))
            {
                doors_.show_locked_door(*this);
                return;
            }
            snapshot_.dialogue = "The way is blocked.";
        }
        if (moved && game() == GoldBoxGame::pool_of_radiance && current_area_ == 0 &&
            current_script_ == 0 && snapshot_.pose.x == 3 && snapshot_.pose.y == 4)
        {
            // The authored wall event sets 4A13 before printing and skips the
            // notice when it is still set. Reopen it on arrival so the current
            // proclamations are shown on later visits as well. The event only
            // reads the notice when it sees the City Hall wall. Allow arrivals
            // from any direction without changing the party's actual facing.
            constexpr EclAddress proclamation_seen{0x4A13};
            constexpr std::uint16_t city_hall_wall = 11;
            machine_.bind_variable(proclamation_seen, 0);
            machine_.bind_variable(ecl_wall_ahead, city_hall_wall);
        }
        if (moved && game() == GoldBoxGame::pool_of_radiance && current_area_ == 0 &&
            snapshot_.pose.x == 5 && snapshot_.pose.y == 5)
        {
            // City Hall's clerk leaves the party in the office. Remember
            // the entrance so the service exit can finish the visit.
            service_exit_ = service_entrance();
        }
        search_destination();
        return;
    }
    if (event_stage_ == EventStage::area_entry)
    {
        if (teleport_arrival_)
        {
            arrive(*std::exchange(teleport_arrival_, std::nullopt));
        }
        update_travel_mode();
        // Curse's wilderness offers its camp (PROGRAM 9) before its menu: the
        // camp comes first, and the menu when it ends.
        if (!((in_curse_wilderness() || in_champions_story_rest()) && snapshot_.camp_offered))
        {
            event_stage_ = EventStage::search;
            // The original redraws the view before the next entries, which
            // reads the event of the square the entry put the party on: the
            // Kraken headquarters' landing moves it after loading the map
            // (ECL4:13 0x8092), and its square's event is not the one before.
            machine_.bind_variable(game_cell(ecl_cell_event),
                                   map_.at(machine_.variable(game_cell(ecl_party_x)),
                                           machine_.variable(game_cell(ecl_party_y)))
                                       .event_raw);
            // Native RunNewScript invokes the pre-move entry once before
            // its arrival search, without moving the party. In particular,
            // wilderness entry consumes its departure lock here; deferring
            // that call until the player's first step traps Luminari's exits.
            const bool native = game() == GoldBoxGame::dark_queen_of_krynn;
            if (native)
            {
                event_stage_ = EventStage::step;
                pending_movement_.reset();
            }
            if (!machine_.start(native ? 0 : 1))
            {
                throw EclError("Cannot search building entrance");
            }
            return;
        }
    }
    if (event_stage_ == EventStage::pre_camp)
    {
        if (!campaign_)
        {
            throw EclError("Rest requires campaign rules");
        }
        // Treasures' camp tells its romance first (camp.pas, CampMainMenu),
        // a camp from its open menu having told it as the menu opened.
        if (!camp_from_menu_ && !std::exchange(romance_told_, false) && vga_.tell_romance(*this))
        {
            return;
        }
        const auto interval = machine_.variable(game_cell(ecl_rest_check_interval)),
                   chance = machine_.variable(game_cell(ecl_rest_interruption_chance));
        const auto add_camp_line = [this](std::string_view line)
        {
            if (!snapshot_.dialogue.empty())
            {
                snapshot_.dialogue += '\n';
            }
            snapshot_.dialogue += line;
            log_diagnostic(LogPriority::info, "camp", line);
        };
        if (std::exchange(camp_opening_, false))
        {
            // Opened, the camp menu waits for the player (open_camp).
            camp_menu_open_ = snapshot_.camp_menu_open = true;
        }
        // Native camp.c disables Rest only for a certain encounter at the
        // first check. Its quiet citadel rooms use interval 0, chance 255:
        // no checks run there, so the chance byte cannot forbid resting.
        else if (game() == GoldBoxGame::dark_queen_of_krynn ? interval == 1 && chance >= 100
                                                            : chance == 255)
        {
            camp_fixing_ = false;
            add_camp_line("Rest is not allowed here.");
        }
        else if (std::exchange(camp_fixing_, false))
        {
            // Treasures' camp Fix: an interruption ends it as it ends a rest.
            auto outcome = vga_.fix_party(*this,
                                          [this](unsigned count)
                                          {
                                              return machine_.engine_random(count);
                                          });
            // A later event reads the selected native record back into the party.
            // Publish the HP and status of this Fix (including a completed first pass).
            for (const auto &write : character_reply(selected_character_).writes)
            {
                machine_.bind_variable(write.address, write.value);
            }
            synchronize_clock();
            for (const auto &word : outcome.words)
            {
                add_camp_line(english(word));
            }
            snapshot_.host_dialogue = std::move(outcome.words);
            if (outcome.interrupted_after)
            {
                event_stage_ = EventStage::camp_interrupted;
                if (!machine_.start(3))
                {
                    throw EclError("Cannot enter camp interruption script");
                }
                return;
            }
        }
        else if (camp_service_.memorizing())
        {
            // The casters chose their spells, and the rest went on for them:
            // an interruption within that time comes now (gametime.pas,
            // CampRest rolls it each step), with the same dice foreseen.
            const auto waited = camp_service_.end_memorizing();
            const auto went_on = static_cast<unsigned>(campaign_->last_rest_minutes() -
                                                       waited.rest.duration_minutes);
            const auto broken =
                went_on ? camp_service_.rest_interruption(interval, chance, went_on,
                                                          [this](unsigned count)
                                                          {
                                                              return machine_.engine_random(count);
                                                          })
                        : std::nullopt;
            if (waited.interrupted || broken)
            {
                if (broken)
                {
                    log_diagnostic(LogPriority::info, "camp",
                                   "interrupted after " +
                                       std::to_string(waited.rest.duration_minutes + *broken) +
                                       " minutes");
                }
                interrupt_camp();
                return;
            }
            add_camp_line(rest_complete_line(waited.rest, true));
            for (const auto &w : character_reply(selected_character_).writes)
            {
                machine_.bind_variable(w.address, w.value);
            }
            synchronize_clock();
        }
        else if (inn_rest_ || camp_rest_)
        {
            const auto clock = game_clock();
            const auto minute = 60 * clock.hour + clock.minute;
            const auto plan = camp_rest_ ? campaign_->preview_camp_rest(*camp_rest_, minute)
                                         : campaign_->preview_inn_rest(*inn_rest_, minute);
            const auto broken = camp_service_.rest_interruption(
                interval, chance, static_cast<unsigned>(plan.duration.count()),
                [this](unsigned sides)
                {
                    return machine_.engine_random(sides);
                });
            if (broken)
            {
                if (camp_rest_)
                {
                    (void)campaign_->rest_at_camp(*camp_rest_, minute,
                                                  std::chrono::minutes{*broken});
                    for (const auto &write : character_reply(selected_character_).writes)
                    {
                        machine_.bind_variable(write.address, write.value);
                    }
                }
                else
                {
                    campaign_->advance_time(std::chrono::minutes{*broken});
                }
                synchronize_clock();
                interrupt_camp();
                return;
            }
            const auto result = camp_rest_ ? campaign_->rest_at_camp(*camp_rest_, minute)
                                           : campaign_->rest_at_inn(*inn_rest_, minute);
            const auto line = [&]() -> rules::Message
            {
                if (!result.recovered)
                {
                    return {"The party rests, but no one can benefit from another Long Rest.", {}};
                }
                if (camp_rest_)
                {
                    return result.injured
                               ? rules::
                                     Message{"Camp rest complete. Some party members still need healing.",
                                             {}}
                               : rules::Message{"Camp rest complete. The party is fully healed.",
                                                {}};
                }
                return result.injured
                           ? rules::
                                 Message{"Inn rest complete. Some party members still need healing.",
                                         {}}
                           : rules::Message{"Inn rest complete. The party is fully healed.", {}};
            }();
            if (camp_rest_)
            {
                add_camp_line(rules::english(line));
                snapshot_.host_dialogue = {line};
            }
            else
            {
                log_diagnostic(LogPriority::info, "camp", rules::english(line));
                snapshot_.inn_rest_notice = line;
            }
            for (const auto &write : character_reply(selected_character_).writes)
            {
                machine_.bind_variable(write.address, write.value);
            }
            synchronize_clock();
        }
        else
        {
            const bool any_length = campaign_->rule_module().rests_any_length();
            if (const auto rested = camp_service_.rest_interruption(*this, interval, chance))
            {
                log_diagnostic(LogPriority::info, "camp",
                               "interrupted after " + std::to_string(*rested) + " minutes");
                // Under rules that rest any length the time rested heals and
                // finishes the spells whose preparation it covered
                // (gametime.pas, CampRest); otherwise an interrupted rest
                // grants nothing and leaves nothing to resume.
                const auto granted =
                    any_length ? camp_service_.camp_rest(*this, std::chrono::minutes{*rested})
                               : std::nullopt;
                if (!granted)
                {
                    campaign_->advance_time(std::chrono::minutes{*rested});
                }
                else if (campaign_->state().spell_rest)
                {
                    campaign_->interrupt_rest_at(std::chrono::minutes{*rested});
                }
                synchronize_clock();
                if (granted && campaign_->state().spell_rest)
                {
                    camp_service_.wait_for_spells(
                        {true, campaign_->state().time_minutes, *granted});
                    ++snapshot_.revision;
                    return;
                }
                interrupt_camp();
                return;
            }
            const auto rested = camp_service_.camp_rest(*this);
            if (rested && any_length && campaign_->state().spell_rest)
            {
                camp_service_.foresee_rest_interruption(*this, interval, chance);
                synchronize_clock();
                camp_service_.wait_for_spells({false, campaign_->state().time_minutes, *rested});
                ++snapshot_.revision;
                return;
            }
            if (rested)
            {
                add_camp_line(rest_complete_line(*rested, any_length));
            }
            else
            {
                add_camp_line("Rest denied: no active member is eligible.");
            }
            for (const auto &w : character_reply(selected_character_).writes)
            {
                machine_.bind_variable(w.address, w.value);
            }
            synchronize_clock();
        }
    }
    const bool requested_memorization =
        (inn_rest_ && inn_rest_->until_memorized) || (camp_rest_ && camp_rest_->until_memorized);
    const bool ending_inn_rest =
        (event_stage_ == EventStage::pre_camp || event_stage_ == EventStage::camp_interrupted) &&
        std::exchange(inn_rest_, std::nullopt).has_value();
    const bool ending_camp_rest =
        (event_stage_ == EventStage::pre_camp || event_stage_ == EventStage::camp_interrupted) &&
        std::exchange(camp_rest_, std::nullopt).has_value();
    encounters_.end_meeting(snapshot_);
    if (event_stage_ == EventStage::camp_interrupted && rest_warded_)
    {
        rest_warded_ = false;
        snapshot_.dialogue += (snapshot_.dialogue.empty() ? "" : "\n") +
                              std::string("The Magic Circle keeps the creatures away.");
        if (!ending_inn_rest && !ending_camp_rest)
        {
            if (const auto rested = camp_service_.camp_rest(*this))
            {
                snapshot_.dialogue +=
                    "\n" + rest_complete_line(*rested, campaign_->rule_module().rests_any_length());
            }
        }
        synchronize_clock();
    }
    else if (event_stage_ == EventStage::camp_interrupted)
    {
        snapshot_.dialogue += (snapshot_.dialogue.empty() ? "" : "\n") +
                              std::string("The rest was interrupted. Rest again to recover.");
    }
    if (event_stage_ == EventStage::camp_interrupted && requested_memorization && campaign_)
    {
        const auto pending = campaign_->unfinished_spell_preparation();
        if (!pending.empty())
        {
            snapshot_.dialogue += "\nSpells still to memorize\n" + pending;
        }
    }
    // A clock the event's script set is the campaign's before anything saves.
    synchronize_clock();
    event_checkpoint_.reset();
    // A script that walks the party out of the shop itself, as Gateway's turn
    // round, step and turn back, leaves it outside already.
    const auto left_shop_pose = shop_service_.take_left_shop_pose();
    if (left_shop_pose && left_shop_pose->x == snapshot_.pose.x &&
        left_shop_pose->y == snapshot_.pose.y)
    {
        step_out_of_shop();
    }
    // Keep the entrance through the rest dialog and any scripted follow-up.
    const bool waiting_at_inn =
        snapshot_.inn_rest_offered || (ending_inn_rest && script_after_camp_);
    if (const auto exit =
            waiting_at_inn ? std::nullopt : std::exchange(service_exit_, std::nullopt);
        exit && exit->area == current_area_)
    {
        const auto same_square = [&](PartyPose pose)
        {
            return pose.x == snapshot_.pose.x && pose.y == snapshot_.pose.y;
        };
        // A script can walk the party out. Finish at the entrance with the
        // outward facing if it is still inside or already on that doorstep.
        if (same_square(exit->inside) || same_square(exit->outside))
        {
            const bool steps_out = same_square(exit->inside);
            const auto side = index(exit->outside.facing);
            const auto &door = map_.at(exit->inside.x, exit->inside.y);
            const bool walkable = door.doors[side] == 1 || (!door.doors[side] && !door.walls[side]);
            if (ending_inn_rest && steps_out && walkable)
            {
                // Run the same step and destination scripts as a manual exit.
                // The paid room's flag and the encounter clock update there.
                bind_pose({exit->inside.x, exit->inside.y, exit->outside.facing});
                pending_movement_ = ExplorationCommand::forward;
                auto rest_notice = std::move(snapshot_.inn_rest_notice);
                begin_event(EventTrigger::step);
                snapshot_.inn_rest_notice = std::move(rest_notice);
                return;
            }
            bind_pose(exit->outside);
            if (ending_inn_rest && game() == GoldBoxGame::pool_of_radiance && current_area_ == 0 &&
                current_script_ == 0)
            {
                // The inn normally resets its paid-room flag when the party
                // walks out (ECL3:0, AE6D). The rest exit skips that step.
                machine_.bind_variable(EclAddress{0x4A07}, 0);
            }
            if (steps_out && ending_inn_rest)
            {
                doors_.party_moved();
                ++snapshot_.footsteps;
            }
            if (steps_out && campaign_)
            {
                pass_time(snapshot_.searching ? step_times_.searching : step_times_.step);
                synchronize_clock();
            }
            // Prepare Word of Recall from the doorstep after leaving services.
            if (temple_square_ && temple_square_->script == current_script_ &&
                temple_square_->pose == exit->inside)
            {
                temple_square_->pose = exit->outside;
            }
        }
    }
    // These offered safe camps wait for the player to leave; that decision,
    // rather than the first night's rest, resumes the native story.
    if ((in_champions_story_rest() || script_after_camp_) &&
        (event_stage_ == EventStage::pre_camp || event_stage_ == EventStage::camp_interrupted))
    {
        snapshot_.camp_offered = !ending_inn_rest;
    }
    // After a camp in Curse's wilderness, its menu returns.
    else if (in_curse_wilderness() &&
             (event_stage_ == EventStage::pre_camp || event_stage_ == EventStage::camp_interrupted))
    {
        event_stage_ = EventStage::search;
        if (!machine_.start(1))
        {
            throw EclError("Cannot return to the wilderness");
        }
        return;
    }
    if (game() == GoldBoxGame::death_knights_of_krynn && snapshot_.game_won)
    {
        notice("Lord Soth is banished, and Sturm's body is at rest. You have won.");
        return;
    }
    // Secret and Treasures have no ending of their own: the scripts tell of
    // the soul's freeing or of Freezefire's fall and the game goes on. The
    // event that does it wins the game as it ends (docs/PROJECT-REFERENCE.md), and the
    // win is shown until the player goes on.
    if (const auto won = traits(game()).won_cell;
        won && won_cell_at_event_start_ == 0 && machine_.variable(*won) == 1)
    {
        won_cell_at_event_start_ = 1;
        snapshot_.game_won = true;
        notice(game() == GoldBoxGame::secret_of_the_silver_blades
                   ? "Eldamar's soul is free, and the Dreadlord is no more. You have won."
                   : "You have won.");
        return;
    }
    snapshot_.phase = TourPhase::completed;
    snapshot_.choices.clear();
    snapshot_.continue_ticket = 0;
    ++snapshot_.revision;
    if (ending_inn_rest && script_after_camp_)
    {
        auto rest_notice = std::move(snapshot_.inn_rest_notice);
        begin_event(EventTrigger::look, std::nullopt, {}, std::exchange(script_after_camp_, {}));
        snapshot_.inn_rest_notice = std::move(rest_notice);
        return;
    }
    if (event_stage_ == EventStage::search && !overland())
    {
        doors_.search_for_secret_door(*this);
        shop_service_.open_own_shop(*this);
    }
}

// After a script's entry, Pool of Radiance travels the wilderness map when the
// script is a wilderness's (25 west, 26 central, 27 east) and left its 3D-area
// cell clear; otherwise it is in a 3D area. The later games number other areas
// 25 to 27, and an area map of theirs is vga_area_map's.
void RolfTourSession::update_travel_mode()
{
    const bool wilderness =
        game() == GoldBoxGame::pool_of_radiance && current_script_ >= 25 && current_script_ <= 27;
    if (wilderness && machine_.variable(game_cell(ecl_in_3d_area)) == 0)
    {
        if (!town_->overland)
        {
            throw EclError("The wilderness map needs START.EXE");
        }
        travel_mode_ = current_script_ - 23;
    }
    else
    {
        travel_mode_ = 1;
    }
    publish_pose();
}

// The original's StepOverland: a step in the party's direction, kept on the
// window, unless the square's terrain is impassable or a poisoned river
// before the Pyramid's sorcerer falls; it takes half a day.
bool RolfTourSession::overland_step()
{
    if (machine_.variable(game_cell(EclAddress{0x6DC9})) == 255)
    {
        return false;
    }
    const auto &world = *town_->overland;
    const auto direction = machine_.variable(game_cell(ecl_overland_direction)) % 8;
    const auto x = static_cast<unsigned>(std::clamp<int>(
                   machine_.variable(game_cell(ecl_overland_x)) + directions::step_x[direction], 0,
                   OverlandWorld::window_columns - 1)),
               y = static_cast<unsigned>(std::clamp<int>(
                   machine_.variable(game_cell(ecl_overland_y)) + directions::step_y[direction], 0,
                   OverlandWorld::rows - 1));
    switch (overland_passage(world.at(world.window_start[travel_mode_ - 2] + x, y)))
    {
    case OverlandPassage::closed:
        return false;
    case OverlandPassage::river:
        if (machine_.variable(game_cell(pyramid_valley_healed)) == 0)
        {
            snapshot_.dialogue = "The river's stench drives you back.";
            return false;
        }
        break;
    case OverlandPassage::open:
        break;
    }
    machine_.bind_variable(game_cell(ecl_overland_x), static_cast<std::uint16_t>(x));
    machine_.bind_variable(game_cell(ecl_overland_y), static_cast<std::uint16_t>(y));
    if (campaign_)
    {
        pass_time(std::chrono::hours{12});
    }
    synchronize_clock();
    publish_pose();
    return true;
}

// As in the original, the party's cell is searched even when the step failed.
void RolfTourSession::search_destination()
{
    pending_movement_.reset();
    event_stage_ = EventStage::search;
    if (!machine_.start(1))
    {
        throw EclError("Cannot search destination");
    }
}

bool DoorHost::locked_door_ahead(const TourHost &tour) const
{
    if (!tour.campaign() || !tour.pending_movement() ||
        tour.script_machine().variable(tour.game_cell(EclAddress{0x6DC9})) == 255)
    {
        return false;
    }
    const auto edge = edge_ahead(tour.loaded_map(), tour.screen().pose);
    const auto &from = tour.loaded_map().at(edge.x, edge.y);
    const auto &to = tour.loaded_map().at(edge.next_x, edge.next_y);
    const auto passable_or_locked = [](unsigned wall, std::uint8_t door)
    {
        return !wall || door == 1 || lock(door);
    };
    return (lock(from.doors[index(edge.side)]) || lock(to.doors[index(edge.other)])) &&
           passable_or_locked(from.walls[index(edge.side)], from.doors[index(edge.side)]) &&
           passable_or_locked(to.walls[index(edge.other)], to.doors[index(edge.other)]);
}

bool DoorHost::wizard_locked_ahead(const TourHost &tour) const
{
    const auto edge = edge_ahead(tour.loaded_map(), tour.screen().pose);
    return tour.loaded_map().at(edge.x, edge.y).doors[index(edge.side)] == wizard_locked_door ||
           tour.loaded_map().at(edge.next_x, edge.next_y).doors[index(edge.other)] ==
               wizard_locked_door;
}

void DoorHost::show_locked_door(TourHost &tour)
{
    door_menu_ = true;
    door_choices_.clear();
    tour.screen().choices.clear();
    // A hidden entrance's lock is picked or opened by Knock (SECRET-1).
    if (!entrance_ahead(tour) && !bash_closed_)
    {
        door_choices_.push_back(DoorMethod::bash);
        tour.screen().choices.push_back("Bash");
    }
    if (!pick_tried_ && tour.campaign()->can_try_door(DoorMethod::pick))
    {
        door_choices_.push_back(DoorMethod::pick);
        tour.screen().choices.push_back("Pick");
    }
    if (tour.campaign()->can_try_door(DoorMethod::knock))
    {
        door_choices_.push_back(DoorMethod::knock);
        tour.screen().choices.push_back("Knock");
    }
    tour.screen().choices.push_back("Exit");
    tour.screen().dialogue = wizard_locked_ahead(tour) ? "Wizard locked." : "Locked.";
    tour.screen().phase = TourPhase::awaiting_continue;
    tour.screen().continue_ticket = tour.new_ticket();
    ++tour.screen().revision;
}

void DoorHost::try_locked_door(TourHost &tour, DoorMethod method)
{
    if (method == DoorMethod::pick)
    {
        pick_tried_ = true;
    }
    const int difficulty =
        wizard_locked_ahead(tour) ? wizard_locked_difficulty : locked_door_difficulty;
    const bool single_step =
        tour.plays_original_records() && original::uses_curse_door_rules(tour.game());
    if (single_step && method == DoorMethod::pick && difficulty == wizard_locked_difficulty)
    {
        return;
    }
    const auto attempts = tour.campaign()->try_door(method, difficulty);
    for (const auto &attempt : attempts)
    {
        tour.screen().door_checks.push_back(
            {tour.campaign()->member(attempt.member).character.sheet().name, method,
             attempt.roll.die, attempt.roll.total, attempt.difficulty, attempt.thieves_tools,
             attempt.magic_lock_picks, attempt.roll.native_sides,
             attempt.roll.native_success_faces});
    }
    if (attempts.empty() || attempts.back().roll.total < attempts.back().difficulty)
    {
        // BashDoor clears the choice when a member has insufficient Strength,
        // after allowing later members to try. A failed die alone permits a retry.
        if (method == DoorMethod::bash && difficulty == wizard_locked_difficulty &&
            tour.plays_original_records() &&
            std::ranges::any_of(attempts,
                                [](const DoorAttempt &attempt)
                                {
                                    return attempt.roll.die == 0;
                                }))
        {
            bash_closed_ = true;
        }
        return;
    }
    tour.screen().door_opened = true;
    // A hidden entrance stays open for good (SECRET-1).
    const auto *shop = entrance_ahead(tour);
    if (shop)
    {
        entrances_[shop->id] = EntranceState::open;
    }
    if (method == DoorMethod::knock && single_step && !shop)
    {
        if (!tour.move_party(*tour.pending_movement(), true))
        {
            throw EclError("The party could not pass the lock");
        }
        return;
    }
    auto &map = tour.loaded_map();
    const auto edge = edge_ahead(map, tour.screen().pose);
    if (!shop && (method == DoorMethod::bash || method == DoorMethod::pick))
    {
        opened_doors_.insert(door_edge_key(tour.current_area(), map, edge));
    }
    unlock_edge(map, edge);
    if (!tour.move_party(*tour.pending_movement()))
    {
        throw EclError("The opened door is still blocked");
    }
}

// Names who parleys: the spokesman whose reaction score the event started with.
void RolfTourSession::announce_spokesman()
{
    if (!campaign_)
    {
        return;
    }
    if (const auto speaker = campaign_->spokesman())
    {
        snapshot_.dialogue +=
            "\n" + campaign_->member(speaker).character.sheet().name + " speaks for the party.";
    }
}

void RolfTourSession::notice(std::string message)
{
    message_only_ = true;
    snapshot_.dialogue = std::move(message);
    snapshot_.phase = TourPhase::awaiting_continue;
    snapshot_.choices = {"Continue"};
    snapshot_.continue_ticket = ++next_ticket_;
    ++snapshot_.revision;
}

void RolfTourSession::announce_win(std::uint64_t request, std::string dialogue)
{
    snapshot_.dialogue = std::move(dialogue);
    victory_ = true;
    snapshot_.game_won = true;
    await_continue(request);
}

void RolfTourSession::await_continue(std::uint64_t request)
{
    damage_request_ = request;
    snapshot_.phase = TourPhase::awaiting_continue;
    snapshot_.choices = {"Continue"};
    snapshot_.continue_ticket = ++next_ticket_;
    ++snapshot_.revision;
}

bool RolfTourSession::use_sting(std::uint64_t ticket)
{
    if (snapshot_.phase != TourPhase::awaiting_continue || !ticket ||
        ticket != snapshot_.continue_ticket || !hall_service_.use_sting(*this))
    {
        return false;
    }
    log_player("presses J under STING");
    return true;
}

std::optional<RolfTourSession::ServiceExit> RolfTourSession::service_entrance() const
{
    if (!event_checkpoint_ || snapshot_.overland || event_checkpoint_->area != current_area_ ||
        event_checkpoint_->snapshot.footsteps == snapshot_.footsteps)
    {
        return std::nullopt;
    }
    const auto approach = event_checkpoint_->snapshot.pose;
    const auto inside = snapshot_.pose;
    if (inside.x != map_.wrapped_x(static_cast<int>(approach.x) + step_x(approach.facing)) ||
        inside.y != map_.wrapped_y(static_cast<int>(approach.y) + step_y(approach.facing)))
    {
        return std::nullopt;
    }
    return ServiceExit{current_area_, inside, {approach.x, approach.y, reversed(approach.facing)}};
}

bool RolfTourSession::choose(std::uint64_t ticket, std::size_t choice)
{
    if (snapshot_.phase != TourPhase::awaiting_continue || !ticket ||
        ticket != snapshot_.continue_ticket || choice >= snapshot_.choices.size())
    {
        return false;
    }
    log_player("chooses \"" + snapshot_.choices[choice] + "\"");
    if (buck_rogers_menus_.choosing())
    {
        return buck_rogers_menus_.choose_in_buck_rogers_menu(*this, choice);
    }
    if (vga_.in_romance())
    {
        return vga_.choose_in_romance(*this, choice);
    }
    if (hall_service_.visiting())
    {
        const bool chosen = hall_service_.choose_at_hall(*this, choice);
        // Curse's win is won as the party leaves the win's training.
        if (const auto request = hall_service_.finished_win_training())
        {
            announce_win(*request, "You have won.");
        }
        return chosen;
    }
    if (vault_service_.visiting())
    {
        return vault_service_.choose_at_vault(*this, choice);
    }
    if (appraisal_service_.appraising())
    {
        // Done appraising, the party is back in the shop or temple.
        if (!appraisal_service_.choose(*this, choice))
        {
            if (temple_service_.visiting())
            {
                temple_service_.show_again(*this);
            }
            else
            {
                shop_service_.step_back(*this);
            }
        }
        return true;
    }
    if (temple_service_.visiting())
    {
        if (temple_service_.appraisal_chosen(choice))
        {
            appraisal_service_.open(*this);
            return true;
        }
        const auto inside = snapshot_.pose;
        const bool chosen = temple_service_.choose_at_temple(*this, choice);
        if (!chosen || temple_service_.visiting())
        {
            return chosen;
        }
        picture_.reset();
        picture_animation_id_.reset();
        snapshot_.sprite_frame = -1;
        ++snapshot_.picture_revision;
        if (!event_checkpoint_ || snapshot_.overland || event_checkpoint_->area != current_area_)
        {
            return true;
        }
        const auto approach = event_checkpoint_->snapshot.pose;
        if (const auto entrance = service_entrance())
        {
            service_exit_ = entrance;
        }
        else if (game() == GoldBoxGame::pool_of_radiance && current_area_ == 0 &&
                 approach == inside)
        {
            // Looking from the temple square, including after loading there,
            // starts a visit without recording a new step into its doorway.
            const auto outside = doorstep_for(inside);
            const auto &entry = map_.at(outside.x, outside.y);
            const auto toward_temple = index(reversed(outside.facing));
            if (entry.event_number() != map_.at(inside.x, inside.y).event_number() &&
                (!entry.walls[toward_temple] || entry.doors[toward_temple] == 1))
            {
                service_exit_ = ServiceExit{current_area_, inside, outside};
            }
        }
        return true;
    }
    if (damage_request_ && std::exchange(win_training_pending_, false))
    {
        // The closing story read, Curse's win opens its training.
        snapshot_.host_dialogue.clear();
        hall_service_.open_hall_after_win(*this, std::exchange(damage_request_, 0));
        return true;
    }
    if (damage_request_)
    {
        auto reply = character_reply(selected_character_);
        if (std::exchange(victory_, false))
        {
            snapshot_.game_won = false;
            reply.writes.push_back({game_cell(EclAddress{0x4AFD}), 255});
        }
        for (const auto &write : std::exchange(damage_writes_, {}))
        {
            reply.writes.push_back(write);
        }
        if (!machine_.resume_host(damage_request_, reply))
        {
            return false;
        }
        damage_request_ = 0;
        snapshot_.host_dialogue.clear();
        snapshot_.phase = TourPhase::running;
    }
    else if (encounters_.menu_open())
    {
        return encounters_.choose_encounter(*this, choice);
    }
    else if (who_request_)
    {
        const auto slot = who_slots_.at(choice);
        const auto previous = std::exchange(selected_character_, slot);
        // Secret's and Champions' WHO ends a failed search (EclWho); Curse's
        // and Gateway's leaves it for the new member's first status read.
        if (status_shows_failed_search(game()))
        {
            member_search_failed_ = false;
        }
        else if (failed_member_search())
        {
            arm_failed_search_read();
        }
        auto reply = character_reply(slot);
        if (!machine_.resume_host(who_request_, reply))
        {
            selected_character_ = previous;
            return false;
        }
        campaign_->select(slot);
        member_chosen_ = true;
        who_request_ = 0;
        who_slots_.clear();
        snapshot_.choosing_member = false;
        snapshot_.phase = TourPhase::running;
    }
    else if (doors_.menu_open())
    {
        try
        {
            doors_.choose(*this, choice);
            search_destination();
        }
        catch (const std::exception &e)
        {
            fail(e.what());
            return true;
        }
        snapshot_.phase = TourPhase::running;
    }
    else if (message_only_)
    {
        message_only_ = false;
        // Secret's win is shown until the player goes on.
        snapshot_.game_won = false;
        snapshot_.phase = TourPhase::completed;
    }
    else
    {
        // Gateway's engine prompts (a CALL) clear the text window once answered.
        const auto &pending = machine_.pending_request();
        const bool engine_prompt =
            pending && pending->instruction && pending->instruction->opcode == 45;
        const bool shop_offer = shop_browse_offer();
        const bool pass_through =
            shop_offer && choice == 2 && snapshot_.choices[choice] == "Pass through";
        const bool declined_shop_offer = shop_offer && choice == 1;
        auto reply = std::optional<std::size_t>(pass_through ? 1 : choice);
        if (pending && pending->kind == EclRequestKind::text)
        {
            reply.reset();
        }
        // ECL3:0 offers Run when the watch responds to either tavern incident.
        // It returns control to the party without clearing the watch's sprite.
        constexpr auto watch_after_brawl = 0xA81B;
        constexpr auto watch_after_pickpocket = 0xADC6;
        const bool fled_watch = game() == GoldBoxGame::pool_of_radiance && current_script_ == 0 &&
                                snapshot_.choices[choice] == "RUN" && pending &&
                                pending->instruction &&
                                (pending->instruction->address == watch_after_brawl ||
                                 pending->instruction->address == watch_after_pickpocket);
        std::optional<HallQuestion> answered;

        if (reply && snapshot_.choices.size() == 2)
        {
            answered = HallQuestion{snapshot_.dialogue, snapshot_.authored_dialogue,
                                    snapshot_.choices, choice};
        }

        if (!machine_.resume(menu_request_, reply))
        {
            return false;
        }

        answered_question_ = std::move(answered);

        if (fled_watch)
        {
            EncounterHost::clear_distance_sprite(*this);
        }
        if (declined_shop_offer)
        {
            shop_service_.leave_after_script(snapshot_.pose);
        }
        if (game() == GoldBoxGame::countdown_to_doomsday)
        {
            // Countdown's authored closing continue prompt announces its win;
            // continuing resumes the original return to Salvation unchanged.
            snapshot_.game_won = false;
        }
        if (engine_prompt)
        {
            snapshot_.dialogue.clear();
        }
        snapshot_.phase = TourPhase::running;
    }
    snapshot_.choices.clear();
    snapshot_.continue_ticket = 0;
    ++snapshot_.revision;
    return true;
}

bool RolfTourSession::input(std::uint64_t ticket, std::string_view value)
{
    if (snapshot_.phase != TourPhase::awaiting_input || !ticket ||
        ticket != snapshot_.continue_ticket)
    {
        return false;
    }
    log_player("answers \"" + std::string(value) + "\"");
    if (snapshot_.taking_credits)
    {
        return buck_rogers_menus_.input_credits(*this, value);
    }
    std::string native_amount;
    const auto &pending = machine_.pending_request();
    if (campaign_ && snapshot_.number_input && pending && pending->instruction &&
        takes_platinum_input(game(), current_script_, pending->instruction->address))
    {
        const auto exchange = platinum_in_purse_units(game(), campaign_->coin_rates());
        unsigned amount{};
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), amount);
        if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() ||
            amount % exchange != 0)
        {
            snapshot_.diagnostic =
                "Enter a gold amount in multiples of " + std::to_string(exchange) + " gp.";
            ++snapshot_.revision;
            return false;
        }
        native_amount = std::to_string(amount / exchange);
        value = native_amount;
    }
    if (!machine_.resume_input(menu_request_, value))
    {
        snapshot_.diagnostic = snapshot_.number_input ? "Enter a whole number from 0 to 65535."
                                                      : "Enter up to 40 characters.";
        ++snapshot_.revision;
        return false;
    }
    snapshot_.diagnostic.clear();
    snapshot_.phase = TourPhase::running;
    snapshot_.continue_ticket = 0;
    ++snapshot_.revision;
    return true;
}

std::string RolfTourSession::shoot_arrows(unsigned arrows, std::string_view missile,
                                          const rules::HazardAttack &arrow)
{
    const bool vowel = std::string_view("aeiou").find(missile.front()) != std::string_view::npos;
    const auto article = (vowel ? "\nAn " : "\nA ") + std::string(missile);
    std::string report;
    for (unsigned n = 0; n < arrows; ++n)
    {
        const auto hit = campaign_->hazard_attack(arrow);
        if (!hit)
        {
            // Spent on a member who is dead: the next may find another.
            continue;
        }
        const auto &result = hit->result;
        const auto &member = campaign_->member(hit->target);
        const auto &name = member.character.sheet().name;
        if (!result.hit)
        {
            log_hazard_rolls(snapshot_, plays_original_records(), result, arrow, name);
            report += article + " misses " + name + ".";
            continue;
        }
        report += article + (result.critical ? " critically hits " : " hits ") + name +
                  hurt(hit, arrow, false);
    }
    return report;
}

void RolfTourSession::finish_damage(std::uint64_t request)
{
    if (campaign_->spokesman())
    {
        await_continue(request);
        return;
    }
    // The script stops here: its following COMBAT must never start an empty
    // fight.
    snapshot_.dialogue += "\nThe party is defeated.";
    defeat_party();
}

void RolfTourSession::defeat_party()
{
    snapshot_.phase = TourPhase::defeated;
    snapshot_.choices.clear();
    snapshot_.continue_ticket = 0;
    ++snapshot_.revision;
}

std::string RolfTourSession::hurt(const std::optional<HazardHit> &hit,
                                  const rules::HazardAttack &hazard)
{
    return hurt(hit, hazard, true);
}

std::string RolfTourSession::hurt(const std::optional<HazardHit> &hit,
                                  const rules::HazardAttack &hazard, bool standalone)
{
    if (!hit)
    {
        return {};
    }
    const auto &result = hit->result;
    const auto &member = campaign_->member(hit->target);
    const auto &name = member.character.sheet().name;
    log_hazard_rolls(snapshot_, plays_original_records(), result, hazard, name);
    if (result.saved && result.damage == 0)
    {
        return "\n" + name + " avoids it.";
    }
    if (!result.hit)
    {
        return "\nThe hazard misses " + name + ".";
    }
    const auto damage = std::to_string(result.damage) + " damage.";
    auto report = standalone ? "\n" + name + " takes " + damage : " for " + damage;
    if (member.vitals.dead)
    {
        report += " " + name + " dies.";
    }
    else if (!result.death_saves.empty())
    {
        report += " " + name +
                  (member.vitals.hit_points ? " falls, then regains 1 HP."
                                            : " falls unconscious and is stable.");
    }
    return report;
}

bool RolfTourSession::handle_town_host(const EclRequest &request)
{
    const auto op = request.instruction->opcode;
    EclHostReply reply;
    // Operand n as a number; address_arg reads the operands that name a script cell.
    const auto arg = [&](unsigned n)
    {
        return request.arguments.at(n).number();
    };
    const auto address_arg = [&](unsigned n)
    {
        return request.arguments.at(n).address();
    };
    // The three item name words an item search gives after its type, the last
    // word first, as an item stores them (a last word of 0 matches any name).
    const auto searched_item_words = [&]
    {
        return std::array{static_cast<std::uint8_t>(arg(3)), static_cast<std::uint8_t>(arg(2)),
                          static_cast<std::uint8_t>(arg(1))};
    };
    const bool clock_moved = adopt_script_clock();
    // The party's own requests need a campaign party: a session copied without
    // one (detached_copy) refuses them rather than reading none.
    static constexpr std::array party_requests{11, 29, 30, 34, 35, 41, 46, 52, 54, 59, 62};
    if (!campaign_ &&
        std::find(party_requests.begin(), party_requests.end(), op) != party_requests.end())
    {
        throw EclError("This event needs the campaign party");
    }
    if (is_buck_rogers(game()) && buck_rogers_.handle_buck_rogers_host(*this, encounters_, request))
    {
        return true;
    }
    if (diagnostic_log_enabled())
    {
        log_diagnostic(
            LogPriority::debug, "script",
            "script " + std::to_string(current_script_) + " asks the host for op " +
                std::to_string(op) +
                (request.instruction ? " at " + std::to_string(request.instruction->address)
                                     : std::string{}) +
                ", record slot " + std::to_string(selected_character_.index) + " with " +
                std::to_string(machine_.variable(game_cell(ecl_character_hit_points))) + " HP");
    }
    // The script's writes into a staged monster's record take effect before
    // whatever it asks next: the original wrote them into the creature itself.
    write_staged_monster();
    switch (op)
    {
    case 10:
        if (is_buck_rogers(game()) && campaign_)
        {
            // EclLoadCharacter masks its refresh bit before walking the links.
            // On a failed search, only status reads as zero. The machine's
            // character window retains the last actual member's ordinal.
            read_character();
            selected_character_ = script_member_slot(arg(0) & 127);
            reply = character_reply(selected_character_);
            break;
        }
        if (const auto monster = staged_monster_index(arg(0) & 127))
        {
            // Pool of Radiance's creature list runs on from the party's
            // members to the staged monsters, so this index names one, which
            // becomes the current creature (eclvm.pas, EclLoadCharacter).
            // Writes made before it was current are not its.
            current_staged_monster_ = monster;
            (void)machine_.consume_script_write(game_cell(ecl_character_npc));
            (void)machine_.consume_script_write(game_cell(ecl_character_allegiance));
            break;
        }
        // A number past the party, and in Pool of Radiance past its staged
        // monsters too (the free-for-all's picks, 8 to 52, for a small
        // party), names no one: the current character or creature stays
        // current (EclLoadCharacter).
        if (campaign_ &&
            script_member_slot(static_cast<unsigned>(arg(0) & 127)).index >= ecl_scanned_slots)
        {
            if (current_staged_monster_)
            {
                break;
            }
            read_character();
            note_failed_member_search();
            reply = character_reply(selected_character_);
            break;
        }
        current_staged_monster_.reset();
        // Every path on names a member, which ends a failed search.
        clear_failed_member_search();
        // Gateway's LOAD CHARACTER with bit 7 makes the member at its position
        // current and, when the script has cleared the name and status,
        // removes that member (its EclLoadCharacter): Erek leaves with
        // Amanitas, though the record the script cleared is another's. The
        // cleared record is not read back into anyone.
        if (arg(0) >= 128 && game() == GoldBoxGame::gateway_to_the_savage_frontier && campaign_)
        {
            const auto target = script_member_slot(static_cast<unsigned>(arg(0) & 127));
            const auto leaving =
                target.index < 8 ? campaign_->state().slots[target.index] : MemberId{};
            const bool cleared = machine_.variable(game_cell(ecl_character_record)) == 0 &&
                                 machine_.variable(game_cell(ecl_character_status)) == 0;
            if (cleared && leaving)
            {
                campaign_->remove(leaving);
                if (selected_character_.index >= 8 ||
                    !campaign_->state().slots[selected_character_.index])
                {
                    selected_character_ = campaign_->state().selected_slot;
                }
            }
            else
            {
                read_character();
                if (leaving)
                {
                    selected_character_ = target;
                }
            }
            reply = character_reply(selected_character_);
            break;
        }
        // The 256-color engine's LOAD CHARACTER reads only its argument's
        // low seven bits (eclvm.pas, EclLoadCharacter, in Pools of
        // Darkness's and Treasures' reconstructions): FIND NPC's high bit
        // left on selects the member, as Myth Drannor's way out does with
        // Nacacia (ECL1:66 0x8658).
        if (arg(0) >= 128 && vga_engine(game()))
        {
            read_character();
            selected_character_ = script_member_slot(static_cast<unsigned>(arg(0) & 127));
            reply = character_reply(selected_character_);
        }
        else if (arg(0) >= 128)
        {
            // The low seven bits name the member as they do alone. The high one
            // sends that member away once the script has blanked the current
            // one's name and status (EclLoadCharacter): Dirten stays at the
            // cleansed Temple of Bane, ECL1:24 0xACC3.
            const auto named = script_member_slot(static_cast<unsigned>(arg(0) & 127));
            if (dismissed_companion())
            {
                campaign_->remove(campaign_->state().slots[named.index]);
            }
            else
            {
                read_character();
                selected_character_ = named;
            }
            reply = character_reply(selected_character_);
        }
        else
        {
            read_character();
            selected_character_ = script_member_slot(arg(0));
            reply = character_reply(selected_character_);
            // LOAD CHARACTER is also used to scan slots. WHO, not that VM
            // cursor, changes the player's chosen party member.
        }
        break;
    case 57:
        read_character();
        if (campaign_)
        {
            // The inn and tavern use a character record to access the shared
            // purse. Continue past the individual payer's status check to
            // the funds check or the wager setup (Pool of Radiance, ECL3:0).
            constexpr std::uint16_t inn_payer = 0xA1B4, tavern_wager = 0xA4F2;
            const auto address = request.instruction->address;
            if (game() == GoldBoxGame::pool_of_radiance && current_area_ == 0 &&
                current_script_ == 0 && (address == inn_payer || address == tavern_wager))
            {
                selected_character_ = campaign_->state().selected_slot;
                reply = character_reply(selected_character_);
                reply.continue_at = address == inn_payer ? 0xA1E5 : 0xA50C;
                break;
            }
            who_slots_.clear();
            snapshot_.choices.clear();
            for (unsigned slot = 0; slot < 8; ++slot)
            {
                if (auto id = campaign_->state().slots[slot])
                {
                    who_slots_.push_back(PartySlot{slot});
                    snapshot_.choices.push_back(campaign_->member(id).character.sheet().name);
                }
            }
            if (who_slots_.empty())
            {
                throw EclError("WHO requires a party member");
            }
            who_request_ = request.id;
            snapshot_.phase = TourPhase::awaiting_continue;
            snapshot_.continue_ticket = ++next_ticket_;
            snapshot_.choosing_member = true;
            // WHO names its own question, after whatever the script has said.
            if (snapshot_.dialogue.find_first_not_of(" \n") == std::string::npos)
            {
                snapshot_.dialogue = request.arguments.at(0).text();
                snapshot_.authored_dialogue.clear();
                snapshot_.mark_authored_dialogue();
            }
            else
            {
                const auto start = snapshot_.dialogue.size();
                snapshot_.dialogue += "\n" + request.arguments.at(0).text();
                snapshot_.mark_authored_dialogue(start + 1);
            }
            ++snapshot_.revision;
            return true;
        }
        selected_character_ = {};
        reply = character_reply(selected_character_);
        break;
    case 12:
        encounters_.setup_monster(*this, request);
        break;
    case 14:
    {
        snapshot_.sprite_frame = -1;
        picture_.reset();
        picture_animation_id_.reset();
        ++snapshot_.picture_revision;
        // The 256-color engine's 254 blanks the picture's box (its ShowPicture).
        constexpr unsigned blank_picture = 254;
        if (arg(0) == 255 || (vga_engine(game()) && arg(0) == blank_picture))
        {
            break;
        }
        // A cancelled auction meets the plaza group rolled last; when none was
        // rolled this visit, one is rolled as the auction opens (PODOL-1).
        if (current_script_ == 18 && arg(0) == 16 && !plaza_group_rolled_)
        {
            roll_plaza_group(request, reply);
        }
        const auto head_id = machine_.variable(game_cell(EclAddress{0x6DE1}));
        if (head_id == 255)
        {
            const auto found = area_resources().pictures.find(arg(0));
            const auto animation = area_resources().animations.find(arg(0));
            if (animation != area_resources().animations.end())
            {
                picture_animation_id_ = arg(0);
            }
            const auto *frames = pic_frames(arg(0));
            if (frames && !frames->empty() && frames != &animation->second)
            {
                picture_ = frames->front().image;
            }
            else if (found != area_resources().pictures.end())
            {
                picture_ = found->second;
            }
            else if (animation != area_resources().animations.end() && !animation->second.empty())
            {
                picture_ = animation->second.front().image;
            }
            // A picture the disk lacks shows none and the script goes on
            // (portrait.pas LoadAnimation): Matrix Cubed's second attack on the
            // ship asks for 64 (ECL1:21 8B51h).
        }
        else
        {
            picture_ = close_up_portrait(area_resources(), head_id, arg(0));
        }
        break;
    }
    case 11:
        encounters_.load_monster(*this, request);
        break;
    case 28:
        shop_service_.shop_stock().clear();
        treasure_service_.forget_staged();
        encounters_.forget_staged();
        current_staged_monster_.reset();
        break;
    case 34:
    {
        // PARTY SURPRISE: 1 in the first output when a Ranger travels with the
        // party, which the SURPRISE that follows takes from the party's chance
        // of being surprised; the second is always 0 (the original's eclvm.pas).
        std::map<EclAddress, std::uint16_t> outputs;
        outputs[address_arg(0)] = campaign_ && has_ranger(*campaign_) ? 1 : 0;
        outputs[address_arg(1)] = 0;
        for (auto [address, value] : outputs)
        {
            reply.writes.push_back({address, value});
        }
        break;
    }
    case 35:
    {
        const int party_threshold = 2 + static_cast<int>(arg(3)) -
                                    static_cast<int>(machine_.variable(game_cell(address_arg(0))));
        const int monster_threshold =
            2 + static_cast<int>(machine_.variable(game_cell(address_arg(1)))) -
            static_cast<int>(arg(2));
        const bool party =
            static_cast<int>(machine_.host_random(request.id, 6)) + 1 <= party_threshold;
        const bool monsters =
            static_cast<int>(machine_.host_random(request.id, 6)) + 1 <= monster_threshold;
        // Both sides may be surprised at once (3). The original writes 2 over
        // that 3, a bug mended here (eclvm.pas, EclSurprise).
        const auto surprised = static_cast<std::uint16_t>((party ? 1 : 0) | (monsters ? 2 : 0));
        reply.writes.push_back({game_cell(ecl_encounter_surprise), surprised});
        break;
    }
    case 41:
        encounters_.open_menu(*this, request);
        return true;
    case 29:
        // Podol Plaza's group roll asks the party's strength (ECL1:18 0xA00D).
        if (current_script_ == 18 && request.instruction && request.instruction->address == 0xA00D)
        {
            plaza_group_rolled_ = true;
        }
        read_character();
        reply = character_reply(selected_character_);
        reply.writes.push_back(
            {address_arg(0), static_cast<std::uint16_t>(party_strength(*campaign_))});
        break;
    case 30:
    {
        read_character();
        reply = character_reply(selected_character_);
        // The 256-color engine's CHECK PARTY reads its operands and does
        // nothing (EclCheckParty): its four cells keep what they hold, as
        // Pools of Darkness's stair guards find (ECL1:17 0x8EF5). So does
        // Champions' for a field it has no case for, the wilderness's 7D1Bh
        // (ECL1:80 0x8869).
        constexpr EclAddress champions_unknown_field{0x7D1B};
        if (vga_engine(game()) || (game() == GoldBoxGame::champions_of_krynn &&
                                   address_arg(0) == champions_unknown_field))
        {
            for (std::size_t n = 2; n < request.arguments.size(); ++n)
            {
                const auto cell = address_arg(static_cast<unsigned>(n));
                std::erase_if(reply.writes,
                              [cell](const EclMemoryWrite &write)
                              {
                                  return write.address == cell;
                              });
                reply.writes.push_back({cell, machine_.variable(cell)});
            }
            break;
        }
        auto values = check_party(*campaign_, pool_of_radiance_address(address_arg(0), game()),
                                  arg(1), game());
        // A trap the Wand of Secrets pointed out is seen as Find Traps sees it.
        constexpr unsigned find_traps_effect = 19;
        if (address_arg(0) == EclAddress{0} && arg(1) == find_traps_effect &&
            doors_.on_wand_trap(*this))
        {
            values[3] = 1;
        }
        std::map<EclAddress, std::uint16_t> outputs;
        for (unsigned n = 0; n < 4; ++n)
        {
            outputs[address_arg(n + 2)] = static_cast<std::uint16_t>(values[n]);
        }
        for (const auto &[address, value] : outputs)
        {
            reply.writes.push_back({address, value});
        }
        break;
    }
    case 52:
        // ECL CLOCK: time passes while a script holds the party. Pool's
        // original read its amount from an unset value (eclvm.pas, EclClock);
        // here it passes the time of arg(0) steps (docs/PROJECT-REFERENCE.md:
        // the nomad camp's escort, ECL7:17 0x9D37). The later games' pass
        // arg(0) of the clock unit arg(1) names: rounds, minutes, tens of
        // minutes, hours, days, months or years (eclvm.pas EclClock,
        // GameTime.AdvanceTime): Secret's 6 hours (ECL1:16 0x979C), Treasures'
        // voyages and stays in hours (ECL1:21 to 24), Countdown's 50 minutes
        // (ECL4:66 0x9FEF), Curse's journeys in days (ECL1:80 0x8EA7),
        // Gateway's overland and voyages 12 hours.
        read_character();
        if (game() == GoldBoxGame::pool_of_radiance)
        {
            campaign_->advance_time(step_times_.step * (arg(0) & 0xFF));
        }
        else
        {
            static constexpr std::array<std::int64_t, 7> seconds{6,     60,      600,     3600,
                                                                 86400, 2592000, 31104000};
            if (arg(1) >= seconds.size())
            {
                throw EclError("Invalid clock unit");
            }
            campaign_->advance_time(std::chrono::seconds{seconds[arg(1)] * (arg(0) & 0xFF)});
        }
        reply = character_reply(selected_character_);
        for (const auto &w : clock_reply().writes)
        {
            reply.writes.push_back(w);
        }
        break;
    case 59:
    {
        // SPELL: which member can cast the original's spell arg(0), as the
        // spell's place in that member's list (255 for nobody) and the
        // member's slot. Only Knock (31) is asked, by Kovel Mansion's locks
        // (ECL3:14 0x9ECA); its caster spends the spell now. The original
        // looked only at the first member's spells, by a slip in its code;
        // every member is asked here (KOVEL-1).
        constexpr unsigned knock = 31;
        // Secret's SPELL, as the Krynn games' and Gateway's, only finds who
        // has the spell memorized (its EclSpell); the script spends it by
        // clearing that place in the member's spells (read_character). The
        // Headquarters' flame sphere asks for a cleric's or a magic-user's
        // Dispel Magic before the player chooses to cast one (ECL1:34
        // 9CBAh). Gateway's squid tank asks for each fire spell and clears
        // every memorized one the water ruins (ECL2:2 0x9263); Ascore's
        // locked door only asks whether anyone could cast Knock, which
        // stays memorized (ECL6:20 0x8549).
        // Curse's asks for Find Traps (22): at the Shrine of Bane's altar
        // (ECL4:33 0x8E2A) and the dead elf's pouch (ECL4:34 0x879F). As its
        // EclSpell, every member is searched and nothing is spent: the
        // script's own write into the member's spells spends it
        // (read_character).
        const bool curse = game() == GoldBoxGame::curse_of_the_azure_bonds;
        if (curse || krynn_game(game()) || game() == GoldBoxGame::secret_of_the_silver_blades ||
            game() == GoldBoxGame::gateway_to_the_savage_frontier)
        {
            read_character();
            reply = character_reply(selected_character_);
            const auto wanted =
                original::spell_id(original::canonical_spell(static_cast<int>(arg(0)), game()));
            std::uint16_t place = 255, slot = 0;
            if (curse)
            {
                found_spell_.reset();
            }
            const auto &slots = campaign_->state().slots;
            for (std::size_t n = 0; n < slots.size(); ++n)
            {
                if (!slots[n])
                {
                    continue;
                }
                slot = static_cast<std::uint16_t>(n);
                const auto spells = campaign_->memorized_spells(slots[n]);
                const auto found = std::ranges::find(spells, wanted);
                if (!wanted.empty() && found != spells.end())
                {
                    place = static_cast<std::uint16_t>(found - spells.begin());
                    if (curse)
                    {
                        found_spell_ = FoundSpell{PartySlot{slot}, place};
                    }
                    break;
                }
            }
            reply.writes.push_back({address_arg(1), place});
            // The caster as LOAD CHARACTER would name it (EclSpell).
            reply.writes.push_back(
                {address_arg(2), static_cast<std::uint16_t>(script_member_index(PartySlot{slot}))});
            break;
        }
        // The 256-color engine asks for any spell: whoever has it memorized casts it.
        if (vga_engine(game()))
        {
            read_character();
            reply = vga_.vga_spell(*this, arg(0), address_arg(1), address_arg(2));
            break;
        }
        if (arg(0) != knock)
        {
            throw EclError("Unsupported SPELL " + std::to_string(arg(0)));
        }
        read_character();
        reply = character_reply(selected_character_);
        std::uint16_t place = 255, slot = 0;
        if (campaign_->can_try_door(DoorMethod::knock))
        {
            const auto caster = campaign_->try_door(DoorMethod::knock, 0).front().member;
            const auto &slots = campaign_->state().slots;
            place = 0;
            slot = static_cast<std::uint16_t>(std::find(slots.begin(), slots.end(), caster) -
                                              slots.begin());
        }
        reply.writes.push_back({address_arg(1), place});
        // The caster as LOAD CHARACTER would name it (EclSpell).
        reply.writes.push_back(
            {address_arg(2), static_cast<std::uint16_t>(script_member_index(PartySlot{slot}))});
        break;
    }
    case 54:
    {
        // ADD NPC names a record of the area's MONnCHA archive: New Phlan's is
        // MON3CHA, whose record 24 has no conversion. Secret keeps one
        // creature file for every disk.
        read_character();
        // The original adds no one to a party of eight before it loads the
        // creature, and the script goes on (AddCreatureToParty, mon_add).
        if (!campaign_->has_room_for_npc())
        {
            reply = character_reply(selected_character_);
            break;
        }
        const unsigned bank = [&]
        {
            if (game() == GoldBoxGame::dark_queen_of_krynn)
            {
                return 1U; // The shared MONCHA.GLB creature table.
            }
            const auto creature_disks = game_disks(game()).monsters;
            return creature_disks.size() == 1 ? creature_disks.front()
                   : current_area_            ? area_resources().bank
                                              : 3;
        }();
        const auto &profiles = current_area_ ? area_resources().npc_profiles : town_->npc_profiles;
        std::optional<Character> companion;
        const Creature *original = nullptr;
        if (plays_original_records() && town_->creatures)
        {
            if (const auto found = town_->creatures->find(
                    {static_cast<std::uint8_t>(bank), static_cast<std::uint8_t>(arg(0))}))
            {
                original = &found->get();
            }
        }
        if (original)
        {
            // Under rules that play the original's records the NPC joins as
            // its record holds it.
            const auto &creation = *campaign_->character_rules();
            auto record_bytes = original->stored.raw;
            if (game() == GoldBoxGame::death_knights_of_krynn)
            {
                record_bytes.insert(record_bytes.end(), original->stored.raw_spell_block.begin(),
                                    original->stored.raw_spell_block.end());
            }
            if (const auto draft = creation.record_draft(record_bytes))
            {
                companion = Character(creation, *draft, {});
            }
        }
        else if (const auto found = profiles.find(arg(0));
                 found != profiles.end() && !(bank == 3 && arg(0) == 24))
        {
            companion = found->second;
        }
        else if (companion_rules_)
        {
            companion = original_companion(bank, arg(0), *companions_, *companion_rules_,
                                           campaign_->rule_module(),
                                           [&](unsigned count)
                                           {
                                               return machine_.host_random(request.id, count);
                                           });
        }
        if (!companion)
        {
            throw EclError("NPC needs an explicit supported conversion/allegiance profile");
        }
        // Secret's and Gateway's NPC joins as its record stands, with its
        // experience and its Hit Points (AddCreatureToParty): Vala with hers,
        // Sir Deric hurt, Krevish with 3,005 experience.
        const bool record_standing = game() == GoldBoxGame::secret_of_the_silver_blades ||
                                     game() == GoldBoxGame::gateway_to_the_savage_frontier;
        const auto standing =
            original && record_standing
                ? std::optional<CampaignParty::RecordedStanding>{{.experience =
                                                                      original->stored.experience,
                                                                  .hit_points =
                                                                      original->stored.current
                                                                          .hit_points_raw}}
                : std::nullopt;
        const auto roster_before = campaign_->state().roster.size();
        const auto joined =
            campaign_->recruit("por:MON" + std::to_string(bank) + "CHA:" + std::to_string(arg(0)),
                               std::move(*companion), arg(1), standing);
        // An NPC who has been with the party before rejoins with what he
        // carries. The original builds him afresh from his record each time
        // (mon_add), so he never holds his record's gear twice.
        const bool first_join = campaign_->state().roster.size() > roster_before;
        // Under the original rules it brings its record's own gear, with what
        // the record has readied in use.
        std::vector<std::uint64_t> readied;
        const auto held = [&]
        {
            std::vector<std::uint64_t> ids;
            for (const auto &item : campaign_->member(joined).character.inventory().items())
            {
                ids.push_back(item.id);
            }
            return ids;
        };
        if (original && first_join)
        {
            for (const auto &item : original->equipment)
            {
                if (original_item::excludes_ammunition(game(), item.stored,
                                                       plays_original_records()))
                {
                    continue;
                }
                const auto before = held();
                campaign_->take_item(joined, item);
                for (const auto id : held())
                {
                    if (item.stored.readied() && std::ranges::find(before, id) == before.end())
                    {
                        readied.push_back(id);
                    }
                }
            }
        }
        // A companion arrives with its gear on (Dirten's mace and armor).
        const auto &member = campaign_->member(joined);
        std::vector<std::uint64_t> unequipped;
        for (const auto &item : member.character.inventory().items())
        {
            if (std::find(member.equipped.begin(), member.equipped.end(), item.id) ==
                    member.equipped.end() &&
                (!original || std::ranges::find(readied, item.id) != readied.end()))
            {
                unequipped.push_back(item.id);
            }
        }
        for (const auto item : unequipped)
        {
            // A record may mark two items readied in one place (Gateway's
            // Brinshaar, ECL3:9): the first is worn, the other stays packed.
            try
            {
                (void)campaign_->equip(joined, item);
            }
            catch (const std::runtime_error &)
            {
            }
        }
        // What it wears is on, so an effect its gear gives is not kept twice.
        if (original && first_join)
        {
            std::vector<EffectRecord> effects;
            std::ranges::transform(original->effects, std::back_inserter(effects),
                                   &SpecialEffect::stored);
            campaign_->keep_record_effects(joined, effects);
        }
        // The newcomer is the current character (AddCharToParty), whose
        // record the script holds: reading it back must find the new member,
        // or it would find one with no money and charge the party the
        // difference.
        const auto &slots = campaign_->state().slots;
        selected_character_ =
            PartySlot{static_cast<unsigned>(std::ranges::find(slots, joined) - slots.begin())};
        campaign_->select(selected_character_);
        reply = character_reply(selected_character_);
        break;
    }
    case 39:
    {
        if (later_ecl_commands(game()))
        {
            vga_.stage_vga_treasure(*this, request);
            break;
        }
        bool money = false;
        for (unsigned n = 0; n < 7; ++n)
        {
            money = money || arg(n);
        }
        // In an area, or in a town building's own script (City Hall's
        // enchanted weapon for the graveyard commission, ECL3:8 0xA780), a
        // fixed item list is script treasure like money; the town script's
        // lists stock its shops.
        if (money || ((current_area_ || current_script_ != 0) && arg(7) != 255))
        {
            stage_treasure(request);
            break;
        }
        if (arg(7) == 255)
        {
            break;
        }
        const auto found = town_->treasure.find(arg(7));
        if (found == town_->treasure.end())
        {
            throw EclError("Unsupported town treasure list");
        }
        // The town script can supply the shop directly from ITEM3.DAX.
        std::ranges::copy_if(found->second, std::back_inserter(shop_service_.shop_stock()),
                             [this](const auto &item)
                             {
                                 return !original_item::excludes_ammunition(
                                     game(), item.stored, plays_original_records());
                             });
        break;
    }
    case 36:
        // A Magic Circle drawn in camp keeps its creature type away: no fight,
        // and the rest goes on.
        if (current_area_ && !encounters_.staged_enemies().empty() &&
            event_stage_ == EventStage::camp_interrupted && camp_warded())
        {
            rest_warded_ = true;
            encounters_.ward_off();
            reply = character_reply(selected_character_);
            reply.writes.push_back({game_cell(ecl_combat_result), 0});
            reply.writes.push_back({game_cell(ecl_monsters_defeated), 0});
            break;
        }
        if (encounters_.fight(*this, request))
        {
            return true;
        }
        // The original's vault, which a script opens by setting its cell to 1
        // before a COMBAT with no monsters (eclvm.pas, EclCombat).
        if (const auto vault = VaultService::vault_cell(game());
            vault && machine_.variable(*vault) == 1)
        {
            if (!campaign_)
            {
                throw EclError("Vault service requires a campaign party");
            }
            read_character();
            vault_service_.open_vault(*this, request.id, *vault, vault_folder_);
            return true;
        }
        if (machine_.variable(game_cell(ecl_temple_service)) == 1)
        {
            if (!campaign_)
            {
                throw EclError("Temple service requires a campaign party");
            }
            read_character();
            // Word of Recall may prepare its sanctuary on this square.
            remember_temple();
            temple_service_.open_temple(*this, request.id);
            return true;
        }
        if (machine_.variable(game_cell(ecl_shop_service)) == 1)
        {
            // Another buyer can still be chosen.
            choose_shopper();
            if (campaign_ && !campaign_->state().slots.at(campaign_->state().selected_slot.index))
            {
                throw EclError("Shopping requires a selected party member");
            }
            read_character();
            // The shop data/shops places on this square sells its record's items.
            bool stocked = shop_service_.stock_from_site(*this);
            // Curse's shop sells the list its script's TREASURE named just before
            // (CMD_Treasure, then CityShop, in its reconstruction).
            if (!stocked && treasure_service_.staged() && game() != GoldBoxGame::pool_of_radiance)
            {
                shop_service_.shop_stock() = treasure_service_.take_staged().items;
            }
            // Secret's, Curse's and Gateway's scripts set the shop's price
            // level first (SAVE to 7F6Dh).
            const bool priced = game() == GoldBoxGame::secret_of_the_silver_blades ||
                                game() == GoldBoxGame::curse_of_the_azure_bonds ||
                                game() == GoldBoxGame::gateway_to_the_savage_frontier;
            const auto price_level =
                priced ? std::optional<std::uint16_t>{machine_.variable(shop_price_level)}
                       : std::nullopt;
            shop_service_.enter_shop(*this, request.id, price_level);
            return true;
        }
        if (treasure_service_.staged())
        {
            // With no monsters loaded, the original COMBAT only hands out the treasure.
            read_character();
            award_staged_treasure();
            if (treasure_service_.pile_size() != 0)
            {
                treasure_service_.open_treasure(*this, request.id, {},
                                                vga_combat_conditions(game(), true));
                return true;
            }
            reply = character_reply(selected_character_);
            reply.conditions = vga_combat_conditions(game(), true);
            break;
        }
        if (machine_.variable(game_cell(ecl_temple_service)) == 1)
        {
            throw EclError("Temple healing service");
        }
        // With no one loaded, the original's COMBAT only ends the encounter
        // (eclvm.pas, EclCombat): a roaming group sized to a weak party can
        // be no one at all.
        reply = character_reply(selected_character_);
        reply.writes.push_back({game_cell(ecl_combat_result), 0});
        reply.writes.push_back({game_cell(ecl_monsters_defeated), 0});
        reply.conditions = vga_combat_conditions(game(), true);
        break;
    case 32:
    {
        const auto found = town_->programs.find(arg(0));
        if (found == town_->programs.end())
        {
            closed_way_ = "The way to another area is not in the game yet.";
            throw EclError(closed_way_);
        }
        reply.next_program = found->second;
        // 0x6E12 names the new script's archive bank: ECL3 for the town.
        const auto script_bank = town_->script_banks.find(arg(0));
        const unsigned bank = script_bank == town_->script_banks.end() ? 3 : script_bank->second;
        reply.writes = {
            {game_cell(EclAddress{0x49F2}), static_cast<std::uint16_t>(current_script_)},
            {game_cell(ecl_script_bank), static_cast<std::uint16_t>(bank)}};
        // Curse's wilderness keeps its back-from-camp flag in a cell Tilverton's
        // sage and Kybor's library set for themselves: arriving with it set,
        // the original skipped loading the roads from where the party stands,
        // and the first journey went where stale cells said (ORIGINAL-RULES.md,
        // Bugs). Coming from elsewhere, the party is not back from camp.
        constexpr unsigned curse_wilderness_script = 80;
        constexpr EclAddress curse_back_from_camp{0x4C13};
        if (game() == GoldBoxGame::curse_of_the_azure_bonds && arg(0) == curse_wilderness_script &&
            current_script_ != curse_wilderness_script)
        {
            reply.writes.push_back({curse_back_from_camp, 0});
        }
        // Gateway's every new script starts in a dungeon (its EclInit); the
        // overland's clears the cell itself.
        if (game() == GoldBoxGame::gateway_to_the_savage_frontier)
        {
            reply.writes.push_back({game_cell(ecl_in_3d_area), 1});
        }
        current_script_ = arg(0);
        snapshot_.script_id = current_script_;
        transition_ = true;
        pending_movement_.reset();
        // Curse's scripts of a disk with no map (the wilderness's, on disk 1)
        // play in the root area, which holds that disk's creatures.
        if (game() != GoldBoxGame::pool_of_radiance &&
            std::ranges::none_of(town_->districts,
                                 [bank](const auto &district)
                                 {
                                     return district.second->bank == bank;
                                 }))
        {
            change_area(0);
        }
        break;
    }
    case vga_play_sound_command:
        vga_.vga_play_sound(*this, arg(0));
        break;
    case 33:
    {
        if (game() == GoldBoxGame::dark_queen_of_krynn)
        {
            // Native LOAD FILES names a GEO record and the combat tile set;
            // the map itself names all three wall sets.
            const auto map = arg(0);
            if (!town_->districts.contains(map))
            {
                throw EclError("Missing Dark Queen GEO " + std::to_string(map));
            }
            change_area(map);
            if (arg(1) != 255)
            {
                dark_queen_combat_set_ = arg(1);
            }
            reply.writes = {{game_cell(ecl_current_map), static_cast<std::uint16_t>(map)},
                            {EclAddress{0xC6}, static_cast<std::uint16_t>(map)},
                            {EclAddress{3}, 0}};
            reply.writes.push_back(
                {EclAddress{0x3D}, native_cell_flags(machine_.variable(game_cell(ecl_party_x)),
                                                     machine_.variable(game_cell(ecl_party_y)))});
            break;
        }
        if (vga_engine(game()))
        {
            reply = vga_.vga_load_files(*this, arg(0), arg(1));
            break;
        }
        // The Buck Rogers games' map 127 is none: the outposts and the solar
        // map are pictures (eclvm.pas EclLoadFiles); in a Venus or Mars
        // wilderness no map loads.
        if (is_buck_rogers(game()))
        {
            constexpr std::uint16_t no_map = 127, venus_wilderness = 0xA2, mars_wilderness = 0xA8;
            const auto kind = machine_.variable(EclAddress{0x4BE6});
            if (arg(0) == 255 || kind == venus_wilderness || kind == mars_wilderness)
            {
                break;
            }
            if (arg(0) == no_map)
            {
                change_area(0);
                reply.writes = {{game_address(ecl_current_map, game()), no_map}};
                break;
            }
        }
        // Original gate transition refresh before NEW ECL selects its district.
        if (arg(0) == 255 && arg(1) == 255 && arg(2) == 127)
        {
            break;
        }
        // A site of the wilderness map clears the view (127) before NEW ECL.
        if (arg(0) == 127 && arg(1) == 127 && arg(2) == 127)
        {
            break;
        }
        // A wilderness script with its 3D-area cell clear shows the
        // wilderness map (LOAD FILES 4,4,0 to 6,6,0); its own district holds
        // its art and creatures.
        if (current_script_ >= 25 && current_script_ <= 27 &&
            machine_.variable(game_cell(ecl_in_3d_area)) == 0 && arg(0) == arg(1) && arg(2) == 0)
        {
            for (const auto &[id, district] : town_->districts)
            {
                if (district->loaded_by(current_script_))
                {
                    change_area(id);
                    break;
                }
            }
            break;
        }
        // In Curse a script loads any map of its disk; 255 keeps the current one.
        if (game() != GoldBoxGame::pool_of_radiance)
        {
            if (arg(0) == 255)
            {
                break;
            }
            if (!town_->districts.contains(arg(0)))
            {
                throw EclError("Resources outside the supported areas (map " +
                               std::to_string(arg(0)) + ")");
            }
            change_area(arg(0));
            const auto &here = map_.at(machine_.variable(game_cell(ecl_party_x)),
                                       machine_.variable(game_cell(ecl_party_y)));
            const auto facing = machine_.variable(game_cell(ecl_party_facing));
            reply.writes = {
                {game_cell(ecl_wall_ahead), here.walls[facing % 4]},
                {game_cell(ecl_cell_event), here.event_raw},
                {game_address(ecl_current_map, game()), static_cast<std::uint16_t>(arg(0))}};
            break;
        }
        // Map 255 keeps the current map: Sokal Keep's elf scroll loads the
        // rune glyphs (bank 16) and then its own art again (bank 2).
        if (current_area_ && arg(0) == 255 && (arg(1) == 16 || arg(1) == 2) && arg(2) == 255)
        {
            break;
        }
        // A district's scripts load its maps: the Slums map 20, Kuto's Well
        // its plaza (29) and catacombs (32), Valjevo Castle's scripts their
        // shared quarters.
        const auto district = town_->districts.find(arg(0));
        // Leaving for the wilderness, the Temple of Bane's block loads a
        // wilderness script's map (ECL1:24 0x997B) before NEW ECL to that
        // script, which loads what it shows itself.
        if (district != town_->districts.end() && !district->second->loaded_by(current_script_) &&
            district->second->script >= 25 && district->second->script <= 27 && arg(1) == 2 &&
            arg(2) == 255)
        {
            break;
        }
        if (district != town_->districts.end() && district->second->loaded_by(current_script_) &&
            (arg(1) == 2 || arg(1) == 255) && arg(2) == 255)
        {
            change_area(arg(0));
        }
        else if (arg(0) == 0 && arg(1) == 0 && arg(2) == 0)
        {
            change_area(0);
        }
        else
        {
            throw EclError("Resources outside the supported areas (map " + std::to_string(arg(0)) +
                           ")");
        }
        const auto &cell = map_.at(machine_.variable(game_cell(ecl_party_x)),
                                   machine_.variable(game_cell(ecl_party_y)));
        const auto facing = machine_.variable(game_cell(ecl_party_facing));
        if (facing >= 4)
        {
            throw EclError("Invalid district entry facing");
        }
        reply.writes = {{game_cell(ecl_wall_ahead), cell.walls[facing]},
                        {game_cell(ecl_cell_event), cell.event_raw}};
        // The original keeps the loaded map's number, which a script with two
        // maps reads to tell them apart (the Temple of Bane, ECL1:24 0x993D).
        if (current_area_)
        {
            reply.writes.push_back(
                {game_address(ecl_current_map, game()), static_cast<std::uint16_t>(current_area_)});
        }
        break;
    }
    case 62:
    {
        // DUMP (Curse): the selected character leaves the party with what it
        // carries, as Alias and Dragonbait leave at the Pit of Moander's way
        // out (ovr003, CMD_Dump). Its slot stays empty, so a script that walks
        // the slots still meets everyone once.
        read_character();
        if (const auto id = campaign_->state().slots.at(selected_character_.index))
        {
            campaign_->remove(id);
        }
        reply = character_reply(selected_character_);
        break;
    }
    case treasures_load_wall_sets_command:
        reply = vga_.treasures_load_wall_sets(*this, arg(0), {arg(1), arg(2), arg(3)});
        break;
    case treasures_find_named_item_command:
    case treasures_take_named_item_command:
    {
        // Treasures' FIND and TAKE NAMED ITEM: an item of the type (0 for
        // any) whose name words are these, the last first (a last word of 0
        // matches any name); TAKE takes the first such item from the party.
        const bool found =
            campaign_ &&
            campaign_->find_named_item(static_cast<std::uint8_t>(arg(0)), searched_item_words(),
                                       op == treasures_take_named_item_command);
        if (op == treasures_find_named_item_command)
        {
            reply.conditions = EclConditions{found, !found, false, false, false, false};
        }
        break;
    }
    case 63:
    {
        // FIND SPECIAL: the equal flag when the selected member has the
        // effect (Curse's EclFindSpecial; the Salamander Cavern's casks ask
        // for Resist Fire, ECL5:50 0x83BE; Pools of Darkness's for a blinded
        // or held member, ECL1:48 0x93CC).
        if (!campaign_)
        {
            throw EclError("Native effect lookup requires a campaign rules module");
        }
        read_character();
        const auto id = selected_character_.index < 8
                            ? campaign_->state().slots[selected_character_.index]
                            : MemberId{};
        std::optional<bool> found = false;
        if (id)
        {
            found = campaign_->rule_module().script_has_effect(
                campaign_->profile(id), campaign_->member(id).vitals, arg(0));
        }
        if (!found)
        {
            throw EclError("The selected rules do not support native effect lookups");
        }
        reply = character_reply(selected_character_);
        reply.conditions = EclConditions{*found, !*found, false, false, false, false};
        break;
    }
    case 64:
        if (game() == GoldBoxGame::gateway_to_the_savage_frontier)
        {
            // Gateway's DESTROY ITEMS takes only the first item in the party
            // of the type with the name words (eclvm.pas EclTakeItem):
            // Lhyssich's meteorite ore, a type 70 like any necklace.
            (void)campaign_->find_named_item(static_cast<std::uint8_t>(arg(0)),
                                             searched_item_words(), true);
            break;
        }
        // DESTROY ITEMS (Curse): every item of the type in the party is gone.
        campaign_->destroy_items(static_cast<std::uint8_t>(arg(0)));
        break;
    case 65:
    {
        // AWARD EXPERIENCE (Secret, eclvm EclAwardExperience): the second
        // operand to every member, or with a first of 0 to the selected
        // character alone, each share divided among its classes. Pools of
        // Darkness and Treasures count the operand in hundreds (EclAwardExperience
        // multiplies it by 100): Thorne's fall is worth 100,000 a member.
        const bool whole_party = arg(0) != 0;
        MemberId only{};
        if (!whole_party)
        {
            read_character();
            only = campaign_->state().slots.at(selected_character_.index);
        }
        const unsigned award_unit = vga_engine(game()) ? 100 : 1;
        campaign_->grant_script_experience(arg(1) * award_unit, only);
        const auto line = whole_party || !only ? std::string("The party gains experience.")
                                               : campaign_->member(only).character.sheet().name +
                                                     " gains experience.";
        snapshot_.dialogue += (snapshot_.dialogue.empty() ? "" : "\n") + line;
        break;
    }
    case 60:
    {
        if (later_ecl_commands(game()))
        {
            vga_.open_vga_store(*this, request);
            return true;
        }
        // PROTECTION: a line of rune glyphs at the operand's address, which the
        // original's code wheel translated; shown translated (SOKAL-1).
        const auto line = rune_text(machine_, address_arg(0));
        const auto start = snapshot_.dialogue.size();
        snapshot_.dialogue += line;
        snapshot_.mark_authored_dialogue(start);
        rune_scroll_ += line + "\n";
        break;
    }
    case 55:
    {
        if (vga_engine(game()))
        {
            reply = vga_.vga_find_npc(*this, request.arguments.at(0).text(), address_arg(1));
            break;
        }
        // The wilderness's sites reset the wall banks (127) before NEW ECL.
        const std::array<unsigned, 3> banks{arg(0), arg(1), arg(2)};
        if (banks == std::array<unsigned, 3>{127, 127, 127})
        {
            break;
        }
        if (gateway_overland())
        {
            load_overland_symbols(detail::load_pieces_banks(banks));
            break;
        }
        // In Curse a script loads the view's walls itself, as the original does
        // (eclvm.pas EclLoadFiles): those of its own disk.
        if (game() != GoldBoxGame::pool_of_radiance)
        {
            const auto disk = town_->script_banks.find(current_script_);
            const auto walls =
                disk == town_->script_banks.end()
                    ? town_->wall_sets.end()
                    : town_->wall_sets.find({disk->second, detail::load_pieces_banks(banks)});
            if (walls == town_->wall_sets.end())
            {
                throw EclError("Unknown wall banks for script " + std::to_string(current_script_));
            }
            wall_art_ = walls->second;
            ++snapshot_.revision;
            break;
        }
        // A script may load its wall banks before its map (Kovel Mansion's
        // entry, ECL3:14 0xB592), so they are checked against its own
        // districts, not the area it came from.
        const bool own_district =
            std::any_of(town_->districts.begin(), town_->districts.end(),
                        [&](const auto &district)
                        {
                            return district.second->loaded_by(current_script_) &&
                                   district.second->pieces == banks;
                        });
        if (!own_district)
        {
            throw EclError(current_area_ ? "Unverified district wall resource profile"
                                         : "Unverified town wall resource profile");
        }
        break;
    }
    case 50:
    {
        if (game() == GoldBoxGame::gateway_to_the_savage_frontier && campaign_)
        {
            // Gateway's FIND ITEM asks for the type and the name words
            // (eclvm.pas EclFindMatchingItem): Silverymoon's Banite robes,
            // Lhyssich's ore.
            const bool found = campaign_->find_named_item(static_cast<std::uint8_t>(arg(0)),
                                                          searched_item_words(), false);
            reply.conditions = EclConditions{found, !found, false, false, false, false};
            break;
        }
        const bool found = campaign_ ? party_has_item(*campaign_, arg(0))
                                     : std::any_of(party_.inventory.begin(), party_.inventory.end(),
                                                   [&](const auto &i)
                                                   {
                                                       return i.stored.type == arg(0);
                                                   });
        reply.conditions = EclConditions{found, !found, false, false, false, false};
        break;
    }
    case 46:
    {
        if (vga_engine(game()))
        {
            read_character();
            vga_.vga_damage(*this, request);
            finish_damage(request.id);
            return true;
        }
        // Arrow volleys: arg(0) arrows of arg(1)d arg(2) + arg(3). A high bit
        // marks the original's other forms (coab CMD_Damage): the dice dealt
        // to the member the script chose, with no saving throw (the Cadorna
        // well's fall), or to a random member who fails a saving throw with
        // the bonus in arg(0)'s low bits, of the type arg(4) names (Mendor's
        // green slime). The original names no damage type; listed_damage gives
        // each call's.
        const auto listed = listed_damage(game(), current_script_, request.instruction->address);
        const bool death_knights = game() == GoldBoxGame::death_knights_of_krynn;
        const bool volley = !(arg(0) & 0x80) && (death_knights || !(arg(4) & 0x80));
        const auto save_modifier = static_cast<int>(arg(0) & (death_knights ? 0x0F : 0x1F));
        // Curse's chosen-member calls name a save as category plus one;
        // zero means none (CMD_Damage). The tower's explosive runes use
        // 90h/84h: bit 10h still deals full damage when the save succeeds.
        const bool curse_chosen =
            (game() == GoldBoxGame::curse_of_the_azure_bonds || krynn_game(game())) &&
            (arg(0) & 0xC0) == 0x80 && (arg(4) & 0x80) &&
            (arg(4) & 7) <= original_save_abilities.size();
        const bool chosen_member =
            ((arg(0) & 0xC0) == 0x80 && (arg(4) & 0x87) == 0x80) || curse_chosen;
        const bool random_member = (arg(0) & (death_knights ? 0xC0 : 0xD0)) == 0x80 &&
                                   !(arg(4) & 0x80) &&
                                   (arg(4) & 7) < original_save_abilities.size();
        // In Curse, Secret and Champions 0x10 hurts a member who saves as much
        // as one who fails (CMD_Damage / EclDamage); the save cannot avoid damage.
        const bool hurt_anyway = (game() == GoldBoxGame::curse_of_the_azure_bonds ||
                                  game() == GoldBoxGame::secret_of_the_silver_blades ||
                                  game() == GoldBoxGame::champions_of_krynn) &&
                                 (arg(0) & 0x10) != 0;
        // Every member, each saving unless arg(0) has 0x20 (Kovel Mansion's gas).
        const bool whole_party = (arg(0) & 0xC0) == 0xC0 &&
                                 (death_knights || !(arg(0) & 0x10) || hurt_anyway) &&
                                 (arg(4) & 7) < original_save_abilities.size();
        if (!campaign_ || (!volley && !chosen_member && !random_member && !whole_party))
        {
            throw EclError("Unsupported DAMAGE form");
        }
        read_character();
        // Gateway's dice with 80h strike the current character in a random
        // member's place (EclDamage, fromCur): the fall into its pit.
        const bool gateway = game() == GoldBoxGame::gateway_to_the_savage_frontier;
        const bool from_current = gateway && (arg(1) & 0x80) != 0;
        const unsigned dice = gateway ? arg(1) & 0x7F : arg(1);
        const bool original_records = plays_original_records();
        const auto strike_current = [&](const rules::HazardAttack &attack)
        {
            const auto id = campaign_->state().slots.at(selected_character_.index);
            if (!id)
            {
                throw EclError("DAMAGE needs a chosen member");
            }
            const auto result = campaign_->hazard_attack(id, attack);
            return result ? std::optional<HazardHit>{{id, *result}} : std::nullopt;
        };
        if (volley)
        {
            // Arrows unless the call names another missile (Kovel Mansion's
            // sling bullets, the lizard men's javelins).
            const auto damage = listed.value_or(unlisted_volley);
            rules::HazardAttack volley_attack{hidden_archer_attack_bonus, dice, arg(2),
                                              static_cast<int>(arg(3)), std::string(damage.type)};
            volley_attack.original_attack = static_cast<int>(arg(4));
            volley_attack.original_picks_anyone = original_records;
            volley_attack.original_harms_fallen = original_records;
            if (from_current)
            {
                for (unsigned blow = 0; blow < arg(0); ++blow)
                {
                    const auto hit = strike_current(volley_attack);
                    snapshot_.dialogue += hurt(hit, volley_attack);
                }
            }
            else
            {
                snapshot_.dialogue += shoot_arrows(arg(0), damage.missile, volley_attack);
            }
        }
        else
        {
            // Only the SRD's resistances need a damage type.
            rules::HazardAttack harm{0, dice, arg(2), static_cast<int>(arg(3)),
                                     original_records
                                         ? std::string()
                                         : std::string(listed.value_or(unlisted_blow).type)};
            harm.automatic = true;
            harm.original_picks_anyone = original_records;
            harm.original_harms_fallen = original_records;
            harm.half_on_save = death_knights && (arg(0) & 0x10) != 0;
            if (whole_party)
            {
                if (!(arg(0) & 0x20) && !hurt_anyway)
                {
                    harm.save_ability = original_save_abilities[arg(4) & 7];
                    harm.save_dc = original_save_dc - save_modifier;
                    harm.original_save = static_cast<int>(arg(4) & 7);
                    harm.original_save_modifier = save_modifier;
                }
                // One roll for the whole party, made before the saves: every
                // member who takes it takes the same. Secret's EclDamage
                // rolls anew before each member's save.
                harm.original_roll_damage_first = true;
                const bool each_rolls =
                    original_records && game() == GoldBoxGame::secret_of_the_silver_blades;
                for (const auto id : campaign_->state().slots)
                {
                    if (id)
                    {
                        const auto result = campaign_->hazard_attack(id, harm);
                        if (!each_rolls && result && !result->damage_dice.empty())
                        {
                            harm.dice = 0;
                            harm.damage_bonus = result->damage_rolled;
                        }
                        snapshot_.dialogue += hurt(
                            result ? std::optional<HazardHit>{{id, *result}} : std::nullopt, harm);
                    }
                }
            }
            else if (random_member)
            {
                harm.save_ability = original_save_abilities[arg(4) & 7];
                harm.save_dc = original_save_dc - save_modifier;
                harm.original_save = static_cast<int>(arg(4) & 7);
                harm.original_save_modifier = save_modifier;
                snapshot_.dialogue += hurt(
                    from_current ? strike_current(harm) : campaign_->hazard_attack(harm), harm);
            }
            else
            {
                if (curse_chosen && (arg(4) & 7) != 0 && (death_knights || !(arg(0) & 0x10)))
                {
                    const auto save = (arg(4) & 7) - 1;
                    harm.save_ability = original_save_abilities[save];
                    harm.save_dc = original_save_dc - save_modifier;
                    harm.original_save = static_cast<int>(save);
                    harm.original_save_modifier = save_modifier;
                }
                snapshot_.dialogue += hurt(strike_current(harm), harm);
            }
        }
        finish_damage(request.id);
        return true;
    }
    case 40:
    {
        // Surrender (Kuto's Well): arg(0) 1 robs the whole party of arg(1)% of its
        // coins; arg(0) 0 robs the chosen member (the kobold caves' pool, ECL8:13
        // 0x9AF6), which here takes that member's share of the party's purse.
        // The original also takes arg(2)% of the items; in Pool of Radiance, by
        // the user's choice, only money is taken (PODOL-1). Curse and Secret
        // take the items too, from the chosen member or everyone (their
        // EclRob): Sargatha's scroll (ECL3:96 8549h) takes half the light ones.
        if (!campaign_ || arg(0) > 1 || arg(1) > 100)
        {
            throw EclError("Unsupported ROB form");
        }
        read_character();
        if (game() == GoldBoxGame::curse_of_the_azure_bonds ||
            game() == GoldBoxGame::secret_of_the_silver_blades)
        {
            const auto &slots = campaign_->state().slots;
            const auto robbed = arg(0) == 1
                                    ? std::vector<MemberId>(slots.begin(), slots.end())
                                    : std::vector<MemberId>{slots.at(selected_character_.index)};
            for (const auto id : robbed)
            {
                if (id)
                {
                    campaign_->rob_items(id, arg(2));
                }
            }
        }
        if (campaign_->uses_personal_wealth())
        {
            // EclRob/RobMoney keeps this fraction of each character's seven
            // individual counts, rounding each down independently.
            const auto &slots = campaign_->state().slots;
            for (unsigned i = 0; i < slots.size(); ++i)
            {
                if (slots[i] && (arg(0) != 0 || i == selected_character_.index))
                {
                    auto own = campaign_->member(slots[i]).personal_wealth;
                    for (auto &count : own)
                    {
                        count =
                            static_cast<std::uint32_t>(std::uint64_t{count} * (100 - arg(1)) / 100);
                    }
                    campaign_->set_personal_wealth(slots[i], own);
                }
            }
        }
        else
        {
            const auto &slots = campaign_->state().slots;
            const auto members =
                static_cast<std::uint64_t>(std::count_if(slots.begin(), slots.end(),
                                                         [](MemberId id)
                                                         {
                                                             return id != 0;
                                                         }));
            const std::uint64_t whole =
                arg(0) == 1 ? 100 : 100 * std::max<std::uint64_t>(1, members);
            auto wealth = campaign_->state().wealth;
            for (auto &coins : wealth)
            {
                coins = static_cast<std::uint32_t>(std::uint64_t{coins} * (whole - arg(1)) / whole);
            }
            campaign_->set_wealth(wealth);
        }
        encounters_.party_robbed();
        reply = character_reply(selected_character_);
        break;
    }
    case 45:
    {
        // Gateway's CALL 8810h changes the current character's coins up into
        // larger ones; here the party's one purse is changed up. The other
        // engine routines are the explorer's (handle_host).
        if (game() != GoldBoxGame::gateway_to_the_savage_frontier || !campaign_ ||
            address_arg(0) != EclAddress{ecl_engine_routines(game()).change_coins_up})
        {
            return false;
        }
        read_character();
        campaign_->set_wealth(change_coins_up(campaign_->state().wealth, campaign_->coin_rates()));
        reply = character_reply(selected_character_);
        break;
    }
    case 56:
        if (arg(0) == 0 && campaign_)
        {
            read_character();
            hall_service_.open_hall(*this, request.id,
                                    std::exchange(answered_question_, std::nullopt));
            return true;
        }
        if (arg(0) == 3 && game() == GoldBoxGame::dark_queen_of_krynn && campaign_)
        {
            read_character();
            if (!campaign_->drain_level(campaign_->state().slots.at(selected_character_.index)))
            {
                throw EclError("The selected rules do not support the native level drain");
            }
            reply = character_reply(selected_character_);
            break;
        }
        // Gateway's and Curse's PROGRAM 3 ends the game as a party's defeat
        // does (partyDefeated): the statuettes given to Sundabar's fountain
        // (Gateway, ECL5:19 0x8FCE), and the end of each game's demo.
        if (arg(0) == 3 && campaign_ &&
            (game() == GoldBoxGame::gateway_to_the_savage_frontier ||
             game() == GoldBoxGame::curse_of_the_azure_bonds))
        {
            read_character();
            defeat_party();
            return true;
        }
        // Gateway's PROGRAM 12h has every member up at full Hit Points, the
        // dead too (HealPartyForProgram: the wish Krevish saved for Ascore),
        // and compares equal when it helped anyone, else not equal, which its
        // script tests (ECL6:28 0x8907).
        if (arg(0) == 0x12 && campaign_ && game() == GoldBoxGame::gateway_to_the_savage_frontier)
        {
            read_character();
            const bool healed = campaign_->restore_every_member();
            reply = character_reply(selected_character_);
            reply.conditions = EclConditions{healed, !healed, false, false, false, false};
            break;
        }
        // Tyranthraxus defeated (PROGRAM 8): the game is won (area byte 0x3FA,
        // the cell 0x4AFD). The original pauses on its closing words, healing
        // no one; then the script goes on, back to the civilized city. Pools
        // of Darkness's is PROGRAM 1, after Gothmenes falls and Bane's crystal
        // is dust (ECL1:75 0x966C), where its original leaves for the closing
        // film; here the win is told and the game goes on.
        if ((arg(0) == 8 || ((game() == GoldBoxGame::pools_of_darkness ||
                              game() == GoldBoxGame::dark_queen_of_krynn) &&
                             arg(0) == 1)) &&
            campaign_)
        {
            const bool darkness_won = game() == GoldBoxGame::pools_of_darkness;
            read_character();
            // Curse's win heals and raises every member (eclvm.pas,
            // EclProgram 8), so the party the win banks (WinnerCapture) and
            // plays on with is whole.
            const bool curse = game() == GoldBoxGame::curse_of_the_azure_bonds;
            if (curse)
            {
                campaign_->restore_every_member();
            }
            std::string story;
            for (const auto &page : town_->closing_story)
            {
                story += page + "\n\n";
            }
            // Curse's original then opens its training for every class
            // (TRAIN_MASK FFh) before it offers to save: the closing story
            // waits on Continue, the hall opens, and the game is won as the
            // party leaves it (the game's option, on by default).
            if (curse && trains_after_win_)
            {
                snapshot_.dialogue = story;
                snapshot_.authored_dialogue.clear();
                snapshot_.mark_authored_dialogue();
                snapshot_.dialogue += "The party may now train in any class.";
                win_training_pending_ = true;
                await_continue(request.id);
                return true;
            }
            // Curse's ending is its own (WinGame); Pool of Radiance's closing
            // story is followed by OpenGoldBox's line.
            announce_win(request.id,
                         story + (game() == GoldBoxGame::pool_of_radiance
                                      ? "Tyranthraxus is destroyed, and Phlan is free of him. You "
                                        "have won."
                                  : darkness_won
                                      ? "Gothmenes has fallen, and Bane's crystal is dust. You "
                                        "have won."
                                      : "You have won."));
            return true;
        }
        if (game() == GoldBoxGame::treasures_of_the_savage_frontier &&
            (arg(0) >= 3 && arg(0) <= 5) && campaign_)
        {
            read_character();
            vga_.treasures_program(*this, request, arg(0));
            return true;
        }
        if (arg(0) != 9 || !campaign_)
        {
            throw EclError("Training/camp service " + std::to_string(arg(0)));
        }
        // The original inn invokes its pre-camp subroutine before PROGRAM 9.
        read_character();
        if (request.instruction)
        {
            offer_inn_rest(request.instruction->address);
        }
        if (snapshot_.inn_rest_offered)
        {
            // The VGA ports resume the script's menu or exit instructions
            // when it runs in the 3D view.
            if (vga_engine(game()) && machine_.variable(EclAddress{0x24}) != 1)
            {
                script_after_camp_ = machine_.address();
            }
            snapshot_.camp_offered = true;
            reply = character_reply(selected_character_);
            reply.exit = true;
            break;
        }
        // Pools of Darkness's PROGRAM 9 opens the camp, and ends the script
        // after it only while the map pane is on (cell 24h); elsewhere the
        // script goes on once the party leaves the camp (eclvm.pas,
        // EclProgram and EnterCamp; decline_camp): the Challenge Ship's
        // captain asks his question (ECL1:24 0x869E), the inn's free room
        // returns to the town's menu (ECL1:27 0x80D4).
        if (game() == GoldBoxGame::pools_of_darkness && current_script_ != darkness_limbo_script &&
            machine_.variable(EclAddress{0x24}) != 1)
        {
            script_after_camp_ = machine_.address();
            snapshot_.camp_offered = true;
            reply = character_reply(selected_character_);
            reply.exit = true;
            break;
        }
        // Elminster's REST in Limbo (ECL1:18 0x8565) camps in the original
        // too; here the party rests a night, as at Pool of Radiance's inn,
        // chooses its spells after it, and the script goes on. Native
        // PROGRAM 9 likewise resumes unless its separate wilderness-view flag
        // (24h) is exactly one.
        if ((game() == GoldBoxGame::pools_of_darkness &&
             current_script_ == darkness_limbo_script) ||
            (game() == GoldBoxGame::dark_queen_of_krynn &&
             machine_.variable(EclAddress{0x24}) != 1) ||
            (game() == GoldBoxGame::death_knights_of_krynn &&
             machine_.variable(EclAddress{0x4CF7}) == 0))
        {
            if (!campaign_->rest())
            {
                campaign_->advance_time(std::chrono::hours{8});
            }
            reply = character_reply(selected_character_);
            for (const auto &w : clock_reply().writes)
            {
                reply.writes.push_back(w);
            }
            break;
        }
        // Elsewhere PROGRAM 9 opens the camp menu and ends the script (coab
        // TryEncamp): the nomad camp's lodging, whose night the kobolds may
        // break (ECL7:17 0xA5EF).
        // Curse's always opens the camp menu (TryEncamp in its reconstruction).
        // So does Pool of Radiance's inn under the original rules (eclvm.pas,
        // EnterCamp): its platinum buys a camp as long as the party likes,
        // which the paid room's zero chance keeps from interruption.
        if (game() != GoldBoxGame::pool_of_radiance || plays_original_records() ||
            machine_.variable(game_cell(ecl_rest_interruption_chance)) == 255 ||
            (machine_.variable(game_cell(ecl_rest_check_interval)) &&
             machine_.variable(game_cell(ecl_rest_interruption_chance))))
        {
            snapshot_.camp_offered = true;
            reply = character_reply(selected_character_);
            reply.exit = true;
            break;
        }
        // No one benefits from a second Long Rest within a day (SRD 5.2.1),
        // but the night at the inn still passes, as the original's always did.
        if (const bool rested = campaign_->rest(); rested)
        {
            snapshot_.dialogue += "\nLong rest complete: eight hours passed; eligible members "
                                  "recovered HP and supported resources.";
        }
        else
        {
            campaign_->advance_time(std::chrono::hours{8});
            snapshot_.dialogue +=
                "\nEight hours passed; no one can benefit from another Long Rest so soon.";
        }
        reply = character_reply(selected_character_);
        for (const auto &w : clock_reply().writes)
        {
            reply.writes.push_back(w);
        }
        break;
    default:
        return false;
    }
    if (clock_moved)
    {
        // First, so that what this request itself wrote stands.
        auto record = character_reply(selected_character_).writes;
        reply.writes.insert(reply.writes.begin(), record.begin(), record.end());
    }
    if (!reply.continue_at)
    {
        reply.continue_at = vala_cage_detour(request);
    }

    if (!reply.continue_at)
    {
        reply.continue_at = full_party_detour(request);
    }

    if (!machine_.resume_host(request.id, reply))
    {
        throw EclError("Town host reply rejected");
    }
    // Native and Matrix LOAD FILES may load a map before the script writes
    // its arrival square/facing. Matrix may still hold an eight-way world
    // heading here. Redraw or event completion publishes the settled3D pose;
    // validating the previous pose at this intermediate load breaks entry.
    if (op == 33 && game() != GoldBoxGame::dark_queen_of_krynn &&
        game() != GoldBoxGame::matrix_cubed)
    {
        publish_pose();
    }
    ++snapshot_.revision;
    return true;
}

// Podol Plaza's roaming-group roll (ECL1:18 0x9F86), from the script's own
// tables: the group's kind, record, size, leaders, speed, parley modifier and
// name, as the script would have rolled them.
void RolfTourSession::roll_plaza_group(const EclRequest &request, EclHostReply &reply)
{
    const auto table = [&](std::uint16_t base, unsigned index) -> unsigned
    {
        return machine_.variable(game_cell(EclAddress{static_cast<std::uint16_t>(base + index)}));
    };
    const unsigned pick = machine_.host_random(request.id, 9);
    const unsigned kind = table(0xB260, pick);
    static constexpr std::array<std::string_view, 4> names{" GOBLINS", " ORCS", " HOBGOBLINS",
                                                           " OGRES"};
    const auto name = names[pick < 4 ? 0 : pick < 7 ? 1 : pick < 8 ? 2 : 3];
    unsigned size = party_strength(*campaign_) / std::max(1u, table(0xB275, kind)) / 3;
    size += machine_.host_random(request.id, size + 1);
    // A mission party whose cover is blown meets twice as many.
    if (machine_.variable(game_cell(EclAddress{0x4A34})) == 64 &&
        machine_.variable(game_cell(EclAddress{0x4A35})) == 255)
    {
        size *= 2;
    }
    size = std::max(size, 2u);
    unsigned leaders = 0;
    if (size >= table(0xB287, kind))
    {
        leaders = table(0xB28D, kind);
        size = std::min(size, 50u);
    }
    for (const auto &[address, value] :
         std::array<std::pair<unsigned, unsigned>, 6>{{{0x4A01, size},
                                                       {0x4A02, table(0xB269, kind)},
                                                       {0x4A03, leaders},
                                                       {0x4A04, kind},
                                                       {0x4A08, table(0xB26F, kind)},
                                                       {0x4A0B, table(0xB27B, kind)}}})
    {
        reply.writes.push_back(
            {EclAddress{static_cast<std::uint16_t>(address)}, static_cast<std::uint16_t>(value)});
    }
    reply.strings.emplace_back(EclAddress{0x9800}, std::string(name));
    plaza_group_rolled_ = true;
}

bool RolfTourSession::on_map(const std::string &archive, unsigned record) const
{
    const auto here = "GEO" + std::to_string(current_area_ ? area_resources().bank : 3) + ".DAX";
    return archive == here && record == current_area_;
}

bool RolfTourSession::standing_at(const std::string &archive, unsigned record,
                                  const std::vector<std::pair<unsigned, unsigned>> &markers) const
{
    return on_map(archive, record) &&
           std::find(markers.begin(), markers.end(),
                     std::pair{snapshot_.pose.x, snapshot_.pose.y}) != markers.end();
}

void DoorHost::apply_map_state(TourHost &tour)
{
    apply_entrances(tour);
    auto &map = tour.loaded_map();
    const auto first = tour.current_area() * door_edges_per_area;
    for (auto door = opened_doors_.lower_bound(first);
         door != opened_doors_.end() && *door < first + door_edges_per_area; ++door)
    {
        const auto local = static_cast<unsigned>(*door - first);
        const auto cell = local / 2;
        if (cell < map.cells.size())
        {
            const auto side = local % 2 ? MapDirection::south : MapDirection::east;
            unlock_edge(map, edge_ahead(map, {cell % map.width, cell / map.width, side}));
        }
    }
}

namespace
{
struct EntranceEdge
{
    std::string_view id;
    unsigned x, y;
    MapDirection side;
};

struct EntranceFace
{
    std::uint8_t wall, door;
};

struct AuthoredEntrance
{
    const char *archive;
    unsigned record, event;
    EntranceEdge edge;
    std::array<EntranceFace, 2> concealed, revealed;
};

// The east wall of the Slums cache. Each face keeps its local masonry
// when the discovery reveals the doorway, including the pale corridor stone.
constexpr std::array authored_entrances{
    AuthoredEntrance{"GEO2.DAX",
                     20,
                     12,
                     {"slums-treasure-cache", 0, 0, MapDirection::east},
                     {{{14, 0}, {7, 0}}},
                     {{{15, 1}, {10, 1}}}}};

bool on_entrance_map(TourHost &tour, const AuthoredEntrance &entrance)
{
    if (tour.game() != GoldBoxGame::pool_of_radiance ||
        !tour.on_map(entrance.archive, entrance.record))
    {
        return false;
    }
    const auto &map = tour.loaded_map();
    const auto &edge = entrance.edge;
    const auto art_count = tour.loaded_wall_art().appearances.size();
    const auto supported = [art_count](EntranceFace face)
    {
        return face.wall <= art_count;
    };
    return edge.x < map.width && edge.y < map.height &&
           map.at(edge.x, edge.y).event_number() == entrance.event &&
           std::ranges::all_of(entrance.concealed, supported) &&
           std::ranges::all_of(entrance.revealed, supported);
}

std::vector<EntranceEdge> secret_entrances(TourHost &tour,
                                           const std::map<std::string, EntranceState> &states,
                                           bool include_found = false)
{
    std::vector<EntranceEdge> sites;
    const auto include = [&states, include_found](std::string_view id)
    {
        const auto state = states.find(std::string(id));
        return include_found || state == states.end() || state->second == EntranceState::hidden;
    };
    for (const auto &shop : tour.shop_service().shops())
    {
        if (shop.entrance && tour.on_map(shop.archive, shop.record) && include(shop.id))
        {
            for (const auto &[x, y] : shop.markers)
            {
                sites.push_back({shop.id, x, y, shop.entrance->secret_door});
            }
        }
    }
    for (const auto &entrance : authored_entrances)
    {
        if (on_entrance_map(tour, entrance) && include(entrance.edge.id))
        {
            sites.push_back(entrance.edge);
        }
    }
    return sites;
}
} // namespace

std::vector<PartyPose> RolfTourSession::secret_door_edges()
{
    std::vector<PartyPose> edges;
    if (overland())
    {
        return edges;
    }
    for (const auto &entrance : secret_entrances(*this, doors_.entrances(), true))
    {
        edges.push_back({entrance.x, entrance.y, entrance.side});
    }
    if (game() == GoldBoxGame::pool_of_radiance)
    {
        for (const auto &door : script_secret_doors)
        {
            if (door.map == current_area_)
            {
                edges.push_back({door.x, door.y, door.side});
            }
        }
    }
    return edges;
}

void DoorHost::reveal_entrance(TourHost &tour, std::string_view id)
{
    entrances_[std::string(id)] = EntranceState::found;
    apply_map_state(tour);
    ++tour.screen().picture_revision;
    ++tour.screen().revision;
}

void DoorHost::apply_entrances(TourHost &tour)
{
    if (!tour.resources())
    {
        return;
    }
    // Set the two faces of one physical edge together.
    auto &map = tour.loaded_map();
    const auto set_edge =
        [&map](unsigned x, unsigned y, MapDirection side, EntranceFace inward, EntranceFace outward)
    {
        auto &cell = map.cells[y * map.width + x];
        cell.walls[index(side)] = inward.wall;
        cell.doors[index(side)] = inward.door;
        const int nx = static_cast<int>(x) + step_x(side), ny = static_cast<int>(y) + step_y(side);
        if (nx >= 0 && ny >= 0 && nx < static_cast<int>(map.width) &&
            ny < static_cast<int>(map.height))
        {
            auto &other =
                map.cells[static_cast<unsigned>(ny) * map.width + static_cast<unsigned>(nx)];
            other.walls[index(reversed(side))] = outward.wall;
            other.doors[index(reversed(side))] = outward.door;
        }
    };
    for (const auto &entrance : authored_entrances)
    {
        if (on_entrance_map(tour, entrance))
        {
            const auto &edge = entrance.edge;
            const auto state = entrances_.find(std::string(edge.id));
            const bool found = state != entrances_.end() && state->second != EntranceState::hidden;
            const auto &faces = found ? entrance.revealed : entrance.concealed;
            set_edge(edge.x, edge.y, edge.side, faces[0], faces[1]);
        }
    }
    for (const auto &shop : tour.shop_service().shops())
    {
        if (!shop.entrance || !tour.on_map(shop.archive, shop.record))
        {
            continue;
        }
        const auto &entrance = *shop.entrance;
        const auto state = entrances_[shop.id];
        for (const auto &[x, y] : shop.markers)
        {
            tour.loaded_map().cells[y * tour.loaded_map().width + x].event_raw = 0;
            for (const auto &[side, wall] : entrance.walls)
            {
                const EntranceFace face{wall, 0};
                set_edge(x, y, side, face, face);
            }
            if (state != EntranceState::hidden)
            {
                const EntranceFace face{
                    entrance.door_wall,
                    static_cast<std::uint8_t>(state == EntranceState::found ? locked_door : 1)};
                set_edge(x, y, entrance.secret_door, face, face);
            }
        }
    }
}

const opengold::ShopSite *DoorHost::entrance_ahead(TourHost &tour) const
{
    const auto edge = edge_ahead(tour.loaded_map(), tour.screen().pose);
    for (const auto &shop : tour.shop_service().shops())
    {
        if (!shop.entrance || !tour.on_map(shop.archive, shop.record))
        {
            continue;
        }
        for (const auto &[x, y] : shop.markers)
        {
            const bool from_inside =
                edge.x == x && edge.y == y && edge.side == shop.entrance->secret_door;
            const bool from_outside =
                edge.next_x == x && edge.next_y == y && edge.other == shop.entrance->secret_door;
            if (from_inside || from_outside)
            {
                return &shop;
            }
        }
    }
    return nullptr;
}

bool DoorHost::on_wand_trap(const TourHost &tour) const
{
    return wand_traps_.contains(tour.current_area() * 256 + tour.screen().pose.y * 16 +
                                tour.screen().pose.x);
}

std::optional<WandSign> DoorHost::point_wand_of_secrets(TourHost &tour, MemberId member,
                                                        std::uint64_t item)
{
    if (!tour.campaign() || !tour.can_leave())
    {
        throw std::runtime_error("The wand can be used only while exploring.");
    }
    tour.campaign()->use_wand_of_secrets(member, item);
    // Squares count as the SRD counts them, diagonals too; of two squares as
    // near, the one fewer steps away is nearer.
    constexpr int reach = 6;
    const auto squares = [&tour](unsigned x, unsigned y)
    {
        const int dx = std::abs(static_cast<int>(x) - static_cast<int>(tour.screen().pose.x)),
                  dy = std::abs(static_cast<int>(y) - static_cast<int>(tour.screen().pose.y));
        return std::pair{std::max(dx, dy), dx + dy};
    };
    // A door is as near as the nearer of its two squares, from which the
    // sign names its wall.
    const auto door_sign = [&](unsigned x, unsigned y, MapDirection side)
    {
        const auto ox = static_cast<unsigned>(static_cast<int>(x) + step_x(side)),
                   oy = static_cast<unsigned>(static_cast<int>(y) + step_y(side));
        return squares(ox, oy) < squares(x, y)
                   ? std::pair{squares(ox, oy), WandSign{ox, oy, reversed(side)}}
                   : std::pair{squares(x, y), WandSign{x, y, side}};
    };
    std::optional<WandSign> sign;
    std::pair nearest{reach + 1, 0};
    const ScriptSecretDoor *script_door = nullptr;
    std::optional<std::string_view> hidden_entrance;
    const ScriptTrap *trap = nullptr;
    const auto consider = [&](std::pair<std::pair<int, int>, WandSign> candidate)
    {
        if (candidate.first >= nearest)
        {
            return false;
        }
        nearest = candidate.first;
        sign = candidate.second;
        script_door = nullptr;
        hidden_entrance.reset();
        trap = nullptr;
        return true;
    };
    for (const auto &door : script_secret_doors)
    {
        const auto found = tour.script_machine().variable(tour.game_cell(EclAddress{door.flag}));
        if (!tour.overland() && door.map == tour.current_area() &&
            (found & door.found) != door.found && consider(door_sign(door.x, door.y, door.side)))
        {
            script_door = &door;
        }
    }
    for (const auto &candidate : script_traps)
    {
        const auto state =
            tour.script_machine().variable(tour.game_cell(EclAddress{candidate.flag})) &
            candidate.mask;
        const auto key = candidate.map * 256 + candidate.y * 16 + candidate.x;
        if (!tour.overland() && candidate.map == tour.current_area() && state != candidate.sprung &&
            !wand_traps_.contains(key) &&
            consider({squares(candidate.x, candidate.y),
                      WandSign{candidate.x, candidate.y, MapDirection::north, true}}))
        {
            trap = &candidate;
        }
    }
    for (const auto &site : secret_entrances(tour, entrances_))
    {
        if (consider(door_sign(site.x, site.y, site.side)))
        {
            hidden_entrance = site.id;
        }
    }
    if (script_door)
    {
        const EclAddress flag{script_door->flag};
        tour.script_machine().bind_variable(tour.game_cell(flag),
                                            tour.script_machine().variable(tour.game_cell(flag)) |
                                                script_door->found);
        ++tour.screen().picture_revision;
    }
    else if (trap)
    {
        wand_traps_.insert(trap->map * 256 + trap->y * 16 + trap->x);
    }
    else if (hidden_entrance)
    {
        reveal_entrance(tour, *hidden_entrance);
    }
    return sign;
}

void DoorHost::choose(TourHost &tour, std::size_t choice)
{
    door_menu_ = false;
    if (choice < door_choices_.size())
    {
        try_locked_door(tour, door_choices_[choice]);
    }
}

void DoorHost::roll_back(std::map<std::string, EntranceState> entrances,
                         std::set<unsigned> wand_traps, std::set<std::uint64_t> opened_doors)
{
    door_menu_ = false;
    door_choices_.clear();
    entrances_ = std::move(entrances);
    wand_traps_ = std::move(wand_traps);
    opened_doors_ = std::move(opened_doors);
}

void DoorHost::reset()
{
    door_menu_ = bash_closed_ = pick_tried_ = false;
    door_choices_.clear();
    entrances_.clear();
    wand_traps_.clear();
    opened_doors_.clear();
}

void DoorHost::search_for_secret_door(TourHost &tour)
{
    if (!tour.campaign())
    {
        return;
    }
    for (const auto &site : secret_entrances(tour, entrances_))
    {
        const auto pose = tour.screen().pose;
        const bool inside = pose.x == site.x && pose.y == site.y;
        const int outside_x = static_cast<int>(site.x) + step_x(site.side),
                  outside_y = static_cast<int>(site.y) + step_y(site.side);
        if (!inside &&
            (outside_x != static_cast<int>(pose.x) || outside_y != static_cast<int>(pose.y)))
        {
            continue;
        }
        const bool searching = tour.event_searched();
        const auto rolls = tour.campaign()->search_for_secret_door(searching);
        if (searching)
        {
            for (const auto &roll : rolls)
            {
                tour.screen().secret_door_searches.push_back(
                    {tour.campaign()->member(roll.member).character.sheet().name, roll.die,
                     roll.needed, std::nullopt});
            }
        }
        if (!rolls.empty() && rolls.back().die <= rolls.back().needed)
        {
            const auto direction = inside ? site.side : reversed(site.side);
            tour.screen().secret_door_found = true;
            reveal_entrance(tour, site.id);
            if (!searching)
            {
                const auto &roll = rolls.back();
                tour.screen().secret_door_searches.push_back(
                    {tour.campaign()->member(roll.member).character.sheet().name, roll.die,
                     roll.needed, direction});
                return;
            }
            static constexpr std::array<std::string_view, 4> found{
                "You find a secret door in the north wall.",
                "You find a secret door in the east wall.",
                "You find a secret door in the south wall.",
                "You find a secret door in the west wall."};
            tour.screen().dialogue +=
                (tour.screen().dialogue.empty() ? "" : "\n") + std::string(found[index(direction)]);
        }
        return;
    }
}

bool fights_for_party(const PhlanResources &area, unsigned record)
{
    // The record's hostile byte (Pool of Radiance's 0x10E) is the side a
    // creature fights on (coab combat_team): 0, the party's, only for
    // Valhingen Graveyard's efreeti, who helps a party carrying his bottle.
    return area.encounter_creatures.at(record).stored.hostile == 0;
}

std::string creature_name(const PhlanResources &area, unsigned record,
                          const ExportedMonster *exported)
{
    return exported ? exported->name : area.encounter_creatures.at(record).stored.name;
}

StagedCreature stage_area_creature(const PhlanResources &area, unsigned record, unsigned icon,
                                   const ExportedMonster *exported, rules::EntityId id,
                                   std::string name, rules::Side side, Difficulty difficulty,
                                   bool original_record, GoldBoxGame game,
                                   std::optional<std::array<VgaColor, 256>> native_palette)
{
    const auto conversion = area.conversions.find(record);
    const auto creature = area.encounter_creatures.find(record);
    if (creature == area.encounter_creatures.end() ||
        (!original_record && conversion == area.conversions.end()))
    {
        throw EclError("Encounter needs an explicit supported creature conversion: record " +
                       std::to_string(record));
    }
    // Rules that play the original's records fight the record itself.
    auto definition = original_record ? creature->second.id.key() : conversion->second.definition;
    // A leader readies a bow only when its art shows one: of the Slums combat
    // icons, only the orc leader's icon 5 does.
    if (definition == "slums-orc-leader" && icon == 5)
    {
        definition = "slums-orc-leader-archer";
    }
    auto fighter = staged_fighter(id, std::move(definition), std::move(name), side,
                                  creature->second, exported, difficulty, game);
    if (area.dark_queen)
    {
        if (!native_palette)
        {
            throw EclError("Native combat icon needs the battlefield palette");
        }
        const auto art = area.dark_queen->icons.icon(icon, *native_palette);
        if (!art)
        {
            throw EclError("Missing Dark Queen combat icon " + std::to_string(icon));
        }
        fighter.footprint = art->footprint;
        return {std::move(fighter), {id, art->ready, art->action}};
    }
    auto art = creature_art(area.combat_archive, icon, exported,
                            fighter.definition.ends_with("-archer"), game);
    if (!art)
    {
        throw EclError("Invalid original combat icon");
    }
    art->entity = id;
    return {std::move(fighter), std::move(*art)};
}

} // namespace opengold::por
