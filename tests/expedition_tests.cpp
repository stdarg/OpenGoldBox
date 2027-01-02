#include "ai_scenario.h"
#include "game_rules.h"
#include "opengold/original_ammunition.h"
#include "opengold/original_combat.h"
#include "opengold/original_rules.h"
#include "opengold/npc_shares.h"
#include "opengold/original_spells.h"
#include "opengold/authored_items.h"
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/character_creator.h"
#include "opengold/coin_purse.h"
#include "opengold/default_party.h"
#include "opengold/dice.h"
#include "opengold/directions.h"
#include "opengold/ecl_party_host.h"
#include "opengold/minimap_landmarks.h"
#include "opengold/combat_demo.h"
#include "opengold/random_treasure.h"
#include "opengold/rolf_tour.h"
#include "opengold/scroll_key.h"
#include "opengold/shop_data.h"
#include "opengold/monster_bundle.h"
#include "opengold/npc_portraits.h"
#include "opengold/srd5.h"
#include "png_size_only.h"
#include "support/member_conditions.h"
#include "installed_games.h"
#include "test_support.h"
#include "temporary_directory.h"
#include "tour_access.h"
#include "teleport_wizard.h"
#include "repository_data.h"
#include <memory>
#include <cstdint>
#include <algorithm>
#include <array>
#include <bitset>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <queue>
#include <random>
#include <set>
#include <sstream>
#include <span>
#include <stdexcept>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <string_view>

using namespace opengold;

// Pool of Radiance's campaign beyond the opening tour, played through the engine.
// Map of this file, top to bottom:
//   helpers        route_choose, settle, recover: they play an expedition
//   checks         purses, treasure, surprise, locks, halls and script fixes
//   saves          resaves_byte_for_byte, resume_quest
//   the areas      Kuto's Well to Valjevo Castle, each played from its entry
//   whole_map      all of it in one party's campaign
//   original rules original_campaign, a party earning the ending
//   fixtures       the write_*_fixtures the Godot checks load
// main's arguments (--sokal, --castle, --whole-map and so on) pick one part.
namespace
{
// A Godot check runs this binary only for the save fixtures its environment
// names; once each is written, the rest of the expedition need not run.
constexpr std::array<const char *, 18> fixture_variables{
    "OPENGOLD_RECRUIT_FIXTURES",      "OPENGOLD_SHOP_FIXTURE",
    "OPENGOLD_HALL_FIXTURE",          "OPENGOLD_HALL_PICKER_FIXTURES",
    "OPENGOLD_ORIGINAL_HALL_FIXTURE", "OPENGOLD_REST_CHOICE_FIXTURE",
    "OPENGOLD_OHLO_FIXTURE",          "OPENGOLD_OHLO_ACCEPTED_FIXTURE",
    "OPENGOLD_SLUMS_FIXTURES",        "OPENGOLD_KUTO_WELL_FIXTURE",
    "OPENGOLD_KUTO_NORRIS_FIXTURE",   "OPENGOLD_GATE_FIXTURE",
    "OPENGOLD_WHOLE_MAP_FIXTURE",     "OPENGOLD_TOWN_SERVICE_FIXTURES",
    "OPENGOLD_SLUMS_EVENT_FIXTURES",  "OPENGOLD_SLUMS_TREASURE_FIXTURE",
    "OPENGOLD_ROPE_GUILD_FIXTURE",    "OPENGOLD_FORTUNE_FIXTURE"};
std::set<std::string, std::less<>> written_fixtures;

bool requested_fixtures_written()
{
    // The other maps' event saves need the whole route, and the suite plays
    // that once: the run that writes them goes on to the route's last checks.
    if (std::getenv("OPENGOLD_AREA_EVENT_FIXTURES"))
    {
        return false;
    }
    bool requested = false;
    for (const auto *variable : fixture_variables)
    {
        if (std::getenv(variable))
        {
            requested = true;
            if (!written_fixtures.contains(variable))
            {
                return false;
            }
        }
    }
    return requested;
}

using opengold::test::check;
using opengold::test::throws;

// Writes the route a party plays as a file the window play-through
// (tests/playtest_campaign.gd) replays with the game's controls. A change the
// route makes outside the game's commands, such as a test's level or healing,
// starts a new segment from a save holding that change.
class RouteRecorder
{
  public:
    void start(const std::filesystem::path &folder, const por::RolfTourSession &town,
               std::shared_ptr<CampaignParty> party, std::string assets)
    {
        std::filesystem::create_directories(folder);
        folder_ = folder;
        if (!file_.is_open())
        {
            file_.open(folder / "route.jsonl");
        }
        party_ = std::move(party);
        assets_ = std::move(assets);
        follow(town);
    }

    // The save reloaded into another session object carries the route on.
    void follow(const por::RolfTourSession &town)
    {
        town_ = &town;
        settled_.clear();
    }

    [[nodiscard]] bool records(const por::RolfTourSession &town) const
    {
        return town_ == &town;
    }

    void stage(std::string_view name)
    {
        if (town_)
        {
            write("{\"t\":\"stage\",\"name\":" + quoted(name) + "}");
        }
    }

    // Before a command from exploration: a difference from the last settled
    // state was made outside the game's commands.
    void before_command(const por::RolfTourSession &town)
    {
        if (!records(town) || !town.can_leave() || party_->in_combat())
        {
            return;
        }
        const auto now = encode_campaign(*party_, &town, assets_);
        if (now != settled_)
        {
            const auto name = "segment-" + std::to_string(segments_++) + ".ogs";
            write_campaign_file(folder_ / name, now);
            write("{\"t\":\"segment\",\"save\":" + quoted(name) + "}");
            settled_ = now;
        }
    }

    void settled(const por::RolfTourSession &town)
    {
        if (records(town) && town.can_leave() && !party_->in_combat())
        {
            settled_ = encode_campaign(*party_, &town, assets_);
        }
    }

    void buy(std::size_t item)
    {
        const auto &slots = party_->state().slots;
        const auto buyer = std::find(slots.begin(), slots.end(), party_->selected());
        write("{\"t\":\"buy\",\"item\":" + std::to_string(item) +
              ",\"slot\":" + std::to_string(buyer - slots.begin()) + "}");
    }

    void take(std::size_t item)
    {
        const auto &slots = party_->state().slots;
        const auto taker = std::find(slots.begin(), slots.end(), party_->selected());
        write("{\"t\":\"take\",\"item\":" + std::to_string(item) +
              ",\"slot\":" + std::to_string(taker - slots.begin()) + "}");
    }

    void write(const std::string &line)
    {
        file_ << line << '\n' << std::flush;
    }

    [[nodiscard]] static std::string quoted(std::string_view text)
    {
        std::string out = "\"";
        for (const char c : text)
        {
            const auto byte = static_cast<unsigned char>(c);
            if (c == '"' || c == '\\')
            {
                out += '\\';
                out += c;
            }
            else if (byte < 0x20)
            {
                std::array<char, 8> code{};
                std::snprintf(code.data(), code.size(), "\\u%04x", byte);
                out += code.data();
            }
            else
            {
                out += c;
            }
        }
        return out + '"';
    }

  private:
    const por::RolfTourSession *town_{};
    std::shared_ptr<CampaignParty> party_;
    std::string assets_, settled_;
    std::filesystem::path folder_;
    std::ofstream file_;
    unsigned segments_{};
};

RouteRecorder route;
// The fresh Original Rules completion uses only player actions. The older
// audit routes retain their explicitly documented setup and fight retries.
bool earned_campaign = false;
bool earned_tyrant_defeated = false;
unsigned earned_stage_retry = 0;

// A temporary folder of this run's own: the suite runs this program for its
// own checks and for the Godot checks' fixtures at once, and the two must not
// write the same saves.
std::filesystem::path scratch_folder(std::string_view name)
{
    return opengold::test::create_temporary_directory(name);
}

// With OPENGOLD_AREA_EVENT_FIXTURES, the route saves the party the first time
// it stands idle on each map ("area-<map>.ogs" in its "arrivals" folder);
// write_area_event_fixtures then walks from there to every event of the map.
class ArrivalSaves
{
  public:
    void start(std::filesystem::path folder, std::string assets)
    {
        std::filesystem::create_directories(folder);
        folder_ = std::move(folder);
        assets_ = std::move(assets);
    }

    void note(const por::RolfTourSession &town, const CampaignParty &party)
    {
        const auto &s = town.snapshot();
        if (folder_.empty() || !s.tour_finished || s.overland || !town.can_leave() ||
            party.in_combat() || saves_.contains(s.area_id))
        {
            return;
        }
        const auto path = folder_ / ("area-" + std::to_string(s.area_id) + ".ogs");
        write_campaign_file(path, encode_campaign(party, &town, assets_));
        saves_.emplace(s.area_id, path);
    }

    // Each map's arrival save, by map; no more are saved after.
    [[nodiscard]] std::map<unsigned, std::filesystem::path> finish()
    {
        folder_.clear();
        return saves_;
    }

  private:
    std::filesystem::path folder_;
    std::string assets_;
    std::map<unsigned, std::filesystem::path> saves_;
};

ArrivalSaves arrivals;

std::string route_place(const por::RolfTourSession &town)
{
    const auto &s = town.snapshot();
    return "\"area\":" + std::to_string(s.area_id) + ",\"x\":" + std::to_string(s.pose.x) +
           ",\"y\":" + std::to_string(s.pose.y) +
           ",\"facing\":" + std::to_string(index(s.pose.facing)) +
           ",\"overland\":" + (s.overland ? "true" : "false");
}

bool route_explore(por::RolfTourSession &town, por::ExplorationCommand command)
{
    route.before_command(town);
    if (route.records(town))
    {
        route.write("{\"t\":\"explore\",\"command\":" + std::to_string(int(command)) + "," +
                    route_place(town) + "}");
    }
    return town.explore(command);
}

bool route_choose(por::RolfTourSession &town, std::uint64_t ticket, std::size_t choice)
{
    if (route.records(town))
    {
        const auto &s = town.snapshot();
        route.write("{\"t\":\"choose\",\"dialogue\":" + RouteRecorder::quoted(s.dialogue) +
                    ",\"choice\":" +
                    RouteRecorder::quoted(choice < s.choices.size() ? s.choices[choice] : "") +
                    ",\"index\":" + std::to_string(choice) + "}");
    }
    return town.choose(ticket, choice);
}

bool route_input(por::RolfTourSession &town, std::uint64_t ticket, std::string_view value)
{
    if (route.records(town))
    {
        route.write(
            "{\"t\":\"input\",\"dialogue\":" + RouteRecorder::quoted(town.snapshot().dialogue) +
            ",\"value\":" + RouteRecorder::quoted(value) + "}");
    }
    return town.input(ticket, value);
}

bool route_camp(por::RolfTourSession &town, RestKind kind)
{
    route.before_command(town);
    if (route.records(town))
    {
        route.write(std::string("{\"t\":\"camp\",\"kind\":\"") +
                    (kind == RestKind::long_rest ? "long" : "short") + "\"," + route_place(town) +
                    "}");
    }
    return town.camp(kind);
}

void route_set_searching(por::RolfTourSession &town, bool searching)
{
    route.before_command(town);
    if (route.records(town))
    {
        route.write(std::string("{\"t\":\"search\",\"on\":") + (searching ? "true" : "false") +
                    "}");
    }
    town.set_searching(searching);
}

bool route_buy(por::RolfTourSession &town, std::uint64_t ticket, std::size_t item)
{
    if (route.records(town))
    {
        route.buy(item);
    }
    return town.buy(ticket, item);
}

// At a treasure the party takes each item it does not already carry, as a
// player leaves the monsters' spare swords behind, each by the living player
// character with most room to carry it (a companion when none can). It leaves
// the rest.
void take_treasure(por::RolfTourSession &town, CampaignParty &party)
{
    const auto carried_by_party = [&](const std::string &label)
    {
        for (const auto id : party.state().slots)
        {
            if (!id)
            {
                continue;
            }
            const auto &items = party.member(id).character.inventory().items();
            if (std::any_of(items.begin(), items.end(),
                            [&](const auto &item)
                            {
                                return item.name == label;
                            }))
            {
                return true;
            }
        }
        return false;
    };
    // The selection goes back to who was selected once the party is done.
    const auto selected = party.state().selected_slot;
    for (std::size_t item = 0; item < town.treasure_pile().size();)
    {
        const auto &entry = town.treasure_pile()[item];
        const auto valuable = por::valuable_kind(town.game(), entry);
        if (valuable == Coin::gems)
        {
            check(town.take_treasure(town.snapshot().continue_ticket, item),
                  "The party takes a gem into its unappraised funds");
            if (route.records(town))
            {
                route.take(item);
            }
            continue;
        }
        if ((!valuable || earned_campaign) && (!earned_campaign || entry.stored.magic_bonus <= 0) &&
            carried_by_party(entry.label()))
        {
            ++item;
            continue;
        }
        // Living player characters first, the one with most room first; a
        // companion only when none can carry it.
        const auto &slots = party.state().slots;
        std::vector<std::size_t> takers;
        for (std::size_t slot = 0; slot < slots.size(); ++slot)
        {
            if (slots[slot] && !party.member(slots[slot]).vitals.dead)
            {
                takers.push_back(slot);
            }
        }
        const auto room = [&](std::size_t slot)
        {
            const auto id = slots[slot];
            const bool companion = !party.member(id).npc_source.empty();
            const auto &offered = town.treasure_pile()[item];
            int owned_bonus = -1;
            if (earned_campaign)
            {
                for (const auto &[key, source] : party.member(id).item_sources)
                {
                    if (source.stored.type == offered.stored.type)
                    {
                        owned_bonus = std::max(owned_bonus, int(source.stored.magic_bonus));
                    }
                }
            }
            return std::tuple{!companion, earned_campaign && party.can_use(id, offered),
                              earned_campaign ? -owned_bonus : 0,
                              static_cast<long>(party.carrying_capacity(id) * 100) -
                                  static_cast<long>(party.carried_weight(id))};
        };
        std::stable_sort(takers.begin(), takers.end(),
                         [&](auto a, auto b)
                         {
                             return room(a) > room(b);
                         });
        const auto left = town.treasure_pile().size();
        bool taken = false;
        for (const auto slot : takers)
        {
            party.select(PartySlot{static_cast<unsigned>(slot)});
            if (town.take_treasure(town.snapshot().continue_ticket, item))
            {
                if (earned_campaign)
                {
                    const auto gained =
                        party.member(slots[slot]).character.inventory().items().back().id;
                    (void)party.auto_equip(slots[slot], gained, UnidentifiedMagic::equip);
                }
                if (route.records(town))
                {
                    route.take(item);
                }
                taken = true;
                break;
            }
        }
        if (!taken)
        {
            ++item;
            continue;
        }
        check(town.treasure_pile().size() == left - 1, "A taken item leaves the pile");
    }
    party.select(selected);
    if (town.treasure_money())
    {
        const auto index = town.treasure_pile().size();
        check(town.take_treasure(town.snapshot().continue_ticket, index),
              "The party collects the pending coins");
        if (route.records(town))
        {
            route.take(index);
        }
    }
    if (route.records(town))
    {
        route.write("{\"t\":\"leave_treasure\"}");
    }
    check(town.leave_treasure(town.snapshot().continue_ticket), "The party leaves the treasure");
}

bool route_leave_shop(por::RolfTourSession &town, std::uint64_t ticket)
{
    if (route.records(town))
    {
        route.write("{\"t\":\"leave_shop\"}");
    }
    return town.leave_shop(ticket);
}

std::unique_ptr<rules::RulesModule> module()
{
    return srd5::load(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                      "data/rules/srd-5.2.1/combat.rules");
}

// What each set of rules plays with, as the game finds it.
RulesFiles rules_files()
{
    const auto game =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    return {std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/rules/srd-5.2.1/combat.rules", game};
}

// The rules a fight of the party's game is fought under.
std::unique_ptr<rules::RulesModule> fight_module(const CampaignParty &party)
{
    return make_rules_module(game_rules_of(party), rules_files());
}

// A player's character (a fighter unless asked): best rolls to Strength,
// Constitution, then Dexterity.
Character character(std::string name, std::uint64_t seed = 42,
                    const std::string &character_class = "fighter")
{
    CharacterCreator creator(srd5::character_rules(), seed);
    creator.select(rules::CreationField::race, "human");
    creator.select(rules::CreationField::character_class, character_class);
    creator.roll();
    creator.name(name);
    std::array<unsigned, 6> best{0, 1, 2, 3, 4, 5};
    const auto &rolls = creator.draft().rolls;
    std::stable_sort(best.begin(), best.end(),
                     [&](unsigned a, unsigned b)
                     {
                         return rolls[a].total() > rolls[b].total();
                     });
    using enum rules::Ability;
    static constexpr std::array priority{strength, constitution, dexterity,
                                         wisdom,   charisma,     intelligence};
    for (unsigned i = 0; i < 6; ++i)
    {
        creator.assign_roll(best[i], priority[i]);
    }
    return Character(creator.rules(), creator.draft(), creator.appearance());
}

// Original armor records convert to the SRD armor of the same name; SRD 5.2.1
// has no Banded Mail, which becomes Splint. Magic armor stays unsupported.
void armor_conversion_tests()
{
    const std::map<unsigned, std::string> armor{
        {50, "leather"},    {51, "padded"},     {52, "studded_leather"}, {53, "ring_mail"},
        {54, "scale_mail"}, {55, "chain_mail"}, {56, "splint"},          {57, "splint"},
        {58, "plate"},      {59, "shield"}};
    for (const auto &[type, key] : armor)
    {
        por::Equipment item;
        item.stored.type = std::uint8_t(type);
        check(equipment_conversion(item, GoldBoxGame::pool_of_radiance) == key,
              "Original armor converts by name");
        item.stored.magic_bonus = 1;
        check(equipment_conversion(item, GoldBoxGame::pool_of_radiance) == key + "+1",
              "Magic armor converts with its bonus");
    }

    // The audited case: a new Cleric buys Scale Mail, pays once and equips it.
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(character("Cleric", 1, "cleric"));
    party.set_wealth({0, 0, 0, 250, 0, 0, 0});
    por::Equipment scale;
    scale.stored.type = 54;
    scale.stored.value = 45;
    party.purchase(id, scale);
    const auto item = party.member(id).character.inventory().items().back().id;
    party.equip(id, item);
    check(party.state().wealth[3] == 205 && party.member(id).equipped.size() == 1,
          "Scale Mail is bought for 45 gp and equipped");
}

void coin_purse_tests()
{
    const Purse gold_and_silver{0, 96, 0, 145, 0, 3, 1};
    const auto view = script_coins(gold_and_silver);
    check(view == Purse{15460, 1546, 309, 154, 15, 3, 1},
          "Scripts see what the whole coin purse affords in each denomination");
    const auto unchanged = settle_script_coins(gold_and_silver, view);
    check(unchanged.purse == gold_and_silver && !unchanged.exchange,
          "A script that only reads coins leaves the purse alone");

    auto inn = view;
    --inn[4];
    const auto paid = settle_script_coins(gold_and_silver, inn);
    check(paid.purse == Purse{0, 96, 0, 135, 0, 3, 1} && paid.exchange &&
              paid.exchange->owed == Coins{0, 0, 0, 0, 1} &&
              paid.exchange->paid == Coins{0, 0, 0, 10, 0} && paid.exchange->change == Coins{},
          "One platinum is paid with ten gold");

    const Purse platinum{0, 0, 0, 5, 1, 0, 0};
    auto exact = script_coins(platinum);
    --exact[4];
    const auto from_platinum = settle_script_coins(platinum, exact);
    check(from_platinum.purse == Purse{0, 0, 0, 5, 0, 0, 0} && !from_platinum.exchange,
          "A purse holding the asked-for coin pays it directly");

    const Purse one_platinum{0, 0, 0, 0, 1, 0, 0};
    auto five_gold = script_coins(one_platinum);
    five_gold[3] -= 5;
    const auto broken = settle_script_coins(one_platinum, five_gold);
    check(broken.purse == Purse{0, 0, 0, 5, 0, 0, 0} && broken.exchange &&
              broken.exchange->paid == Coins{0, 0, 0, 0, 1} &&
              broken.exchange->change == Coins{0, 0, 0, 5, 0},
          "A larger coin is broken and the change returned in gold");

    const Purse one_gold{0, 0, 0, 1, 0, 0, 0};
    auto three_silver = script_coins(one_gold);
    three_silver[1] -= 3;
    check(settle_script_coins(one_gold, three_silver).purse == Purse{0, 7, 0, 0, 0, 0, 0},
          "Change below a gold piece comes back in silver");

    auto treasure = view;
    treasure[1] += 50;
    check(settle_script_coins(gold_and_silver, treasure).purse == Purse{0, 146, 0, 145, 0, 3, 1},
          "Coins a script adds are added as given");

    // The party purse holds more of a coin than a script's 16-bit cell shows.
    const Purse hoard{0, 0, 0, 70000, 0, 70000, 0};
    auto hoard_view = script_coins(hoard);
    check(hoard_view[3] == script_coin_limit && hoard_view[5] == script_coin_limit,
          "A script cell shows at most 65,535 coins or gems");
    hoard_view[3] -= 10;
    --hoard_view[5];
    const auto spent = settle_script_coins(hoard, hoard_view);
    check(spent.purse == Purse{0, 0, 0, 69990, 0, 69999, 0} && !spent.exchange,
          "What a script takes comes out of the coins it could not see");

    auto gem = view;
    --gem[5];
    check(settle_script_coins(gold_and_silver, gem).purse == Purse{0, 96, 0, 145, 0, 2, 1},
          "Gems are taken as gems, never converted to coins");

    // A price in gold is paid with any coins: gold first, then the largest
    // coins that do not overpay, then one coin broken with change.
    check(gold_value(gold_and_silver) == 154 && gold_value(Purse{0, 9, 0, 9, 0, 9, 9}) == 9,
          "The purse is worth its coins in whole gold, gems and jewelry apart");
    check(pay_gold(gold_and_silver, 100).purse == Purse{0, 96, 0, 45, 0, 3, 1} &&
              !pay_gold(gold_and_silver, 100).exchange,
          "Gold pays a price it covers");
    const Purse rewarded{0, 0, 0, 5, 150, 0, 1};
    const auto cure = pay_gold(rewarded, 100);
    check(cure.purse == Purse{0, 0, 0, 5, 140, 0, 1} && cure.exchange &&
              cure.exchange->paid == Coins{0, 0, 0, 0, 10} && cure.exchange->change == Coins{},
          "Platinum pays what gold cannot");
    const auto broke = pay_gold(Purse{0, 0, 0, 2, 1, 0, 0}, 7);
    check(broke.purse == Purse{0, 0, 0, 5, 0, 0, 0} && broke.exchange &&
              broke.exchange->paid == Coins{0, 0, 0, 2, 1} &&
              broke.exchange->change == Coins{0, 0, 0, 5, 0},
          "Gold and a broken platinum pay together, with change in gold");
    check(pay_gold(Purse{0, 96, 0, 145, 0, 0, 0}, 154).purse == Purse{0, 6, 0, 0, 0, 0, 0},
          "Silver pays the rest of a price");
    check(pay_gold(Purse{0, 0, 0, 0, 1, 0, 0}, 3).purse == Purse{0, 0, 0, 7, 0, 0, 0},
          "A platinum piece breaks into change for a small price");
    check(throws(
              [&]
              {
                  (void)pay_gold(Purse{0, 9, 0, 9, 0, 9, 9}, 10);
              }),
          "Coins worth less than the price cannot pay it");

    auto everything = view;
    std::fill(everything.begin(), everything.begin() + 5, 0);
    check(throws(
              [&]
              {
                  (void)settle_script_coins(gold_and_silver, everything);
              }),
          "A script cannot take more than the purse is worth");
}

std::shared_ptr<const por::EclProgram> program(std::vector<std::uint8_t> body)
{
    std::vector<std::uint8_t> bytes{0, 0};
    for (int n = 0; n < 5; ++n)
    {
        bytes.insert(bytes.end(), {1, 1, 0x15, 0x99});
    }
    bytes.push_back(0);
    bytes.insert(bytes.end(), body.begin(), body.end());
    return std::make_shared<const por::EclProgram>(
        por::EclProgram::decode(bytes, "expedition payment"));
}

void settle_synthetic(por::RolfTourSession &town)
{
    for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
    {
        town.advance(.5);
    }
    check(town.snapshot().phase == por::TourPhase::completed, "Synthetic event completes");
}

// The script pays one platinum (SAVE 14 into the shown 15), stores the character
// (one read), then ends the event (a second read). Only the first may charge.
void script_payment_tests()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)party->add_pc(character("Arden"));
    party->set_wealth({0, 96, 0, 145, 0, 0, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    auto payment = program({9, 0, 14, 1, 0xC3, 0x6B, 10, 0, 128, 0});
    por::RolfTourSession town({}, payment, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);
    check(town.script_variable(por::EclAddress{0x6BC3}) == 15,
          "The script sees fifteen affordable platinum");
    check(route_explore(town, por::ExplorationCommand::look), "Payment event starts");
    settle_synthetic(town);
    check(party->state().wealth == Purse{0, 96, 0, 135, 0, 0, 0},
          "The payment is charged exactly once across both script reads");
    check(town.snapshot().payments.size() == 1 && town.snapshot().payments[0].payer == "Arden" &&
              town.snapshot().payments[0].coins.paid == Coins{0, 0, 0, 10, 0},
          "The exchange is reported for the payer");
    check(town.script_variable(por::EclAddress{0x6BC3}) == 14 &&
              town.script_variable(por::EclAddress{0x6BC1}) == 144,
          "The script then sees the settled purse");

    auto reader = program({10, 0, 128, 0});
    por::RolfTourSession reading({}, reader, {}, 0x9914, {}, resources);
    reading.campaign_party(party);
    settle_synthetic(reading);
    reading.explore(por::ExplorationCommand::look);
    settle_synthetic(reading);
    check(party->state().wealth == Purse{0, 96, 0, 135, 0, 0, 0} &&
              reading.snapshot().payments.empty(),
          "Events that only read coins never change the purse");

    const CoinRates original_rates{{1, 10, 100, 200, 1000}};
    const Purse legacy{140, 13, 0, 6, 1, 0, 0};
    auto written = script_coins(legacy, original_rates);
    written[0] += 30;
    written[1] += 4;
    check(settle_script_gold(legacy, written, original_rates).purse ==
              Purse{140, 13, 0, 7, 1, 0, 0},
          "Two fractional script rewards are combined and credited as one gold piece");
    written = script_coins(legacy, original_rates);
    written[0] -= 50;
    written[1] -= 4;
    check(settle_script_gold(legacy, written, original_rates).purse == legacy,
          "A combined script charge below one gold piece costs zero");
    written[2] -= 2;
    const auto rounded = settle_script_gold(legacy, written, original_rates);
    check(rounded.purse == Purse{140, 13, 0, 5, 1, 0, 0} && rounded.exchange &&
              rounded.exchange->owed == Coins{0, 0, 0, 1, 0},
          "A mixed script charge is rounded down once and reports the amount taken");
}

// Runs a synthetic event until it waits or ends, acknowledging a rollback
// notice. Returns true when the event failed and was rolled back.
bool settle_or_rollback(por::RolfTourSession &town, bool until_idle = true)
{
    for (unsigned n = 0; n < 100 && (town.snapshot().phase == por::TourPhase::running ||
                                     town.snapshot().phase == por::TourPhase::treasure);
         ++n)
    {
        if (town.snapshot().phase == por::TourPhase::running)
        {
            town.advance(.5);
            continue;
        }
        // At a treasure the selected member takes everything it can.
        if (town.treasure_money())
        {
            check(town.take_treasure(town.snapshot().continue_ticket, town.treasure_pile().size()),
                  "Take pending coins from the treasure");
        }
        while (!town.treasure_pile().empty() &&
               town.take_treasure(town.snapshot().continue_ticket, 0))
        {
        }
        check(town.leave_treasure(town.snapshot().continue_ticket),
              "The party leaves the treasure");
    }
    const auto &s = town.snapshot();
    const bool rolled_back = s.phase == por::TourPhase::awaiting_continue &&
                             s.dialogue.starts_with("This event is not supported yet");
    if (rolled_back)
    {
        check(route_choose(town, s.continue_ticket, 0), "The rollback notice is acknowledged");
    }
    if (until_idle)
    {
        check(town.snapshot().phase == por::TourPhase::completed, "Synthetic event ends");
    }
    return rolled_back;
}

// Runs one synthetic Look. False means the event failed and was rolled back.
bool look(por::RolfTourSession &town)
{
    check(route_explore(town, por::ExplorationCommand::look), "The event starts");
    return !settle_or_rollback(town);
}

// A training hall's PROGRAM 0 in a synthetic event: leaving without buying
// charges nothing, and a session bought before the script later fails is
// rolled back with the event, gold, experience and the session's record alike.
void hall_event_tests()
{
    for (const bool failing : {false, true})
    {
        for (const bool buying : {false, true})
        {
            auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
            (void)party->add_pc(character("Arden"));
            party->set_wealth({0, 0, 0, 1000, 0, 0, 0});
            const auto before = party->checkpoint();
            std::vector<std::uint8_t> body{0x38, 0, 0};
            if (failing)
            {
                // LOAD MONSTER of a record no area converts fails the event.
                body.insert(body.end(), {0x0B, 0, 4, 0, 1, 0, 4});
            }
            body.push_back(0);
            auto resources = std::make_shared<por::PhlanResources>();
            por::RolfTourSession town({}, program(body), {}, 0x9914, {}, resources);
            town.campaign_party(party);
            settle_synthetic(town);
            test::TourAccess::set_string(town, por::ecl_training_hall_name, "FIGHTERS ");
            check(route_explore(town, por::ExplorationCommand::look), "The hall's event starts");
            for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
            {
                town.advance(.5);
            }
            const auto &choices = town.snapshot().choices;
            check(!choices.empty() && choices.front().starts_with("Arden: session of experience") &&
                      choices.back() == "Cancel",
                  "The hall lists Arden's session first and Cancel last");
            if (buying)
            {
                check(route_choose(town, town.snapshot().continue_ticket, 0) &&
                          party->member(party->state().slots[0]).experience > 0,
                      "Arden buys a session of experience");
            }
            check(route_choose(town, town.snapshot().continue_ticket,
                               town.snapshot().choices.size() - 1),
                  "The party leaves the hall");
            const bool rolled_back = settle_or_rollback(town);
            check(rolled_back == failing, "Only the failing script rolls back");
            const auto &member = party->member(party->state().slots[0]);
            const bool charged = party->state().wealth != before.wealth;
            check(charged == (buying && !failing) && (member.experience > 0) == charged,
                  buying && !failing ? "A session is paid for once"
                  : failing          ? "A failed event refunds the session and its experience"
                                     : "Leaving without buying charges nothing");
        }
    }
}

// PROGRAM 8, the original's victory after Tyranthraxus: the event pauses on
// the closing story and words, a hurt member is healed, and the game's won cell is set
// as the event goes on to its end.
void victory_program_tests()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto arden = party->add_pc(character("Arden"));
    const auto bryn = party->add_pc(character("Bryn", 2));
    auto state = party->checkpoint();
    party->rule_module().set_hit_points(state.roster.front().vitals,
                                        state.roster.front().character.sheet(), 1);
    state.roster[1].vitals.hit_points = 0;
    state.roster[1].vitals.dead = true;
    party->restore(std::move(state));
    auto resources = std::make_shared<por::PhlanResources>();
    resources->closing_story = {"The first page.", "The second page."};
    auto victory = program({0x38, 0, 8, 0});
    por::RolfTourSession town({}, victory, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);
    check(route_explore(town, por::ExplorationCommand::look), "The victory event starts");
    for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
    {
        town.advance(.5);
    }
    check(town.snapshot().phase == por::TourPhase::awaiting_continue &&
              town.snapshot().dialogue.starts_with("The first page.\n\nThe second page.\n\n") &&
              town.snapshot().dialogue.find("You have won") != std::string::npos &&
              party->member(arden).vitals.hit_points == 1 && party->member(bryn).vitals.dead,
          "The victory pauses on its closing words and, as in the original, heals no one");
    check(route_choose(town, town.snapshot().continue_ticket, 0),
          "The closing words are acknowledged");
    settle_synthetic(town);
    check(town.snapshot().phase == por::TourPhase::completed &&
              town.script_variable(por::EclAddress{0x4AFD}) == 255,
          "The game's won cell is set and the event ends");
}

// PARTY SURPRISE reports a Ranger in the party in its first output and 0 in
// its second, as the original did.
void party_surprise_tests()
{
    for (const bool ranger : {false, true})
    {
        auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
        (void)party->add_pc(character("Arden"));
        (void)party->add_pc(character("Bryn", 7, ranger ? "ranger" : "cleric"));
        // PARTY SURPRISE 0x6E79, 0x6E7A, then EXIT.
        auto surprise = program({0x22, 1, 0x79, 0x6E, 1, 0x7A, 0x6E, 0});
        por::RolfTourSession town({}, surprise, {}, 0x9914, {},
                                  std::make_shared<por::PhlanResources>());
        town.campaign_party(party);
        settle_synthetic(town);
        test::TourAccess::set_variable(town, por::EclAddress{0x6E7A}, 9);
        check(route_explore(town, por::ExplorationCommand::look), "The surprise event starts");
        settle_synthetic(town);
        check(town.script_variable(por::EclAddress{0x6E79}) == (ranger ? 1u : 0u) &&
                  town.script_variable(por::EclAddress{0x6E7A}) == 0,
              ranger ? "A Ranger in the party is reported to the surprise roll"
                     : "A party without a Ranger reports none");
    }
}

// The encounter menu answers as the original's table does (eclvm.pas
// EclEncounter), at a distance and adjacent.
void encounter_table_tests()
{
    constexpr std::size_t fight = 0, wait = 1, flee = 2, advance = 3, parley = 4;
    const auto turn = [](std::size_t choice, unsigned response, unsigned distance,
                         bool escapes = false, bool outrun = false)
    {
        return por::encounter_turn(choice, response, distance, escapes, outrun);
    };
    const auto ends = [](por::EncounterTurn t, unsigned result)
    {
        return t.result == result;
    };
    const auto waits = [](por::EncounterTurn t)
    {
        return !t.result && !t.closer;
    };
    const auto closes = [](por::EncounterTurn t)
    {
        return !t.result && t.closer;
    };
    check(ends(turn(flee, 0, 1, true), 2) && ends(turn(flee, 0, 1, false), 1) &&
              ends(turn(wait, 0, 0), 1) && ends(turn(parley, 0, 0), 1),
          "Answer 0: a flight needs the slowest member to keep up; anything else is a fight");
    check(ends(turn(flee, 1, 0), 2) && ends(turn(flee, 3, 1), 2) && ends(turn(flee, 4, 0), 2),
          "Answers 1, 3 and 4 let the party flee whatever its speed");
    check(waits(turn(wait, 1, 1)) && closes(turn(advance, 1, 2)) && ends(turn(parley, 1, 0), 3) &&
              ends(turn(fight, 1, 2), 1),
          "Answer 1: waiting waits, advancing closes in, adjacent the monsters parley");
    check(ends(turn(fight, 2, 1, false, true), 0) && ends(turn(fight, 2, 1, false, false), 1) &&
              ends(turn(wait, 2, 1), 0) && ends(turn(flee, 2, 0, true), 0),
          "Answer 2: the monsters leave, unless attacked when the party can catch them");
    check(waits(turn(wait, 3, 0)) && closes(turn(wait, 3, 1)) && ends(turn(parley, 3, 0), 3) &&
              ends(turn(fight, 3, 2), 1),
          "Answer 3: the monsters close in; adjacent, both sides wait or parley");
    check(closes(turn(wait, 4, 1)) && closes(turn(advance, 4, 2)) && ends(turn(wait, 4, 0), 3) &&
              ends(turn(fight, 4, 0), 1),
          "Answer 4: the monsters close in to parley, and a fight is still a fight");
}

Purse party_purse(const PartyState &state)
{
    return state.wealth;
}

unsigned claims_starting(const PartyState &state, std::string_view prefix)
{
    return unsigned(std::count_if(state.claimed_rewards.begin(), state.claimed_rewards.end(),
                                  [&](const auto &id)
                                  {
                                      return id.starts_with(prefix);
                                  }));
}

constexpr std::string_view synthetic_treasure = "por:ECL3:0:treasure:";

// The shape of Ohlo's hand-in: TREASURE 150 pp, 1 jewelry and one random item,
// COMBAT with no monsters, then the completion flag 0x4A04. Optionally guarded
// by that flag, and optionally failing afterwards while the second member is selected.
std::shared_ptr<const por::EclProgram> treasure_program(bool guarded, bool failing,
                                                        std::uint8_t items = 129)
{
    std::vector<std::uint8_t> body;
    if (guarded)
    {
        body.insert(body.end(), {3, 1, 0x04, 0x4A, 0, 255, 22, 0});
    }
    body.insert(body.end(), {39, 0, 0, 0, 0, 0, 0, 0, 0, 0, 150, 0, 0, 0, 1, 0, items, 36});
    body.insert(body.end(), {9, 0, 255, 1, 0x04, 0x4A});
    if (failing)
    {
        // ROB form 2, which no script uses, fails after the award.
        body.insert(body.end(), {3, 1, 0xB4, 0x6D, 0, 1, 22, 40, 0, 2, 0, 0, 0, 0});
    }
    body.push_back(0);
    return program(body);
}

std::shared_ptr<por::PhlanResources> treasure_test_resources()
{
    auto resources = std::make_shared<por::PhlanResources>();
    resources->item_templates.resize(71);
    resources->item_words.resize(215);
    resources->item_words[101] = "Gem";
    resources->item_words[214] = "Jewelry";
    return resources;
}

void script_treasure_tests()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("Arden"));
    party->add_pc(character("Bryn", 2));
    auto resources = treasure_test_resources();
    por::RolfTourSession town({}, treasure_program(true, true), {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);

    party->select(PartySlot{1});
    const auto before = party->checkpoint();
    check(!look(town) && town.script_diagnostics().size() == 1,
          "A failure after the award reports and rolls back the event");
    check(party_purse(party->checkpoint()) == party_purse(before) &&
              party->state().claimed_rewards == before.claimed_rewards &&
              town.script_variable(por::EclAddress{0x4A04}) == 0,
          "The rollback restores purses, claims and the quest flag together");

    party->select(PartySlot{0});
    check(look(town), "The retried event completes");
    const auto paid = party->checkpoint();
    check(paid.wealth == Purse{0, 0, 0, 1500, 0, 0, 0} &&
              claims_starting(paid, synthetic_treasure) == 1 &&
              town.script_variable(por::EclAddress{0x4A04}) == 255 &&
              paid.roster[0].experience == 0,
          "The party receives 1,500 gp and the jewelry once, with no XP");
    const auto &arden = paid.roster[0];
    check(arden.character.inventory().items().size() == 2 && arden.item_sources.size() == 2 &&
              paid.roster[1].character.inventory().items().empty() &&
              party->unappraised_valuable(arden.id, arden.character.inventory().items().back().id),
          "The selected member takes the random item and unappraised jewelry");
    const auto &item = arden.character.inventory().items().front();
    const auto &source = arden.item_sources.at(item.id);
    check(item.original_type == source.stored.type && source.stored.stored_name.empty() &&
              item.definition_id == equipment_conversion(source, GoldBoxGame::pool_of_radiance),
          "The generated item keeps its original record as provenance");

    // The same script stream generates the same item.
    auto twin = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    twin->add_pc(character("Arden"));
    por::RolfTourSession again({}, treasure_program(true, false), {}, 0x9914, {}, resources);
    again.campaign_party(twin);
    settle_synthetic(again);
    check(look(again), "The same treasure runs in a second campaign");
    const auto &twin_member = twin->state().roster[0];
    check(twin_member.item_sources.size() == 2 &&
              twin_member.item_sources.begin()->second.stored.raw == source.stored.raw,
          "Random treasure is deterministic from the saved script random state");

    check(look(town) && party_purse(party->checkpoint()) == party_purse(paid) &&
              party->state().claimed_rewards == paid.claimed_rewards,
          "The completed flag keeps a revisit from paying again");

    // A script that reaches the same TREASURE again pays again, as the
    // original did: its flags, not the engine, guard a reward (City Hall pays
    // every reward through one instruction).
    por::RolfTourSession repeat({}, treasure_program(false, false), {}, 0x9914, {}, resources);
    auto other = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    other->add_pc(character("Cora", 3));
    repeat.campaign_party(other);
    settle_synthetic(repeat);
    check(look(repeat), "The unguarded treasure pays");
    const auto once = other->checkpoint();
    check(look(repeat) && party_purse(other->checkpoint())[3] == 2 * party_purse(once)[3] &&
              other->state().claimed_rewards.size() == once.claimed_rewards.size() + 1 &&
              repeat.script_diagnostics().empty(),
          "An unguarded treasure reached again pays again under an identity of its own");
}

// The generator follows the original tables for scripted dice.
void random_treasure_tables()
{
    const auto scripted = [](std::vector<unsigned> rolls)
    {
        return [rolls, next = std::size_t{0}](unsigned sides) mutable
        {
            check(next < rolls.size() && rolls[next] <= sides, "Scripted roll fits its die");
            return rolls[next++];
        };
    };
    // Weapon table: d100 10 then d100 36 is a long sword; d20 15 makes it +2.
    constexpr auto pool = GoldBoxGame::pool_of_radiance;
    constexpr auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    for (unsigned type_roll : {28U, 92U})
    {
        const auto missile =
            por::random_treasure_items(1, scripted({10, type_roll, 15}), pool).at(0);
        check(missile.type == (type_roll == 28 ? 28 : 73) && missile.stack_size == 10 &&
                  missile.value == 300 && missile.weight == 40 && missile.magic_bonus == 2 &&
                  missile.name_components[2] == (type_roll == 28 ? 28 : 61),
              "Pool's original random treasure can roll ten matching +2 missiles");
    }
    const auto sword = por::random_treasure_items(1, scripted({10, 36, 15}), pool).at(0);
    check(sword.type == 36 && sword.magic_bonus == 2 && sword.name_components[1] == 0xA3 &&
              sword.name_components[2] == 36 && sword.weight == 60 && sword.value == 4000 &&
              sword.hidden_name_words == 6,
          "A generated +2 long sword has the original name, weight and value");
    // d100 95, d15 5 is a potion; d8 6 selects the first preset record.
    const auto potion = por::random_treasure_items(1, scripted({95, 5, 6}), pool).at(0);
    check(potion.type == 71 && potion.magic_bonus == 1 && potion.value == 800 &&
              potion.weight == 1 && potion.effect_codes == std::array<std::uint8_t, 3>{3, 0x63, 0},
          "A generated potion uses its original preset record");
    // Curse's table: d100 70 is a magic-user scroll of d3 = 2 spells: level 1
    // (d13 13) and level 5 (d4 4).
    const auto scroll = por::random_treasure_items(1, scripted({70, 2, 1, 13, 5, 4}), curse).at(0);
    check(scroll.type == 61 && scroll.value == 1800 && scroll.name_components[1] == 0xD3 &&
              scroll.effect_codes == std::array<std::uint8_t, 3>{21, 94, 0},
          "A generated scroll records its original spell codes");
    // Pool of Radiance's own table (money.pas, the scrolls): a spell's level is
    // a d3, and a clerical third-level spell is 35 + d9. d100 90 is a cleric
    // scroll of d3 = 2 spells: level 3 (d9 1) and level 3 (d9 9), Animate Dead
    // and Remove Curse.
    const auto cleric = por::random_treasure_items(1, scripted({90, 2, 3, 1, 3, 9}), pool).at(0);
    check(cleric.type == 62 && cleric.value == 1800 &&
              cleric.effect_codes == std::array<std::uint8_t, 3>{36, 44, 0},
          "Pool's random cleric scroll holds third-level spells 36 to 44");
    // Its level die has three sides, so no spell above the third level is written.
    bool above_third = false;
    std::mt19937 dice(11);
    const por::DieRoller roll = [&](unsigned sides)
    {
        return std::uniform_int_distribution<unsigned>(1, sides)(dice);
    };
    for (const auto &item : por::random_treasure_items(127, roll, pool))
    {
        if (item.type != 61 && item.type != 62)
        {
            continue;
        }
        for (const auto code : item.effect_codes)
        {
            const auto *written = original::spell(code);
            above_third = above_third || (code != 0 && (!written || written->level > 3));
        }
    }
    check(!above_third, "Pool's random scrolls hold spells of the first three levels only");
}

// Secret and Champions have distinct rolls even for items whose type
// numbers they share (eclvm.pas EclTreasure, money.pas GenerateRandomItem).
void secret_and_champions_random_treasure_tables()
{
    const auto scripted = [](std::vector<unsigned> rolls)
    {
        return [rolls, next = std::size_t{0}](unsigned sides) mutable
        {
            check(next < rolls.size() && rolls[next] <= sides, "Scripted roll fits its die");
            return rolls[next++];
        };
    };
    constexpr auto secret = opengold::GoldBoxGame::secret_of_the_silver_blades;
    // d100 10 a weapon, d100 70 and d4 1 a sword, d20 5 a long sword (18);
    // d10 8 makes it +2, the word "+2" (112) hidden with the rest.
    const auto sword = por::random_treasure_items(1, scripted({10, 70, 1, 5, 8}), secret).at(0);
    check(sword.type == 18 && sword.magic_bonus == 2 &&
              sword.name_components == std::array<std::uint8_t, 3>{0, 112, 18} &&
              sword.weight == 60 && sword.value == 2000 && sword.hidden_name_words == 6,
          "Secret's +2 long sword has its type, words, weight and value");
    // SRD omits the arrows (30) and rolls again. Secret's sling (28, Pool's
    // quarrels) stays; d10 1 makes it +1.
    const auto sling = por::random_treasure_items(1, scripted({10, 30, 3, 10, 50, 16, 1}), secret,
                                                  por::TreasureAmmunition::none)
                           .at(0);
    check(sling.type == 28 && sling.magic_bonus == 1 && sling.weight == 1 && sling.value == 1000,
          "Secret's arrows are rolled again, and its sling is kept");
    // d100 90 armor, d20 5 banded mail (35); d10 10 makes it +3, "Mail" its
    // second word and only the plus hidden.
    const auto mail = por::random_treasure_items(1, scripted({90, 5, 10}), secret).at(0);
    check(mail.type == 35 && mail.magic_bonus == 3 &&
              mail.name_components == std::array<std::uint8_t, 3>{113, 47, 35} &&
              mail.weight == 350 && mail.value == 6000 && mail.hidden_name_words == 4,
          "Secret's banded mail +3 has its type, words, weight and value");
    // d100 65 a cleric's scroll of d3 2 spells: level 1 (d8 3) and level 6
    // (d2 2), known at once.
    const auto scroll = por::random_treasure_items(1, scripted({65, 2, 1, 3, 6, 2}), secret).at(0);
    check(scroll.type == 40 && scroll.value == 1050 &&
              scroll.name_components == std::array<std::uint8_t, 3>{101, 39, 38} &&
              scroll.effect_codes == std::array<std::uint8_t, 3>{3, 56, 0} &&
              scroll.hidden_name_words == 0,
          "Secret's cleric scroll records its spells");
    // d100 97 and d6 3 a potion (47); d8 6 the Potion of Speed's record.
    const auto potion = por::random_treasure_items(1, scripted({97, 3, 6}), secret).at(0);
    check(potion.type == 47 && potion.value == 225 &&
              potion.name_components == std::array<std::uint8_t, 3>{92, 90, 53} &&
              potion.effect_codes == std::array<std::uint8_t, 3>{1, 57, 0},
          "Secret's potion copies its preset record");

    constexpr auto champions = opengold::GoldBoxGame::champions_of_krynn;
    const auto reward = [&](std::vector<unsigned> rolls)
    {
        return por::random_treasure_items(1, scripted(rolls), champions).at(0);
    };
    const auto blade = reward({10, 70, 1, 5, 8});
    check(blade.type == 18 && blade.magic_bonus == 1 && blade.value == 1000 &&
              blade.name_components == std::array<std::uint8_t, 3>{0, 111, 18},
          "The same dice give a +1 long sword in Champions");
    const auto white = reward({21, 3, 2, 1, 8, 2, 3, 4, 7});
    check(white.type == 39 && white.hidden_name_words == 0x24 && white.value == 1050 &&
              white.name_components == std::array<std::uint8_t, 3>{102, 40, 119} &&
              white.effect_codes == std::array<std::uint8_t, 3>{21, 33, 89},
          "White scrolls use the white spellbook, word and robe bit");
    const auto red = reward({65, 2, 1, 3, 6, 4, 4});
    check(red.type == 39 && red.hidden_name_words == 0x14 && red.value == 1050 &&
              red.name_components == std::array<std::uint8_t, 3>{101, 40, 120} &&
              red.effect_codes == std::array<std::uint8_t, 3>{55, 84, 0},
          "Red scrolls use the red spellbook, word and robe bit");
    const auto divine = reward({70, 3, 1, 4, 3, 4, 4, 4});
    check(divine.type == 40 && divine.hidden_name_words == 0 && divine.value == 1200 &&
              divine.effect_codes == std::array<std::uint8_t, 3>{6, 42, 69},
          "Champions' cleric scrolls roll four spell levels and are known");
    const auto arrows = reward({20, 25, 20, 10});
    check(arrows.type == 30 && arrows.stack_size == 20 && arrows.value == 150 &&
              arrows.magic_bonus == 2,
          "Champions keeps a rolled stack of enchanted arrows with its value");
    const auto ring = reward({85, 10});
    check(ring.type == 59 && ring.magic_bonus == 2 && ring.save_bonus == 0 &&
              ring.name_components[0] == 112 && ring.value == 2000,
          "Champions keeps a ring's rolled plus");
    const auto armor = reward({95, 5, 10});
    check(armor.type == 35 && armor.magic_bonus == 2 && armor.value == 4000,
          "Champions' banded mail tops out at +2");
    const auto healing = reward({96, 3, 5});
    const auto bolt = reward({1, 11, 5, 9, 5});
    check(healing.type == 48 && healing.value == 200 && healing.save_bonus == 1 &&
              healing.effect_codes == std::array<std::uint8_t, 3>{1, 3, 0} && bolt.type == 7 &&
              bolt.value == 1500 && bolt.save_bonus == 1 &&
              bolt.effect_codes == std::array<std::uint8_t, 3>{1, 51, 0},
          "Healing potions and lightning javelins use Champions' native spells and saves");
    check(reward({100, 4, 6}).value == 400 && reward({100, 5}).type == 52 &&
              reward({100, 6}).type == 53 && reward({1, 11, 1, 9}).value == 1000,
          "Champions uses its extra healing, wand, giant strength and dart records");
}

// A script's scan of the party may stop on slot 8, which no member fills (the
// Cadorna Textile House's events do); a save made then loads.
void scanned_slot_save_tests()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)party->add_pc(character("Arden"));
    auto resources = std::make_shared<por::PhlanResources>();
    const auto script = program({10, 0, 8, 0});
    resources->programs.emplace(0, script);
    por::RolfTourSession town({}, script, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);
    check(look(town), "The event that scans slot 8 runs");
    const auto rules = module();
    const auto bytes = encode_campaign(*party, &town, "scan");
    auto loaded = decode_campaign(bytes, *srd5::character_rules(), *rules, "scan", &town);
    check(loaded.town.has_value(), "A save made after a script scanned slot 8 loads");
}

// A full purse can leave the coin entry pending while equipment is collected.
void deferred_treasure_tests()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    const auto arden = party->add_pc(character("Arden"));
    party->set_wealth({0, 0, 0, purse_limit - 100, 0, 0, 0});
    const auto script = treasure_program(true, false);
    auto resources = treasure_test_resources();
    resources->programs.emplace(0, script);
    por::RolfTourSession town({}, script, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);
    check(route_explore(town, por::ExplorationCommand::look), "The treasure event starts");
    for (int step = 0; step < 100 && town.snapshot().phase == por::TourPhase::running; ++step)
    {
        town.advance(1);
    }
    const auto ticket = town.snapshot().continue_ticket;
    check(town.snapshot().phase == por::TourPhase::treasure && town.treasure_money() == 1500 &&
              !town.take_treasure(ticket, town.treasure_pile().size()),
          "The oversized deposit stays in the open Loot dialog");
    const auto count = town.collect_treasure(ticket, town.plan_treasure_pickup(false)(nullptr));
    check(count == 2 && town.treasure_entry_count() == 1 && town.treasure_money() == 1500 &&
              party->member(arden).character.inventory().items().size() == 2 &&
              party->state().wealth[3] == purse_limit - 100,
          "Take All collects the items and leaves the coins when the purse is full");
    party->set_wealth({0, 0, 0, 0, 100, 0, 0});
    check(town.collect_treasure(town.snapshot().continue_ticket, {}) == 1 &&
              town.treasure_entry_count() == 0 &&
              party->state().wealth == Purse{0, 0, 0, 1500, 100, 0, 0},
          "Once there is room, Take All collects the gold once");
    check(town.leave_treasure(town.snapshot().continue_ticket), "The script resumes after Loot");
    settle_synthetic(town);
    check(look(town) && party->state().wealth == Purse{0, 0, 0, 1500, 100, 0, 0} &&
              claims_starting(party->checkpoint(), synthetic_treasure) == 1,
          "Collected treasure is not collected again");
}

// One synthetic door: (0,0) east is locked (code 2); (1,0) west is an ordinary door.
por::GeoMap locked_door_map()
{
    por::GeoMap map;
    map.cells[0].walls[1] = 1;
    map.cells[0].doors[1] = 2;
    map.cells[1].walls[3] = 1;
    map.cells[1].doors[3] = 1;
    return map;
}

// Steps east and answers the Locked menu. True when the party got through or the
// destination's event failed (it is then rolled back).
bool try_door(por::RolfTourSession &town, const std::string &choice,
              const std::vector<std::string> &offered = {"Bash", "Exit"})
{
    check(route_explore(town, por::ExplorationCommand::forward), "The step starts");
    settle_or_rollback(town, false);
    const auto &s = town.snapshot();
    check(s.dialogue == "Locked." && s.choices == offered,
          "A locked door offers the original choices the party can use");
    const auto chosen = std::find(s.choices.begin(), s.choices.end(), choice);
    check(route_choose(town, s.continue_ticket, std::size_t(chosen - s.choices.begin())),
          "The door choice is accepted");
    const bool rolled_back = settle_or_rollback(town);
    return rolled_back || town.snapshot().pose.x == 1;
}

// The d20 faces from 1 to 20 that reach `difficulty` with `modifier`.
int winning_faces(int difficulty, int modifier)
{
    int faces = 0;
    for (int die = 1; die <= 20; ++die)
    {
        faces += die + modifier >= difficulty;
    }
    return faces;
}

// Thieves' Tools double a Rogue's chance to pick a lock (LOCK-1): the check's
// difficulty drops until twice as many d20 faces win.
void thieves_tools_tests(const std::shared_ptr<CampaignParty> &party, MemberId rogue,
                         const std::shared_ptr<const por::EclProgram> &passable,
                         const std::shared_ptr<por::PhlanResources> &resources)
{
    por::Equipment tools;
    tools.stored.type = authored_item::thieves_tools;
    check(equipment_conversion(tools, GoldBoxGame::pool_of_radiance) == "thieves_tools" &&
              tools.label() == "Thieves' Tools" &&
              module()->equipment_info("thieves_tools").slot == rules::EquipmentSlot::carried,
          "Thieves' Tools are carried gear");
    party->purchase(rogue, tools);
    for (unsigned tries = 0;; ++tries)
    {
        check(tries < 40, "A Rogue with Thieves' Tools eventually picks the lock");
        por::RolfTourSession town(locked_door_map(), passable, {}, 0x9914, {}, resources);
        town.campaign_party(party);
        settle_synthetic(town);
        route_explore(town, por::ExplorationCommand::turn_right);
        const bool picked = try_door(town, "Pick", {"Bash", "Pick", "Exit"});
        const auto &check_made = town.snapshot().door_checks.at(0);
        const int modifier = check_made.total - check_made.die;
        check(check_made.thieves_tools && check_made.difficulty <= 15 &&
                  winning_faces(check_made.difficulty, modifier) ==
                      std::min(20, 2 * winning_faces(15, modifier)),
              "Thieves' Tools double the d20 faces that pick the lock");
        check(picked == (check_made.total >= check_made.difficulty),
              "The lowered difficulty decides the pick");
        if (picked)
        {
            break;
        }
        check(!try_door(town, "Exit"), "After a failed Pick the lock offers only Bash and Exit");
    }
}

// A conscious Rogue adds Pick: Dexterity (Sleight of Hand), once per lock until
// the party moves, as the original allowed one pick attempt per step.
void pick_lock_tests()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("Arden"));
    const auto rogue = party->add_pc(character("Sly", 7, "rogue"));
    auto resources = std::make_shared<por::PhlanResources>();
    const auto passable = program({0});
    for (unsigned tries = 0;; ++tries)
    {
        check(tries < 40, "A Rogue eventually picks the lock");
        por::RolfTourSession town(locked_door_map(), passable, {}, 0x9914, {}, resources);
        town.campaign_party(party);
        settle_synthetic(town);
        route_explore(town, por::ExplorationCommand::turn_right);
        const bool picked = try_door(town, "Pick", {"Bash", "Pick", "Exit"});
        const auto &checks = town.snapshot().door_checks;
        check(checks.size() == 1 && checks[0].member == "Sly" &&
                  checks[0].method == DoorMethod::pick && checks[0].difficulty == 15,
              "Only the Rogue tries, with one Dexterity (Sleight of Hand) check");
        if (picked)
        {
            check(town.snapshot().door_opened && town.map().at(0, 0).doors[1] == 1,
                  "A picked lock opens the door");
            break;
        }
        check(!try_door(town, "Exit"), "After a failed Pick the lock offers only Bash and Exit");
    }
    thieves_tools_tests(party, rogue, passable, resources);

    auto unconscious = party->checkpoint();
    for (auto &member : unconscious.roster)
    {
        if (member.id == rogue)
        {
            member.vitals.hit_points = 0;
        }
    }
    party->restore(unconscious);
    por::RolfTourSession town(locked_door_map(), passable, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);
    route_explore(town, por::ExplorationCommand::turn_right);
    check(!try_door(town, "Exit"), "An unconscious Rogue cannot pick a lock");
}

void locked_door_tests()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("Arden"));
    party->add_pc(character("Bryn", 2));
    auto resources = std::make_shared<por::PhlanResources>();
    // The destination's search fails, so an opened door must be rolled back too.
    const auto failing = program({3, 1, 0x4B, 0xC0, 0, 1, 22, 40, 0, 2, 0, 0, 0, 0, 0});
    por::RolfTourSession town(locked_door_map(), failing, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);
    route_explore(town, por::ExplorationCommand::turn_right);

    const auto random = party->state().random_state;
    check(!try_door(town, "Exit") && town.snapshot().pose.x == 0 &&
              party->state().random_state == random && town.map().at(0, 0).doors[1] == 2 &&
              town.snapshot().door_checks.empty(),
          "Exit leaves the door locked and rolls nothing");

    unsigned tries = 0;
    while (!try_door(town, "Bash"))
    {
        const auto &checks = town.snapshot().door_checks;
        check(checks.size() == 2 && !town.snapshot().door_opened && checks[0].member == "Arden" &&
                  checks[1].member == "Bryn" && checks[0].method == DoorMethod::bash &&
                  checks[0].difficulty == 15 && checks[0].total < 15 &&
                  town.map().at(0, 0).doors[1] == 2,
              "A failed Bash records every member's check and leaves the door locked");
        check(++tries < 40, "The party eventually forces the door");
    }
    check(town.snapshot().pose.x == 0 && town.map().at(0, 0).doors[1] == 2 &&
              town.script_diagnostics().size() == 1,
          "A failure beyond the door rolls back the move and relocks it");

    const auto passable = program({0});
    por::RolfTourSession open(locked_door_map(), passable, {}, 0x9914, {}, resources);
    open.campaign_party(party);
    settle_synthetic(open);
    open.explore(por::ExplorationCommand::turn_right);
    for (tries = 0; !try_door(open, "Bash"); ++tries)
    {
        check(tries < 40, "The party eventually forces the door");
    }
    const auto &opened = open.snapshot();
    check(opened.pose.x == 1 && open.map().at(0, 0).doors[1] == 1 && opened.door_opened &&
              !opened.door_checks.empty() && opened.door_checks.back().total >= 15,
          "A successful Bash records its checks, unlocks the door and moves the party");
    open.explore(por::ExplorationCommand::turn_around);
    open.explore(por::ExplorationCommand::forward);
    settle_synthetic(open);
    check(open.snapshot().pose.x == 0, "The opened door stays open in both directions");
    pick_lock_tests();
}

void opened_doors_survive_map_changes_and_load()
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    party->add_pc(character("Arden"));
    party->add_pc(character("Sly", 7, "rogue"));
    por::GeoMap doors;
    for (unsigned y = 0; y < 10; ++y)
    {
        auto &west = doors.cells[y * doors.width];
        auto &east = doors.cells[y * doors.width + 1];
        west.walls[1] = west.doors[1] = east.walls[3] = east.doors[3] = 2;
    }

    // Both maps share a script: a gate's event runs LOAD FILES for the next area.
    constexpr por::EclAddress gate{0x4a04};
    const auto passable = program({3, 1,    0x04, 0x4a, 0, 1,  22, 33, 0, 20, 0, 2, 0, 255, 3,
                                   1, 0x04, 0x4a, 0,    2, 22, 33, 0,  0, 0,  0, 0, 0, 0});
    auto resources = std::make_shared<por::PhlanResources>();
    auto district = std::make_shared<por::PhlanResources>();
    resources->map = doors;
    resources->programs.emplace(0, passable);
    district->map = doors;
    resources->districts.emplace(20, district);
    por::RolfTourSession prototype(doors, passable, {}, 0x9914, {}, resources);
    auto town = prototype.detached_copy();
    town.campaign_party(party);
    settle_synthetic(town);

    const std::vector<std::string> choices{"Bash", "Pick", "Exit"};
    constexpr unsigned opened_count = 8;
    for (unsigned y = 0; y < opened_count; ++y)
    {
        const std::string method = y % 2 ? "Pick" : "Bash";
        for (unsigned attempts = 0;; ++attempts)
        {
            check(attempts < 60, "The party eventually opens its next test door");
            test::TourAccess::place(town, {0, y, por::MapDirection::east});
            if (try_door(town, method, choices))
            {
                break;
            }
            test::TourAccess::place(town, {2, y, por::MapDirection::west});
            check(route_explore(town, por::ExplorationCommand::forward),
                  "Move to allow a new Pick attempt");
            settle_synthetic(town);
        }
    }

    const auto seeded = party->checkpoint();
    bool failed = false;
    for (std::uint64_t seed = 1; seed < 40 && !failed; ++seed)
    {
        auto trial = seeded;
        trial.random_state = RandomState{seed};
        party->restore(std::move(trial));
        auto attempted = town.detached_copy();
        attempted.attach_restored_party(party);
        test::TourAccess::place(attempted, {0, opened_count, por::MapDirection::east});
        if (!try_door(attempted, "Bash", choices))
        {
            check(!attempted.snapshot().door_checks.empty(), "A failed Bash rolls for the party");
            town = std::move(attempted);
            failed = true;
        }
    }
    check(failed, "The save includes a real failed attempt alongside the opened doors");

    const auto take_gate = [&](por::RolfTourSession &session, unsigned choice, unsigned destination)
    {
        test::TourAccess::set_variable(session, gate, static_cast<std::uint16_t>(choice));
        check(route_explore(session, por::ExplorationCommand::look),
              "Activate the test gate's event");
        settle_synthetic(session);
        check(session.snapshot().area_id == destination,
              "The gate loads its destination's base map");
        test::TourAccess::set_variable(session, gate, 0);
    };
    const auto cross_opened = [&](por::RolfTourSession &session)
    {
        for (unsigned y = 0; y < opened_count; ++y)
        {
            test::TourAccess::place(session, {0, y, por::MapDirection::east});
            for (unsigned x : {1U, 0U})
            {
                check(route_explore(session, por::ExplorationCommand::forward),
                      "Step through the open door");
                settle_synthetic(session);
                check(session.snapshot().pose.x == x && session.snapshot().door_checks.empty(),
                      "The unlocked edge is passable from either face without a roll");
                check(route_explore(session, por::ExplorationCommand::turn_around),
                      "Turn toward the door");
                settle_synthetic(session);
            }
        }
        for (unsigned y : {opened_count, opened_count + 1})
        {
            test::TourAccess::place(session, {0, y, por::MapDirection::east});
            check(!try_door(session, "Exit", choices),
                  "Failed and untouched locks still offer a door check");
        }
    };
    take_gate(town, 1, 20);
    test::TourAccess::place(town, {0, 0, por::MapDirection::east});
    check(!try_door(town, "Exit", choices), "The same edge on a different map is still locked");
    take_gate(town, 2, 0);
    cross_opened(town);
    take_gate(town, 1, 20);

    const auto bytes = encode_campaign(*party, &town, "persist-doors");
    auto without_doors = town.detached_copy();
    test::TourAccess::discard_saved_door_edges(without_doors);
    const auto without_edges = encode_campaign(*party, &without_doors, "persist-doors");
    const auto header_end = [](const std::string &save)
    {
        return save.find('\n', save.find('\n') + 1);
    };
    const auto growth =
        (bytes.size() - header_end(bytes)) - (without_edges.size() - header_end(without_edges));
    check(growth == 27,
          "Eight opened edges add 27 bytes to the save body: " + std::to_string(growth));

    auto loaded = decode_campaign(bytes, *srd5::character_rules(), party->rule_module(),
                                  "persist-doors", &prototype);
    auto reloaded_party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    reloaded_party->restore(std::move(loaded.party));
    auto &reloaded = *loaded.town;
    reloaded.attach_restored_party(reloaded_party);
    check(reloaded.snapshot().area_id == 20, "Reload starts in the saved district");
    test::TourAccess::place(reloaded, {0, 0, por::MapDirection::east});
    check(!try_door(reloaded, "Exit", choices), "The saved edges do not unlock another map");
    take_gate(reloaded, 2, 0);
    cross_opened(reloaded);
}

using Answer = std::function<std::size_t(const por::TourSnapshot &)>;
std::size_t stand_and_fight(const por::TourSnapshot &s);
void keep_rest_choices(CampaignParty &party);

// Original peaceful answers. Roaming groups are fled from, as in the audited
// trip, so the four-orc paper event is the expedition's only fight.
std::size_t peaceful(const por::TourSnapshot &s)
{
    if (earned_campaign)
    {
        const auto bash = std::ranges::find(s.choices, "Bash");
        if (bash != s.choices.end())
        {
            return static_cast<std::size_t>(bash - s.choices.begin());
        }
        const auto battle = std::ranges::find(s.choices, "Fight");
        if (s.area_id == 2 && battle != s.choices.end())
        {
            return static_cast<std::size_t>(battle - s.choices.begin());
        }
    }
    if (s.choosing_member)
    {
        return 0;
    }
    if (s.choices.size() == 4 && s.choices[0] == "Fight")
    {
        return 2;
    }
    for (const auto *safe : {"Pass through", "NO", "LEAVE", "RUN", "GO", "NONE", "EXIT"})
    {
        for (std::size_t n = 0; n < s.choices.size(); ++n)
        {
            if (s.choices[n] == safe)
            {
                return n;
            }
        }
    }
    return s.choices.size() - 1;
}

// Every combat definition fight() has faced, in order.
std::vector<std::string> enemies_fought;
// The flag the city watch's fight sets: temples and shops refuse the party.
constexpr por::EclAddress attacked_the_watch{0x4AC0};
// Every monster a script fielded on the party's side, by rules definition.
std::vector<std::string> allies_fought;

// How each fight fight() played began: where the party stood, the encounter
// distance and each combatant's starting square.
struct FightStart
{
    por::PartyPose pose;
    unsigned distance{};
    std::map<rules::EntityId, rules::Cell> cells;
};

std::vector<FightStart> fights_started;
// Fights that started on the wilderness map.
unsigned wilderness_fights = 0;

// The last encounter fight() played, as the town staged it.
std::optional<CampaignEncounter> last_encounter;
// The fights whose script set a to-hit cell (PARTY_THAC0_MODIFIER 0x6E71 or
// MONSTER_THAC0_MODIFIER 0x6E70).
unsigned script_to_hit_fights = 0;
// Set, the next won fights that offer to go on ("Continue Battle") are
// fought on for one round, as a player who answers yes, then won.
bool fight_on_once = false;
unsigned fights_fought_on = 0;

// The monsters every fight in the game has: the catalog's export in data/monsters,
// with its art from asset-pack/monsters.
const std::shared_ptr<const por::MonsterBundle> &game_monsters()
{
    static const auto monsters = std::make_shared<const por::MonsterBundle>(
        por::load_monster_bundle(std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/monsters",
                                 std::filesystem::path(OPENGOLD_SOURCE_DIR) / "asset-pack/monsters",
                                 test::png_size_only));
    return monsters;
}

// Plays the route on other dice: OPENGOLD_FIGHT_SEED_OFFSET=N moves every fight's
// seed, to measure how often the route holds rather than whether one play does.
unsigned fight_seed_offset()
{
    const char *offset = std::getenv("OPENGOLD_FIGHT_SEED_OFFSET");
    return offset ? 1000u * static_cast<unsigned>(std::stoul(offset)) : 0u;
}

// Tyranthraxus's guards bar the way to him and no rest separates the two fights.
bool facing_the_dragon_next(const por::RolfTourSession &town)
{
    return town.snapshot().dialogue.find("GUARDS, KILL THESE PESTS") != std::string::npos;
}

// A player who only just beats the guards reloads rather than face the dragon
// with nobody standing; a test that kept that win would lose every fight after.
bool fit_for_the_dragon(const CampaignParty &party)
{
    unsigned hit_points = 0;
    unsigned most_hit_points = 0;
    for (const auto id : party.state().slots)
    {
        if (id)
        {
            hit_points += party.member(id).vitals.hit_points;
            most_hit_points += party.hit_point_maximum(id);
        }
    }
    return hit_points * 2 >= most_hit_points;
}

// This run replays part of the route for another run, whose scenario pack it must
// not write into: its numbering would start over and overwrite the first fights.
bool replays_part_of_the_route = false;

unsigned dead_members(const PartyState &state)
{
    return static_cast<unsigned>(std::count_if(state.roster.begin(), state.roster.end(),
                                               [](const auto &member)
                                               {
                                                   return member.vitals.dead;
                                               }));
}

void fight(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party)
{
    if (town.monster_picture())
    {
        check(town.start_encounter(), "The monster close-up is dismissed");
    }
    check(town.pending_encounter().has_value(), "The original encounter reaches combat");
    for (const auto &enemy : town.pending_encounter()->enemies)
    {
        enemies_fought.push_back(enemy.definition);
    }
    for (const auto &ally : town.pending_encounter()->allies)
    {
        allies_fought.push_back(ally.definition);
    }
    last_encounter = *town.pending_encounter();
    // A script's to-hit cells, signed bytes, are added to the attack rolls of
    // the party's side and of the monsters (fxengine.pas, AttackRoll).
    const auto script_to_hit = [&town](std::uint16_t cell)
    {
        return static_cast<int>(
            static_cast<std::int8_t>(town.script_variable(por::EclAddress{cell}) & 0xFF));
    };
    const int party_to_hit = script_to_hit(0x6E71), monsters_to_hit = script_to_hit(0x6E70);
    script_to_hit_fights += party_to_hit != 0 || monsters_to_hit != 0 ? 1 : 0;
    check(last_encounter->party_to_hit == party_to_hit &&
              std::ranges::all_of(last_encounter->enemies,
                                  [monsters_to_hit](const auto &enemy)
                                  {
                                      return enemy.original_strength.to_hit == monsters_to_hit;
                                  }),
          "The script's to-hit cells reach the fight");
    const auto before_fight = party->checkpoint();
    FightStart start{town.snapshot().pose, town.pending_encounter()->distance, {}};
    check(town.snapshot().overland ||
              start.distance <= por::open_squares_ahead(town.map(), start.pose),
          "The monsters are never further away than the party can see");
    // On the wilderness map the fight faces the step, a diagonal one the
    // direction to its left, with the monsters 2 squares away (PLACE-2).
    check(!town.snapshot().overland ||
              (town.pending_encounter()->facing ==
                   static_cast<por::MapDirection>(town.snapshot().overland_direction / 2) &&
               start.distance == 2),
          "A wilderness fight faces the step, 2 squares away");
    if (town.snapshot().overland)
    {
        ++wilderness_fights;
    }
    // The fights for opengold_ai_lab (dev_tools/ai_lab/README.md).
    const char *pack = std::getenv("OPENGOLD_AI_SCENARIOS");
    if (pack && !replays_part_of_the_route)
    {
        static unsigned scenarios_written = 0;
        std::ostringstream name;
        name << std::setw(4) << std::setfill('0') << ++scenarios_written;
        write_ai_scenario(pack, name.str(), *party, *town.pending_encounter());
    }
    // The lab must play a fight as the game does. A sample is enough, as each
    // replay costs a whole fight.
    static unsigned fights_met = 0;
    std::optional<AiFightResult> lab_result;
    // The AI lab plays the SRD's fights.
    const bool original_rules = party->rule_module().plays_original_records();
    if (!original_rules && fights_met++ % 20 == 0)
    {
        const auto saved =
            decode_campaign(encode_campaign(*party, nullptr, ai_scenario_assets),
                            *srd5::character_rules(), *module(), ai_scenario_assets, nullptr);
        lab_result =
            play_ai_fight(module, saved.party,
                          decode_ai_encounter(encode_ai_encounter(*town.pending_encounter())),
                          default_difficulty, default_difficulty, 42 + fight_seed_offset());
    }
    std::set<rules::EntityId> enemy_casters;
    if (earned_campaign)
    {
        const auto root = town.resources();
        const auto area =
            town.snapshot().area_id ? root->districts.at(town.snapshot().area_id) : root;
        for (const auto &enemy : town.pending_encounter()->enemies)
        {
            for (const auto &[record, creature] : area->encounter_creatures)
            {
                const auto &levels = creature.stored.levels;
                if (creature.id.key() == enemy.definition &&
                    (levels.cleric || levels.druid || levels.mage))
                {
                    enemy_casters.insert(enemy.id);
                }
            }
        }
    }
    unsigned earned_commands = 0;
    bool prayed = false, hastened = false;
    std::set<rules::EntityId> silenced;
    std::optional<std::pair<rules::EntityId, rules::EntityId>> silence_aim;
    const auto earned_command = [&](const rules::CombatSession &session)
    {
        const auto held = session.shared_snapshot();
        const auto &state = *held;
        const auto actor =
            std::ranges::find(state.combatants, state.actor, &rules::CombatantView::id);
        const auto commands = session.legal_commands();
        ++earned_commands;
        if (actor != state.combatants.end() && actor->side == rules::Side::party &&
            town.pending_encounter()->mirror && earned_commands > 150)
        {
            // Two spent magic-users otherwise keep guarding at range.
            // A player can close the gap and finish with a real weapon.
            for (const auto &command : commands)
            {
                const auto target =
                    std::ranges::find(state.combatants, command.target, &rules::CombatantView::id);
                // Never a blow at the party's own side (Attack Ally).
                if ((command.verb == "melee" || command.verb == "ranged" ||
                     command.verb == "throw") &&
                    target != state.combatants.end() && target->side != actor->side)
                {
                    return command;
                }
            }
            const auto enemy =
                std::ranges::find_if(state.combatants,
                                     [&](const auto &unit)
                                     {
                                         return unit.side != actor->side && unit.conscious;
                                     });
            if (enemy != state.combatants.end())
            {
                const auto distance = [&](rules::Cell cell)
                {
                    return std::max(std::abs(cell.x - enemy->cell.x),
                                    std::abs(cell.y - enemy->cell.y));
                };
                const rules::Command *nearer = nullptr;
                for (const auto &command : commands)
                {
                    if (command.verb == "move" &&
                        distance(command.destination) < distance(actor->cell) &&
                        (!nearer || distance(command.destination) < distance(nearer->destination)))
                    {
                        nearer = &command;
                    }
                }
                if (nearer)
                {
                    return *nearer;
                }
            }
        }
        if (actor != state.combatants.end() && actor->side == rules::Side::party)
        {
            const rules::CombatantView *patient = nullptr;
            for (const auto &unit : state.combatants)
            {
                const auto distance = std::max(std::abs(unit.cell.x - actor->cell.x),
                                               std::abs(unit.cell.y - actor->cell.y));
                if (unit.side == actor->side && !unit.dead && distance <= 1 &&
                    unit.hit_points * 2 <= unit.max_hit_points &&
                    (!patient || unit.hit_points < patient->hit_points))
                {
                    patient = &unit;
                }
            }
            if (patient)
            {
                for (const auto &command : commands)
                {
                    if (command.verb == "aim" && command.item == 3 && command.target == patient->id)
                    {
                        return command;
                    }
                }
                for (const auto &command : commands)
                {
                    if (command.verb == "cast" && command.item == 3)
                    {
                        return command;
                    }
                }
            }
        }
        if (actor != state.combatants.end() && actor->side == rules::Side::party)
        {
            if (!town.pending_encounter()->mirror &&
                party->member(actor->id).character.sheet().original->class_levels[5] &&
                std::ranges::count_if(state.combatants,
                                      [&](const auto &unit)
                                      {
                                          return unit.side != actor->side && unit.conscious;
                                      }) < 6)
            {
                // Save the magic-user's few prepared spells for the horde.
                return choose_quick_command(session, false, Searching::party);
            }
            if (silence_aim && silence_aim->first == actor->id)
            {
                const auto target = std::ranges::find(state.combatants, silence_aim->second,
                                                      &rules::CombatantView::id);
                if (target != state.combatants.end())
                {
                    for (const auto &command : commands)
                    {
                        if (command.verb == "aim" && command.destination == target->cell)
                        {
                            silenced.insert(target->id);
                            silence_aim.reset();
                            return command;
                        }
                    }
                }
            }
            for (const auto &enemy : state.combatants)
            {
                const auto distance = std::max(std::abs(enemy.cell.x - actor->cell.x),
                                               std::abs(enemy.cell.y - actor->cell.y));
                if (enemy.side != actor->side && enemy.conscious && distance <= 12 &&
                    enemy_casters.contains(enemy.id) && !silenced.contains(enemy.id))
                {
                    for (const auto &command : commands)
                    {
                        if (command.verb == "cast" && command.item == 25)
                        {
                            silence_aim = std::pair{actor->id, enemy.id};
                            return command;
                        }
                    }
                }
            }
            for (const auto &command : commands)
            {
                if (command.verb == "cast" && command.item == 42 && !prayed)
                {
                    prayed = true;
                    return command;
                }
                if (command.verb == "cast" && command.item == 48 && !hastened)
                {
                    hastened = true;
                    return command;
                }
            }
        }
        return choose_quick_command(session, true, Searching::party);
    };
    // Replay a lost battle from its opening, as a player can after saving
    // before the encounter. The enclosing campaign can still retry the stage.
    constexpr unsigned earned_fight_tries = 8;
    const unsigned tries = earned_campaign ? earned_fight_tries : 100U;
    // So is a win that killed someone, while another looks likely: a test that
    // kept it would walk on to the dragon with the dead, as no route raises them.
    constexpr unsigned reloads_for_a_death = 20;
    for (unsigned attempt = 0; attempt < tries; ++attempt)
    {
        party->restore(before_fight);
        earned_commands = 0;
        prayed = hastened = false;
        silenced.clear();
        silence_aim.reset();
        CombatDemo combat(fight_module(*party));
        combat.campaign_party(party);
        combat.ask_to_continue(fight_on_once);
        bool fought_on = false;
        // A stage reload retries both the script and combat dice. Otherwise
        // every reload can reach the same fight and repeat the same loss.
        // The base is 42 unless OPENGOLD_FIGHT_SEED_OFFSET asks for other dice;
        // its steps are wider than the retries, so no two offsets share a seed.
        const std::uint64_t earned_fight_seed = 42 + fight_seed_offset();
        combat.encounter(*town.pending_encounter(),
                         earned_campaign
                             ? earned_fight_seed + earned_stage_retry * earned_fight_tries + attempt
                             : 42 + fight_seed_offset() + attempt);
        if (attempt == 0)
        {
            // Held by name: a range-for does not keep a temporary pointer alive
            // for the loop, and nothing below changes the fight.
            const auto opening = combat.combat().shared_snapshot();

            for (const auto &unit : opening->combatants)
            {
                start.cells[unit.id] = unit.cell;
            }
            fights_started.push_back(start);
            if (town.pending_encounter()->party_resting && !original_rules)
            {
                const auto log = opening->log();
                for (const auto id : party->state().slots)
                {
                    if (id && party->member(id).vitals.hit_points > 0)
                    {
                        const auto line =
                            party->member(id).character.sheet().name + " wakes up prone.";
                        check(std::count(log.begin(), log.end(), line) == 1,
                              "Each resting member wakes up Prone");
                    }
                }
            }
        }
        unsigned commands = 0;
        unsigned directional_aims = 0;

        for (; commands < 4000 &&
               (combat.combat().shared_snapshot()->outcome == rules::Outcome::ongoing ||
                combat.asking_to_continue());
             ++commands)
        {
            if (combat.asking_to_continue())
            {
                combat.answer_continue(!fought_on);
                check(fought_on ||
                          combat.combat().shared_snapshot()->outcome == rules::Outcome::ongoing,
                      "Continue Battle's yes fights on");
                fights_fought_on += fought_on ? 0 : 1;
                fought_on = true;
                continue;
            }
            const auto chosen = earned_campaign
                                    ? earned_command(combat.combat())
                                    : choose_demo_command(combat.combat(), Searching::party);
            if (chosen.verb == "area_move")
            {
                const auto aim = combat.combat().shared_snapshot()->area_targeting;
                directional_aims = aim && aim->spell.from_caster ? directional_aims + 1 : 0;
                check(directional_aims <= 2,
                      "A computer controlled breath or directional spell must cast or cancel");
            }
            else
            {
                directional_aims = 0;
            }
            check(combat.submit(chosen), "Combat accepts the command");
            if (std::getenv("OPENGOLD_TRACE") && commands % 250 == 249)
            {
                const auto held = combat.combat().shared_snapshot();
                const auto &now = *held;
                std::cerr << "TRACE fight at " << commands << " (" << chosen.verb << " by "
                          << chosen.actor << " to " << chosen.target << " at "
                          << chosen.destination.x << ',' << chosen.destination.y << "):";
                for (const auto &unit : now.combatants)
                {
                    std::cerr << ' ' << unit.name << '=' << unit.hit_points << '@' << unit.cell.x
                              << ',' << unit.cell.y;
                }
                const auto log = now.log();
                std::cerr << " | " << (log.empty() ? "" : log.back()) << '\n';
            }
        }

        const auto ended = combat.combat().shared_snapshot();
        const auto &result = *ended;

        if (earned_campaign && std::getenv("OPENGOLD_TRACE_COMBAT"))
        {
            for (const auto &line : result.log())
            {
                std::cerr << "TRACE battle log " << line << '\n';
            }
        }
        if (earned_campaign && result.outcome == rules::Outcome::victory)
        {
            for (const auto &unit : result.combatants)
            {
                if (unit.side == rules::Side::opposition && unit.definition == "MON5CHA.DAX:66")
                {
                    check(
                        unit.hit_points <= 0 || unit.dead,
                        "The earned campaign defeats the real Tyranthraxus rather than taking a ceasefire");
                    earned_tyrant_defeated = true;
                }
            }
        }
        check(attempt != 0 || !lab_result || *lab_result == ai_fight_result(result, commands),
              "The AI lab replays a fight just as the game plays it, with the same dice");
        if (std::getenv("OPENGOLD_TRACE"))
        {
            std::cerr << "TRACE fight " << commands << " commands, try " << attempt << ", "
                      << (result.outcome == rules::Outcome::victory ? "won" : "not won") << '\n';
            if (earned_campaign && dead_members(party->state()) > dead_members(before_fight))
            {
                for (const auto &unit : result.combatants)
                {
                    if (unit.side == rules::Side::party)
                    {
                        std::cerr << "TRACE casualty state " << unit.name << ": " << unit.hit_points
                                  << " hp, dead " << unit.dead << ", " << unit.status << '\n';
                    }
                }
                const auto log = result.log();
                for (std::size_t line = log.size() > 18 ? log.size() - 18 : 0; line < log.size();
                     ++line)
                {
                    std::cerr << "TRACE casualty log " << log[line] << '\n';
                }
            }
        }
        if (earned_campaign && town.pending_encounter()->mirror &&
            result.outcome == rules::Outcome::defeat &&
            dead_members(party->state()) <= dead_members(before_fight))
        {
            check(town.resolve_combat(result),
                  "The arena accepts the actual defeat and recovers its champion");
            return;
        }
        if (result.outcome == rules::Outcome::victory &&
            !(facing_the_dragon_next(town) && !fit_for_the_dragon(*party)) &&
            ((earned_campaign && earned_tyrant_defeated) || attempt >= reloads_for_a_death ||
             [&]
             {
                 const auto count = [&](const PartyState &state)
                 {
                     return std::ranges::count_if(state.roster,
                                                  [&](const PartyMember &member)
                                                  {
                                                      return member.vitals.dead &&
                                                             (!earned_campaign ||
                                                              member.npc_source.empty());
                                                  });
                 };
                 return count(party->state()) <= count(before_fight);
             }()))
        {
            if (route.records(town))
            {
                route.write(
                    "{\"t\":\"fight\",\"area\":" + std::to_string(town.snapshot().area_id) +
                    ",\"enemies\":" + std::to_string(town.pending_encounter()->enemies.size()) +
                    ",\"tries\":" + std::to_string(attempt + 1) + "}");
            }
            check(town.resolve_combat(result), "Exploration accepts the victory");
            return;
        }
    }
    throw std::runtime_error("The party wins its fight");
}

// The prompt's NO.
std::size_t decline(const por::TourSnapshot &s)
{
    const auto no = std::ranges::find(s.choices, "NO");
    check(no != s.choices.end(), "The question takes NO for an answer: " + s.dialogue);
    return static_cast<std::size_t>(no - s.choices.begin());
}

// Plays the current event until exploration resumes or a shop opens.
void settle(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
            const Answer &answer = peaceful, std::string_view typed = "0")
{
    for (unsigned n = 0; n < 5000; ++n)
    {
        const auto &s = town.snapshot();
        switch (s.phase)
        {
        case por::TourPhase::completed:
        case por::TourPhase::shopping:
            arrivals.note(town, *party);
            check(town.script_diagnostics().empty(),
                  "The route uses only supported events" +
                      (town.script_diagnostics().empty()
                           ? std::string{}
                           : ": " + town.script_diagnostics().back() + " (script " +
                                 std::to_string(s.script_id) + ", area " +
                                 std::to_string(s.area_id) + " at " + std::to_string(s.pose.x) +
                                 "," + std::to_string(s.pose.y) +
                                 (s.overland ? ", wilderness " + std::to_string(s.overland_x) +
                                                   "," + std::to_string(s.overland_y)
                                             : std::string{}) +
                                 ")"));
            route.settled(town);
            return;
        case por::TourPhase::running:
            if (earned_campaign && party->state().spell_rest)
            {
                keep_rest_choices(*party);
            }
            town.advance(.5);
            break;
        case por::TourPhase::awaiting_continue:
            if (std::getenv("OPENGOLD_TRACE"))
            {
                std::cerr << "TRACE area " << s.area_id << " (" << s.pose.x << "," << s.pose.y
                          << ") " << s.dialogue << " {frame " << s.sprite_frame << "} [";
                for (const auto &choice : s.choices)
                {
                    std::cerr << choice << '|';
                }
                std::cerr << "]\n";
            }

            // A hall asks its question again once a route cancels its list,
            // done training.
            check(route_choose(town, s.continue_ticket,
                               test::TourAccess::hall_asks_again(town) ? decline(s) : answer(s)),
                  "The script accepts the answer");
            break;
        case por::TourPhase::awaiting_input:
            check(route_input(town, s.continue_ticket, typed), "The script accepts the input");
            break;
        case por::TourPhase::combat:
            fight(town, party);
            break;
        case por::TourPhase::treasure:
            take_treasure(town, *party);
            break;
        default:
            throw std::runtime_error("Event failed: " + s.diagnostic);
        }
    }
    std::string choices;
    for (const auto &c : town.snapshot().choices)
    {
        choices += " [" + c + "]";
    }
    throw std::runtime_error("Event did not finish: " + town.snapshot().dialogue + choices);
}

void face(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party, unsigned facing)
{
    for (unsigned turns = 0; index(town.snapshot().pose.facing) != facing; ++turns)
    {
        if (turns >= 4)
        {
            const auto &s = town.snapshot();
            std::cerr << "TRACE stuck turning: phase " << int(s.phase) << " facing "
                      << index(s.pose.facing) << " dialogue " << s.dialogue << '\n';
        }
        check(turns < 8, "The party faces the way it turns");
        check(route_explore(town, por::ExplorationCommand::turn_right), "The party turns");
        settle(town, party);
    }
}

void step(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party, unsigned facing,
          const Answer &answer = peaceful, std::string_view typed = "0")
{
    face(town, party, facing);
    route_explore(town, por::ExplorationCommand::forward);
    settle(town, party, answer, typed);
    if (std::getenv("OPENGOLD_TRACE"))
    {
        const auto &s = town.snapshot();
        for (const auto &door : s.door_checks)
        {
            std::cerr << "TRACE door " << door.member << " rolls " << door.total << " vs "
                      << door.difficulty << '\n';
        }
        std::cerr << "TRACE step " << facing << " -> area " << s.area_id << " (" << s.pose.x << ","
                  << s.pose.y << ")"
                  << (earned_campaign
                          ? " loaded " +
                                std::to_string(town.script_variable(por::ecl_current_map)) +
                                " event " +
                                std::to_string(town.map().at(s.pose.x, s.pose.y).event_raw)
                          : std::string{})
                  << (s.overland ? " wilderness " + std::to_string(s.overland_x) + "," +
                                       std::to_string(s.overland_y)
                                 : std::string{})
                  << '\n';
    }
}

bool party_wounded(const CampaignParty &party)
{
    for (const auto id : party.state().slots)
    {
        if (id)
        {
            // The current maximum: Life Drain or Harm may have lowered it.
            const auto &member = party.member(id);
            if (!member.vitals.dead && member.vitals.hit_points < party.hit_point_maximum(id))
            {
                return true;
            }
        }
    }
    return false;
}

// Keeps the spell and training choices a finished rest offers as they are, one
// member at a time, as each choice renews the rest's ticket.
void keep_rest_choices(CampaignParty &party)
{
    while (party.state().spell_rest && !party.state().spell_rest->members.empty())
    {
        const auto id = party.state().spell_rest->members.front();
        if (!earned_campaign)
        {
            party.keep_rest_spells(id);
            continue;
        }
        const auto options = party.spell_choice_options(id);
        if (!options.may_prepare)
        {
            party.keep_rest_spells(id);
            continue;
        }
        const auto &numbers = *party.member(id).character.sheet().original;
        std::vector<std::string> prepared;
        // Static: MSVC gives a lambda its own copy of a plain constexpr local,
        // so the distance from favorites.begin() mixed two arrays.
        static constexpr std::array favorites{"bless",          "cure_light_wounds", "shield",
                                              "haste",          "fireball",          "knock",
                                              "stinking_cloud", "silence",           "hold_person",
                                              "sleep",          "magic_missile",     "prayer",
                                              "dispel_magic"};
        for (const auto &[prefix, slots] :
             {std::pair{std::string("cleric:"), numbers.cleric_slots},
              std::pair{std::string("magic_user:"), numbers.magic_user_slots}})
        {
            for (int level = 1; level <= 5; ++level)
            {
                std::vector<std::string> candidates;
                for (const auto &choice : options.preparation)
                {
                    // Early magic-users need their scarce slots for Sleep;
                    // add Shield once a third first-level slot is available.
                    if (party.member(id).character.sheet().level < 4 &&
                        choice.id.find(":shield") != std::string::npos)
                    {
                        continue;
                    }
                    const auto number = original::spell_number(choice.id);
                    if (choice.id.starts_with(prefix) && number &&
                        original::spell(*number)->level == level)
                    {
                        candidates.push_back(choice.id);
                    }
                }
                std::ranges::stable_sort(
                    candidates, {},
                    [&](const std::string &key)
                    {
                        // Keep one door-opening spell and one party Haste;
                        // use the remaining slots for fighting and healing.
                        if ((key.find('#') != std::string::npos &&
                             (key.find("knock") != std::string::npos ||
                              key.find("haste") != std::string::npos ||
                              key.find("silence") != std::string::npos ||
                              key.find("prayer") != std::string::npos ||
                              key.find("bless") != std::string::npos ||
                              key.find("shield") != std::string::npos)) ||
                            (key.find("sleep#") != std::string::npos && !key.ends_with("#2")))
                        {
                            return static_cast<std::ptrdiff_t>(favorites.size());
                        }
                        const auto found =
                            std::ranges::find_if(favorites,
                                                 [&](std::string_view name)
                                                 {
                                                     return key.find(name) != std::string::npos;
                                                 });
                        return found - favorites.begin();
                    });
                const auto count =
                    std::min(candidates.size(), static_cast<std::size_t>(slots.at(level - 1)));
                prepared.insert(prepared.end(), candidates.begin(), candidates.begin() + count);
            }
        }
        party.choose_spells(id, {{}, std::move(prepared)});
    }
    while (party.state().training_rest && !party.state().training_rest->members.empty())
    {
        const auto &rest = *party.state().training_rest;
        party.keep_rest_training(rest.ticket, rest.members.front());
    }
}

// Camps where the party stands until `rested` holds: a Long Rest when anyone is
// eligible, otherwise a Short Rest spending Hit Dice. Interruptions are played
// like any encounter, and the party rests again.
void rest_until(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
                const std::function<bool()> &rested, const std::string &goal)
{
    for (unsigned tries = 0; !rested(); ++tries)
    {
        check(tries < 40, goal);
        // A rest taken before may leave a caster's spell choices open.
        keep_rest_choices(*party);
        const auto info = party->rest_info(RestKind::long_rest);
        const bool long_rest = std::any_of(info.begin(), info.end(),
                                           [](const auto &member)
                                           {
                                               return member.denial == RestDenial::none;
                                           });
        check(route_camp(town, long_rest ? RestKind::long_rest : RestKind::short_rest),
              "Camp starts");
        settle(town, party);
        keep_rest_choices(*party);
        route.settled(town);
        if (!party->state().short_rest)
        {
            continue;
        }
        // Each spend renews the ticket, so it is read again every time.
        const auto members = party->state().short_rest->members;
        for (const auto id : members)
        {
            const auto &member = party->member(id);
            const auto recovery =
                party->rule_module().recovery_info(member.character.sheet(), member.vitals);
            if (recovery.hit_dice && member.vitals.hit_points < party->hit_point_maximum(id))
            {
                (void)party->heal_with_hit_dice(party->state().short_rest->ticket, id);
            }
        }
        party->finish_short_rest(party->state().short_rest->ticket);
        route.settled(town);
    }
}

// Healing here spends actual memorized spells; it never rests or supplies HP.
void cast_earned_cures(const std::shared_ptr<CampaignParty> &party)
{
    for (const auto caster : party->state().slots)
    {
        if (!caster || party->member(caster).vitals.dead ||
            party->member(caster).vitals.hit_points <= 0)
        {
            continue;
        }
        for (unsigned spell = 0; spell < 30 && party_wounded(*party); ++spell)
        {
            const auto actions = party->camp_actions(caster);
            const auto cure = std::ranges::find_if(actions,
                                                   [](const rules::CampAction &action)
                                                   {
                                                       return action.id.find("cure_light_wounds") !=
                                                              std::string::npos;
                                                   });
            if (cure == actions.end())
            {
                break;
            }
            const auto target = std::ranges::find_if(
                party->state().slots,
                [&](MemberId id)
                {
                    return id && !party->member(id).vitals.dead &&
                           party->member(id).vitals.hit_points < party->hit_point_maximum(id);
                });
            if (target == party->state().slots.end())
            {
                break;
            }
            party->use_camp_action(caster, *target, cure->id);
        }
    }
}

void buff_earned_party(const std::shared_ptr<CampaignParty> &party)
{
    for (const std::string_view spell : {"cleric:bless", "cleric:prayer", "magic_user:haste"})
    {
        for (const auto id : party->state().slots)
        {
            if (!id || party->member(id).vitals.dead || party->member(id).vitals.hit_points <= 0)
            {
                continue;
            }
            const auto actions = party->camp_actions(id);
            const auto found =
                std::ranges::find_if(actions,
                                     [&](const rules::CampAction &action)
                                     {
                                         return action.id.ends_with(spell) && action.whole_party;
                                     });
            if (found != actions.end())
            {
                party->use_camp_action(id, id, found->id);
                break;
            }
        }
    }
    for (const auto id : party->state().slots)
    {
        if (id && !party->member(id).vitals.dead && party->member(id).vitals.hit_points > 0)
        {
            const auto actions = party->camp_actions(id);
            const auto shield =
                std::ranges::find_if(actions,
                                     [](const rules::CampAction &action)
                                     {
                                         return action.id.ends_with("magic_user:shield");
                                     });
            if (shield != actions.end())
            {
                party->use_camp_action(id, id, shield->id);
            }
        }
    }
}

// Camps until nobody living is wounded.
void recover(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party)
{
    if (earned_campaign)
    {
        // Cast actual memorized cures, then rest through the location's
        // interruption checks. No hit points or time are supplied by setup.
        for (unsigned rests = 0; rests < 40; ++rests)
        {
            keep_rest_choices(*party);
            cast_earned_cures(party);
            const bool spells_spent = std::ranges::any_of(
                party->state().slots,
                [&](MemberId id)
                {
                    if (!id || party->member(id).vitals.dead ||
                        party->member(id).vitals.hit_points <= 0)
                    {
                        return false;
                    }
                    return party->memorized_spells(id).size() <
                           party->member(id).character.sheet().prepared_spells.size();
                });
            const bool unconscious = std::ranges::any_of(
                party->state().slots,
                [&](MemberId id)
                {
                    return id && !party->member(id).vitals.dead &&
                           party->member(id).vitals.description == "unconscious";
                });
            if (!party_wounded(*party) && !spells_spent && !unconscious)
            {
                return;
            }
            check(town.camp(party->proposed_rest()), "The earned route starts a real timed camp");
            settle(town, party, stand_and_fight);
        }
        if (std::getenv("OPENGOLD_TRACE"))
        {
            for (const auto id : party->state().slots)
            {
                if (id)
                {
                    std::cerr << "TRACE recovery " << party->member(id).character.sheet().name
                              << ' ' << party->member(id).vitals.hit_points << '/'
                              << party->hit_point_maximum(id) << " hp, prepared "
                              << party->member(id).character.sheet().prepared_spells.size()
                              << ", memorized " << party->memorized_spells(id).size() << '\n';
                }
            }
        }
        throw std::runtime_error("The earned party recovers through actual camp actions");
    }
    rest_until(town, party, [&] { return !party_wounded(*party); }, "The party recovers by camping");
}

// Breadth-first walk over open edges, through the original movement events.
// With bash_doors, locked doors are part of the route and are retried until forced.
// With camp_when_hurt, the party recovers by camping whenever a step leaves it wounded.
// The walk also ends early once `arrived` holds.
void walk_to(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party, unsigned tx,
             unsigned ty, const Answer &answer = peaceful, bool bash_doors = false,
             bool camp_when_hurt = false, std::string_view typed = "0",
             const std::function<bool()> &arrived = {})
{
    const auto locked = [&](unsigned wall, unsigned door)
    {
        return bash_doors && wall && door == 2;
    };
    static constexpr std::array<int, 4> dx{0, 1, 0, -1}, dy{-1, 0, 1, 0};
    std::set<std::pair<int, int>> refused;
    for (unsigned moves = 0; moves < 400; ++moves)
    {
        const auto p = town.snapshot().pose;
        if ((p.x == tx && p.y == ty) || (arrived && arrived()))
        {
            return;
        }
        std::array<int, 256> previous;
        previous.fill(-1);
        std::queue<int> cells;
        const int origin = p.y * 16 + p.x;
        cells.push(origin);
        previous[origin] = origin;
        while (!cells.empty())
        {
            const int cell = cells.front();
            cells.pop();
            for (unsigned d = 0; d < 4; ++d)
            {
                const int x = cell % 16 + dx[d], y = cell / 16 + dy[d];
                if (x < 0 || y < 0 || x >= 16 || y >= 16)
                {
                    continue;
                }
                // As the engine steps: only the wall on the party's side stops it.
                const auto &a = town.map().at(cell % 16, cell / 16);
                const auto blocked = [&](unsigned wall, unsigned door)
                {
                    return !locked(wall, door) && (door > 1 || (wall && !door));
                };
                if (blocked(a.walls[d], a.doors[d]))
                {
                    continue;
                }
                const int next = y * 16 + x;
                if (previous[next] >= 0 || refused.contains({cell, next}))
                {
                    continue;
                }
                previous[next] = cell;
                cells.push(next);
            }
        }
        int next = int(ty * 16 + tx);
        // A refused step may only have met a random encounter; try those edges again.
        if (previous[next] < 0 && !refused.empty())
        {
            refused.clear();
            continue;
        }
        check(previous[next] >= 0, "The destination is reachable");
        while (previous[next] != origin)
        {
            next = previous[next];
        }
        const unsigned facing = next % 16 > int(p.x)   ? 1
                                : next % 16 < int(p.x) ? 3
                                : next / 16 > int(p.y) ? 2
                                                       : 0;
        step(town, party, facing, answer, typed);
        if (camp_when_hurt)
        {
            if (earned_campaign)
            {
                cast_earned_cures(party);
            }
            else
            {
                recover(town, party);
            }
        }
        const auto now = town.snapshot().pose;
        const int reached = int(now.y * 16 + now.x);
        const auto &edge = town.map().at(p.x, p.y);
        const auto &far = town.map().at(next % 16, next / 16);
        const bool door_held = locked(edge.walls[facing], edge.doors[facing]) ||
                               locked(far.walls[(facing + 2) % 4], far.doors[(facing + 2) % 4]);
        // A held door is bashed again. Fleeing a roaming group relocates the
        // party; quest walks then replan rather than giving up on the edge.
        const bool fled = bash_doors && reached != origin;
        if (reached != next && !door_held && !fled)
        {
            refused.insert({origin, next});
        }
    }
    throw std::runtime_error("Walk did not arrive");
}

struct Expedition
{
    std::shared_ptr<CampaignParty> party;
    por::RolfTourSession town;
};

// The town's shops and temples, as the game gives them to a new campaign and
// to an opened save. The earned campaign plays with the Options screen's
// default Original shops; the other expeditions test the modified shops.
void use_shop_data(por::RolfTourSession &town)
{
    town.use_shop_data(std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/shops",
                       earned_campaign ? ShopStock::original : ShopStock::modified);
}

// Six created fighters with the new-character purse, after Rolf's tour, in a
// town that uses data/shops and, unless told otherwise, data/monsters as the
// game does.
Expedition create_party(const std::filesystem::path &directory,
                        std::shared_ptr<const por::MonsterBundle> monsters = game_monsters(),
                        const por::EncounterData &encounters = repository_encounters())
{
    auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    std::uint64_t seed = 1;
    for (const auto *name : {"Arden", "Bryn", "Cora", "Darin", "Elin", "Fenn"})
    {
        (void)party->add_pc(character(name, seed++));
        party->add_coins(Coin::gold, 250);
    }
    auto town = por::RolfTourSession::load(directory, encounters, {}, std::move(monsters));
    use_shop_data(town);
    town.companion_rules(srd5::character_rules(), repository_companions());
    town.campaign_party(party);
    settle(town, party);
    return {party, std::move(town)};
}

void walk_into_shop(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
                    unsigned x, unsigned y)
{
    walk_to(town, party, x, y,
            [=](const por::TourSnapshot &s)
            {
                return s.pose.x == x && s.pose.y == y && !s.choices.empty() &&
                               s.choices.front() == "YES"
                           ? std::size_t{0}
                           : peaceful(s);
            });
}

// The shop's quote and actual charge share Charm Person's temporary discount.
void charm_at_the_general_store(const std::filesystem::path &directory)
{
    auto [party, town] = create_party(directory);
    party->remove(party->state().slots[5]);
    auto wizard = character("Mira", 9, "wizard");
    const std::array<std::string, 1> spells{"charm_person"};
    const auto scroll = wizard.add_item(
        {.definition_id = rules::scroll_key(true, spells), .name = "Scroll of Charm Person"});
    const auto caster = party->add_pc(std::move(wizard));
    const auto outdoors = party->scroll_uses(caster, scroll);
    check(outdoors.size() == 1 && outdoors.front().casts.empty(),
          "Charm Person has no exploration target outside a shop");

    walk_into_shop(town, party, 15, 8);
    check(town.snapshot().phase == por::TourPhase::shopping, "The general store opens");

    const auto arms = std::ranges::find_if(town.shop_stock(),
                                           [&](const auto &item)
                                           {
                                               const auto index = &item - town.shop_stock().data();
                                               return town.shop_price(index) >= 2;
                                           });

    check(arms != town.shop_stock().end(), "The store has something that costs at least two gold");
    const auto item = static_cast<std::size_t>(arms - town.shop_stock().begin());
    const auto full_price = town.shop_price(item);
    const auto item_name = arms->label();

    const auto in_shop = party->scroll_uses(caster, scroll, true);
    check(in_shop.size() == 1 && in_shop.front().casts.size() == 1 &&
              in_shop.front().casts.front().on_shopkeeper,
          "The scroll offers Charm Person on the current shopkeeper");
    auto before = party->checkpoint();
    // These seeds give 14 (a save against the level-one scroll's DC 13)
    // and 6 (a failed save), respectively.
    before.random_state.value = 3;
    party->restore(before);
    const auto resisted =
        town.charm_shopkeeper_from_scroll(caster, scroll, in_shop.front().casts.front().id);
    check(!resisted.worked && town.shop_price(item) == full_price &&
              !party->member(caster).character.inventory().find(scroll),
          "A successful saving throw consumes the scroll without changing prices");

    before.random_state.value = 1;
    party->restore(before);
    const auto charmed =
        town.charm_shopkeeper_from_scroll(caster, scroll, in_shop.front().casts.front().id);
    check(charmed.worked && !party->member(caster).character.inventory().find(scroll),
          "A failed saving throw charms the shopkeeper and consumes the scroll");

    const auto discount_price = full_price / 2 + full_price % 2;
    const auto purse = party->purse_gold();
    check(town.shop_price(item) == discount_price &&
              town.buy(town.snapshot().continue_ticket, item) &&
              party->purse_gold() == purse - discount_price,
          "The listed half-price discount is the amount charged");
    check(town.leave_shop(town.snapshot().continue_ticket) &&
              town.snapshot().phase != por::TourPhase::shopping,
          "The party leaves the charmed shop");
    // Before advancing the shop's closing script, the same stock has its
    // usual price again. Opening another shop also starts without a discount.
    check(town.shop_stock().at(item).label() == item_name && town.shop_price(item) == full_price,
          "Leaving clears the discount from the same merchandise");
}

// The general store at (15,8) sells the original's oil and the gear its
// data/shops record adds (Torch, Acid, Alchemist's Fire, Magic Ink), all converting to SRD items.
void general_store_gear(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    auto &[party, town] = trip;
    party->make_leader(party->state().slots[2]);
    walk_into_shop(town, party, 15, 8);
    check(town.snapshot().phase == por::TourPhase::shopping, "The general store opens");
    check(party->selected() == party->leader(), "The leader deals with the shopkeeper");
    const auto &stock = town.shop_stock();
    std::set<std::string> sold;
    for (const auto &item : stock)
    {
        sold.insert(equipment_conversion(item, GoldBoxGame::pool_of_radiance));
    }
    check(sold.contains("oil") && sold.contains("torch") && sold.contains("acid") &&
              sold.contains("alchemists_fire"),
          "The general store sells Oil, Torches, Acid and Alchemist's Fire");
    for (unsigned level = 1; level <= 8; ++level)
    {
        const auto ink =
            std::find_if(stock.begin(), stock.end(),
                         [&](const auto &item)
                         {
                             return equipment_conversion(item, GoldBoxGame::pool_of_radiance) ==
                                    rules::magic_ink_key(level);
                         });
        check(ink != stock.end() && ink->stored.value == 1000 * level,
              "Magic Ink of each spell level costs 1000 gp a level");
    }
    check(std::none_of(stock.begin(), stock.end(),
                       [](const auto &item)
                       {
                           return equipment_conversion(item, GoldBoxGame::pool_of_radiance) ==
                                  rules::magic_ink_key(9);
                       }),
          "No Magic Ink above the highest spell level, 8");
    const auto acid =
        std::find_if(stock.begin(), stock.end(),
                     [](const auto &item)
                     {
                         return equipment_conversion(item, GoldBoxGame::pool_of_radiance) == "acid";
                     });
    check(acid->stored.value == 25 &&
              route_buy(town, town.snapshot().continue_ticket, std::size_t(acid - stock.begin())),
          "A vial of Acid costs 25 gp");
    const auto &items = party->member(party->selected()).character.inventory().items();
    check(std::any_of(items.begin(), items.end(),
                      [](const auto &item)
                      {
                          return item.definition_id == "acid";
                      }),
          "The buyer carries the Acid");
}

void buy_and_equip(Expedition &trip)
{
    auto &[party, town] = trip;
    walk_into_shop(town, party, 13, 8);
    check(town.snapshot().phase == por::TourPhase::shopping, "The arms shop opens");
    const auto &stock = town.shop_stock();
    check(std::none_of(stock.begin(), stock.end(),
                       [](const auto &item)
                       {
                           return equipment_conversion(item, GoldBoxGame::pool_of_radiance)
                               .starts_with("por:unsupported:");
                       }),
          "Every item the arms shop sells converts to SRD equipment");
    for (unsigned slot = 0; slot < 6; ++slot)
    {
        party->select(PartySlot{slot});
        // Original long sword, chain mail and shield records.
        for (const unsigned type : {36u, 55u, 59u})
        {
            const auto offered = std::find_if(stock.begin(), stock.end(),
                                              [&](const auto &item)
                                              {
                                                  return item.stored.type == type;
                                              });
            check(offered != stock.end(), "The arms shop stocks fighter gear");
            check(route_buy(town, town.snapshot().continue_ticket,
                            std::size_t(offered - stock.begin())),
                  "The party buys its gear");
        }
    }
    party->select(PartySlot{0});
    check(route_leave_shop(town, town.snapshot().continue_ticket), "The party leaves the shop");
    settle(town, party);
    for (const auto id : party->state().slots)
    {
        if (id)
        {
            for (const auto &item : party->member(id).character.inventory().items())
            {
                party->equip(id, item.id);
            }
            check(party->member(id).equipped.size() == 3 &&
                      party->state().wealth == Purse{0, 0, 0, 6 * (250 - 15 - 75 - 15), 0, 0, 0},
                  "The party pays in gold and each fighter equips sword, mail and shield");
        }
    }
}

unsigned orc_rewards(const CampaignParty &party)
{
    const auto &claimed = party.state().claimed_rewards;
    return unsigned(std::count(claimed.begin(), claimed.end(), "por:ECL2:20:search1:orcs:v1") +
                    std::count(claimed.begin(), claimed.end(), "por:ECL2:20:search1:orcs:v1:loot"));
}

// What a crossing between areas swaps: the map, its wall art, the script and
// its archive bank (ECL3 for the town), and the area's own map memory.
struct AreaContext
{
    unsigned area{}, script{};
    std::uint16_t bank{};
    std::vector<std::uint8_t> map;
    std::vector<opengold::Pixels> art;
    por::MapKnowledge visited;
    bool operator==(const AreaContext &) const = default;
};

AreaContext area_context(const por::RolfTourSession &town)
{
    const auto &s = town.snapshot();
    AreaContext context{s.area_id, s.script_id, town.script_variable(por::ecl_script_bank),
                        town.map().raw};
    for (const auto &appearance : town.wall_art().appearances)
    {
        for (const auto &image : appearance)
        {
            context.art.push_back(image.rgba);
        }
    }
    context.visited = s.visited;
    return context;
}

bool posed(const por::RolfTourSession &town, unsigned x, unsigned y, por::MapDirection facing)
{
    return town.snapshot().pose == por::PartyPose{x, y, facing};
}

void defeat_four_orcs(Expedition &trip)
{
    auto &[party, town] = trip;
    walk_to(town, party, 0, 4);
    const auto in_town = area_context(town);
    step(town, party, 3);
    const auto in_slums = area_context(town);
    check(in_slums.area == 20 && in_slums.script == 20 && in_slums.bank == 2 &&
              posed(town, 15, 4, por::MapDirection::west),
          "The west gate leads into the Slums, on its east edge and still facing west");
    check(in_slums.map != in_town.map && in_slums.art != in_town.art &&
              in_slums.visited.count() == 1,
          "The Slums bring their own map, wall art and map memory");
    // The route passes (13,1), where the orcs argue over their papers.
    const auto purse_before = party->state().wealth;
    walk_to(town, party, 12, 1);
    check(town.script_variable(por::ecl_slums_orc_victory) == 255 && orc_rewards(*party) == 2,
          "The four-orc victory sets its original flag and claims XP and loot once");
    for (const auto &member : party->state().roster)
    {
        check(member.experience == 300, "Every fighter earns the victory XP");
    }
    Purse raw_loot{};
    coins(raw_loot, Coin::silver) = 96;
    check(party->state().wealth[1] == purse_before[1] &&
              party->state().wealth[3] ==
                  purse_before[3] + gold_value(raw_loot, party->coin_rates(), CoinRounding::up),
          "The orcs' silver is collected as whole gold");
    walk_to(town, party, 15, 4);
    step(town, party, 1);
    check(town.snapshot().area_id == 0 && posed(town, 0, 4, por::MapDirection::east),
          "The east edge of the Slums returns to New Phlan's west gate, facing east");
    check(area_context(town) == in_town,
          "Back in town: its map, wall art, script, bank and map memory as they were");
}

// Six created fighters under the original rules, each with a long sword
// equipped and the new-character purse.
std::shared_ptr<CampaignParty> original_fighters(const std::filesystem::path &directory,
                                                 bool elf_leader = false)
{
    auto party =
        new_campaign_party({GameRules::Set::original, original::default_aging}, rules_files());
    std::ifstream file(directory / "ITEMS", std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), {}};
    const auto types = *por::decode_item_templates(bytes);
    constexpr std::uint8_t long_sword = 36;
    std::uint64_t seed = 11;
    for (const auto *name : {"Arden", "Bryn", "Cora", "Darin", "Elin", "Fenn"})
    {
        CharacterCreator creator(party->character_rules(), seed++);
        creator.select(rules::CreationField::race,
                       elf_leader && std::string_view(name) == "Arden" ? "elf" : "human");
        creator.select(rules::CreationField::character_class, "fighter");
        creator.name(name);
        for (int page = 0; page < 3; ++page)
        {
            creator.next();
        }
        creator.roll();
        for (int page = 0; page < 3; ++page)
        {
            creator.next();
        }
        const auto id = party->add_pc(creator.create_character());
        std::array<std::uint8_t, 63> raw{};
        raw[46] = long_sword;
        raw[55] = 60;
        por::Equipment sword;
        sword.stored = por::decode_items(raw)->front();
        sword.base = types.at(long_sword);
        party->take_item(id, sword);
        party->equip(id, party->member(id).character.inventory().items().back().id,
                     rules::EquipmentOperation::equip);
    }
    return party;
}

// Under the original rules, six human fighters armed with long swords walk into
// the Slums and beat the four orcs there with the original's own records,
// earning the original's experience for them.
void original_rules_orcs(const std::filesystem::path &directory)
{
    auto party = original_fighters(directory);
    const auto created = party->checkpoint();
    auto town = por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
    town.campaign_party(party);
    settle(town, party);
    walk_to(town, party, 0, 4);
    step(town, party, 3);
    const auto before = enemies_fought.size();
    // The player answers yes to Continue Battle once the orcs are down, and
    // ends the fight as the next round ends.
    fight_on_once = true;
    walk_to(town, party, 14, 1);
    // A roaming encounter on the way to the papers can already have paid XP.
    const auto before_orcs = party->checkpoint();
    const auto fought_on_before = fights_fought_on;
    walk_to(town, party, 12, 1);
    fight_on_once = false;
    check(fights_fought_on > fought_on_before,
          "With the orcs down the party is asked to continue the battle, and fights on");
    check(town.script_variable(por::ecl_slums_orc_victory) == 255,
          "Under the original rules the party beats the four orcs");
    check(enemies_fought.size() > before && enemies_fought.back().starts_with("MON2CHA.DAX:"),
          "The orcs fight as the original's records");
    // Pool's AwardExperience divides among enabled party members and adds
    // 10% for a single-class fighter with Strength above 15 (postcbt.pas).
    const auto check_fighter_shares =
        [&](const PartyState &prior, unsigned total, const std::string &reason)
    {
        const auto enabled = [](const PartyMember &fighter)
        {
            return fighter.vitals.hit_points > 0 && !fighter.vitals.dead;
        };
        const auto &roster = party->state().roster;
        const auto standing = std::ranges::count_if(roster, enabled);
        check(standing > 0, "An enabled fighter wins the encounter");
        const unsigned share = total / static_cast<unsigned>(standing);
        for (const auto &member : roster)
        {
            const auto prior_member = std::ranges::find(prior.roster, member.id, &PartyMember::id);
            const unsigned bonus =
                member.character.sheet().scores[rules::Ability::strength] > 15 ? share / 10 : 0;
            const unsigned earned = enabled(member) ? share + bonus : 0;
            check(prior_member != prior.roster.end() &&
                      member.experience == prior_member->experience + earned,
                  reason + ": " + member.character.sheet().name);
        }
    };
    // Each installed orc is worth 10 + 5 HP. DetermineLootExp counts the
    // 96 silver at 20 to 1 and the orc cleric's +1 scroll at 400 XP.
    check_fighter_shares(before_orcs, 4 * 15 + 96 / 20 + 400, "The orcs pay their native XP");

    // Fifty-nine monster XP plus one scripted gold piece divides evenly
    // between any two to six enabled fighters. Dividing them separately
    // loses one XP per fighter, even if somebody went down in combat.
    party->restore(created);
    auto resources = std::make_shared<por::PhlanResources>(*town.resources()->districts.at(20));
    resources->monsters.reset();
    auto &orc = resources->encounter_creatures.at(4);
    orc.stored.base_xp_award = 59;
    orc.stored.xp_per_hit_point = 0;
    orc.stored.wealth.fill(0);
    orc.equipment.clear();
    const auto rewards = program(
        {11, 0, 4, 0, 1, 0, 4, 39, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 255, 36, 0});
    por::RolfTourSession combined({}, rewards, {}, 0x9914, {}, resources);
    combined.campaign_party(party);
    settle_synthetic(combined);
    check(route_explore(combined, por::ExplorationCommand::look),
          "The combined-reward fight starts");
    test::TourAccess::show_encounter_picture(combined, Image{1, 1, 0, 0, {255, 0, 0, 255}});
    check(combined.picture().has_value(), "An encounter image is present before the battle");
    settle(combined, party);
    check(!combined.picture() && !combined.scene_animation() &&
              combined.snapshot().sprite_frame < 0,
          "Returning from a victory clears its encounter image without moving");
    check_fighter_shares(created, 60, "Combat and script treasure pay one combined award");
}

void post_battle_loot_save(const std::filesystem::path &directory)
{
    auto party = original_fighters(directory);
    const auto campaign =
        por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
    auto resources = std::make_shared<por::PhlanResources>(*campaign.resources()->districts.at(20));
    resources->monsters.reset();
    auto &orc = resources->encounter_creatures.at(4);
    orc.stored.wealth.fill(0);
    orc.stored.wealth[static_cast<std::size_t>(Coin::silver)] = 96;
    orc.equipment.clear();
    for (const auto type : {36u, 59u})
    {
        por::Equipment item;
        item.stored.type = static_cast<std::uint8_t>(type);
        item.stored.stack_size = 1;
        item.base = campaign.resources()->item_templates.at(type);
        item.decoded_name = type == 36 ? "Long Sword" : "Shield";
        orc.equipment.push_back(std::move(item));
    }
    const auto script = program({11, 0, 4, 0, 1, 0, 4, 36, 9, 0, 255, 1, 0x04, 0x4A, 0});
    resources->programs[0] = script;
    por::RolfTourSession town({}, script, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);
    check(route_explore(town, por::ExplorationCommand::look), "The loot test starts an encounter");
    for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
    {
        town.advance(.5);
    }
    check(town.pending_encounter() && !town.can_save() &&
              throws(
                  [&]
                  {
                      (void)encode_campaign(*party, &town, "post-battle");
                  }),
          "An active fight cannot be saved");
    const auto purse_before = party->state().wealth;
    fight(town, party);
    check(town.can_save() && town.snapshot().phase == por::TourPhase::treasure &&
              town.treasure_pile().size() == 2 && town.treasure_money() == 5 &&
              party->state().wealth == purse_before,
          "The party can save with the victory loot still on the ground");
    const auto selected = party->selected();
    const auto reloaded = [&](const std::string &saved)
    {
        auto next = new_campaign_party(game_rules_of(*party), rules_files());
        auto decoded = decode_campaign(saved, *next->character_rules(), next->rule_module(),
                                       "post-battle", &town);
        reseed_after_load(decoded, Difficulty::normal, 73);
        check(decoded.town.has_value(), "The post-battle save restores the town");
        next->restore(std::move(decoded.party));
        auto loaded = std::move(*decoded.town);
        loaded.attach_restored_party(next);
        check(loaded.can_save() && loaded.snapshot().phase == por::TourPhase::treasure &&
                  !loaded.pending_encounter(),
              "Reloading the post-battle save opens the pile without starting combat");
        return std::pair{std::move(loaded), next};
    };
    auto [first, first_party] = reloaded(encode_campaign(*party, &town, "post-battle"));
    check(first.treasure_money() == 5 && first_party->state().wealth == purse_before,
          "Restoring open Loot preserves the pending five gold pieces");
    const auto collected = first.treasure_pile().at(0).label();
    const auto remaining = first.treasure_pile().at(1).label();
    const auto item_count = first_party->member(selected).character.inventory().items().size();
    check(first.take_treasure(first.snapshot().continue_ticket, 0),
          "The selected member takes one item");
    first_party->select(PartySlot{1});
    auto purse_paid = purse_before;
    coins(purse_paid, Coin::gold) += 5;
    check(first.take_treasure(first.snapshot().continue_ticket, first.treasure_pile().size()) &&
              !first.treasure_money() && first_party->state().wealth == purse_paid,
          "Taking gold with the second character selected credits the shared purse");
    auto [second, second_party] = reloaded(encode_campaign(*first_party, &first, "post-battle"));
    const auto retained = second_party->member(selected).character.inventory().items();
    check(retained.size() == item_count + 1 && retained.back().name == collected &&
              second.treasure_pile().size() == 1 && !second.treasure_money() &&
              second_party->state().wealth == purse_paid &&
              second.treasure_pile().front().label() == remaining,
          "The collected item stays with its recipient and only the untaken gear remains");
    const auto experience = second_party->member(selected).experience;
    check(second.leave_treasure(second.snapshot().continue_ticket), "The restored pile can close");
    settle_synthetic(second);
    check(second.script_variable(por::EclAddress{0x4A04}) == 255 &&
              second_party->member(selected).experience == experience,
          "Leaving the restored loot resumes the script without paying the fight again");
}

// Pool of Radiance's scripts write into a staged monster's record after a
// LOAD CHARACTER names it, counted on from the party's members (eclvm.pas,
// EclLoadCharacter; eclmenu.pas, SpecialWriteZ1). An NPC byte of 0xB2 is a
// creature the computer runs at morale 100, which never breaks
// (combatai.pas, CheckMorale): Kobold Caves' four trolls (ECL8:13 0xA12F)
// fight to the death under both rules. The Pitt's free-for-all (ECL1:18
// 0xAD0F) also sets byte 0x10C to 0x80 on 21 random picks: under the original
// rules they fight on the party's side, under the SRD's none does (PODOL-1).
void staged_monster_records(const std::filesystem::path &directory)
{
    const auto staged = [](por::RolfTourSession &town, unsigned script, std::uint32_t address)
    {
        opengold::test::TourAccess::inspect_instruction(town, script, address);
        check(town.pending_encounter().has_value(), "The script reaches its fight");
        return *town.pending_encounter();
    };
    const auto never_breaks = [](const rules::Participant &fighter)
    {
        return fighter.npc_byte == 0xB2 && fighter.morale == 100;
    };
    const auto played = [&](const std::shared_ptr<CampaignParty> &party, bool original)
    {
        auto town =
            por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
        town.campaign_party(party);
        settle(town, party);
        // The trolls are staged first; the SRD rules' fitting keeps some.
        const auto throne_room = staged(town, 13, 0xA0FF);
        const auto troll = throne_room.enemies.front().definition;
        const auto trolls = std::ranges::count_if(throne_room.enemies,
                                                  [&](const rules::Participant &fighter)
                                                  {
                                                      return fighter.definition == troll;
                                                  });
        check(std::ranges::count_if(throne_room.enemies, never_breaks) == trolls &&
                  (original ? trolls == 4 : trolls >= 1) && throne_room.allies.empty(),
              "The king's trolls, and only they, never break, and they stay his");
        const auto free_for_all = staged(town, 18, 0xACD1);
        if (original)
        {
            check(!free_for_all.allies.empty() && free_for_all.allies.size() <= 21 &&
                      std::ranges::all_of(free_for_all.allies, never_breaks) &&
                      std::ranges::none_of(free_for_all.enemies, never_breaks) &&
                      free_for_all.allies.size() + free_for_all.enemies.size() == 50,
                  "Under the original rules the free-for-all's picks never break and fight on "
                  "the party's side");
        }
        else
        {
            check(free_for_all.allies.empty(),
                  "Under the SRD rules every monster of the free-for-all is the party's enemy");
        }
    };
    played(original_fighters(directory), true);
    played(create_party(directory).party, false);
}

// The original's hall under the original rules: a member is chosen, told what
// it will become, trained for 1000 gp, and turned away without the
// experience; a magic-user learns a spell.
void original_hall_tests()
{
    auto party =
        new_campaign_party({GameRules::Set::original, original::default_aging}, rules_files());
    std::uint64_t seed = 70;
    for (const auto *klass : {"fighter", "magic_user"})
    {
        CharacterCreator creator(party->character_rules(), seed++);
        creator.select(rules::CreationField::race, "human");
        creator.select(rules::CreationField::character_class, klass);
        creator.name(klass == std::string_view("fighter") ? "Arden" : "Mira");
        for (const bool roll : {false, false, false, true, false, false})
        {
            if (roll)
            {
                creator.roll();
            }
            creator.next();
        }
        (void)party->add_pc(creator.create_character());
    }
    party->set_wealth({0, 0, 0, 2500, 0, 0, 0});
    party->award_experience(2600, "test:original-hall");
    for (const auto *hall : {"FIGHTERS ", "MAGIC USERS "})
    {
        auto resources = std::make_shared<por::PhlanResources>();
        por::RolfTourSession town({}, program({0x38, 0, 0, 0}), {}, 0x9914, {}, resources);
        town.campaign_party(party);
        settle_synthetic(town);
        test::TourAccess::set_string(town, por::ecl_training_hall_name, hall);
        check(route_explore(town, por::ExplorationCommand::look), "The hall's event starts");
        for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
        {
            town.advance(.5);
        }
        const bool fighters = std::string_view(hall) == "FIGHTERS ";
        check(town.snapshot().choices ==
                  std::vector<std::string>{fighters ? "Arden" : "Mira", "Cancel"},
              "The original's hall lists the member it trains and Cancel");
        const std::size_t trainee = fighters ? 0 : 1;
        check(route_choose(town, town.snapshot().continue_ticket, 0) &&
                  town.snapshot().dialogue.find("will become:") != std::string::npos &&
                  town.snapshot().dialogue.find("a level 2") != std::string::npos,
              "The hall says what the member will become");
        check(route_choose(town, town.snapshot().continue_ticket, 0), "The member trains");
        if (!fighters)
        {
            check(town.snapshot().dialogue.find("Choose a spell") != std::string::npos,
                  "A magic-user chooses a spell to learn");
            check(route_choose(town, town.snapshot().continue_ticket, 0), "It learns a spell");
        }
        const auto &member = party->member(party->state().slots[trainee]);
        check(member.character.sheet().level == 2 &&
                  town.snapshot().dialogue.find("has trained") != std::string::npos,
              "The member is trained a level");
        check(
            route_choose(town, town.snapshot().continue_ticket, town.snapshot().choices.size() - 1),
            "The party leaves the hall");
    }
    check(gold_value(party->state().wealth) == 500, "Each training cost 1000 gp");
    check(party->member(party->state().slots[1]).character.sheet().original->known_spells.size() ==
              5,
          "The magic-user learned a fifth spell");
}

// Gives the party's members these amounts of experience, in order, and the
// party 20,000 gp.
void set_experience(CampaignParty &party, std::initializer_list<unsigned> experience)
{
    auto ready = party.checkpoint();
    std::size_t member = 0;

    for (const auto amount : experience)
    {
        ready.roster.at(member++).experience = amount;
    }

    ready.wealth = {0, 0, 0, 20'000, 0, 0, 0};
    party.restore(std::move(ready));
}

// An original-rules party of Pool of Radiance for its halls' lists (#1462),
// with 20,000 gp. In order: Mira, a magic-user, and Tanis, an elven
// fighter/magic-user, with the experience for their next levels (Tanis's
// 10,000 are 5,000 in each class); Novice, a magic-user without any; Arden, a
// fighter, Mara, a cleric, and Rowan, a Paladin, with theirs. Creation offers
// the Paladin while `paladins_enabled` says so, as the game's Enable Paladins
// option does.
std::shared_ptr<CampaignParty> hall_trainees(std::function<bool()> paladins_enabled)
{
    auto files = rules_files();
    files.allow_pool_paladins = std::move(paladins_enabled);
    auto party = new_campaign_party({GameRules::Set::original, original::default_aging}, files);
    std::uint64_t seed = 90;

    const auto join = [&](const char *race, const char *klass, const char *name)
    {
        CharacterCreator creator(party->character_rules(), seed++);
        creator.select(rules::CreationField::race, race);
        creator.select(rules::CreationField::character_class, klass);
        creator.name(name);

        for (const bool roll : {false, false, false, true, false, false})
        {
            if (roll)
            {
                creator.roll();
            }

            creator.next();
        }

        (void)party->add_pc(creator.create_character());
    };

    join("human", "magic_user", "Mira");
    join("elf", "fighter_magic_user", "Tanis");
    join("human", "magic_user", "Novice");
    join("human", "fighter", "Arden");
    join("human", "cleric", "Mara");
    join("human", "paladin", "Rowan");
    set_experience(*party, {2600, 10'000, 0, 2600, 2600, 2800});
    return party;
}

// The original's hall lists only the members its training accepts now
// (#1462): one with a class the hall teaches, the experience for that class's
// next level, a level below the game's limit, and a party that can pay. A
// multiclass member trains in the hall's class alone. Pool of Radiance's
// Clerics' hall also trains Paladins while the game's Enable Paladins option
// offers them, and says so in its greeting.
void original_hall_lists_who_it_trains()
{
    bool paladins_enabled = true;

    const auto party = hall_trainees(
        [&paladins_enabled]
        {
            return paladins_enabled;
        });

    const auto mage = party->state().slots[0];
    const auto fighter_mage = party->state().slots[1];
    const auto paladin = party->state().slots[5];

    const auto with_experience = [&](std::initializer_list<unsigned> experience)
    {
        set_experience(*party, experience);
    };

    using Names = std::vector<std::string>;

    const auto visit = [&](const char *hall)
    {
        auto resources = std::make_shared<por::PhlanResources>();
        por::RolfTourSession town({}, program({0x38, 0, 0, 0}), {}, 0x9914, {}, resources);
        town.campaign_party(party);
        settle_synthetic(town);
        test::TourAccess::set_string(town, por::ecl_training_hall_name, hall);
        check(route_explore(town, por::ExplorationCommand::look), "The hall's event starts");

        for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
        {
            town.advance(.5);
        }

        return town;
    };

    const auto pick = [](por::RolfTourSession &town, std::string_view label)
    {
        const auto &choices = town.snapshot().choices;
        const auto found = std::ranges::find(choices, label);
        return found != choices.end() &&
               route_choose(town, town.snapshot().continue_ticket,
                            static_cast<std::size_t>(found - choices.begin()));
    };

    const auto says = [](const por::RolfTourSession &town, std::string_view words)
    {
        return town.snapshot().dialogue.find(words) != std::string::npos;
    };

    const auto class_level = [&](MemberId id, std::size_t slot)
    {
        return party->member(id).character.sheet().original->class_levels.at(slot);
    };

    constexpr std::size_t fighter_slot = 2, paladin_slot = 3, magic_user_slot = 5;
    {
        auto town = visit("MAGIC USERS ");
        check(town.snapshot().choices == Names{"Mira", "Tanis", "Cancel"} &&
                  says(town, "Training costs 1000 gp. Who will train?"),
              "The Magic-Users' hall lists the magic-user and the fighter/magic-user with the "
              "experience, and neither the novice nor the fighter");
        check(pick(town, "Tanis") && says(town, "a level 2 Magic-User") && !says(town, "Fighter"),
              "The multiclass member will rise in the hall's class alone");
        check(pick(town, "Train") && says(town, "Choose a spell") &&
                  route_choose(town, town.snapshot().continue_ticket, 0) &&
                  says(town, "Tanis has trained") &&
                  class_level(fighter_mage, magic_user_slot) == 2 &&
                  class_level(fighter_mage, fighter_slot) == 1 &&
                  gold_value(party->state().wealth) == 19'000,
              "It trains as a magic-user, though its fighter class has the experience too");
        check(town.snapshot().choices == Names{"Mira", "Cancel"},
              "A trained member leaves the list until it has the experience again");
    }

    check(visit("FIGHTERS ").snapshot().choices == Names{"Tanis", "Arden", "Rowan", "Cancel"},
          "The Fighters' hall lists its fighters and the Paladin");
    check(por::HallService::greeting_classes(*party, "CLERICS ") == "CLERICS AND PALADINS " &&
              por::HallService::greeting_classes(*party, "FIGHTERS ") == "FIGHTERS AND PALADINS " &&
              por::HallService::greeting_classes(*party, "MAGIC USERS ") == "MAGIC USERS " &&
              por::HallService::greeting_classes(*party, "ACOLYTE") == "ACOLYTE",
          "A hall's greeting names the Paladins it trains beside its script's class");
    {
        auto town = visit("CLERICS ");
        check(town.snapshot().choices == Names{"Mara", "Rowan", "Cancel"},
              "With Paladins enabled the Clerics' hall lists the cleric and the Paladin");
        check(pick(town, "Rowan") && says(town, "a level 2 Paladin") && pick(town, "Train") &&
                  says(town, "Rowan has trained") && class_level(paladin, paladin_slot) == 2 &&
                  party->member(paladin).character.sheet().character_class == "Paladin",
              "The Paladin it trains rises as a Paladin");
    }

    with_experience({2600, 10'000, 0, 2600, 2600, 5600});
    paladins_enabled = false;
    check(por::HallService::greeting_classes(*party, "CLERICS ") == "CLERICS " &&
              visit("CLERICS ").snapshot().choices == Names{"Mara", "Cancel"},
          "With Paladins off the Clerics' hall greets and lists clerics alone");
    paladins_enabled = true;
    {
        auto town = visit("THIEVES ");
        check(town.snapshot().choices == Names{"Cancel"} &&
                  town.snapshot().dialogue == "No one in the party can train here now.",
              "A hall that can train no one says so and offers only to leave");
        check(pick(town, "Cancel") && town.snapshot().phase != por::TourPhase::awaiting_continue,
              "The party leaves the hall that trains no one");
    }

    // The level limit: Pool of Radiance's magic-users stop at the sixth.
    for (unsigned level = 2;
         party->hall_training(mage, TrainingHall::magic_users).denial == TrainingDenial::none;
         ++level)
    {
        const auto spells =
            party->advancement_options(mage, party->default_advancement(mage)).spells;
        party->train_at_hall_level(mage, TrainingHall::magic_users,
                                   spells.empty() ? std::vector<std::string>{}
                                                  : std::vector<std::string>{spells.front().id});
        check(class_level(mage, magic_user_slot) == static_cast<int>(level),
              "The magic-user trains a level");
        with_experience({1'000'000, 0, 0, 0, 0, 0});
    }

    check(class_level(mage, magic_user_slot) == 6 &&
              visit("MAGIC USERS ").snapshot().choices == Names{"Cancel"},
          "A magic-user at the game's level limit is not listed, whatever its experience");
    with_experience({0, 0, 0, 2600, 0, 0});
    party->set_wealth({0, 0, 0, 999, 0, 0, 0});
    {
        const auto town = visit("FIGHTERS ");
        check(town.snapshot().choices == Names{"Cancel"} &&
                  town.snapshot().dialogue ==
                      "Training costs 1000 gp.\nNo one in the party can train here now.",
              "A party that cannot pay is told the price and that no one can train");
    }
}

// The approach to each of New Phlan's four training halls (ECL3:11).
struct PhlanHall
{
    unsigned x{};
    unsigned y{};
    unsigned facing{};
    std::string_view save;
};

constexpr PhlanHall clerics_hall{6, 0, 3, "clerics.ogs"},
    magic_users_hall{6, 0, 1, "magic-users.ogs"}, fighters_hall{8, 1, 0, "fighters.ogs"},
    thieves_hall{9, 1, 0, "thieves.ogs"};

// A new game of `party` standing at the hall's door, facing it.
por::RolfTourSession at_hall_door(const std::filesystem::path &directory,
                                  const std::shared_ptr<CampaignParty> &party,
                                  const PhlanHall &hall)
{
    auto town = por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
    use_shop_data(town);
    town.companion_rules(party->character_rules(), repository_companions());
    town.campaign_party(party);
    settle(town, party);
    walk_to(town, party, hall.x, hall.y);
    face(town, party, hall.facing);
    return town;
}

// The same rule through New Phlan's own script (#1462): each hall's greeting
// names the classes it trains, and YES lists the members it trains now.
void new_phlan_halls_greet_and_list(const std::filesystem::path &directory)
{
    bool paladins_enabled = true;

    const auto party = hall_trainees(
        [&paladins_enabled]
        {
            return paladins_enabled;
        });

    using Names = std::vector<std::string>;

    struct Seen
    {
        std::string greeting, answer;
        Names listed;
    };

    const auto visit = [&](const PhlanHall &hall)
    {
        Seen seen;
        auto town = at_hall_door(directory, party, hall);
        check(route_explore(town, por::ExplorationCommand::forward), "The party enters the hall");

        settle(town, party,
               [&](const por::TourSnapshot &s) -> std::size_t
               {
                   if (s.dialogue.find("DO YOU WANT TO TRAIN?") != std::string::npos)
                   {
                       const auto answer = seen.listed.empty() ? "YES" : "NO";
                       seen.greeting = s.dialogue;
                       return static_cast<std::size_t>(std::ranges::find(s.choices, answer) -
                                                       s.choices.begin());
                   }

                   if (!s.choices.empty() && s.choices.back() == "Cancel")
                   {
                       seen.answer = s.dialogue;
                       seen.listed = s.choices;
                       return s.choices.size() - 1;
                   }

                   return peaceful(s);
               });

        return seen;
    };

    const auto greets = [](const Seen &seen, std::string_view classes)
    {
        return seen.greeting ==
               "'WE TRAIN ONLY " + std::string(classes) + " HERE. DO YOU WANT TO TRAIN?'";
    };

    const auto clerics = visit(clerics_hall);
    check(greets(clerics, "CLERICS AND PALADINS") &&
              clerics.listed == Names{"Mara", "Rowan", "Cancel"},
          "With Paladins enabled the Clerics' Hall greets and lists clerics and Paladins: " +
              clerics.greeting);
    const auto mages = visit(magic_users_hall);
    check(greets(mages, "MAGIC USERS") && mages.listed == Names{"Mira", "Tanis", "Cancel"} &&
              mages.answer == "Training costs 1000 gp. Who will train?",
          "The Magic-Users' Hall lists its two members with the experience: " + mages.greeting);
    const auto fighters = visit(fighters_hall);
    check(greets(fighters, "FIGHTERS AND PALADINS") &&
              fighters.listed == Names{"Tanis", "Arden", "Rowan", "Cancel"},
          "The Fighters' Hall greets and lists fighters and Paladins: " + fighters.greeting);
    const auto thieves = visit(thieves_hall);
    check(greets(thieves, "THIEVES") && thieves.listed == Names{"Cancel"} &&
              thieves.answer == "No one in the party can train here now.",
          "The Thieves' Hall says it can train no one of this party: " + thieves.greeting);
    paladins_enabled = false;
    const auto clerics_alone = visit(clerics_hall);
    check(greets(clerics_alone, "CLERICS") && clerics_alone.listed == Names{"Mara", "Cancel"},
          "With Paladins off the Clerics' Hall greets and lists clerics alone: " +
              clerics_alone.greeting);
}

// Cancel at a hall's list asks the hall's question again (#1463), with the
// party, its gold and its square as they were: YES lists the members again and
// NO lets the script go on. The list keeps its exit last, which the view shows
// below it, when it lists no one too.
void hall_cancel_returns_to_the_question(const std::filesystem::path &directory)
{
    const auto party = hall_trainees(
        []
        {
            return true;
        });

    for (const auto &hall : {magic_users_hall, clerics_hall, thieves_hall})
    {
        auto town = at_hall_door(directory, party, hall);

        const auto pick = [&town](std::string_view label)
        {
            const auto &choices = town.snapshot().choices;
            const auto found = std::ranges::find(choices, label);
            return found != choices.end() &&
                   route_choose(town, town.snapshot().continue_ticket,
                                static_cast<std::size_t>(found - choices.begin()));
        };

        const auto run = [&town]
        {
            for (unsigned n = 0; n < 400 && town.snapshot().phase == por::TourPhase::running; ++n)
            {
                town.advance(.5);
            }
        };

        const auto exit_row = [&town]
        {
            const auto exit = town.hall_exit_choice();
            return exit && *exit == town.snapshot().choices.size() - 1
                       ? town.snapshot().choices.back()
                       : std::string{};
        };

        check(route_explore(town, por::ExplorationCommand::forward), "The party enters the hall");
        run();
        const auto question = town.snapshot();
        check(question.choices == std::vector<std::string>{"YES", "NO"} && exit_row().empty(),
              "The hall asks whether to train: " + question.dialogue);

        const auto levels = [&party]
        {
            std::vector<std::array<int, 8>> held;

            for (const auto &member : party->state().roster)
            {
                held.push_back(member.character.sheet().original->class_levels);
            }

            return held;
        };

        const auto levels_before = levels();
        const auto wealth_before = party->state().wealth;

        const auto asked_again = [&]
        {
            const auto &now = town.snapshot();
            return now.phase == por::TourPhase::awaiting_continue &&
                   now.dialogue == question.dialogue &&
                   now.authored_dialogue == question.authored_dialogue &&
                   now.choices == question.choices && now.host_dialogue.empty() &&
                   now.host_choices.empty() && exit_row().empty() && now.pose == question.pose &&
                   levels() == levels_before && party->state().wealth == wealth_before;
        };

        check(pick("YES"), "The party asks to train");
        run();
        const auto listed = town.snapshot().choices;
        check(exit_row() == "Cancel", "The list ends with Cancel");
        check(pick("Cancel") && asked_again(),
              "Cancel asks the hall's question again and changes nothing");
        check(pick("YES") && town.snapshot().choices == listed, "YES lists the members again");

        if (listed.size() > 1)
        {
            check(pick(listed.front()) && exit_row() == "Back" && pick("Back") &&
                      town.snapshot().choices == listed,
                  "Back returns from a member's training to the list");
        }

        check(pick("Cancel") && asked_again() && pick("NO"), "The party declines the second time");
        settle(town, party);
        check(town.can_leave() && town.snapshot().pose == question.pose &&
                  levels() == levels_before && party->state().wealth == wealth_before,
              "The hall's script goes on, and the party stands in the hall");
    }
}

// Pool of Radiance's STING (chargen.pas, MainMenu and TrainingMenu): J at a
// hall's menu, which the game offers only when launched with --sting, trains
// for nothing, in any class and without the experience. The visit alone keeps
// it: the next visit, and a reloaded save, train as usual. The SRD rules'
// halls have no such training.
void original_hall_sting_tests()
{
    auto party =
        new_campaign_party({GameRules::Set::original, original::default_aging}, rules_files());
    std::uint64_t seed = 70;
    for (const auto *klass : {"fighter", "magic_user"})
    {
        CharacterCreator creator(party->character_rules(), seed++);
        creator.select(rules::CreationField::race, "human");
        creator.select(rules::CreationField::character_class, klass);
        creator.name(klass == std::string_view("fighter") ? "Arden" : "Mira");
        for (const bool roll : {false, false, false, true, false, false})
        {
            if (roll)
            {
                creator.roll();
            }
            creator.next();
        }
        (void)party->add_pc(creator.create_character());
    }
    party->set_wealth({0, 0, 0, 0, 0, 0, 0});
    const auto visit_fighters_hall = [](const std::shared_ptr<CampaignParty> &visitors)
    {
        auto resources = std::make_shared<por::PhlanResources>();
        por::RolfTourSession town({}, program({0x38, 0, 0, 0}), {}, 0x9914, {}, resources);
        town.campaign_party(visitors);
        settle_synthetic(town);
        test::TourAccess::set_string(town, por::ecl_training_hall_name, "FIGHTERS ");
        check(route_explore(town, por::ExplorationCommand::look), "The hall's event starts");
        for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
        {
            town.advance(.5);
        }
        return town;
    };

    // A party that cannot pay is told the price and offered no one to train.
    const auto refused_for_gold = [](const por::RolfTourSession &town)
    {
        return town.snapshot().choices == std::vector<std::string>{"Cancel"} &&
               town.snapshot().dialogue.find("Training costs 1000 gp.") != std::string::npos;
    };
    const auto fighter = party->state().slots[0];
    const auto mage = party->state().slots[1];
    {
        auto town = visit_fighters_hall(party);
        check(refused_for_gold(town), "Without J the hall asks its fee");
        check(town.use_sting(town.snapshot().continue_ticket) &&
                  town.snapshot().dialogue.find("I Understand, master...") != std::string::npos,
              "J answers as the original's STING does");
        check(route_choose(town, town.snapshot().continue_ticket, 1) &&
                  town.snapshot().dialogue.find("a level 2 Magic-User") != std::string::npos,
              "Under STING the fighters' hall trains a magic-user without experience");
        check(route_choose(town, town.snapshot().continue_ticket, 0) &&
                  town.snapshot().dialogue.find("Choose a spell") != std::string::npos &&
                  route_choose(town, town.snapshot().continue_ticket, 0),
              "The magic-user still learns a spell");
        check(route_choose(town, town.snapshot().continue_ticket, 0) &&
                  route_choose(town, town.snapshot().continue_ticket, 0) &&
                  town.snapshot().dialogue.find("has trained") != std::string::npos,
              "Under STING the fighter trains too");
        check(route_choose(town, town.snapshot().continue_ticket,
                           town.snapshot().choices.size() - 1),
              "The party leaves the hall");
        check(!town.use_sting(town.snapshot().continue_ticket),
              "Away from a hall J does nothing");
    }
    for (const auto id : {fighter, mage})
    {
        check(party->member(id).character.sheet().level == 2 && party->member(id).experience == 0,
              "Each member rose a level and kept its experience");
    }
    check(party->member(mage).character.sheet().original->known_spells.size() == 5,
          "The magic-user learned a fifth spell");
    check(gold_value(party->state().wealth) == 0, "STING's training is free");
    {
        auto town = visit_fighters_hall(party);
        check(refused_for_gold(town), "The next visit trains as usual");
    }
    const auto saved = encode_campaign(*party, nullptr, "sting-check");
    const auto loaded = decode_campaign(saved, *party->character_rules(), party->rule_module(),
                                        "sting-check", nullptr);
    auto reloaded =
        new_campaign_party({GameRules::Set::original, original::default_aging}, rules_files());
    reloaded->restore(loaded.party);
    check(reloaded->member(fighter).character.sheet().level == 2 &&
              reloaded->member(mage).character.sheet().level == 2,
          "A save keeps the levels STING trained");
    {
        auto town = visit_fighters_hall(reloaded);
        check(refused_for_gold(town), "A reloaded save trains as usual");
    }

    auto srd = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)srd->add_pc(character("Arden"));
    auto town = visit_fighters_hall(srd);
    check(!town.use_sting(town.snapshot().continue_ticket),
          "The SRD rules' halls have no STING training");
}

// Valjevo Castle's trap door (ECL5:7): the member who looks down turns to
// stone on a failed petrification save, the d20 below it (DEVIATIONS.md). The
// original stones on a d20 at or above the save; the loaded script reads its
// roll one higher (0x9C54) and compares the save with it (0x9C5D), so "save
// at or above the roll" is "d20 below the save".
void trap_door_glance_stones_on_a_failed_save(const std::filesystem::path &directory)
{
    const auto loaded =
        por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
    const auto &castle = *loaded.resources()->programs.at(7);
    const auto raise = castle.instruction(0x9C54);
    const auto compare = castle.instruction(0x9C5D);
    check(raise.operands.at(0).value == 2 && raise.operands.at(1).value == 0x6E82,
          "The trap door's roll is read one higher");
    check(compare.operands.at(0).value == 0x6B9B && compare.operands.at(1).value == 0x6E82,
          "The trap door compares the petrification save with the roll");
    const auto next = castle.instruction(compare.next);
    check(por::ecl_opcode(next.opcode, GoldBoxGame::pool_of_radiance).name == "IF >=",
          "A save at or above the roll leads to the stoning");
}

// A script's TREASURE is followed by COMBAT even with no monsters. The
// original still awards its treasure experience there (EclCombat/PostCombat).
void original_script_treasure_experience()
{
    auto party =
        new_campaign_party({GameRules::Set::original, original::default_aging}, rules_files());
    for (unsigned n = 0; n < 2; ++n)
    {
        CharacterCreator creator(party->character_rules(), 70 + n);
        creator.select(rules::CreationField::race, "human");
        creator.select(rules::CreationField::character_class, "fighter");
        creator.name(n ? "Bryn" : "Arden");
        for (int page = 0; page < 3; ++page)
        {
            creator.next();
        }
        creator.roll();
        for (int page = 0; page < 3; ++page)
        {
            creator.next();
        }
        (void)party->add_pc(creator.create_character());
    }
    auto resources = treasure_test_resources();
    por::RolfTourSession town({}, treasure_program(true, true, 255), {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);
    party->select(PartySlot{1});
    check(!look(town), "A later failure rolls the original treasure event back");
    check(party->state().claimed_rewards.empty() && party->purse_gold() == 0 &&
              std::ranges::all_of(party->state().roster,
                                  [](const PartyMember &member)
                                  {
                                      return member.experience == 0;
                                  }),
          "Treasure experience, money and claims roll back together");
    party->select(PartySlot{0});
    check(look(town), "The original treasure event succeeds on retry");
    for (const auto &member : party->state().roster)
    {
        constexpr unsigned share = (150 * 5 + 2200) / 2;
        const auto expected =
            share +
            (member.character.sheet().scores[rules::Ability::strength] > 15 ? share / 10 : 0);
        check(member.experience == expected,
              "Scripted treasure earns its divided experience and original prime-score bonus");
    }
    const auto once = party->checkpoint();
    check(look(town) && party->state().claimed_rewards == once.claimed_rewards &&
              party->state().roster[0].experience == once.roster[0].experience,
          "A completed treasure event awards no repeated experience");

    por::RolfTourSession repeat({}, treasure_program(false, false, 255), {}, 0x9914, {}, resources);
    repeat.campaign_party(party);
    settle_synthetic(repeat);
    check(look(repeat),
          "A script can legitimately pay through the same treasure instruction again");
    for (std::size_t n = 0; n < once.roster.size(); ++n)
    {
        check(party->state().roster[n].experience == 2 * once.roster[n].experience,
              "A new script-authorized award earns experience exactly once");
    }
}

// Only the stay confirmation asks for an answer. The driver's other prompts
// may still acknowledge the clerk's refusal or the end of a rest.
Answer inn_answer(bool stay, unsigned fee, int &confirmations)
{
    return [stay, fee, &confirmations](const por::TourSnapshot &s)
    {
        check(!s.choosing_member && s.dialogue.find("WHO WILL PAY") == std::string::npos,
              "The inn charges the party without asking for a payer");
        for (std::size_t n = 0; n < s.choices.size(); ++n)
        {
            if (s.choices[n] == (stay ? "YES" : "NO"))
            {
                check(s.dialogue.find(std::to_string(fee) + " gp") != std::string::npos &&
                          s.dialogue.find("PLATINUM") == std::string::npos,
                      "The inn quotes the correct whole-gold charge");
                ++confirmations;
                return n;
            }
        }
        return peaceful(s);
    };
}

Purse party_purse(const CampaignParty &party)
{
    return party.state().wealth;
}

// Under the original rules the inn's platinum opens the camp (eclvm.pas
// PROGRAM 9, EnterCamp): the party rests as long as it likes, and the paid
// room's chance of zero lets nothing interrupt it, rest after rest.
void original_inn(const std::filesystem::path &directory)
{
    auto party = original_fighters(directory);
    party->set_wealth({0, 0, 0, 6, 0, 0, 0});
    auto town = por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
    town.campaign_party(party);
    settle(town, party);
    auto state = party->checkpoint();
    state.roster.front().vitals.hit_points = 1;
    party->restore(std::move(state));
    walk_to(town, party, 4, 11);
    int confirmations = 0;
    const auto before = party->checkpoint();
    const auto doorstep = town.snapshot().pose;
    step(town, party, 2, inn_answer(false, 5, confirmations));
    check(confirmations == 1 && party->state().wealth == before.wealth &&
              !town.snapshot().camp_offered,
          "Declining the Original Rules inn leaves the purse and rest status alone");
    check(town.snapshot().pose == por::PartyPose{doorstep.x, doorstep.y, por::MapDirection::north},
          "Declining a south-facing inn entrance turns the party north on the doorstep");
    party->set_wealth({0, 0, 0, 4, 0, 0, 0});
    step(town, party, 2, inn_answer(true, 5, confirmations));
    check(confirmations == 2 && party->purse_gold() == 4 && !town.snapshot().camp_offered &&
              town.snapshot().dialogue == "The party needs 5 gp to stay here.",
          "Original Rules inns refuse an unaffordable stay in gold terms");
    step(town, party, 0);
    party->set_wealth(before.wealth);
    const PartySlot selected{1};
    party->select(selected);
    party->turn_to_stone(party->selected());
    step(town, party, 2, inn_answer(true, 5, confirmations));
    auto paid = before.wealth;
    coins(paid, Coin::gold) -= 5;
    check(confirmations == 3 && town.snapshot().inn_rest_offered && party->state().wealth == paid &&
              party->state().selected_slot == selected &&
              party->state().time_minutes - before.time_minutes < 60,
          "Under the original rules the 5 gp inn stay opens the camp");
    const auto rested = party->checkpoint();
    const auto footsteps = town.snapshot().footsteps;
    {
        auto camp = town.detached_copy();
        auto camping_party = original_fighters(directory);
        camping_party->restore(rested);
        camp.attach_restored_party(camping_party);
        check(camp.camp(std::chrono::minutes{5}, false),
              "Ordinary camp actions can still be used in the paid room");
        settle(camp, camping_party);
        check(camp.snapshot().pose == town.snapshot().pose &&
                  camp.snapshot().footsteps == footsteps,
              "Ordinary camping in an inn does not trigger a paid checkout");
    }
    check(town.start_inn_rest({.duration = std::chrono::hours{72}}),
          "The paid room offers a time selected by the player");
    settle(town, party);
    check(party->state().time_minutes == rested.time_minutes + 72 * 60 + 1 &&
              town.snapshot().footsteps == footsteps + 1 && !town.snapshot().inn_rest_offered &&
              party->state().roster.front().vitals.hit_points ==
                  rested.roster.front().vitals.hit_points + 3,
          "The inn completes a timed stay, heals naturally and walks the party out");
    check(party->state().wealth == paid, "The inn's long stay costs 5 gp");
    check(town.snapshot().pose ==
                  por::PartyPose{doorstep.x, doorstep.y, por::MapDirection::north} &&
              town.can_save(),
          "The saved party pose after an inn rest is outside its door, facing away");
    step(town, party, 2, inn_answer(false, 5, confirmations));
    check(confirmations == 4 && town.snapshot().pose.x == doorstep.x &&
              town.snapshot().pose.y == doorstep.y && party->state().wealth == paid,
          "The same inn offers a room again after the party finishes a stay");
}

void original_inn_memorization()
{
    using namespace std::chrono_literals;
    auto party =
        new_campaign_party({GameRules::Set::original, original::default_aging}, rules_files());
    const auto roster = load_default_party(std::filesystem::path(OPENGOLD_SOURCE_DIR) /
                                           "data/default_parties/POOLRAD.json");
    add_default_party(*party, roster);
    const auto healer = std::ranges::find_if(
        party->state().slots,
        [&](MemberId id)
        {
            return id &&
                   std::ranges::any_of(party->camp_actions(id), &rules::CampAction::healing_spell);
        });
    check(healer != party->state().slots.end(),
          "The default party has a cleric with healing spells");
    const auto caster = *healer;
    const auto patient = party->state().slots.front();
    const auto prepared = party->memorized_spells(caster);
    auto state = party->checkpoint();
    state.roster.front().vitals.hit_points = 1;
    party->restore(std::move(state));
    party->use_camp_action(caster, patient, "cast:cleric:cure_light_wounds");
    auto injured = party->checkpoint();
    injured.roster.front().vitals.hit_points = 1;
    party->restore(injured);
    check(party->memorized_spells(caster).size() + 1 == prepared.size(),
          "The cleric begins the inn visit with one spent spell");
    const InnRestRequest request{.until_healed = true, .use_healing_spells = true};
    const auto preview = party->preview_inn_rest(request, 8 * 60);
    check(preview.healing_spells == 1 && party->state().time_minutes == injured.time_minutes &&
              party->member(patient).vitals.hit_points == 1,
          "Preview predicts using the remaining Cure Light Wounds without changing the party");
    const auto result = party->rest_at_inn(request, 8 * 60);
    check(result.duration == preview.duration && result.recovered && !result.injured &&
              party->memorized_spells(caster) == prepared && !party->state().spell_rest,
          "The original rules restore used copies and keep the same memorized selection");
}

void wait_for_time_gated_shop()
{
    const auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
    (void)party->add_pc(character("Arden"));
    const auto resources = std::make_shared<por::PhlanResources>();
    // A native ECL shop that closes at 14:00. Its gate reads the same clock
    // cell as New Phlan's services, and a successful visit enters the shop host.
    const auto service = program({3, 1, 0xC9, 0x49, 0, 14, 27, 0, 9, 0, 1, 1, 0x6C, 0x6E, 36, 0});
    por::RolfTourSession town({}, service, {}, 0x9914, {}, resources);
    town.campaign_party(party);
    settle_synthetic(town);
    check(town.game_clock().hour == 12 && town.wait_for(std::chrono::hours{9}),
          "Wait advances a new party's clock from noon to evening");
    check(town.explore(por::ExplorationCommand::look), "Visit the shop in the evening");
    settle_synthetic(town);
    const auto outside = town.snapshot().pose;
    auto wounded = party->checkpoint();
    wounded.roster.front().vitals.hit_points = 1;
    party->restore(wounded);
    check(!town.wait_for(std::chrono::hours{0}) &&
              !town.wait_for(std::chrono::hours{por::max_exploration_wait_hours + 1}) &&
              party->state().time_minutes == wounded.time_minutes,
          "An out of range wait does not pass time");
    check(town.wait_for(std::chrono::hours{9}) && town.snapshot().pose == outside &&
              party->state().time_minutes == wounded.time_minutes + 9 * 60 &&
              town.script_variable(por::ecl_clock_hour) == 6 &&
              party->state().roster.front().vitals.hit_points == 1,
          "Waiting crosses midnight without moving or healing and updates the script clock");
    check(town.explore(por::ExplorationCommand::look), "Visit the same shop in the morning");
    for (unsigned n = 0; n < 100 && town.snapshot().phase == por::TourPhase::running; ++n)
    {
        town.advance(.5);
    }
    check(town.snapshot().phase == por::TourPhase::shopping,
          "The morning visit opens the shop: " + town.snapshot().diagnostic + " / " +
              town.snapshot().dialogue);
    const auto shopping_time = party->state().time_minutes;
    check(!town.wait_for(std::chrono::hours{1}) && party->state().time_minutes == shopping_time,
          "A wait cannot run while shopping");
}

// A party that flees earns nothing under the original rules, though it
// killed a monster on the way out (postcbt.pas, DetermineCombatResults pays
// only a fight won); the SRD's flight pays for the monsters killed (FLEE-1).
// One Slums orc is met; the fight's result is made a flight with the orc
// dead and every member away.
void flight_experience(const std::filesystem::path &directory)
{
    for (const bool original_rules : {true, false})
    {
        auto party = original_rules ? original_fighters(directory) : create_party(directory).party;
        const auto town =
            por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
        auto resources = std::make_shared<por::PhlanResources>(*town.resources()->districts.at(20));
        por::RolfTourSession site({}, program({11, 0, 4, 0, 1, 0, 4, 36, 0}), {}, 0x9914, {},
                                  resources);
        site.campaign_party(party);
        settle_synthetic(site);
        check(route_explore(site, por::ExplorationCommand::look), "The orc's fight starts");
        for (unsigned n = 0; n < 100 && site.snapshot().phase == por::TourPhase::running; ++n)
        {
            site.advance(.5);
        }
        if (site.monster_picture())
        {
            check(site.start_encounter(), "The monster close-up is dismissed");
        }
        check(site.snapshot().phase == por::TourPhase::combat && site.pending_encounter(),
              "The party fights the orc");
        CombatDemo combat(fight_module(*party));
        combat.campaign_party(party);
        combat.encounter(*site.pending_encounter(), 1);
        auto result = combat.combat().snapshot();
        result.outcome = rules::Outcome::fled;
        for (auto &unit : result.combatants)
        {
            if (unit.side == rules::Side::party)
            {
                unit.fled = true;
            }
            else
            {
                unit.hit_points = 0;
            }
        }
        party->apply_combat(result);
        party->end_combat();
        const auto before = party->member(party->state().slots[0]).experience;
        check(site.resolve_combat(result), "Exploration accepts the flight");
        const auto after = party->member(party->state().slots[0]).experience;
        check(original_rules ? after == before : after > before,
              original_rules ? "A flight earns no experience under the original rules"
                             : "A flight earns the experience of the monsters killed (FLEE-1)");
    }
}

// The obvious slips in Pool of Radiance's scripts that the game mends by
// reading an operand anew (ORIGINAL-RULES.md, Bugs): the western
// wilderness's roaming roll 15 meets the buccaneers (ECL6:25 0xAB70), whose
// group entry names them, and the lizard men's keep counts the giant lizards
// left from those killed (ECL8:16 0x99AD).
void pool_script_fixes(const std::filesystem::path &directory)
{
    const auto town =
        por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
    const auto &programs = town.resources()->programs;
    const auto &western = *programs.at(25);
    const auto roll = western.instruction(0xAB70);
    const auto buccaneers = western.instruction(0xAD76);
    check(roll.operands.at(17).value == 0xAD76 &&
              buccaneers.operands.at(0).text.find("BUCCANEER") != std::string::npos,
          "The western wilderness's roaming roll 15 meets the buccaneers");
    check(programs.at(16)->instruction(0x99AD).operands.at(0).value == 0x4A5F,
          "The lizard men's keep counts the giant lizards left from those killed");
}

// After a won fight a hired NPC who is up takes its share of every kind of
// coin first (postcbt.pas, NpcTreasureShare): its record's share count, of
// shares that count one for each other member, scaled by the leader's
// Charisma (npc_share_percent; the owner, 2026-12-20), and the game says what
// it took. A hireling of New Phlan's hall (MON3CHA) with a share joins six
// fighters, who beat one Slums orc guarding 140 gp and 13 pp.
void npc_treasure_share(const std::filesystem::path &directory)
{
    for (const bool original_rules : {true, false})
    {
        auto party = original_rules ? original_fighters(directory) : create_party(directory).party;
        const auto town =
            por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
        const auto &creatures = *town.resources()->creatures;
        unsigned hireling = 0, weight = 0;
        for (const unsigned record : {108U, 103U, 122U, 36U, 111U, 112U, 109U, 110U})
        {
            const auto found = creatures.find({3, static_cast<std::uint8_t>(record)});
            if (found && (found->get().stored.npc_treasure_share & 7) != 0)
            {
                hireling = record;
                weight = found->get().stored.npc_treasure_share & 7;
                break;
            }
        }
        check(weight > 0, "A hireling's record holds a treasure share");
        auto companion = party->member(party->state().slots[0]).character;
        companion.rename("Hireling");
        (void)party->recruit("por:MON3CHA:" + std::to_string(hireling), std::move(companion), 70);

        auto resources = std::make_shared<por::PhlanResources>(*town.resources()->districts.at(20));
        resources->creatures = town.resources()->creatures;
        auto &orc = resources->encounter_creatures.at(4);
        orc.stored.wealth.fill(0);
        orc.equipment.clear();
        por::RolfTourSession site({}, program({11, 0, 4,   0, 1,  0, 4, 39, 0, 0, 0,   0,  0,
                                               0,  0, 140, 0, 13, 0, 0, 0,  0, 0, 255, 36, 0}),
                                  {}, 0x9914, {}, resources);
        site.campaign_party(party);
        settle_synthetic(site);
        const auto before = party->state().wealth;
        check(route_explore(site, por::ExplorationCommand::look),
              "The guarded treasure's fight starts");
        settle(site, party);
        const unsigned shares = 6 + weight;
        const auto percent = static_cast<unsigned>(original::npc_share_percent(
            party->member(party->leader()).character.sheet().scores[rules::Ability::charisma]));
        const unsigned gold = 140 / shares * weight * percent / 100,
                       platinum = 13 / shares * weight * percent / 100;
        auto paid = before;
        const auto platinum_worth =
            static_cast<unsigned>(party->coin_rates().worth[4] / party->coin_rates().worth[3]);
        coins(paid, Coin::gold) += 140 - gold + (13 - platinum) * platinum_worth;
        const auto said =
            "Hireling takes " + std::to_string(gold + platinum * platinum_worth) + " gp.";
        check(party->state().wealth == paid &&
                  site.snapshot().dialogue.find(said) != std::string::npos,
              "A hired NPC takes its share of a won fight's coins, and says how much");
    }
}

// The original inn (ECL3:0, south of (4,11)) asks the chosen character for one platinum.
void rest_at_inn(Expedition &trip)
{
    auto &[party, town] = trip;
    // The orcs start their fight in contact (PLACE-1) and may drop a fighter.
    // Stable, it comes round within four hours (1d4 hours), so the whole party
    // can take the inn's Long Rest.
    party->advance_time(std::chrono::hours{4});
    walk_to(town, party, 4, 11);
    const auto leave_inn = [&]
    {
        if (town.snapshot().pose.y == 12)
        {
            step(town, party, 0);
        }
    };

    int confirmations = 0;
    auto before = party->checkpoint();
    const auto start = party_purse(*party);
    step(town, party, 2, inn_answer(false, 10, confirmations));
    check(confirmations == 1 && town.snapshot().dialogue == "THEN YOU MUST LEAVE." &&
              party_purse(*party) == start &&
              party->state().roster[0].vitals == before.roster[0].vitals &&
              party->state().time_minutes - before.time_minutes == 1,
          "Declining the quote costs nothing and grants no rest, only the step's minute");
    leave_inn();

    // A party worth less than one platinum (9 gp 9 sp) is refused by the script.
    const auto savings = party_purse(*party);
    party->set_wealth({0, 9, 0, 9, 0, 0, 0});
    before = party->checkpoint();
    const auto unpaid = party_purse(*party);
    step(town, party, 2, inn_answer(true, 10, confirmations));
    check(confirmations == 2 && town.snapshot().dialogue == "The party needs 10 gp to stay here." &&
              party_purse(*party) == unpaid && town.snapshot().payments.empty() &&
              party->state().time_minutes - before.time_minutes == 1,
          "An unaffordable stay is refused with the purse unchanged, only the step's minute "
          "passing");
    leave_inn();

    party->set_wealth(savings);
    before = party->checkpoint();
    step(town, party, 2, inn_answer(true, 10, confirmations));
    auto expected = savings;
    expected[3] -= 10;
    check(confirmations == 3 && party_purse(*party) == expected,
          "The party pays the quoted 10 gp once");
    const auto &payments = town.snapshot().payments;
    check(payments.size() == 1 && payments[0].coins.owed == Coins{0, 0, 0, 10, 0} &&
              payments[0].coins.paid == Coins{0, 0, 0, 10, 0} &&
              payments[0].coins.change == Coins{},
          "The exchange is reported to the player");
    check(town.snapshot().inn_rest_offered && town.start_inn_rest({}),
          "SRD lodging offers the same rest controls after payment");
    settle(town, party);
    check(party->state().time_minutes >= before.time_minutes + 480,
          "The long rest advances the clock eight hours");
    check(town.snapshot().inn_rest_notice &&
              rules::english(*town.snapshot().inn_rest_notice).find("The party is fully healed.") !=
                  std::string::npos,
          "The inn reports full healing after the party steps outside");
    for (const auto &member : party->state().roster)
    {
        check(member.vitals.hit_points == member.character.sheet().hit_points &&
                  member.last_rest_minutes,
              "The long rest restores every fighter");
    }
    leave_inn();
    // A second night within a day passes with no Long Rest's benefits (SRD 5.2.1).
    const auto rested = party->checkpoint();
    step(town, party, 2, inn_answer(true, 10, confirmations));
    check(town.start_inn_rest({}), "The inn accepts a second stay");
    settle(town, party);
    check(party->state().time_minutes >= rested.time_minutes + 480,
          "A second night at the inn advances the clock eight hours");
    check(party->state().roster[0].last_rest_minutes == rested.roster[0].last_rest_minutes,
          "A second night at the inn within a day does not grant another Long Rest");
    check(town.snapshot().inn_rest_notice &&
              rules::english(*town.snapshot().inn_rest_notice)
                      .find("no one can benefit from another Long Rest") != std::string::npos,
          "The inn explains why a second Long Rest was denied after the party steps outside");
    leave_inn();
}

// Walks back to the completed four-orc event and looks: nothing may repeat.
void revisit_orcs(Expedition &trip)
{
    auto &[party, town] = trip;
    walk_to(town, party, 0, 4);
    step(town, party, 3);
    walk_to(town, party, 12, 1);
    // Roaming groups met on the way may be fought; the revisit itself pays nothing.
    const auto before = party->checkpoint();
    route_explore(town, por::ExplorationCommand::look);
    settle(town, party);
    check(town.script_variable(por::ecl_slums_orc_victory) == 255 && orc_rewards(*party) == 2 &&
              party->state().claimed_rewards == before.claimed_rewards,
          "The completed event does not fight or reward again");
    check(party->state().wealth == before.wealth, "Revisiting pays nothing");
    for (std::size_t n = 0; n < before.roster.size(); ++n)
    {
        check(party->state().roster[n].experience == before.roster[n].experience,
              "Revisiting keeps XP");
    }
}

constexpr std::string_view ohlo_reward = "por:ECL2:20:treasure:a390:v1";

// Ohlo's commission: bash locked doors, TALK and parley NICE, accept, SPEAK at
// the booth, GIVE the potion. Roaming groups are still fled from.
std::size_t quest_answer(const por::TourSnapshot &s)
{
    for (const auto *wanted : {"Bash", "TALK", "NICE", "ACCEPT THE COMMISSION", "SPEAK", "GIVE"})
    {
        for (std::size_t n = 0; n < s.choices.size(); ++n)
        {
            if (s.choices[n] == wanted)
            {
                return n;
            }
        }
    }
    return peaceful(s);
}

// Steps west from (14,10) into Ohlo's room until the forced door lets the party
// in. Returns the party as it was just before the step that reached Ohlo.
PartyState enter_ohlo_room(Expedition &trip, std::uint16_t until_commission)
{
    auto &[party, town] = trip;
    walk_to(town, party, 14, 10, quest_answer, true);
    auto before = party->checkpoint();
    for (unsigned tries = 0; town.script_variable(por::EclAddress{0x4A04}) != until_commission;
         ++tries)
    {
        check(tries < 40, "The party forces Ohlo's door");
        before = party->checkpoint();
        step(town, party, 3, quest_answer);
    }
    const auto pose = town.snapshot().pose;
    check(earned_campaign ||
              (pose.x == 14 && pose.y == 10 && pose.facing == por::MapDirection::east),
          "Ohlo's script returns the party outside his door");
    return before;
}

unsigned ohlo_rewards(const CampaignParty &party)
{
    const auto &claimed = party.state().claimed_rewards;
    return unsigned(std::count(claimed.begin(), claimed.end(), ohlo_reward));
}

// From New Phlan: spend the four orcs' XP on level two, as in the audit, enter
// the Slums and accept Ohlo's commission. The party waits outside his door.
void accept_commission(Expedition &trip)
{
    auto &[party, town] = trip;
    for (const auto id : party->state().slots)
    {
        if (id)
        {
            check(party->can_advance(id), "The orcs' experience earns level two");
            party->advance(id, party->default_advancement(id));
        }
    }
    walk_to(town, party, 0, 4);
    step(town, party, 3);
    check(town.snapshot().area_id == 20, "The west gate leads into the Slums");

    const auto accepting = enter_ohlo_room(trip, 250);
    check(town.script_variable(por::EclAddress{0x4A81}) == 0 &&
              party_purse(*party) == party_purse(accepting) &&
              party->state().claimed_rewards == accepting.claimed_rewards,
          "Accepting the commission sets its flag and pays nothing");
}

// Fetches the potion from the Old Rope Guild booth. Saving is refused while
// the booth's dialogue waits for an answer.
void fetch_potion(Expedition &trip, const std::string &assets)
{
    auto &[party, town] = trip;
    // The fights on the way to the booth wear down a party that never rests.
    walk_to(town, party, 14, 12, quest_answer, true, true);
    face(town, party, 1);
    route_explore(town, por::ExplorationCommand::forward);
    while (town.snapshot().phase == por::TourPhase::running)
    {
        town.advance(.5);
    }
    check(town.snapshot().phase == por::TourPhase::awaiting_continue,
          "The booth's dialogue waits for an answer");
    check(throws(
              [&]
              {
                  (void)encode_campaign(*party, &town, assets);
              }),
          "A save during the booth's dialogue is refused");
    settle(town, party, quest_answer, "ohlo");
    check(town.script_variable(por::EclAddress{0x4A81}) == 250 &&
              town.snapshot().dialogue.find("RETURNS WITH A PACKAGE") != std::string::npos,
          "Speaking Ohlo's name at the booth obtains the potion");
    check(speaking_npc_portrait(town.snapshot()) == "NPCs/ohlos-potion-keeper.png",
          "The real rope-guild booth shows its own portrait");
}

// Walks from the booth back to Ohlo's door.
void return_to_ohlo(Expedition &trip)
{
    walk_to(trip.town, trip.party, 14, 10, quest_answer, true);
}

// Ohlo's reward, from just before the hand-in to just after it.
void check_ohlo_reward(const PartyState &before, const PartyState &after)
{
    auto claims = before.claimed_rewards;
    claims.emplace_back(ohlo_reward);
    check(after.claimed_rewards == claims, "The hand-in claims only Ohlo's reward");
    check(after.wealth[3] == before.wealth[3] + 1500 && after.wealth[4] == before.wealth[4] &&
              after.wealth[6] == before.wealth[6],
          "The party receives Ohlo's coins in its shared purse");
    const auto original_items = [](const PartyState &state)
    {
        std::size_t count = 0;
        for (const auto &member : state.roster)
        {
            count += member.item_sources.size();
        }
        return count;
    };
    check(original_items(after) == original_items(before) + 2,
          "Ohlo's jewelry and random item go into the characters' packs");
    for (std::size_t n = 0; n < after.roster.size(); ++n)
    {
        check(after.roster[n].experience == before.roster[n].experience,
              "The original hand-in grants no experience");
    }
}

// Hands the potion to Ohlo for his reward, then returns to New Phlan.
void hand_in_potion(Expedition &trip)
{
    auto &[party, town] = trip;
    const auto before = enter_ohlo_room(trip, 255);
    check(town.script_variable(por::EclAddress{0x4A81}) == 255 && ohlo_rewards(*party) == 1,
          "Handing in the potion completes the quest and claims the reward once");
    check_ohlo_reward(before, party->checkpoint());
    walk_to(town, party, 15, 4);
    step(town, party, 1);
    check(town.snapshot().area_id == 0, "The party returns to New Phlan");
}

// After completion, Ohlo's room and the booth are quiet and pay nothing again.
void revisit_ohlo(Expedition &trip)
{
    auto &[party, town] = trip;
    if (town.snapshot().area_id == 0)
    {
        walk_to(town, party, 0, 4);
        step(town, party, 3);
    }
    // Each quiet visit is checked on its own, apart from roaming fights on the way.
    const auto visit = [&](unsigned x, unsigned y, unsigned facing)
    {
        walk_to(town, party, x, y, quest_answer, true);
        const auto before = party->checkpoint();
        step(town, party, facing, quest_answer, "OHLO");
        const bool arrived = town.snapshot().pose.x == x + (facing == 1 ? 1 : -1);
        check(!arrived || (party_purse(*party) == party_purse(before) &&
                           party->state().claimed_rewards == before.claimed_rewards),
              "A completed quest location pays nothing again");
    };
    for (unsigned tries = 0; town.snapshot().pose.x != 13; ++tries)
    {
        check(tries < 40, "The party forces Ohlo's door again");
        visit(14, 10, 3);
    }
    step(town, party, 1);
    visit(14, 12, 1);
    // 0x4A04 is area-local (cleared on entering the Slums); 0x4A81 records completion.
    check(town.snapshot().pose.x == 15 && town.script_variable(por::EclAddress{0x4A81}) == 255 &&
              ohlo_rewards(*party) == 1,
          "Revisiting Ohlo and the booth keeps the quest complete without a second reward");
}

// Fights the monsters that interrupt a camp instead of fleeing them.
std::size_t stand_and_fight(const por::TourSnapshot &s)
{
    return s.choices.size() == 4 && s.choices[0] == "Fight" ? 0 : peaceful(s);
}

// Camps on a Slums street, where the original script rolls for interruptions,
// until monsters attack. The party fights, wakes Prone, wins and rests again.
void slums_camp_ambush(Expedition &trip)
{
    auto &[party, town] = trip;
    if (town.snapshot().area_id == 0)
    {
        walk_to(town, party, 0, 4);
        step(town, party, 3);
    }
    walk_to(town, party, 14, 4);
    check(town.script_variable(por::EclAddress{0x6E82}) == 0 &&
              town.script_variable(por::EclAddress{0x4ABB}) < 254,
          "The party stands on an uncleared Slums street without a special event");
    bool attacked = false;
    for (unsigned tries = 0; tries < 60; ++tries)
    {
        const auto before = party->state().time_minutes;
        check(route_camp(town, RestKind::short_rest), "Camp starts");
        while (town.snapshot().phase == por::TourPhase::running ||
               town.snapshot().phase == por::TourPhase::awaiting_continue)
        {
            const auto &s = town.snapshot();
            if (s.phase == por::TourPhase::running)
            {
                town.advance(.5);
            }
            else
            {
                check(route_choose(town, s.continue_ticket, stand_and_fight(s)), "Answer accepted");
            }
        }
        check(town.script_variable(por::ecl_rest_check_interval) == 24 &&
                  town.script_variable(por::ecl_rest_interruption_chance) == 24,
              "The original pre-camp script sets the street's 24/24 profile");
        if (town.snapshot().phase == por::TourPhase::combat)
        {
            check(town.snapshot().dialogue.starts_with("Your camp is attacked!"),
                  "The interruption is announced");
            if (town.monster_picture())
            {
                check(town.start_encounter(), "The monster close-up is dismissed");
            }
            check(town.pending_encounter()->party_resting,
                  "The camp's monsters find the party resting");
            check(party->state().time_minutes == before + 60,
                  "A Short Rest's check falls at its last five-minute step");
            settle(town, party, stand_and_fight);
            const auto &text = town.snapshot().dialogue;
            check(text.ends_with("The rest was interrupted. Rest again to recover.") &&
                      !party->state().short_rest,
                  "Victory returns to exploration with no rest benefits");
            attacked = true;
            continue;
        }
        check(town.snapshot().phase == por::TourPhase::completed, "The camp finishes");
        if (const auto &spending = party->state().short_rest)
        {
            party->finish_short_rest(spending->ticket);
            if (attacked)
            {
                break;
            }
        }
    }
    check(attacked, "Camping on a Slums street is eventually interrupted");
    const auto &text = town.snapshot().dialogue;
    check(text.ends_with(
              "Short rest complete: one hour passed; eligible members can spend Hit Dice."),
          "After the fight the party rests again");
}

std::filesystem::path revisit_result(const std::filesystem::path &save)
{
    return std::filesystem::path(save).concat(".revisit");
}

// Loads a saved campaign as the game does, which must re-encode to the same bytes.
Expedition load_expedition(const std::filesystem::path &save,
                           const std::filesystem::path &directory,
                           std::optional<std::uint64_t> fresh = {})
{
    const auto assets = campaign_asset_identity(directory);
    const auto bytes = read_campaign_file(save);
    const auto selected_rules = game_rules_of(saved_campaign_rules(bytes));
    auto party = new_campaign_party(selected_rules, rules_files());
    const auto creation = party->character_rules();
    const auto base =
        por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
    auto loaded = decode_campaign(bytes, *creation, party->rule_module(), assets, &base);
    if (fresh)
    {
        reseed_after_load(loaded, default_difficulty, *fresh);
    }
    party->restore(std::move(loaded.party));
    Expedition trip{party, std::move(*loaded.town)};
    trip.town.attach_restored_party(party);
    use_shop_data(trip.town);
    trip.town.companion_rules(creation, repository_companions());
    if (!fresh)
    {
        auto restored = encode_campaign(*party, &trip.town, assets);
        if (loaded.dialogue)
        {
            restored = append_campaign_dialogue(std::move(restored), *loaded.dialogue);
        }
        check(restored == bytes, "The reloaded campaign differs from " + save.string());
    }
    return trip;
}

// Every saved game in `folder` and below loads as the game loads it and saves
// again byte for byte: the expedition fixtures, or the saves another build of
// the game wrote (#399).
void resaves_byte_for_byte(const std::filesystem::path &folder,
                           const std::filesystem::path &directory)
{
    std::size_t saves = 0;
    for (const auto &entry : std::filesystem::recursive_directory_iterator(folder))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".ogs")
        {
            static_cast<void>(load_expedition(entry.path(), directory));
            ++saves;
        }
    }
    check(saves > 0, "The folder holds saved games");
    std::cout << saves << " saved games load and save again byte for byte\n";
}

// Runs in a fresh process: load the save, revisit the orcs and Ohlo, camp in the
// Slums and record the result.
void reload_and_revisit(const std::filesystem::path &save, const std::filesystem::path &directory)
{
    const auto assets = campaign_asset_identity(directory);
    auto trip = load_expedition(save, directory);
    auto &party = trip.party;
    check(!party->rest(), "The inn's rest timer survives the reload");
    revisit_orcs(trip);
    revisit_ohlo(trip);
    slums_camp_ambush(trip);
    write_campaign_file(revisit_result(save), encode_campaign(*party, &trip.town, assets));
}

std::filesystem::path checkpoint_save(const std::filesystem::path &folder,
                                      std::string_view checkpoint)
{
    return folder / (std::string(checkpoint) + ".ogs");
}

std::filesystem::path resume_result(const std::filesystem::path &save)
{
    return std::filesystem::path(save).concat(".resumed");
}

// Runs in a fresh process: load a save made in the Slums during Ohlo's quest and
// play on to the next save point, recording the result. Loading relocks forced
// doors, so the run that reaches Ohlo's door with the potion records the result
// there and then forces his door again to finish the quest.
void resume_quest(std::string_view checkpoint, const std::filesystem::path &save,
                  const std::filesystem::path &directory)
{
    const auto assets = campaign_asset_identity(directory);
    auto trip = load_expedition(save, directory);
    const auto &town = trip.town;
    check(town.snapshot().area_id == 20 && town.script_variable(por::EclAddress{0x4A04}) == 250 &&
              ohlo_rewards(*trip.party) == 0,
          "The Slums save keeps the accepted commission and no reward");
    if (checkpoint == "accepted")
    {
        check(town.script_variable(por::EclAddress{0x4A81}) == 0, "The potion is not yet fetched");
        fetch_potion(trip, assets);
        write_campaign_file(resume_result(save), encode_campaign(*trip.party, &trip.town, assets));
        return;
    }
    check(town.script_variable(por::EclAddress{0x4A81}) == 250,
          "The fetched potion is kept for the hand-in");
    return_to_ohlo(trip);
    write_campaign_file(resume_result(save), encode_campaign(*trip.party, &trip.town, assets));
    hand_in_potion(trip);
}

// Checks a save the game wrote after the player handed in the potion, starting
// from the fixture saved at Ohlo's door (OPENGOLD_OHLO_FIXTURE).
void verify_hand_in(const std::filesystem::path &at_door, const std::filesystem::path &handed_in,
                    const std::filesystem::path &directory)
{
    const auto before = load_expedition(at_door, directory);
    const auto after = load_expedition(handed_in, directory);
    check(after.town.snapshot().area_id == 20 &&
              after.town.script_variable(por::EclAddress{0x4A81}) == 255 &&
              ohlo_rewards(*after.party) == 1,
          "The game's save holds the completed quest and one reward");
    check_ohlo_reward(before.party->checkpoint(), after.party->checkpoint());
}

// The save tests/area_crossing_tests.gd wrote after walking from the west gate
// into the Slums and back: the town as the fixture left it, with nothing of the
// Slums in its map memory, and the four-orc victory kept without a second reward.
void verify_gate_crossing(const std::filesystem::path &gate, const std::filesystem::path &crossed,
                          const std::filesystem::path &directory)
{
    const auto before = load_expedition(gate, directory);
    const auto after = load_expedition(crossed, directory);
    check(posed(after.town, 0, 4, por::MapDirection::east) &&
              area_context(after.town) == area_context(before.town),
          "The game's save is back at the west gate with the town as it was");
    check(after.town.script_variable(por::ecl_slums_orc_victory) == 255 &&
              orc_rewards(*after.party) == 2,
          "The crossing keeps the orc victory and claims nothing twice");
}

int run(const std::string &command)
{
#ifdef _WIN32
    return std::system(("\"" + command + "\"").c_str()); // cmd.exe strips one outer pair of quotes.
#else
    return std::system(command.c_str());
#endif
}

// Leaving the Slums by any edge but the east one enters Kuto's Well
// (ECL2:20's NEW ECL 29): its plaza map 29, under script 29.
void enter_kutos_well(Expedition &trip, const std::filesystem::path &folder,
                      const std::filesystem::path &directory)
{
    auto &[party, town] = trip;
    if (town.snapshot().area_id == 0)
    {
        walk_to(town, party, 0, 4);
        step(town, party, 3);
    }
    check(town.snapshot().area_id == 20, "The party is in the Slums");
    // A doorway in the Slums' west edge.
    unsigned edge = 16;
    for (unsigned y = 0; y < 16 && edge == 16; ++y)
    {
        if (town.map().at(0, y).doors[3] == 1)
        {
            edge = y;
        }
    }
    check(edge < 16, "The Slums have a west doorway");
    walk_to(town, party, 0, edge, quest_answer, true, true);
    step(town, party, 3, quest_answer);
    const auto s = town.snapshot();
    check(s.area_id == 29 && s.script_id == 29, "Leaving the Slums westward enters Kuto's Well");
    const auto save = folder / "kutos-well.ogs";
    write_campaign_file(save, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    const auto reloaded = load_expedition(save, directory);
    check(reloaded.town.snapshot().area_id == 29 && reloaded.town.snapshot().script_id == 29,
          "A save in Kuto's Well loads back there");
    // North of the well, kobolds wait in ambush and more climb out behind them.
    const auto lead = party->state().slots[0];
    const auto experience = party->member(lead).experience;
    walk_to(town, party, 7, 4, peaceful, false, true);
    check(party->member(lead).experience > experience,
          "The party wins Kuto's Well fights and earns their XP");
}

// Answers "YES" to climbing down the well and to taking found treasure, picks
// `stand` (FIGHT or SURRENDER) before Norris, and otherwise answers peacefully.
Answer catacomb_answer(std::string stand)
{
    return [stand = std::move(stand)](const por::TourSnapshot &s) -> std::size_t
    {
        if (s.dialogue.find("CLIMB DOWN") != std::string::npos ||
            s.dialogue.find("DO YOU TAKE IT?") != std::string::npos)
        {
            return 0;
        }
        for (std::size_t n = 0; n < s.choices.size(); ++n)
        {
            if (s.choices[n] == stand)
            {
                return n;
            }
        }
        return peaceful(s);
    };
}

unsigned party_coins(const CampaignParty &party)
{
    unsigned coins = 0;
    for (const auto id : party.state().slots)
    {
        if (id)
        {
            for (const auto amount : party.state().wealth)
            {
                coins += amount;
            }
        }
    }
    return coins;
}

std::size_t party_items(const CampaignParty &party)
{
    std::size_t items = 0;
    for (const auto &member : party.state().roster)
    {
        items += member.equipped.size() + member.item_sources.size();
    }
    return items;
}

// For the game play-test (tests/playtest_kutos_well.gd): the campaign saved at
// `from`, walked to a square beside (x, y) and facing it, written to `fixture`.
// With `bash_doors`, the party may stand at a locked door into the target and
// bashes any locked door on the way, answering prompts with `answer`.
void write_approach_fixture(const std::filesystem::path &from, unsigned x, unsigned y,
                            const std::filesystem::path &fixture,
                            const std::filesystem::path &directory, bool bash_doors = false,
                            const Answer &answer = peaceful)
{
    auto trip = load_expedition(from, directory);
    static constexpr std::array<int, 4> dx{0, 1, 0, -1}, dy{-1, 0, 1, 0};
    for (unsigned facing = 0; facing < 4; ++facing)
    {
        const int nx = int(x) - dx[facing], ny = int(y) - dy[facing];
        if (nx < 0 || ny < 0 || nx > 15 || ny > 15)
        {
            continue;
        }
        const auto &cell = trip.town.map().at(unsigned(nx), unsigned(ny));
        if (cell.walls[facing] && cell.doors[facing] != 1 &&
            !(bash_doors && cell.doors[facing] == 2))
        {
            continue;
        }
        walk_to(trip.town, trip.party, unsigned(nx), unsigned(ny), answer, bash_doors, bash_doors);
        face(trip.town, trip.party, facing);
        write_campaign_file(
            fixture, encode_campaign(*trip.party, &trip.town, campaign_asset_identity(directory)));
        return;
    }
    throw std::runtime_error("No open square beside the play-test target");
}

// Below Kuto's Well: an arrow volley, Norris the Gray's band, his treasure and
// the hideout where the party then rests undisturbed. From a save made before
// Norris, surrendering instead costs the party its money and frees it above.
void kutos_well_catacombs(Expedition &trip, const std::filesystem::path &folder,
                          const std::filesystem::path &directory)
{
    auto &[party, town] = trip;
    if (const auto *fixture = std::getenv("OPENGOLD_KUTO_WELL_FIXTURE"))
    {
        const auto plaza = folder / "kutos-plaza.ogs";
        write_campaign_file(plaza,
                            encode_campaign(*party, &town, campaign_asset_identity(directory)));
        write_approach_fixture(plaza, 7, 7, fixture, directory);
        written_fixtures.insert("OPENGOLD_KUTO_WELL_FIXTURE");
    }
    walk_to(town, party, 7, 7, catacomb_answer("FIGHT"), false, true);
    check(town.snapshot().area_id == 32, "The well's rungs lead down to the catacombs");
    face(town, party, 2);
    route_explore(town, por::ExplorationCommand::forward);
    // Past the catacombs' description, the volley waits on its report.
    for (unsigned n = 0;
         n < 200 && town.snapshot().dialogue.find("\nAn arrow ") == std::string::npos; ++n)
    {
        if (town.snapshot().phase == por::TourPhase::awaiting_continue)
        {
            check(route_choose(town, town.snapshot().continue_ticket, 0),
                  "The description continues");
        }
        else
        {
            town.advance(.5);
        }
    }
    const auto &volley = town.snapshot();
    std::string rolls;
    for (const auto &roll : volley.exploration_rolls)
    {
        rolls += rules::english(roll) + roll.detail + "\n";
    }
    check(volley.phase == por::TourPhase::awaiting_continue &&
              volley.dialogue.find("VOLLEY OF ARROWS") != std::string::npos &&
              volley.dialogue.find("\nAn arrow ") != std::string::npos &&
              rolls.find("d20 ") != std::string::npos &&
              rolls.find("needs ") != std::string::npos &&
              std::ranges::any_of(volley.authored_dialogue,
                                  [](const auto &span)
                                  {
                                      return span.second.find("VOLLEY OF ARROWS") !=
                                             std::string::npos;
                                  }),
          "An arrow volley reports each arrow's attack roll before the story continues");
    if (volley.dialogue.find(" hits ") != std::string::npos)
    {
        check(rolls.find("(1d6: ") != std::string::npos,
              "An arrow that hits shows its damage die: " + rolls);
    }
    settle(town, party, catacomb_answer("FIGHT"));
    // No camping here: until Norris falls, his band interrupts every rest.
    const auto save = folder / "before-norris.ogs";
    write_campaign_file(save, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    if (const auto *fixture = std::getenv("OPENGOLD_KUTO_NORRIS_FIXTURE"))
    {
        write_approach_fixture(save, 10, 3, fixture, directory);
        written_fixtures.insert("OPENGOLD_KUTO_NORRIS_FIXTURE");
    }

    const auto lead = party->state().slots[0];
    const auto experience = party->member(lead).experience;
    walk_to(town, party, 10, 3, catacomb_answer("FIGHT"));
    // The script sets the meeting at distance 2 and walks the band up twice
    // (ECL8:29 0x9D23-0x9D34): Norris stands right in front of the leader.
    const auto &norris = fights_started.back();
    check(norris.pose.facing == por::MapDirection::north && norris.distance == 0 &&
              norris.cells.at(1000) == rules::Cell{27, 12} &&
              norris.cells.at(lead) == rules::Cell{27, 13},
          "Norris's band starts the fight directly in front of the party");
    check(town.script_variable(por::EclAddress{0x4A24}) == 255 &&
              party->member(lead).experience > experience,
          "The party defeats Norris the Gray's band and earns his XP");
    // A party that leaves before taking Norris's loot finds it on its return,
    // though the cell that offers it is one every new script clears (ECL8:29
    // 0x9F09; ORIGINAL-RULES.md, Bugs): clearing it stands in for the trip.
    {
        const auto after_norris = folder / "after-norris.ogs";
        write_campaign_file(after_norris,
                            encode_campaign(*party, &town, campaign_asset_identity(directory)));
        auto returned = load_expedition(after_norris, directory);
        constexpr por::EclAddress loot_offered{0x4A0F};
        opengold::test::TourAccess::set_variable(returned.town, loot_offered, 0);
        const auto before = party_coins(*returned.party);
        walk_to(returned.town, returned.party, 13, 1, catacomb_answer("FIGHT"), false, true);
        const auto looted = party_coins(*returned.party);
        check(looted > before, "Norris's loot waits for a party that left before taking it");
        opengold::test::TourAccess::set_variable(returned.town, loot_offered, 0);
        walk_to(returned.town, returned.party, 10, 3, catacomb_answer("FIGHT"));
        walk_to(returned.town, returned.party, 13, 1, catacomb_answer("FIGHT"), false, true);
        check(party_coins(*returned.party) == looted, "Norris's loot is found only once");
    }
    const auto coins = party_coins(*party);
    walk_to(town, party, 13, 1, catacomb_answer("FIGHT"), false, true);
    check(party_coins(*party) > coins, "The bandits' treasure is taken");
    check(route_camp(town, RestKind::short_rest), "Camp starts in the hideout");
    settle(town, party);
    check(town.snapshot().dialogue.find("Short rest complete") != std::string::npos,
          "With Norris gone, the party rests undisturbed in his hideout");
    party->finish_short_rest(party->state().short_rest->ticket);

    auto captive = load_expedition(save, directory);
    const auto items = party_items(*captive.party);
    check(party_coins(*captive.party) > 0, "The party carries money before surrendering");
    walk_to(captive.town, captive.party, 10, 3, catacomb_answer("SURRENDER"));
    check(party_coins(*captive.party) == 0 && party_items(*captive.party) == items &&
              captive.town.snapshot().area_id == 29,
          "Surrendering to Norris costs all money, keeps items and frees the party above");
}

// The Slums' set encounters with converted creatures (docs/PROJECT-REFERENCE.md):
// the hobgoblins arguing over gold and the gathering of monster leaders are
// fought, and the trolls and ogres reach combat with the treasure they guard.
// Walks toward (x, y) for the event there. Some events move the party off the
// square afterwards, so not arriving is accepted; any other failure is not.
void visit(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party, unsigned x,
           unsigned y, const Answer &answer)
{
    try
    {
        walk_to(town, party, x, y, answer, true, true);
    }
    catch (const std::runtime_error &e)
    {
        if (std::string_view(e.what()) != "Walk did not arrive")
        {
            throw;
        }
    }
}

// Restores every living member's Hit Points, so one check's fight does not
// decide the next.
void heal(CampaignParty &party)
{
    check(!earned_campaign, "The unassisted campaign never uses injected healing");
    auto state = party.checkpoint();
    for (auto &member : state.roster)
    {
        // Through the rules, so a downed member's stable recovery clock ends too.
        if (!member.vitals.dead)
        {
            party.rule_module().set_hit_points(
                member.vitals, member.character.sheet(),
                std::min(member.character.sheet().hit_points, party.hit_point_maximum(member.id)));
        }
    }
    party.restore(std::move(state));
}

// Shared story walks can be used by both audits and a real completion. Only
// the documented audit routes get their old between-event healing setup.
void recover_for_route(Expedition &trip)
{
    if (earned_campaign)
    {
        if (trip.town.snapshot().area_id == 7)
        {
            recover(trip.town, trip.party);
        }
        else
        {
            cast_earned_cures(trip.party);
        }
    }
    else
    {
        heal(*trip.party);
    }
}

// A level-3 Wizard with Knock prepared, recruited to open Podol's wizard-locked
// doors.
Character knock_wizard()
{
    rules::CharacterDraft d;
    d.race = "human";
    d.gender = "female";
    d.character_class = "wizard";
    d.background = "sage";
    d.alignment = "neutral_good";
    d.name = "Gwen";
    d.rolled = true;
    for (auto &r : d.rolls)
    {
        r = {{6, 5, 4, 1}, 3};
    }
    d.cantrips = std::vector<std::string>{"fire_bolt", "ray_of_frost", "chill_touch"};
    const std::vector<std::string> spells{"magic_missile"};
    d.spells = rules::SpellChoices{{{"spellbook:1", spells}}, spells, {}, {}};
    d.training = {{"class:wizard", {"medicine", "nature"}}};
    CampaignParty party(module(), GoldBoxGame::pool_of_radiance);
    const auto id = party.add_pc(Character(*srd5::character_rules(), d, {}));
    party.award_experience(900, "wizard-xp");
    for (unsigned level = 2; level <= 3; ++level)
    {
        auto choice = party.default_advancement(id);
        if (level == 3)
        {
            (*choice.spell_learning)["spellbook:3"] = {"knock", "shatter"};
            choice.spells = party.member(id).character.sheet().prepared_spells;
            choice.spells.insert(choice.spells.end(), {"knock", "shatter"});
        }
        party.advance(id, choice);
    }
    return party.member(id).character;
}

// Podol's hidden temple of Ilmater, behind wizard-locked doors (PODOL-1): Bash
// fails against DC 35 and Knock opens the door; the healer's YES opens the
// temple's Heal list at its own prices, with its priest's portrait; camping there is never
// interrupted.
void podol_temple(Expedition &trip)
{
    auto &[party, town] = trip;
    party->recruit("test:knock-wizard", knock_wizard());
    auto offerings = original_temple_offerings();
    offerings.at(2).price_gp = 90; // Ilmater's Cure Light Wounds, in its own record
    town.temples({{"GEO1.DAX",
                   18,
                   {{1, 15}},
                   offerings,
                   "shops/temple-ilmater.png",
                   "Hidden Temple of Ilmater"}});
    walk_to(town, party, 2, 13);
    face(town, party, 3);
    const auto knock_door = [&](std::string_view method)
    {
        route_explore(town, por::ExplorationCommand::forward);
        for (unsigned n = 0; n < 50 && town.snapshot().phase == por::TourPhase::running; ++n)
        {
            town.advance(.5);
        }
        const auto &s = town.snapshot();
        check(s.dialogue == "Wizard locked." && s.choices.back() == "Exit",
              "The temple's door is wizard locked");
        const auto chosen = std::find(s.choices.begin(), s.choices.end(), method);
        check(chosen != s.choices.end(), std::string(method) + " is offered");
        check(route_choose(town, s.continue_ticket,
                           static_cast<std::size_t>(chosen - s.choices.begin())),
              "Try the door");
    };
    knock_door("Bash");
    const auto bashes = town.snapshot().door_checks;
    check(!bashes.empty() && bashes.back().difficulty == 35 && !town.snapshot().door_opened,
          "Bashing a wizard-locked door is a DC 35 check, and it holds");
    settle(town, party);
    check(town.snapshot().pose.x == 2, "The party is still outside");
    knock_door("Knock");
    check(town.snapshot().door_opened, "Knock opens the wizard-locked door");
    settle(town, party);
    check(town.snapshot().pose.x == 1 && town.snapshot().pose.y == 13, "The party is inside");
    // The healer at (1,15).
    auto state = party->checkpoint();
    auto &hurt = state.roster.front();
    hurt.vitals.hit_points = 1;
    party->restore(std::move(state));
    const auto hurt_id = party->state().roster.front().id;
    const auto gold = coins(party->state().wealth, Coin::gold);
    bool healed = false;
    walk_to(town, party, 1, 14);
    face(town, party, 2);
    const auto approach = town.snapshot().pose;
    const auto temple_mark = [&]
    {
        const auto &view = town.snapshot();
        return minimap_landmarks(view.area_id, town.map(), view.visited, view.seen, town.shops(),
                                 town.temples(), {})[15 * town.map().width + 1];
    };
    check(!temple_mark(),
          "The hidden Temple of Ilmater is absent before entering its service square");
    check(route_explore(town, por::ExplorationCommand::forward), "Enter Ilmater's service square");
    settle(town, party,
           [&](const por::TourSnapshot &s) -> std::size_t
           {
               const auto pick = [&](std::string_view label)
               {
                   for (std::size_t n = 0; n < s.choices.size(); ++n)
                   {
                       if (s.choices[n].starts_with(label))
                       {
                           return n;
                       }
                   }
                   throw std::runtime_error("No choice " + std::string(label));
               };
               if (s.dialogue.find("IN NEED OF HEALING") != std::string::npos)
               {
                   return pick("YES");
               }
               if (s.dialogue.starts_with("The clerics cast "))
               {
                   healed = true;
                   return pick("Leave");
               }
               if (s.dialogue == "The clerics will cast these spells for the party.")
               {
                   check(std::find(s.choices.begin(), s.choices.end(),
                                   "Cure Light Wounds (90 gp)") != s.choices.end(),
                         "The temple of Ilmater charges its own record's prices");
                   check(speaking_npc_portrait(s, town.shops(), town.temples()) ==
                             "shops/temple-ilmater.png",
                         "Ilmater's priest presides over the Heal list");
                   return pick("Cure Light Wounds");
               }
               if (s.dialogue == "Choose who receives Cure Light Wounds.")
               {
                   return pick(party->member(hurt_id).character.sheet().name);
               }
               if (s.dialogue.starts_with("The clerics will cast Cure Light Wounds on "))
               {
                   return pick("Pay");
               }
               return peaceful(s);
           });
    check(healed && party->member(hurt_id).vitals.hit_points > 1 &&
              coins(party->state().wealth, Coin::gold) == gold - 90,
          "The temple of Ilmater heals a member for 90 gp");
    check(town.snapshot().pose ==
              por::PartyPose{approach.x, approach.y, por::reversed(approach.facing)},
          "Leave returns to the temple approach facing away");
    const auto found_temple = temple_mark();
    check(found_temple && found_temple->category == LandmarkCategory::temple &&
              found_temple->name == "Hidden Temple of Ilmater",
          "The actual temple visit discloses its category on Podol Plaza's map");
    // The healer says the party may rest here as long as it likes.
    opengold::test::TourAccess::place(town, {1, 15, approach.facing});
    for (unsigned rest = 0; rest < 3; ++rest)
    {
        check(route_camp(town, RestKind::short_rest), "Camp in the temple");
        settle(town, party);
        check(town.snapshot().dialogue.find("Short rest complete") != std::string::npos &&
                  party->state().short_rest,
              "Nothing interrupts a rest in the temple");
        party->finish_short_rest(party->state().short_rest->ticket);
    }
}

// Answers with the first of `labels` a menu offers, else peacefully.
Answer prefer(std::vector<std::string> labels)
{
    return [labels = std::move(labels)](const por::TourSnapshot &s) -> std::size_t
    {
        for (const auto &label : labels)
        {
            for (std::size_t n = 0; n < s.choices.size(); ++n)
            {
                if (s.choices[n] == label)
                {
                    return n;
                }
            }
        }
        return peaceful(s);
    };
}

// Steps off a city block's edge onto the wilderness map at the city's western
// edge (11,28), leaves its menu, and comes back in by `entrance`.
void out_to_city_edge(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
                      unsigned facing, const std::string &entrance)
{
    step(town, party, facing, prefer({"LEAVE"}));
    const auto &s = town.snapshot();
    check(s.overland && s.script_id == 26 && s.overland_x == 11 && s.overland_y == 28,
          "The city's west edge leads onto the wilderness map at (11,28)");
    check(route_explore(town, por::ExplorationCommand::north), "Step away from the city");
    settle(town, party);
    check(route_explore(town, por::ExplorationCommand::south), "Step back to the city");
    settle(town, party, prefer({entrance}));
}

// Steps once into the Pitt (4,8) from its door, answering with `answer`.
void enter_pitt(Expedition &trip, const Answer &answer)
{
    auto &[party, town] = trip;
    walk_to(town, party, 5, 8, answer);
    step(town, party, 3, answer);
}

// The Pitt (docs/PROJECT-REFERENCE.md, PODOL-1): the drunk buccaneer's
// bribe, his duel with one member, the patrons' fight, heavy drinking and the
// free-for-all, each played from the save made on entering the plaza.
void podol_pitt(const std::filesystem::path &save, const std::filesystem::path &directory)
{
    const auto pitt_state = [](const Expedition &trip)
    {
        return trip.town.script_variable(por::EclAddress{0x4A37});
    };
    {
        auto trip = load_expedition(save, directory);
        const auto coins = party_coins(*trip.party);
        const auto items = party_items(*trip.party);
        enter_pitt(trip, prefer({"BRIBE", "YES"}));
        check(party_coins(*trip.party) < coins && party_coins(*trip.party) >= coins * 8 / 10 &&
                  party_items(*trip.party) == items && pitt_state(trip) == 0,
              "The bribe costs a tenth of the money and no items, and he comes back");
    }
    // The duel: only the chosen member fights the buccaneer, the SRD Pirate.
    const auto duel = [&](const Answer &later)
    {
        auto trip = load_expedition(save, directory);
        const auto lead = trip.party->state().slots[0];
        const auto fought = fights_started.size();
        enter_pitt(trip, prefer({"CHALLENGE"}));
        check(fights_started.size() == fought + 1 && fights_started.back().cells.size() == 2 &&
                  fights_started.back().cells.contains(lead) && pitt_state(trip) == 1,
              "The challenger alone fights the buccaneer");
        check(std::find(enemies_fought.end() - 1, enemies_fought.end(), "buccaneer") !=
                  enemies_fought.end(),
              "The buccaneer is the SRD Pirate");
        // Back out, then in again: the patrons ignore the party now.
        enter_pitt(trip, later);
        return trip;
    };
    {
        auto trip = duel(prefer({"DRINK HEAVILY"}));
        const auto items = party_items(*trip.party);
        check(party_coins(*trip.party) == 0 && party_items(*trip.party) == items &&
                  trip.town.snapshot().pose.x == 2 && trip.town.snapshot().pose.y == 10,
              "Drinking heavily, the party wakes on (2,10) robbed of its money but not its items");
    }
    {
        auto trip = duel(prefer({"ATTACK"}));
        check(pitt_state(trip) >= 2, "Attacking the patrons wrecks the bar");
    }
    {
        const auto fought = fights_started.size();
        auto trip = duel(prefer({"MIX WITH MONSTERS", "INSULT BACK"}));
        check(fights_started.size() > fought + 1 && trip.town.script_diagnostics().empty(),
              "Insulting back starts the free-for-all, which the party wins");
    }
    // A champion on 1 Hit Point who loses the duel: not the party's defeat; he
    // is left on 1 Hit Point, as in the original. Seeds are tried until the
    // buccaneer wins one.
    for (std::uint64_t seed = 1; seed < 40; ++seed)
    {
        auto trip = load_expedition(save, directory);
        auto state = trip.party->checkpoint();
        state.roster.front().vitals.hit_points = 1;
        trip.party->restore(std::move(state));
        const auto lead = trip.party->state().roster.front().id;
        auto &[party, town] = trip;
        walk_to(town, party, 5, 8);
        face(town, party, 3);
        route_explore(town, por::ExplorationCommand::forward);
        for (unsigned n = 0; n < 2000 && town.snapshot().phase != por::TourPhase::combat; ++n)
        {
            const auto &s = town.snapshot();
            if (s.phase == por::TourPhase::awaiting_continue)
            {
                check(route_choose(town, s.continue_ticket, prefer({"CHALLENGE"})(s)), "Answer");
            }
            else
            {
                town.advance(.5);
            }
        }
        if (town.monster_picture())
        {
            check(town.start_encounter(), "The close-up is dismissed");
        }
        CombatDemo combat(module());
        combat.campaign_party(party);
        combat.encounter(*town.pending_encounter(), seed);
        for (unsigned n = 0;
             n < 4000 && combat.combat().snapshot().outcome == rules::Outcome::ongoing; ++n)
        {
            check(combat.submit(choose_demo_command(combat.combat(), Searching::party)),
                  "Combat accepts the command");
        }
        const auto result = combat.combat().snapshot();
        if (result.outcome != rules::Outcome::defeat)
        {
            continue;
        }
        check(town.resolve_combat(result) && town.snapshot().phase != por::TourPhase::defeated &&
                  town.script_variable(por::ecl_combat_result) == 128,
              "A lost duel is not the party's defeat; the script hears 128");
        check(!party->member(lead).vitals.dead && party->member(lead).vitals.hit_points == 1,
              "The champion is left on 1 Hit Point");
        settle(town, party);
        return;
    }
    throw std::runtime_error("No seed's buccaneer wins the duel");
}

// Enters Podol Plaza by Kuto's Well's west edge, answering Podol's events
// with `answer`.
void enter_podol(Expedition &trip, const Answer &answer = peaceful)
{
    auto &[party, town] = trip;
    unsigned edge = 16;
    for (unsigned y = 0; y < 16 && edge == 16; ++y)
    {
        const auto &cell = town.map().at(0, y);
        if (!cell.walls[3] || cell.doors[3] == 1)
        {
            edge = y;
        }
    }
    check(edge < 16, "Kuto's Well has a west way out");
    walk_to(town, party, 0, edge, peaceful, earned_campaign);
    step(town, party, 3, answer);
    check(town.snapshot().area_id == 18 && town.snapshot().script_id == 18,
          "Leaving Kuto's Well westward enters Podol Plaza");
}

// Podol Plaza on the council's mission to learn what is auctioned there,
// from a save in Kuto's Well. City Hall offers that commission only after one
// of its first three is done, which this route does not do, so the test sets
// the commission's flag (0x4AB0) itself.
void podol_mission(const std::filesystem::path &kuto, const std::filesystem::path &directory)
{
    // Each try reseeds the script's dice: whether a group or a rumour comes
    // first is a roll, and a fight on the plaza blows the party's cover.
    const auto commissioned = [&](std::uint32_t seed)
    {
        auto trip = load_expedition(kuto, directory);
        opengold::test::TourAccess::set_variable(trip.town, por::EclAddress{0x4AB0}, 1);
        opengold::test::TourAccess::seed_dice(trip.town, seed);
        return trip;
    };
    const auto approach = [](const Expedition &trip)
    {
        return trip.town.script_variable(por::EclAddress{0x4A35});
    };
    // Disguised as monsters: the party overhears rumours on the plaza, waits
    // out the auction, and greets the robed orc. False when its cover was
    // blown first.
    const auto disguised_visit = [&](std::uint32_t seed)
    {
        auto trip = commissioned(seed);
        auto &[party, town] = trip;
        // A haughty answer passes most questionings by a party this strong.
        const auto disguised = prefer({"DISGUISE PARTY AS MONSTERS.", "HAUGHTY", "Fight",
                                       "STAND AND LISTEN", "WAIT FOR WINNER", "GREET", "YES"});
        enter_podol(trip, disguised);
        step(town, party, 3, disguised);
        check(town.script_variable(por::EclAddress{0x4A34}) == 64,
              "On the mission, the party chooses how to cross the plaza");
        // Back and forth across the plaza, a step at a time: a rumour is
        // printed with no menu after it.
        walk_to(town, party, 8, 9, disguised);
        bool rumour = false;
        for (unsigned steps = 0; steps < 120 && !rumour && approach(trip) == 1; ++steps)
        {
            heal(*party);
            step(town, party, steps % 2 ? 1 : 3, disguised);
            rumour =
                town.snapshot().dialogue.find("AS YOU MOVE YOU OVERHEAR SOME") != std::string::npos;
        }
        if (!rumour || approach(trip) != 1)
        {
            return false;
        }
        heal(*party);
        visit(town, party, 7, 7, disguised);
        check(town.script_variable(por::EclAddress{0x4AB0}) == 254 && approach(trip) == 254,
              "Waiting out the auction learns what is sold: the mission is done");
        // The robed orc greets a disguised party and names a meeting.
        heal(*party);
        walk_to(town, party, 13, 8, disguised);
        step(town, party, 1, disguised);
        check(town.script_variable(por::EclAddress{0x4A38}) == 1,
              "The robed orc recruits the party and names a meeting in two hours");
        // Out of the shrine, three hours, then in again for the meeting.
        walk_to(town, party, 13, 8, disguised);
        party->advance_time(std::chrono::hours(3));
        heal(*party);
        const auto fought = fights_started.size();
        step(town, party, 1, disguised);
        check(fights_started.size() > fought && town.script_variable(por::EclAddress{0x4A38}) == 2,
              "At the meeting the creatures gathered there test the party's loyalty on it");
        return true;
    };
    bool disguised = false;
    for (std::uint32_t seed = 1; seed <= 10 && !disguised; ++seed)
    {
        disguised = disguised_visit(seed);
    }
    check(disguised, "On some seed a disguised party overhears a rumour before a fight");
    // Sneaking: the crowd always notices a sneaking party at the auction,
    // which is cancelled; with no roaming group met this visit, a fresh plaza
    // group attacks (PODOL-1).
    const auto sneaking_visit = [&](std::uint32_t seed)
    {
        auto trip = commissioned(seed);
        auto &[party, town] = trip;
        const auto sneaking =
            prefer({"SNEAK, REMAINING UNSEEN", "HAUGHTY", "Fight", "MOVE IN CLOSER"});
        enter_podol(trip, sneaking);
        step(town, party, 3, sneaking);
        const auto fought = fights_started.size();
        heal(*party);
        visit(town, party, 7, 7, sneaking);
        // Only the auction's own fight counts: a roaming group met on the way
        // blows the party's cover before it gets there.
        if (fights_started.size() != fought + 1 || fights_started.back().pose.x != 7)
        {
            return false;
        }
        check(town.script_diagnostics().empty() &&
                  town.script_variable(por::EclAddress{0x4AB0}) == 254,
              "The cancelled auction's crowd, a fresh plaza group, attacks the party");
        return true;
    };
    bool cancelled = false;
    for (std::uint32_t seed = 1; seed <= 10 && !cancelled; ++seed)
    {
        cancelled = sneaking_visit(seed);
    }
    check(cancelled, "On some seed a sneaking party reaches the auction unseen");
}

void visit_city_hall_clerk(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
                           const Answer &answer = peaceful)
{
    walk_to(town, party, 4, 5, answer);
    step(town, party, static_cast<unsigned>(index(por::MapDirection::east)), answer);
}

// City Hall's clerk (ECL3:8, (5,5), past the guards at (4,5)) pays for Podol
// Plaza from reward slot 10, 250 gp and 200 pp: once for the auction mission
// (0x4AB0 = 254) and once for clearing the plaza (0x4AE7 = 254), each flag
// then 255. A new party in New Phlan stands in for one back from the plaza,
// with the flag Podol's script sets.
void city_hall_rewards(const std::filesystem::path &directory)
{
    for (const auto flag : {por::EclAddress{0x4AB0}, por::EclAddress{0x4AE7}})
    {
        auto trip = create_party(directory);
        auto &[party, town] = trip;
        opengold::test::TourAccess::set_variable(town, flag, 254);
        bool praised = false;
        const Answer clerk = [&](const por::TourSnapshot &s) -> std::size_t
        {
            praised = praised || s.dialogue.find("PODAL PLAZA") != std::string::npos;
            return peaceful(s);
        };
        const auto before = party->state().wealth;
        visit_city_hall_clerk(town, party, clerk);
        auto paid = before;
        const auto platinum_worth =
            static_cast<unsigned>(party->coin_rates().worth[4] / party->coin_rates().worth[3]);
        coins(paid, Coin::gold) += 250 + 200 * platinum_worth;
        check(praised && party->state().wealth == paid && town.script_variable(flag) == 255,
              "City Hall's clerk credits the full gold value for Podol Plaza");
        check(town.snapshot().pose == por::PartyPose{4, 5, por::MapDirection::west},
              "The clerk leaves the party outside its entrance facing west");
        visit_city_hall_clerk(town, party, clerk);
        check(party->state().wealth == paid, "City Hall pays for Podol Plaza only once");
    }
}

// Cadorna's family treasure brought back sealed (0x4AC8 = 1) is taken by the
// city watch at New Phlan's west gate (ECL3:0 0xAB2A, at (0,4)), which marks
// the reward due (0x4AB8 = 254) and the box handed in (255); City Hall's clerk
// then pays its 20 gems (reward slot 18) once, and 0x4AB8 becomes 255. A
// party calling on the clerk before the watch takes the box is paid nothing
// yet. An opened box (128) earns Cadorna's threat on entering City Hall, which
// settles the payment unpaid (0x4AB8 = 255). A new party in New Phlan stands
// in for one back from the textile house, with the flag that script sets.
void cadorna_payment(const std::filesystem::path &directory)
{
    for (const std::uint16_t box : std::initializer_list<std::uint16_t>{1, 128})
    {
        auto trip = create_party(directory);
        auto &[party, town] = trip;
        opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AC8}, box);
        unsigned thanks = 0;
        const Answer clerk = [&](const por::TourSnapshot &s) -> std::size_t
        {
            if (s.dialogue.find("CADORNA LEFT THIS PAYMENT") != std::string::npos)
            {
                ++thanks;
            }
            return peaceful(s);
        };
        const auto call_on_clerk = [&]
        {
            visit_city_hall_clerk(town, party, clerk);
        };
        const auto before = party->state().wealth;
        call_on_clerk();
        if (box == 128)
        {
            check(thanks == 0 && party->state().wealth == before &&
                      town.script_variable(por::EclAddress{0x4AB8}) == 255,
                  "Cadorna pays nothing to a party that opened his box");
            continue;
        }
        check(thanks == 0 && party->state().wealth == before &&
                  town.script_variable(por::EclAddress{0x4AB8}) == 0,
              "City Hall pays nothing for Cadorna's box the watch has not taken");
        walk_to(town, party, 0, 4, clerk);
        check(town.script_variable(por::EclAddress{0x4AC8}) == 255 &&
                  town.script_variable(por::EclAddress{0x4AB8}) == 254,
              "The watch at the west gate takes Cadorna's sealed box");
        call_on_clerk();
        call_on_clerk();
        auto paid = before;
        coins(paid, Coin::gems) += 20;
        check(
            thanks == 1 && party->state().wealth == paid &&
                town.script_variable(por::EclAddress{0x4AB8}) == 255,
            "The party collects City Hall's 20 unappraised gems for Cadorna's sealed treasure once");
    }
}

// Whether (x, y) can be walked to from `from` over open edges and unlocked doors.
bool reachable(const por::GeoMap &map, por::PartyPose from, unsigned x, unsigned y)
{
    static constexpr std::array<int, 4> dx{0, 1, 0, -1}, dy{-1, 0, 1, 0};
    std::set<unsigned> seen{from.y * 16 + from.x};
    std::queue<unsigned> cells;
    cells.push(from.y * 16 + from.x);
    while (!cells.empty())
    {
        const auto cell = cells.front();
        cells.pop();
        if (cell == y * 16 + x)
        {
            return true;
        }
        for (unsigned d = 0; d < 4; ++d)
        {
            const int nx = int(cell % 16) + dx[d], ny = int(cell / 16) + dy[d];
            if (nx < 0 || ny < 0 || nx >= 16 || ny >= 16)
            {
                continue;
            }
            const auto &a = map.at(cell % 16, cell / 16);
            const auto &b = map.at(nx, ny);
            const unsigned reverse = (d + 2) % 4;
            const auto blocked = [](unsigned wall, unsigned door)
            {
                return (door > 1 && !(earned_campaign && door == 2)) || (wall && !door);
            };
            if (!blocked(a.walls[d], a.doors[d]) && !blocked(b.walls[reverse], b.doors[reverse]) &&
                seen.insert(ny * 16 + nx).second)
            {
                cells.push(ny * 16 + nx);
            }
        }
    }
    return false;
}

// A square on the map's edge facing `facing` (0 north to 3 west) that opens
// off the map and that the party can walk to.
por::PartyPose edge_opening(const por::GeoMap &map, por::PartyPose party, unsigned facing)
{
    for (unsigned n = 0; n < 16; ++n)
    {
        const unsigned x = facing == 1 ? 15 : facing == 3 ? 0 : n;
        const unsigned y = facing == 0 ? 0 : facing == 2 ? 15 : n;
        const auto &cell = map.at(x, y);
        if ((!cell.walls[facing] || cell.doors[facing] == 1) && reachable(map, party, x, y))
        {
            return {x, y, static_cast<por::MapDirection>(facing)};
        }
    }
    check(false, "The map has a way out on that edge");
    return {};
}

// Plays every step until `done` holds, walking back and forth over the
// squares between (x1,y) and (x2,y), at most `steps` times.
bool pace_until(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
                unsigned x1, unsigned x2, unsigned y, const std::function<bool()> &done,
                const Answer &answer, std::string_view typed, unsigned steps = 200)
{
    for (unsigned n = 0; n < steps && !done(); ++n)
    {
        const auto at = town.snapshot().pose;
        const unsigned target = at.x == x1 ? x2 : x1;
        if (at.y != y)
        {
            walk_to(town, party, x1, y, answer, false, false, typed);
            continue;
        }
        step(town, party, target > at.x ? 1 : 3, answer, typed);
        recover(town, party);
    }
    return done();
}

// Whether any member carries an item of the definition.
bool carried(const CampaignParty &party, std::string_view definition)
{
    for (const auto &member : party.state().roster)
    {
        for (const auto &item : member.character.inventory().items())
        {
            if (item.definition_id == definition)
            {
                return true;
            }
        }
    }
    return false;
}

// Whether any member holds an item of the original item type.
bool holds_original(const CampaignParty &party, unsigned type)
{
    for (const auto &member : party.state().roster)
    {
        for (const auto &[id, source] : member.item_sources)
        {
            if (source.stored.type == type)
            {
                return true;
            }
        }
    }
    return false;
}

// Looks where the party stands, up to `tries` times, until `found` holds.
bool look_until(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
                const std::function<bool()> &found, const Answer &answer, unsigned tries = 60)
{
    for (unsigned n = 0; n < tries && !found(); ++n)
    {
        route_explore(town, por::ExplorationCommand::look);
        settle(town, party, answer);
    }
    return found();
}

// Sokal Keep (docs/PROJECT-REFERENCE.md), by boat from New Phlan's docks:
// the harbor master's free passage while the keep is haunted, the dead elf's
// scroll read translated, the undead patrol sent off with SHESTNI, the
// haunts' diary and gems for LUX, the frogs and the smithy's hammer, the
// insects, the orc and hobgoblin raid, the illusory wall's arms and armor,
// Ferran Martinez told the truth, the patrol passed with SAMOSUD after, and
// the boat home.
void play_sokal_keep(Expedition &trip, const std::filesystem::path &directory)
{
    auto &[party, town] = trip;
    const auto variable = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    // The harbor master, met stepping north onto the dock at (11,1), books
    // the only passage; the boat leaves from the pier's end at (15,1).
    walk_to(town, party, 11, 2);
    step(town, party, 0);
    check(town.script_variable(por::EclAddress{0x4A01}) == 1,
          "The harbor master books the only passage, to Sokal Keep");
    walk_to(town, party, 15, 1);
    check(town.snapshot().area_id == 21 && town.snapshot().script_id == 21,
          "The harbor master's boat takes the party to Sokal Keep");
    const auto folder = scratch_folder("opengold-sokal");
    const auto keep = folder / "sokal-keep.ogs";
    write_campaign_file(keep, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    check(load_expedition(keep, directory).town.snapshot().area_id == 21,
          "A save in Sokal Keep loads back there");
    {
        // With four patrols beaten, the number at which they stop coming,
        // the keep's camp is never interrupted (ECL4:21 0x9A29, fixed:
        // ORIGINAL-RULES.md, Bugs).
        auto resting = load_expedition(keep, directory);
        constexpr por::EclAddress patrols_beaten{0x4A03};
        opengold::test::TourAccess::set_variable(resting.town, patrols_beaten, 4);
        check(route_camp(resting.town, RestKind::short_rest), "Camp starts in Sokal Keep");
        settle(resting.town, resting.party);
        check(resting.town.script_variable(por::ecl_rest_check_interval) == 0 &&
                  resting.town.script_variable(por::ecl_rest_interruption_chance) == 0,
              "Four patrols beaten, Sokal Keep is safe to rest in");
    }
    const auto fight_them = prefer({"COMBAT", "Fight", "YES", "TELL THE TRUTH?"});
    const auto talk = prefer({"Advance", "Parley", "NICE", "YES", "TELL THE TRUTH?", "SEARCH"});

    // The dead elf's scroll, read by looking, holds three words. On the way
    // the party flees patrols: a wrong word means a fight, and after four
    // beaten no patrol comes to hear the right one.
    visit(town, party, 6, 13,
          [&](const por::TourSnapshot &s) -> std::size_t
          {
              return s.dialogue.find("UNDEAD") != std::string::npos ? peaceful(s) : talk(s);
          });
    std::string scroll;
    route_explore(town, por::ExplorationCommand::look);
    settle(town, party,
           [&](const por::TourSnapshot &s) -> std::size_t
           {
               scroll += s.dialogue;
               return talk(s);
           });
    check(scroll.find("LUX") != std::string::npos && scroll.find("SAMOSUD") != std::string::npos &&
              scroll.find("SHESTNI") != std::string::npos,
          "The elf's scroll shows its three words translated");

    if (earned_campaign)
    {
        // A low-level party can free the keep by telling Ferran the truth.
        // The optional courtyard raid remains part of the separate audit.
        walk_to(town, party, 7, 10, talk, true, true, "LUX");
        check(variable(0x4A26) == 255 && variable(0x4AA7) == 254,
              "The earned party frees Sokal Keep through Ferran's actual dialogue");
        const auto south = edge_opening(town.map(), town.snapshot().pose, 2);
        walk_to(town, party, south.x, south.y, talk);
        step(town, party, 2, prefer({"YES"}));
        check(town.snapshot().area_id == 0, "The earned party takes the boat home from Sokal");
        std::filesystem::remove_all(folder);
        return;
    }

    // The undead patrol leaves for the password.
    heal(*party);
    check(pace_until(
              town, party, 4, 6, 6,
              [&]
              {
                  return variable(0x4A19) == 1;
              },
              talk, "SHESTNI"),
          "The undead patrol leaves when told SHESTNI");

    // The barracks' haunts, answered with LUX, point to the diary and gems.
    check(pace_until(
              town, party, 4, 6, 3,
              [&]
              {
                  return variable(0x4A29) == 255;
              },
              talk, "LUX", 12),
          "The haunts tell of the diary, and the gems are taken");

    // The frogs of the smithy, then its old hammer, found by looking.
    heal(*party);
    check(pace_until(
              town, party, 13, 14, 7,
              [&]
              {
                  return variable(0x4A0E) == 255;
              },
              fight_them, "", 12),
          "The smithy's frogs are beaten");
    visit(town, party, 15, 6, fight_them);
    check(look_until(
              town, party,
              [&]
              {
                  return variable(0x4A28) == 255;
              },
              fight_them) &&
              holds_original(*party, 20),
          "Looking in the smithy finds the Hammer +1");

    // The insects, the raid, and the arms behind the illusory wall.
    heal(*party);
    visit(town, party, 2, 11, fight_them);
    check(variable(0x4A0B) == 255, "The insects are beaten");
    heal(*party);
    visit(town, party, 7, 4, fight_them);
    check(variable(0x4AD7) == 255, "The orc and hobgoblin raid is beaten");
    visit(town, party, 12, 0, fight_them);
    check(variable(0x4A21) == 255, "The stands' arms and armor are taken");

    // Ferran Martinez, given LUX and the truth, frees the keep.
    walk_to(town, party, 7, 10, talk, true, true, "LUX");
    check(variable(0x4A26) == 255 && variable(0x4AA7) == 254,
          "Ferran Martinez, told the truth, frees the keep's spirits");
    // Ferran's word, SAMOSUD, now passes the patrols.
    // No patrol comes once four are beaten (0x4A03), as a long way here can do.
    if (variable(0x4A03) < 4)
    {
        check(variable(0x4A19) == 0 && pace_until(
                                           town, party, 4, 6, 6,
                                           [&]
                                           {
                                               return variable(0x4A19) == 1;
                                           },
                                           talk, "SAMOSUD"),
              "After Ferran, the undead patrol leaves when told SAMOSUD");
    }

    // The boat home.
    const auto south = edge_opening(town.map(), town.snapshot().pose, 2);
    walk_to(town, party, south.x, south.y, talk);
    step(town, party, 2, prefer({"YES"}));
    check(town.snapshot().area_id == 0, "The boat takes the party back to New Phlan");
    std::filesystem::remove_all(folder);
}

void sokal_keep(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 900, "test:sokal-keep-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 3)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    play_sokal_keep(trip, directory);
}

// One step on the wilderness map in `direction` (0 north and on clockwise to
// 7), played to its end.
void travel(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
            unsigned direction, const Answer &answer = peaceful)
{
    check(
        route_explore(town, static_cast<por::ExplorationCommand>(
                                static_cast<unsigned>(por::ExplorationCommand::north) + direction)),
        "The party sets off across the wilderness");
    settle(town, party, answer);
}

// Walks out of the central wilderness's grove or ruined huts: the squares at
// its edge (event 10) lead back out to the wilderness map.
void leave_grove(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party)
{
    std::optional<std::pair<unsigned, unsigned>> border;
    for (unsigned y = 0; y < 16 && !border; ++y)
    {
        for (unsigned x = 0; x < 16 && !border; ++x)
        {
            if (town.map().at(x, y).event_number() == 10 &&
                reachable(town.map(), town.snapshot().pose, x, y))
            {
                border = {x, y};
            }
        }
    }
    check(border.has_value(), "The grove or the huts have a way out");
    // The first edge square the walk reaches leads out.
    try
    {
        walk_to(town, party, border->first, border->second, peaceful, true, true);
    }
    catch (const std::runtime_error &)
    {
        check(town.snapshot().overland, "The walk ends only on leaving the grove or the huts");
    }
}

// Wilderness squares a journey goes around, by script * 100 + x and y:
// sites that lead to areas not in the game yet, which only refuse and step
// back, or sites another test plays.
std::set<std::pair<unsigned, unsigned>> closed_sites;

// The first of the eight directions on a shortest way across the party's
// wilderness window from (from_x,from_y) to (x,y), over squares the party may
// enter: rivers only once the Pyramid's valley is healed.
std::optional<unsigned> overland_heading(const por::RolfTourSession &town, unsigned from_x,
                                         unsigned from_y, unsigned x, unsigned y)
{
    const auto &world = opengold::test::TourAccess::overland_world(town);
    const bool rivers = town.script_variable(por::EclAddress{0x4AA2}) != 0;
    constexpr unsigned columns = por::OverlandWorld::window_columns,
                       rows = por::OverlandWorld::rows;
    // Scripts 25-27 are the western, central and eastern windows; the central
    // window's first two columns and the eastern's first three lead west.
    const unsigned window = town.snapshot().script_id - 25;
    const int first_column = window == 1 ? 2 : window == 2 ? 3 : 0;
    const auto start_column = world.window_start[window];
    const auto open = [&](unsigned cx, unsigned cy)
    {
        const auto passage = por::overland_passage(world.at(start_column + cx, cy));
        return passage == por::OverlandPassage::open ||
               (rivers && passage == por::OverlandPassage::river);
    };
    // Breadth-first from the goal, so each square knows its step toward it.
    std::vector<int> distance(columns * rows, -1);
    std::queue<std::pair<unsigned, unsigned>> squares;
    distance[y * columns + x] = 0;
    squares.push({x, y});
    while (!squares.empty())
    {
        const auto [cx, cy] = squares.front();
        squares.pop();
        for (unsigned direction = 0; direction < 8; ++direction)
        {
            const int nx = int(cx) + por::directions::step_x[direction],
                      ny = int(cy) + por::directions::step_y[direction];
            if (nx < first_column || ny < 0 || nx >= int(columns) || ny >= int(rows) ||
                distance[ny * columns + nx] >= 0 || !open(unsigned(nx), unsigned(ny)) ||
                closed_sites.contains({(window + 25) * 100 + unsigned(nx), unsigned(ny)}))
            {
                continue;
            }
            distance[ny * columns + nx] = distance[cy * columns + cx] + 1;
            squares.push({unsigned(nx), unsigned(ny)});
        }
    }
    for (unsigned direction = 0; direction < 8; ++direction)
    {
        const int nx = int(from_x) + por::directions::step_x[direction],
                  ny = int(from_y) + por::directions::step_y[direction];
        if (nx >= 0 && ny >= 0 && nx < int(columns) && ny < int(rows) &&
            distance[ny * columns + nx] >= 0 &&
            distance[ny * columns + nx] < distance[from_y * columns + from_x])
        {
            return direction;
        }
    }
    return std::nullopt;
}

// Steps across the wilderness map toward (x,y) by a shortest way, until it
// arrives or `arrived` holds.
void travel_to(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party, unsigned x,
               unsigned y, const Answer &answer = peaceful,
               const std::function<bool()> &arrived = {})
{
    for (unsigned steps = 0; steps < 80; ++steps)
    {
        if (arrived && arrived())
        {
            return;
        }
        const auto &s = town.snapshot();
        // A roaming roll may lead into the grove or the huts on the way.
        if (!s.overland && s.area_id == 26 && s.script_id == 26)
        {
            leave_grove(town, party);
            continue;
        }
        if (!s.overland || (s.overland_x == x && s.overland_y == y))
        {
            return;
        }
        const auto heading = overland_heading(town, s.overland_x, s.overland_y, x, y);
        check(heading.has_value(), "The wilderness has a way to the destination");
        travel(town, party, *heading, answer);
    }
    throw std::runtime_error("The wilderness journey did not arrive");
}

// The Central Wilderness (docs/PROJECT-REFERENCE.md): the harbor's
// western boat to the wilderness map once Sokal Keep is freed, its view and a
// save there, the sea that stops a step, half a day a step, and the city's
// western edge, whose south entrance leads into the Cadorna Textile House.
void central_wilderness(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 6500, "test:wilderness-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 5)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AA7}, 255);
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"WEST"}));
    check(town.script_variable(por::EclAddress{0x4A01}) == 1,
          "Once Sokal Keep is freed, the harbor master sells passage west");
    walk_to(town, party, 15, 1, prefer({"STAY"}));
    const auto &s = town.snapshot();
    check(s.overland && s.script_id == 26 && s.overland_x == 7 && s.overland_y == 29,
          "The western boat lands the party on the wilderness map at (7,29)");
    const auto view = town.observe_view();
    check(view.width == 120 && view.height == 120,
          "The wilderness view shows the 5 x 5 squares around the party");
    const auto folder = scratch_folder("opengold-wilderness");
    const auto save = folder / "central-wilderness.ogs";
    write_campaign_file(save, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    const auto loaded = load_expedition(save, directory);
    check(loaded.town.snapshot().overland && loaded.town.snapshot().overland_x == 7 &&
              loaded.town.snapshot().overland_y == 29,
          "A save on the wilderness map loads back there");
    std::filesystem::remove_all(folder);
    const auto minutes = party->state().time_minutes;
    travel(town, party, 4);
    check(town.snapshot().overland_y == 29 && party->state().time_minutes == minutes,
          "The sea stops a step south, and no time passes");
    travel(town, party, 2);
    check(town.snapshot().overland_x == 8 && party->state().time_minutes == minutes + 720,
          "A step east takes half a day");
    // A roaming group met on the wilderness map is fought on a field grown
    // from the terrain.
    const auto fights = fights_started.size();
    for (unsigned n = 0; n < 200 && fights_started.size() == fights; ++n)
    {
        travel(town, party, n % 2 ? 4 : 0, prefer({"Fight"}));
        recover(town, party);
    }
    check(fights_started.size() == fights + 1 && last_encounter &&
              last_encounter->field.tiles.size() == 1250,
          "A wilderness group is fought on a wilderness battlefield");
    travel_to(town, party, 8, 28);
    // The grove and the ruined huts, about one wilderness step in 420: a
    // step's arrival rolls RANDOM 19 for a meeting (0 meets one) and then
    // RANDOM 20 for its kind (20 is the grove or the huts). The dice that
    // bring them are found on a copy of the script machine, then rolled.
    std::optional<std::uint32_t> grove;
    for (std::uint32_t seed = 1; seed < 100000 && !grove; ++seed)
    {
        auto dice = opengold::test::TourAccess::machine(town);
        dice.seed_random(seed);
        if (dice.engine_random(20) == 0 && dice.engine_random(21) == 20)
        {
            grove = seed;
        }
    }
    check(grove.has_value(), "Some dice lead to the grove or the huts");
    opengold::test::TourAccess::seed_dice(town, *grove);
    travel(town, party, 0, prefer({"ENTER", "INVESTIGATE"}));
    check(!town.snapshot().overland && town.snapshot().area_id == 26,
          "The grove or the huts are a 3D area of their own");
    leave_grove(town, party);
    check(town.snapshot().overland && town.snapshot().overland_x == 8 &&
              town.snapshot().overland_y == 27,
          "Leaving the grove or the huts returns the party to the wilderness map");
    travel_to(town, party, 11, 28, prefer({"SOUTH"}));
    check(town.snapshot().area_id == 2 && !town.snapshot().overland,
          "The city's western edge leads south into the Cadorna Textile House");
}

// Kovel Mansion (docs/PROJECT-REFERENCE.md), the thieves' guild on the
// city's northeast block: the harbor's boat to the bay and the city's eastern
// edge, a save in the mansion, a trap the Rogue disarms, the jail's thugs, the
// chase after the guild master, the ambush and the weapons' gas, the guild
// beaten so camps are safe, the cabinets opened with Knock and by force, and
// the way out north onto the wilderness map.
void play_kovel_mansion(Expedition &trip, const std::filesystem::path &directory)
{
    auto &[party, town] = trip;
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"BAY"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY", "NORTH"}));
    check(town.snapshot().area_id == 14 && !town.snapshot().overland &&
              town.snapshot().pose.x == 15 && town.snapshot().pose.y == 4,
          "The bay's boat and the city's eastern edge lead north into Kovel Mansion");
    const auto folder = scratch_folder("opengold-kovel");
    const auto save = folder / "kovel-mansion.ogs";
    write_campaign_file(save, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    check(load_expedition(save, directory).town.snapshot().area_id == 14,
          "A save in Kovel Mansion loads back there");
    std::filesystem::remove_all(folder);
    // While the guild stands its thieves break up every camp with slings, so
    // the party is healed between walks instead.
    check(route_camp(town, RestKind::long_rest), "Camp in the mansion");
    settle(town, party);
    check(town.snapshot().dialogue.find("THIEVES WITH SLINGS") != std::string::npos,
          "The guild's slingers break up a camp in the mansion");
    const auto fight_them = prefer({"Bash", "ATTACK HIM", "ATTACK", "DISARM TRAP", "YES"});
    const auto guild = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    // Every prompt the party answers, to check what the events said.
    std::string heard;
    const auto prowl = [&](unsigned x, unsigned y, const Answer &answer)
    {
        recover_for_route(trip);
        const Answer noting = [&](const por::TourSnapshot &s)
        {
            heard += s.dialogue + "\n";
            return answer(s);
        };
        walk_to(town, party, x, y, noting, true);
    };

    // The trap room at (4,3): with the Rogue the party may see the trap and
    // disarm it; either way it is spent.
    prowl(4, 3, fight_them);
    check(guild(0x4A05) == 1, "The trap at (4,3) is disarmed or sprung once");

    // The jail at (10,12): ten thugs beating an old thief.
    prowl(10, 12, fight_them);
    check((guild(0x4A48) & 2) != 0, "The jail's thugs are beaten and the old thief's papers taken");

    // The guild master's chase from (6,5).
    const auto killed = guild(0x4A45);
    prowl(6, 5, prefer({"Bash", "YES", "EAST", "ATTACK", "ATTACK HIM"}));
    check(guild(0x4A45) == killed + 1 &&
              heard.find("YOU HAVE CAUGHT ONE OF THE THIEVES") != std::string::npos,
          "The party chases the thieves through the mansion and fights the guild master");

    // The ambush at (8,13): fifteen thieves and three masters.
    prowl(8, 13, fight_them);
    check(guild(0x4A19) == 1, "The ambush is beaten");

    // The weapons at (3,4): taking some sets off the gas and more thieves.
    prowl(3, 4, prefer({"Bash", "TAKE SOME", "ATTACK", "ATTACK HIM", "YES"}));

    // The cabinets at (14,10): A is locked and opened with Knock, B is
    // smashed open, C may be trapped. On the way the thief at (7,3) is the
    // twenty-first beaten; the guild beaten, the party camps beside the
    // cabinets until the wizard can cast Knock, whatever fights came before.
    prowl(13, 10, fight_them);
    // A thief who slipped away is not beaten. More step out of nowhere, but
    // not twice on the same event: the party goes between two of its rooms.
    for (unsigned n = 0; n < 40 && guild(0x4A45) < 21; ++n)
    {
        prowl(8, n % 2 ? 3 : 12, fight_them);
    }
    prowl(13, 10, fight_them);
    check(guild(0x4A45) >= 21 && guild(0x4AB2) == 254,
          "With twenty-one thieves beaten the guild no longer troubles the party's camps");
    rest_until(
        town, party,
        [&]
        {
            return party->can_try_door(DoorMethod::knock);
        },
        "The wizard regains a slot for Knock by camping");
    std::set<std::string> examined;
    bool knocked = false;
    const auto cabinets = [&](const por::TourSnapshot &s) -> std::size_t
    {
        const auto has = [&](std::string_view label)
        {
            return std::find(s.choices.begin(), s.choices.end(), label) != s.choices.end();
        };
        if (has("CAST KNOCK"))
        {
            const auto label = knocked ? "BREAK" : "CAST KNOCK";
            knocked = true;
            return prefer({label})(s);
        }
        if (has("A") && has("LEAVE"))
        {
            for (const auto *label : {"A", "B", "C"})
            {
                if (examined.insert(label).second)
                {
                    return prefer({label})(s);
                }
            }
            return prefer({"LEAVE"})(s);
        }
        return fight_them(s);
    };
    const auto wealth = party->state().wealth;
    prowl(14, 10, cabinets);
    check(guild(0x4AEA) == 1 && guild(0x4AEB) == 1 && guild(0x4AEC) == 1,
          "The three cabinets are opened and emptied");
    check(knocked && heard.find("NO ONE IN THE PARTY HAS THE KNOCK SPELL") == std::string::npos,
          "The wizard casts Knock on cabinet A");
    const Purse cabinet_money{0, 1500, 0, 1800, 0, 0, 0};
    check(party->state().wealth[std::size_t(Coin::gold)] >=
              wealth[std::size_t(Coin::gold)] + gold_value(cabinet_money, party->coin_rates()),
          "Cabinets B and C pay the combined value of their silver and gold in GP");

    // North off the map: the wilderness at the city's northern edge.
    const auto north = edge_opening(town.map(), town.snapshot().pose, 0);
    walk_to(town, party, north.x, north.y, fight_them);
    step(town, party, 0, prefer({"LEAVE"}));
    check(town.snapshot().overland && town.snapshot().overland_x == 13 &&
              town.snapshot().overland_y == 26,
          "Kovel Mansion's north edge leads onto the wilderness map");
}

void kovel_mansion(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->recruit("test:kovel-rogue", character("Sly", 7, "rogue"));
    party->recruit("test:knock-wizard", knock_wizard());
    party->award_experience(8 * 6500, "test:kovel-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 5)
        {
            auto choice = party->default_advancement(id);
            party->advance(id, choice);
            keep_rest_choices(*party);
        }
    }
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AA7}, 255);
    play_kovel_mansion(trip, directory);
}

// The Temple of Bane (docs/PROJECT-REFERENCE.md): City Hall's summons to
// Tyr's bishop, Dirten joining, the bay's boat and the city's eastern edge
// south into the street before the orcs' mansion, the mansion's orcs, the
// goblin slaves let go, the temple's guards, its three trapdoors found by
// searching, the horde and its half-orc cleric, and Dirten staying behind.
void play_temple_of_bane(Expedition &trip, const std::filesystem::path &directory)
{
    auto &[party, town] = trip;
    visit_city_hall_clerk(town, party);
    check(town.script_variable(por::EclAddress{0x4A9B}) == 254,
          "City Hall summons the party to Tyr's bishop");
    walk_to(town, party, 10, 5, prefer({"YES"}));
    const auto &slots = party->state().slots;
    const auto joined =
        std::find_if(slots.begin(), slots.end(),
                     [&](MemberId id)
                     {
                         return id && party->member(id).npc_source == "por:MON3CHA:107";
                     });
    check(joined != slots.end(), "Dirten joins the party at the bishop's request");
    const auto dirten = *joined;
    if (earned_campaign)
    {
        // Like a player preparing a newly recruited companion, ready the
        // weapon and armor he actually brought, using ordinary equipment actions.
        std::vector<std::uint64_t> gear;
        const auto &companion = party->member(dirten);
        for (const auto &item : companion.character.inventory().items())
        {
            const auto slot = party->rule_module().equipment_info(item.definition_id).slot;
            if ((slot == rules::EquipmentSlot::weapon || slot == rules::EquipmentSlot::armor) &&
                std::ranges::find(companion.equipped, item.id) == companion.equipped.end())
            {
                gear.push_back(item.id);
            }
        }
        for (const auto item : gear)
        {
            (void)party->equip(dirten, item);
        }
    }
    const auto &sheet = party->member(dirten).character.sheet();
    check(sheet.name == "Dirten" && sheet.level == 5 && sheet.character_class == "Cleric" &&
              sheet.scores[rules::Ability::strength] == 10 &&
              sheet.scores[rules::Ability::dexterity] == 10 &&
              sheet.scores[rules::Ability::constitution] == 9 &&
              sheet.scores[rules::Ability::intelligence] == 15 &&
              sheet.scores[rules::Ability::wisdom] == 16 &&
              sheet.scores[rules::Ability::charisma] == 15 &&
              party->member(dirten).equipped.size() == 2,
          "Dirten is a level-5 Cleric with his record's scores, his mace and armor on");

    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"BAY"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1,
         earned_campaign ? prefer({"STAY", "SOUTH", "Fight"}) : prefer({"STAY", "SOUTH"}));
    // A roaming encounter immediately after arrival may move an earned
    // party that fled; the actual transition still must reach the temple street.
    check(town.snapshot().area_id == 31 &&
              (earned_campaign || (town.snapshot().pose.x == 15 && town.snapshot().pose.y == 4)),
          "The city's eastern edge leads south into the street before the Temple of Bane");
    const auto folder = scratch_folder("opengold-temple");
    const auto save = folder / "temple-of-bane.ogs";
    write_campaign_file(save, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    check(load_expedition(save, directory).town.snapshot().area_id == 31,
          "A save before the Temple of Bane loads back there");
    std::filesystem::remove_all(folder);

    const auto temple = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    const auto fight_them = prefer({"Bash", "ATTACK", "COMBAT", "Fight", "SEARCH THE BEDS",
                                    "LET THEM GO", "OPEN TRAPDOOR", "DESTROY ALTAR", "YES"});
    const auto prowl = [&](unsigned x, unsigned y)
    {
        recover_for_route(trip);
        walk_to(town, party, x, y, fight_them, true);
    };
    // The orcs' mansion, entered from the south.
    prowl(10, 9);
    check(temple(0x4AA8) == 254, "The mansion's orcs are beaten");
    prowl(6, 8);
    check((temple(0x4A2E) & 16) != 0, "The six orcs and their ogre are beaten");
    prowl(14, 8);
    check((temple(0x4A2E) & 32) != 0, "The goblin slaves are let go");

    // West into the temple's block, to its doors.
    prowl(0, 4);
    step(town, party, 3, fight_them);
    check(town.snapshot().area_id == 24, "The street's west edge leads to the temple's block");
    prowl(2, 7);
    check(temple(0x4A0F) == 1, "The temple's guards are beaten");

    // The three trapdoors inside, found by searching.
    for (const auto &[x, y, bit] : std::array<std::tuple<unsigned, unsigned, unsigned>, 3>{
             {{5, 5, 1}, {9, 12, 2}, {12, 9, 4}}})
    {
        prowl(x, y);
        check(look_until(
                  town, party,
                  [&]
                  {
                      return (temple(0x4A2D) & bit) != 0;
                  },
                  fight_them),
              "Searching finds a trapdoor's treasure");
    }
    check(temple(0x4ABD) == 254, "The horde and its half-orc cleric are beaten");
    check(std::find(slots.begin(), slots.end(), dirten) == slots.end(),
          "Dirten stays behind at the cleansed temple");
}

void temple_of_bane(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 6500, "test:temple-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 5)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    // City Hall's clerk names three commissions at most, the bishop's sixth:
    // the party stands in for one that has finished the five before it (the
    // Slums, Sokal Keep, the books, the auction and Cadorna's commission).
    for (const auto done : {0x4ABB, 0x4AA7, 0x4AC2, 0x4AB0, 0x4A97})
    {
        opengold::test::TourAccess::set_variable(town, por::EclAddress{std::uint16_t(done)}, 255);
    }
    play_temple_of_bane(trip, directory);
}

// The nomad camp (docs/PROJECT-REFERENCE.md), north of the city: entered
// from the wilderness map, the nomads met in peace, the headman's feast and
// a night's lodging, the party staying to fight the kobolds, and the
// headman's reward.
void play_nomad_camp(Expedition &trip)
{
    auto &[party, town] = trip;
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"WEST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    travel_to(town, party, 12, 11, prefer({"ENTER"}));
    check(town.snapshot().area_id == 17 && !town.snapshot().overland,
          "The nomads' camp is a 3D area of its own");
    // Steps take the original's minute: the party rests at the camp's edge
    // to meet the headman in the morning, before hour 14, when the feast
    // is that night (ECL7:17 0xA422).
    rest_until(
        town, party,
        [&]
        {
            const auto hour = town.script_variable(por::EclAddress{0x49C9});
            return hour >= 6 && hour < 12;
        },
        "The party rests at the camp's edge until morning");
    keep_rest_choices(*party);
    // The nomads are met in peace; the kobolds are fought.
    const Answer guest = [](const por::TourSnapshot &s)
    {
        if (s.dialogue.find("THE NOMADS WAIT") != std::string::npos)
        {
            return prefer({"Parley"})(s);
        }
        return prefer({"YES", "STAY AND FIGHT", "DESTROY THE KOBOLDS", "Fight"})(s);
    };
    walk_to(town, party, 8, 8, guest, false, false, "0",
            [&] { return town.snapshot().camp_offered; });
    const auto nomads = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    // From hour 14 the headman's feast is tomorrow: he lodges the party first
    // (ECL7:17 0xA422), and the feast follows in the morning.
    if (town.script_variable(por::EclAddress{0x49C9}) != 18)
    {
        rest_until(
            town, party,
            [&]
            {
                return town.snapshot().camp_offered &&
                       town.script_variable(por::EclAddress{0x49C9}) == 18;
            },
            "The feast comes the next day");
    }
    check(town.snapshot().camp_offered && (nomads(0x4A7C) & 1) != 0 &&
              town.script_variable(por::EclAddress{0x49C9}) == 18,
          "After the headman's feast, which lasts until evening, the nomads lodge the party "
          "and offer a night's rest");
    // An interrupted rest brings no midnight; the party lies down again.
    for (unsigned tries = 0; tries < 10 && nomads(0x4A7D) != 3; ++tries)
    {
        check(route_camp(town, RestKind::long_rest), "Camp in the nomads' lodging");
        settle(town, party, guest);
    }
    check(nomads(0x4A7D) == 3 && town.script_variable(por::EclAddress{0x49C9}) == 0,
          "At midnight the headman asks the party to stay against the kobolds, and it stays");
    rest_until(town, party, [&] { return nomads(0x4A7E) > 0; },
               "The kobolds attack the next evening");
    const auto gold = coins(party->state().wealth, Coin::gold);
    const auto enemies_before = enemies_fought.size(), allies_before = allies_fought.size();
    for (unsigned n = 0; n < 10 && !(nomads(0x4A7C) & 8) && !town.snapshot().overland; ++n)
    {
        heal(*party);
        // The last phase's fight may end the walk: the nomads send the party out.
        walk_to(town, party, 9, n % 2 ? 12 : 10, guest, false, false, "0",
                [&]
                {
                    return town.snapshot().overland;
                });
    }
    // The party's NPCs take their shares of the fight's coins, the reward
    // among them (npc_takings; the owner, 2026-12-20).
    unsigned taken = 0;
    for (const auto &taking : npc_takings(*party, {0, 0, 0, 8000, 0, 0, 0},
                                          [](const PartyMember &)
                                          {
                                              return 0U;
                                          }))
    {
        taken += taking.coins[3];
    }
    check((nomads(0x4A7C) & 8) != 0 &&
              coins(party->state().wealth, Coin::gold) >= gold + 8000 - taken,
          "With the kobolds broken the shaman pays the promised reward");
    // The script puts the nomads, and at the last Hassad and his guards, on
    // the party's side (ECL7:17 0x9A74).
    const std::vector<std::string> wave_enemies(enemies_fought.begin() + enemies_before,
                                                enemies_fought.end()),
        wave_allies(allies_fought.begin() + allies_before, allies_fought.end());
    const auto has = [](const std::vector<std::string> &fought, std::string_view definition)
    {
        return std::ranges::find(fought, definition) != fought.end();
    };
    check(has(wave_allies, "hassad") && has(wave_allies, "nomad-guard") &&
              has(wave_allies, "wilderness-bandit") && !has(wave_enemies, "hassad") &&
              !has(wave_enemies, "nomad-guard") && !has(wave_enemies, "wilderness-bandit"),
          "The nomads, Hassad and his guards fight beside the party against the kobolds");
    check(town.snapshot().overland && town.snapshot().overland_x == 12 &&
              town.snapshot().overland_y == 11,
          "The nomads send the party back out onto the wilderness map");
}

void nomad_camp(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 6500, "test:nomad-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 5)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AA7}, 255);
    play_nomad_camp(trip);
}

// The Pyramid (docs/PROJECT-REFERENCE.md), in the poisoned valley west of the
// camp: the rowboat in the reeds and the secret door, the souls Yarash keeps,
// the teleporters into his laboratories, the password, the pumping room's
// slaves, the fountain's equipment destroyed, Yarash beaten, and the valley
// healing.
void play_pyramid(Expedition &trip)
{
    auto &[party, town] = trip;
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"WEST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    travel_to(town, party, 6, 14, prefer({"YES", "ENTER"}));
    check(town.snapshot().area_id == 22 && !town.snapshot().overland,
          "The rowboat in the reeds and the secret door lead into the Pyramid");
    // Every prompt the party answers, to check what the events said; the
    // souls Yarash keeps are met in peace where they allow it.
    std::string heard;
    const Answer noting = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"Parley", "YES", "Fight"})(s);
    };
    const auto at = [&](unsigned area, unsigned x, unsigned y)
    {
        const auto &s = town.snapshot();
        return s.area_id == area && s.pose.x == x && s.pose.y == y;
    };
    const auto walk = [&](unsigned x, unsigned y, const Answer &answer,
                          const std::function<bool()> &arrived, std::string_view typed = "0")
    {
        heal(*party);
        walk_to(town, party, x, y, answer, true, false, typed, arrived);
    };
    // The prison of souls: the teleporters at (14,8) and (14,9), then the
    // passage at (6,1) into the laboratories.
    walk(14, 8, noting, [&] { return at(22, 5, 11); });
    check(at(22, 5, 11), "The teleporter at (14,8) sends the party to (5,11)");
    walk(14, 9, noting, [&] { return at(22, 0, 0); });
    check(at(22, 0, 0), "The teleporter at (14,9) sends the party to (0,0)");
    walk(6, 1, noting, [&] { return town.snapshot().area_id == 23; });
    check(at(23, 0, 12), "The passage at (6,1) leads into Yarash's laboratories");
    // The rocks send the party on by a flag's parity (0x4A4D bit 1); in
    // Search mode a rock is noticed first (a strange tingle), and one may be
    // thrown to flip the flag.
    bool thrown = true;
    const Answer rock = [&](const por::TourSnapshot &s)
    {
        if (std::find(s.choices.begin(), s.choices.end(), "THROW A ROCK") != s.choices.end())
        {
            heard += s.dialogue + "\n";
            const auto choice = prefer({thrown ? "MOVE ON" : "THROW A ROCK"})(s);
            thrown = true;
            return choice;
        }
        return noting(s);
    };
    route_set_searching(town, true);
    walk(15, 12, rock, [&] { return town.snapshot().area_id == 23 && town.snapshot().pose.y < 8; });
    check(heard.find("STRANGE TINGLE") != std::string::npos && at(23, 11, 3),
          "In Search mode the rocks at (15,12) are noticed; moving on sends the party to (11,3)");
    thrown = false;
    walk(12, 3, rock, [&] { return at(23, 0, 4); });
    check(at(23, 0, 4), "A rock thrown at (12,3) flips the rocks: they send the party to (0,4)");
    thrown = false;
    walk(0, 2, rock, [&] { return at(23, 0, 0); });
    check(at(23, 0, 0), "A rock thrown at (0,2) sends the party to (0,0)");
    route_set_searching(town, false);
    // The password door, read from dwarvish runes, the fountain, and Yarash.
    walk(1, 1, noting, [] { return false; }, "NOKNOK");
    check(heard.find("SIX DWARVISH RUNES") != std::string::npos &&
              heard.find("NOKNOK") != std::string::npos,
          "The door's six dwarvish runes read NOKNOK, the password");
    walk(2, 1, prefer({"DESTROY THE EQUIPMENT"}), [] { return false; });
    check(town.script_variable(por::EclAddress{0x4AB3}) == 254,
          "The fountain's equipment is destroyed");
    walk(4, 1, prefer({"Bash", "Fight"}), [] { return false; });
    check((town.script_variable(por::EclAddress{0x4A52}) & 4) != 0, "Yarash is beaten");
    walk(6, 1, noting, [] { return false; });
    check(look_until(town, party,
                     [&] { return (town.script_variable(por::EclAddress{0x4A52}) & 128) != 0; },
                     noting),
          "Searching Yarash's desk finds his papers");
    // The pumping room's three chained lizard men, met nicely, are freed and
    // tell of their tribe in the swamp (0x4A52 bit 1).
    const Answer nicely = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"Parley", "Advance", "NICE"})(s);
    };
    walk(5, 4, nicely,
         [&]
         {
             return (town.script_variable(por::EclAddress{0x4A52}) & 1) != 0;
         });
    check((town.script_variable(por::EclAddress{0x4A52}) & 1) != 0 &&
              heard.find("ENTRY 35") != std::string::npos,
          "The pumping room's lizard men are freed and tell of their tribe");
    // The dial's teleporter back to the prison, by way of the desk, and its
    // north door out.
    walk(6, 1, noting,
         []
         {
             return false;
         });
    walk(6, 0, noting, [&] { return town.snapshot().area_id == 22; });
    check(at(22, 15, 8), "The dial's teleporter returns the party to the prison of souls");
    walk(15, 0, noting, [] { return false; });
    face(town, party, 0);
    check(look_until(town, party,
                     [&] { return (town.script_variable(por::EclAddress{0x4A4B}) & 1) != 0; },
                     noting),
          "Searching finds the prison's north door");
    route_explore(town, por::ExplorationCommand::forward);
    settle(town, party, noting);
    check(town.snapshot().overland && town.script_variable(por::EclAddress{0x4AA2}) == 255 &&
              heard.find("BEGINNING TO RECOVER") != std::string::npos,
          "Leaving the Pyramid, the valley begins to heal and its rivers open");
    // The original's Yarash ending recolors the valley's tiles, by START.EXE's
    // two lists: Black to Blue and Light Gray to Green, then Light Gray alone.
    const auto &world = opengold::test::TourAccess::overland_world(town);
    const auto &plain = opengold::test::TourAccess::overland_tiles(town, false),
               &healed = opengold::test::TourAccess::overland_tiles(town, true);
    check(world.healing.size() == 2 && world.healing[0].tiles.size() == 11 &&
              world.healing[1].tiles.size() == 18 && world.healing[0].to[0] == 1 &&
              world.healing[0].to[7] == 2 && world.healing[1].to[0] == 0,
          "START.EXE gives the valley's two recolorings");
    check(healed.size() == plain.size() && healed[101].rgba != plain[101].rgba &&
              healed[86].rgba != plain[86].rgba && healed[0].rgba == plain[0].rgba,
          "The healed valley's tiles take their new colors and the rest keep theirs");
}

void pyramid(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 14000, "test:pyramid-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 6)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AA7}, 255);
    play_pyramid(trip);
}

// Explores a wilderness window's cave from the square it entered on, its way
// out (`stay` declines it, `leave` takes it): the farthest room reachable
// from the entrance, then back out onto the wilderness map.
void explore_cave(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
                  const char *stay, const char *leave)
{
    const auto entrance = town.snapshot().pose;
    std::optional<std::pair<unsigned, unsigned>> room;
    for (unsigned y = 0; y < 16; ++y)
    {
        for (unsigned x = 0; x < 16; ++x)
        {
            const auto &cell = town.map().at(x, y);
            if (cell.event_number() != 0 && (x != entrance.x || y != entrance.y) &&
                reachable(town.map(), entrance, x, y))
            {
                room = {x, y};
            }
        }
    }
    check(room.has_value(), "The cave has a room to explore");
    heal(*party);
    walk_to(town, party, room->first, room->second, prefer({"Fight", "ATTACK", "APPROACH", stay}),
            true);
    heal(*party);
    walk_to(town, party, entrance.x, entrance.y,
            prefer({"Fight", "ATTACK", "APPROACH", leave}), true, false, "0",
            [&] { return town.snapshot().overland; });
}

// The western wilderness (docs/PROJECT-REFERENCE.md): stepping west
// off the central window, the anhkhegs, the dark cave a roaming roll finds,
// and the way back east; its sites are western_sites's.
void western_wilderness(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 14000, "test:west-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 6)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    // The party stands in for one City Hall sent to rescue the Bivant heir
    // from the Buccaneers (0x4A8C) and with a message for the Zhentil keep
    // (0x4A98).
    for (const auto commission : {0x4AA7, 0x4A8C, 0x4A98})
    {
        opengold::test::TourAccess::set_variable(town, por::EclAddress{std::uint16_t(commission)},
                                                 255);
    }
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"WEST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    std::string heard;
    const Answer noting = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"Parley", "YES", "Fight", "ENTER", "ENTER CAVE", "STAY", "LEAVE CAVE"})(s);
    };
    // A square of the central window's second column with open ground west.
    const auto &world = opengold::test::TourAccess::overland_world(town);
    std::optional<unsigned> crossing;
    for (unsigned y = 35; y > 0 && !crossing; --y)
    {
        if (por::overland_passage(world.at(14, y)) == por::OverlandPassage::open &&
            por::overland_passage(world.at(15, y)) == por::OverlandPassage::open &&
            overland_heading(town, 7, 29, 2, y))
        {
            crossing = y;
        }
    }
    check(crossing.has_value(), "The central window has a way west");
    travel_to(town, party, 2, *crossing, noting);
    travel(town, party, 6, noting);
    check(town.snapshot().script_id == 25 && town.snapshot().overland &&
              town.snapshot().overland_x == 14 && town.snapshot().overland_y == *crossing,
          "Stepping west off the central window enters the western wilderness");
    // The Buccaneers' base, the Zhentil outpost and the dragon's cave have a
    // test of their own (western_sites); this one's routes keep clear of them.
    for (const auto &[x, y] : std::array<std::pair<unsigned, unsigned>, 3>{{{12, 31}, {3, 32}, {10, 9}}})
    {
        closed_sites.insert({town.snapshot().script_id * 100 + x, y});
    }
    // The anhkhegs at (8,24).
    heal(*party);
    const auto fights = fights_started.size();
    travel_to(town, party, 8, 24, noting);
    check(town.script_variable(por::EclAddress{0x4A0F}) == 1 && fights_started.size() > fights,
          "Two anhkhegs erupt at (8,24) and are beaten");
    // The dark cave, about one step in 420, as the central window's grove.
    std::optional<std::uint32_t> cave;
    for (std::uint32_t seed = 1; seed < 100000 && !cave; ++seed)
    {
        auto dice = opengold::test::TourAccess::machine(town);
        dice.seed_random(seed);
        if (dice.engine_random(20) == 0 && dice.engine_random(21) == 20)
        {
            cave = seed;
        }
    }
    check(cave.has_value(), "Some dice lead to the dark cave");
    opengold::test::TourAccess::seed_dice(town, *cave);
    travel(town, party, 0, prefer({"ENTER", "STAY IN"}));
    check(!town.snapshot().overland && town.snapshot().area_id == 25,
          "A roaming roll finds the dark cave, a 3D area of its own");
    explore_cave(town, party, "STAY IN", "LEAVE CAVE");
    check(town.snapshot().overland && town.snapshot().script_id == 25,
          "The dark cave's passage leads back outside");
    // Back east into the central window.
    std::optional<unsigned> east;
    for (unsigned y = 35; y > 0 && !east; --y)
    {
        if (por::overland_passage(world.at(15, y)) == por::OverlandPassage::open &&
            por::overland_passage(world.at(16, y)) == por::OverlandPassage::open &&
            overland_heading(town, town.snapshot().overland_x, town.snapshot().overland_y, 15, y))
        {
            east = y;
        }
    }
    check(east.has_value(), "The western window has a way east");
    travel_to(town, party, 15, *east, noting);
    travel(town, party, 2, noting);
    check(town.snapshot().script_id == 26 && town.snapshot().overland &&
              town.snapshot().overland_x == 3,
          "Stepping east off the western window returns to the central wilderness");
    for (const auto &[x, y] : std::array<std::pair<unsigned, unsigned>, 3>{{{12, 31}, {3, 32}, {10, 9}}})
    {
        closed_sites.erase({2500 + x, y});
    }
}

// The eastern wilderness (docs/PROJECT-REFERENCE.md): the harbor's
// eastern boat, a kobold horde, the wyverns' cave a roaming
// roll finds, and the boat home to New Phlan.
void eastern_wilderness(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 14000, "test:east-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 6)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AA7}, 255);
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"EAST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    check(town.snapshot().script_id == 27 && town.snapshot().overland &&
              town.snapshot().overland_x == 9 && town.snapshot().overland_y == 29,
          "The harbor's eastern boat lands the party on the eastern wilderness at (9,29)");
    std::string heard;
    const Answer noting = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"Parley", "YES", "Fight", "ENTER", "SMALL", "LEAVE CAVE"})(s);
    };
    // The kobold horde near the caves, met on the way there or now.
    heal(*party);
    const auto horde_beaten = [&] { return town.script_variable(por::EclAddress{0x4A11}) == 255; };
    travel_to(town, party, 7, 14, noting, horde_beaten);
    check(horde_beaten(), "A screaming horde of kobolds attacks near their caves and is beaten");
    // The wyverns' cave, about one step in 420.
    std::optional<std::uint32_t> cave;
    for (std::uint32_t seed = 1; seed < 100000 && !cave; ++seed)
    {
        auto dice = opengold::test::TourAccess::machine(town);
        dice.seed_random(seed);
        if (dice.engine_random(20) == 0 && dice.engine_random(21) == 20)
        {
            cave = seed;
        }
    }
    check(cave.has_value(), "Some dice lead to the wyverns' cave");
    heal(*party);
    // A step onto open ground next to the party, so the step rolls.
    const auto &world = opengold::test::TourAccess::overland_world(town);
    std::optional<unsigned> open_step;
    for (unsigned direction = 0; direction < 8 && !open_step; ++direction)
    {
        const int nx = int(town.snapshot().overland_x) + por::directions::step_x[direction],
                  ny = int(town.snapshot().overland_y) + por::directions::step_y[direction];
        if (nx >= 3 && nx < 16 && ny >= 0 && ny < 36 &&
            !closed_sites.contains({2700 + unsigned(nx), unsigned(ny)}) &&
            por::overland_passage(world.at(world.window_start[2] + nx, ny)) ==
                por::OverlandPassage::open)
        {
            open_step = direction;
        }
    }
    check(open_step.has_value(), "The party can step onto open ground");
    opengold::test::TourAccess::seed_dice(town, *cave);
    travel(town, party, *open_step, prefer({"ENTER", "STAY"}));
    check(!town.snapshot().overland && town.snapshot().area_id == 27,
          "A roaming roll finds the wyverns' cave, a 3D area of its own");
    explore_cave(town, party, "STAY", "LEAVE");
    check(town.snapshot().overland && town.snapshot().script_id == 27,
          "The wyverns' cave leads back outside");
    // The boat home.
    heal(*party);
    travel_to(town, party, 9, 29, prefer({"TAKE BOAT"}),
              [&] { return !town.snapshot().overland; });
    check(town.snapshot().area_id == 0 && town.snapshot().script_id == 0,
          "The eastern wilderness's boat returns the party to New Phlan");
}

// The kobold caves (docs/PROJECT-REFERENCE.md), by the eastern
// wilderness: the small cave, the king's hall and his envoys, Princess
// Fatima, the efreeti in the brass bottle, the wyvern, the king's end and
// the community's wealth, and the way out with Fatima taking her leave.
void play_kobold_caves(Expedition &trip)
{
    auto &[party, town] = trip;
    check(!town.position_hidden(), "New Phlan shows the party's coordinates");
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"EAST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    std::string heard;
    // The party answers to stay, to parley where offered, to fight where met,
    // and declines to be the vampires the efreeti seeks.
    const Answer noting = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        if (s.dialogue.find("WANT TO LEAVE") != std::string::npos ||
            s.dialogue.find("VAMPIRES") != std::string::npos)
        {
            return prefer({"NO"})(s);
        }
        return prefer({"Bash", "SMALL", "Fight", "FIGHT", "YES", "AGREE", "FOLLOW", "PULL IT OUT",
                       "GIVE IT WATER", "DISARM IT"})(s);
    };
    travel_to(town, party, 6, 15, noting, [&] { return !town.snapshot().overland; });
    check(town.snapshot().area_id == 13 && town.snapshot().pose.x == 6 &&
              town.snapshot().pose.y == 15,
          "The small cave by the eastern wilderness leads into the kobold caves");
    // The caves' script keeps the party lost (ECL8:13 0x9922 sets 49FBh).
    check(town.position_hidden(), "The kobold caves hide the party's coordinates and the area map");
    const auto kobolds = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    const auto wealth = party->state().wealth;
    // The king's hall, by way of the pool, the truce and the wyvern.
    recover_for_route(trip);
    walk_to(town, party, 5, 3, noting, true);
    check(heard.find("FALLS INTO A POOL OF WATER") != std::string::npos &&
              party->state().wealth != wealth,
          "A member falls into the pool and the party loses that member's share of its money");
    check(heard.find("I AM TO ESCORT YOU TO OUR TREASURE") != std::string::npos &&
              kobolds(0x4A8E) == 1,
          "The truce kobold leads the party past its traps to the wyvern, which is beaten");
    check(kobolds(0x4A8D) == 4, "The king's horde and envoys are beaten, and the king escapes");
    for (const auto &[x, y] : std::array<std::pair<unsigned, unsigned>, 5>{
             {{1, 3}, {7, 0}, {10, 1}, {13, 1}, {14, 6}}})
    {
        recover_for_route(trip);
        walk_to(town, party, x, y, noting, true);
    }
    const auto &slots = party->state().slots;
    const auto joined = std::find_if(slots.begin(), slots.end(),
                                     [&](MemberId id)
                                     {
                                         return id &&
                                                party->member(id).npc_source == "por:MON8CHA:104";
                                     });
    check(joined != slots.end(), "Princess Fatima joins the party");
    const auto fatima_id = *joined;
    const auto &fatima = party->member(fatima_id);
    check(fatima.character.sheet().level == 4 &&
              fatima.character.sheet().scores[rules::Ability::strength] == 18 &&
              fatima.character.sheet().scores[rules::Ability::dexterity] == 18 &&
              fatima.character.sheet().scores[rules::Ability::constitution] == 16 &&
              fatima.equipped.size() == 3,
          "Fatima is a level-4 Fighter with her record's scores, her sword, armor and shield on");
    check(kobolds(0x4AB6) == 254 && kobolds(0x4A8D) == 7 && kobolds(0x4A8E) == 2,
          "The king dies in his own pit, and the community's wealth and the wyvern's are taken");
    // The brass bottle, found by searching.
    recover_for_route(trip);
    walk_to(town, party, 12, 0, noting, true);
    check(look_until(town, party, [&] { return kobolds(0x4AD3) != 0; }, noting, 5) &&
              heard.find("EFREETI SAMIR AHWAHL") != std::string::npos,
          "Searching finds the brass bottle, whose efreeti returns to it");
    // The way out, where Fatima takes her leave.
    recover_for_route(trip);
    walk_to(town, party, 6, 15, prefer({"Bash", "Fight", "YES"}), true, false, "0",
            [&] { return town.snapshot().overland; });
    check(town.snapshot().overland && town.snapshot().script_id == 27 &&
              std::find(slots.begin(), slots.end(), fatima_id) == slots.end(),
          "Leaving the caves, Fatima goes her own way");
}

void kobold_caves(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 23000, "test:kobold-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 7)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AA7}, 255);
    const auto fights_before = script_to_hit_fights;
    play_kobold_caves(trip);
    // The narrow caves' fights make the kobolds 2 better to hit and the party
    // 2 worse (ECL8:13 0x9D2F, 0x9DF2, 0xB3FA).
    check(script_to_hit_fights > fights_before,
          "A narrow cave's fight takes the script's to-hit cells");
}

// The lizard men's keep (docs/PROJECT-REFERENCE.md), the ruined castle in
// the eastern wilderness's quicksand: the old lizard man and his champion's
// duel, the flooded lower level and a pool's lizard men, and the way out.
void play_lizard_keep(Expedition &trip)
{
    auto &[party, town] = trip;
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"EAST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    std::string heard;
    // The party parleys with the old lizard man, fights what attacks it, and
    // dives into the pools and climbs the stairs it finds.
    const Answer noting = [&](const por::TourSnapshot &s) -> std::size_t
    {
        heard += s.dialogue + "\n";
        if (s.dialogue.find("PATIENTLY") != std::string::npos)
        {
            return prefer({"Parley"})(s);
        }
        // The old lizard man asks again until his champion is one of the living.
        if (s.choosing_member)
        {
            check(s.dialogue.find("WHO WILL BE MY CHAMPION?") != std::string::npos,
                  "The old lizard man's question is on screen while the party chooses");
            std::size_t choice = 0;
            for (const auto id : party->state().slots)
            {
                if (id && !party->member(id).vitals.dead)
                {
                    return choice;
                }
                choice += id ? 1 : 0;
            }
        }
        return prefer({"ENTER", "Bash", "Fight", "YES"})(s);
    };
    travel_to(town, party, 11, 8, noting,
              [&]
              {
                  return !town.snapshot().overland;
              });
    check(town.snapshot().area_id == 16 && town.snapshot().pose.x == 8 &&
              town.snapshot().pose.y == 14,
          "The drawbridge over the quicksand leads into the lizard men's keep");
    // The old lizard man waits at one of three places on the first level.
    const auto story_told = [&]
    {
        return heard.find("WILL NOT JOIN TYRANTHRAXUS") != std::string::npos;
    };
    for (const auto &[x, y] : std::array<std::pair<unsigned, unsigned>, 8>{
             {{4, 3}, {3, 7}, {10, 4}, {5, 12}, {6, 6}, {9, 6}, {7, 9}, {15, 4}}})
    {
        if (story_told())
        {
            break;
        }
        heal(*party);
        walk_to(town, party, x, y, noting, true, false, "SAVIOR", story_told);
    }
    check(story_told() && heard.find("DO YOU REALLY MEAN SAVIOR") != std::string::npos &&
              town.script_variable(por::EclAddress{0x4A60}) == 255,
          "The old lizard man knows the friend-word SAVIOR, and his champion beats Drythh");
    // The keep's script bans magic as the party enters (ECL8:16 0x9BEE): no
    // spell outside a fight, and none in its fights.
    bool refused = false;
    try
    {
        town.cast_outside_combat(party->state().slots[0], party->state().slots[0], "cure_wounds");
    }
    catch (const std::exception &e)
    {
        refused = std::string_view(e.what()) == "No one can cast spells in this area";
    }
    check(town.magic_barred() && refused && last_encounter && last_encounter->no_magic,
          "No one casts a spell in the lizard men's keep, in its fights or out of them");
    // The stairs down to the flooded lower level, and one of its pools.
    heal(*party);
    walk_to(town, party, 9, 8, noting, true, false, "0",
            [&]
            {
                return town.snapshot().area_id == 30;
            });
    check(town.snapshot().area_id == 30, "Stairs lead down to the keep's flooded lower level");
    heal(*party);
    walk_to(town, party, 9, 6, noting, true);
    check(heard.find("YOU DIVE INTO THE POOL") != std::string::npos &&
              heard.find("THROW JAVELINS") != std::string::npos &&
              heard.find("\nA javelin ") != std::string::npos,
          "The lower level's pools hide lizard men, who throw javelins at divers");
    // Back up, and out by the drawbridge.
    heal(*party);
    walk_to(town, party, 10, 8, noting, true);
    face(town, party, 0);
    route_explore(town, por::ExplorationCommand::forward);
    // Up the stairs, then not straight back down them.
    settle(town, party,
           [&](const por::TourSnapshot &s)
           {
               return s.dialogue.find("LEADING DOWN") != std::string::npos ? prefer({"NO"})(s)
                                                                           : noting(s);
           });
    check(town.snapshot().area_id == 16, "The tunnel slopes back up to the first level");
    heal(*party);
    walk_to(town, party, 8, 15, noting, true);
    face(town, party, 2);
    route_explore(town, por::ExplorationCommand::forward);
    settle(town, party, prefer({"LEAVE"}));
    check(town.snapshot().overland && town.snapshot().script_id == 27,
          "The drawbridge leads back out to the eastern wilderness");
    check(!town.magic_barred(), "Out of the keep, magic works again");
}

void lizard_keep(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 23000, "test:lizard-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 7)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    // The party stands in for one that freed the Pyramid's chained lizard
    // men (0x4A52 bit 1), who told it their tribe's friend-word.
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AA7}, 255);
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4A52}, 1);
    play_lizard_keep(trip);
}

// Drives the trader's wagon from New Phlan by way of Podol Plaza's north edge
// through Stojanow Gate, the toll paid, onto its north side. Every prompt the
// party meets is added to `heard`.
void drive_through_stojanow_gate(Expedition &trip, std::string &heard)
{
    auto &[party, town] = trip;
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"WEST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    travel_to(town, party, 11, 28, prefer({"NORTH"}), [&] { return !town.snapshot().overland; });
    check(town.snapshot().area_id == 18, "The city's west edge leads into Podol Plaza");
    walk_to(town, party, 4, 0, peaceful);
    step(town, party, 0, peaceful);
    check(town.snapshot().area_id == 9, "Podol Plaza's north edge leads to Stojanow Gate");
    // The wagon driver sells his wagon and warns of the bugbears; the toll
    // paid, the gate opens and the party drives through to the north side.
    // A bugbear may see through the party (a d9 roll, ECL2:9 0xABE4); it
    // flees and drives up again.
    const Answer paying = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"TAKE THE PUNCH", "TAKE IT", "YES", "Parley", "Bash", "FLEE"})(s);
    };
    const auto through = [&]
    {
        return town.snapshot().pose.x == 8 && town.snapshot().pose.y == 5;
    };
    for (unsigned tries = 0; tries < 10 && !through(); ++tries)
    {
        walk_to(town, party, 7, 12, paying, true);
        step(town, party, 0, paying);
    }
    check(heard.find("LETS HAVE THE 15 GOLD") != std::string::npos && through(),
          "With the trader's wagon and the toll paid, the gate opens onto its north side");
}

// A new party of `level` driven through Stojanow Gate.
Expedition through_stojanow_gate(const std::filesystem::path &directory, int level,
                                 std::string &heard)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * (level == 7   ? 23000
                                 : level == 8 ? 34000
                                              : 48000),
                            "test:gate-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < level)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AA7}, 255);
    drive_through_stojanow_gate(trip, heard);
    check(heard.find("HERE'S YOUR WAGON") != std::string::npos,
          "The trader sells the party his wagon");
    return trip;
}

// Stojanow Gate (docs/PROJECT-REFERENCE.md): Podol Plaza's north edge, the
// wagon bought and the toll paid, both towers' garrisons, the old town north
// and back, the bugbears beyond the passage and the gate taken, and the way
// back south to Podol Plaza.
void play_stojanow_gate(Expedition &trip, std::string &heard)
{
    auto &[party, town] = trip;
    const Answer noting = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"ATTACK", "Fight", "Bash", "YES"})(s);
    };
    const auto gate = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    // Each tower's stairs lead up to its garrison: a mage, an aide and three
    // ettins.
    const auto climb = [&](unsigned x)
    {
        heal(*party);
        walk_to(town, party, x, 5, noting);
        step(town, party, 2, noting);
        check(town.snapshot().pose.x == x && town.snapshot().pose.y == 7,
              "The tower's stairs, climbed facing south, lead up to its garrison");
        heal(*party);
        step(town, party, 0, noting);
        check(town.snapshot().pose.x == x && town.snapshot().pose.y == 5,
              "The tower's stairs lead back down");
    };
    climb(4);
    // The tower's fight rings the alarm, which lasts an hour from the hour it
    // rang (ECL2:9 0x9C0C, fixed: ORIGINAL-RULES.md, Bugs).
    check(gate(0x4A64) != 0 && gate(0x4A64) == gate(0x4A62) + 1,
          "Stojanow Gate's alarm lasts an hour from when it rang");
    climb(11);
    check((gate(0x4A77) & 12) == 12, "Both towers' garrisons are beaten");
    // North of the gate lies Valjevo's old town.
    walk_to(town, party, 4, 0, noting);
    step(town, party, 0, peaceful);
    check(town.snapshot().area_id == 6, "The gate's north edge leads into Valjevo's old town");
    step(town, party, 2, peaceful);
    check(town.snapshot().area_id == 9, "The old town's south edge leads back to the gate");
    // South through the gate's passage, which opens from its north side, onto
    // the bugbears waiting beyond: with them beaten the gate is taken.
    heal(*party);
    walk_to(town, party, 7, 6, noting);
    step(town, party, 2, noting);
    check(heard.find("BUGBEARS WERE WAITING") != std::string::npos &&
              town.snapshot().dialogue.find("YOU HAVE TAKEN THE GATE") != std::string::npos &&
              (gate(0x4A77) & 16) != 0 && gate(0x4AB9) == 254,
          "The bugbears beyond the passage beaten, the gate is taken");
    for (unsigned n = 0; n < 3; ++n)
    {
        step(town, party, 2, noting);
    }
    check(town.snapshot().pose.x == 7 && town.snapshot().pose.y == 10,
          "The passage leads back out to the gate's south side");
    // Back south to Podol Plaza.
    walk_to(town, party, 4, 15, noting, true);
    step(town, party, 2, noting);
    check(town.snapshot().area_id == 18, "The gate's south edge leads back to Podol Plaza");
}

void stojanow_gate(const std::filesystem::path &directory)
{
    std::string heard;
    auto trip = through_stojanow_gate(directory, 7, heard);
    play_stojanow_gate(trip, heard);
}

// Valjevo's old town (docs/PROJECT-REFERENCE.md): through Stojanow
// Gate, the washerwomen's disguise, the Temple of Bane's blessing and altar,
// the smithy's fire giants, the castle north and back, and the way back to
// the gate.
void play_valjevo_old_town(Expedition &trip, std::string &heard)
{
    auto &[party, town] = trip;
    walk_to(town, party, 4, 0, peaceful);
    step(town, party, 0, peaceful);
    check(town.snapshot().area_id == 6, "The gate's north edge leads into Valjevo's old town");
    const auto old_town = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    const auto answering = [&](std::vector<std::string> labels) -> Answer
    {
        return [&heard, labels](const por::TourSnapshot &s)
        {
            heard += s.dialogue + "\n";
            return prefer(labels)(s);
        };
    };
    // The washerwomen, spoken to nicely, give the party their clothes.
    walk_to(town, party, 12, 13, answering({"NICE", "YES", "LEAVE"}), true);
    check((old_town(0x4A65) & 1) != 0 &&
              town.snapshot().dialogue.find("WE WILL KEEP SILENCE") != std::string::npos,
          "The washerwomen disguise the party as townsfolk");
    // The Temple of Bane's blessing hurts every member who is not evil, and
    // the priest sees through the party.
    heal(*party);
    walk_to(town, party, 1, 2, answering({"ACCEPT BLESSING", "YES", "Fight", "Bash"}), true);
    check(heard.find("DOUBLES UP IN AGONY") != std::string::npos &&
              heard.find("A FIREBALL EXPLODES") != std::string::npos,
          "Bane's blessing hurts the party's good members and the priest attacks");
    // Behind the altar, the offering box and the crossed swords.
    heal(*party);
    walk_to(town, party, 1, 0, answering({"YES", "Fight", "Bash"}), true);
    check(heard.find("CROSSED SWORDS") != std::string::npos,
          "The altar keeps an offering box and two crossed swords");
    // The smith and his fire giants, fought; they work until the fourteenth
    // hour (ECL5:6 0x9FEE).
    rest_until(
        town, party,
        [&]
        {
            return town.script_variable(por::ecl_clock_hour) <= 14;
        },
        "The party camps until the smithy's working hours");
    heal(*party);
    walk_to(town, party, 1, 14, answering({"Fight", "YES", "Bash"}), true);
    check((old_town(0x4A69) & 8) != 0, "The smith and his fire giants are beaten");
    // North lies Valjevo Castle; south, the gate.
    heal(*party);
    walk_to(town, party, 3, 0, peaceful, true);
    step(town, party, 0, peaceful);
    check(town.snapshot().area_id == 3, "The old town's north edge leads into Valjevo Castle");
    step(town, party, 2, peaceful);
    check(town.snapshot().area_id == 6, "The castle's south edge leads back to the old town");
    walk_to(town, party, 4, 15, peaceful, true);
    step(town, party, 2, peaceful);
    check(town.snapshot().area_id == 9, "The old town's south edge leads back to Stojanow Gate");
}

void valjevo_old_town(const std::filesystem::path &directory)
{
    std::string heard;
    auto trip = through_stojanow_gate(directory, 8, heard);
    play_valjevo_old_town(trip, heard);
}

// Answers for the western window's sites, noting every prompt in `heard`;
// they keep out of the window's dark cave and, once the dragon has spoken,
// out of his cave too.
Answer western_answer(std::string &heard, std::vector<std::string> labels)
{
    return [&heard, labels = std::move(labels)](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        if (s.dialogue.find("SMALL DARK CAVE") != std::string::npos)
        {
            return prefer({"LEAVE"})(s);
        }
        if (s.dialogue.find("LARGE CAVE") != std::string::npos &&
            heard.find("SILVER BOTTLE OF GREAT POWER") != std::string::npos)
        {
            return prefer({"IGNORE CAVE"})(s);
        }
        return prefer(labels)(s);
    };
}

// From New Phlan by the harbor's western boat across the central wilderness
// into the western window.
void into_western_window(Expedition &trip, std::string &heard)
{
    auto &[party, town] = trip;
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"WEST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    const auto &world = opengold::test::TourAccess::overland_world(town);
    std::optional<unsigned> crossing;
    for (unsigned y = 35; y > 0 && !crossing; --y)
    {
        if (por::overland_passage(world.at(14, y)) == por::OverlandPassage::open &&
            por::overland_passage(world.at(15, y)) == por::OverlandPassage::open &&
            overland_heading(town, 7, 29, 2, y))
        {
            crossing = y;
        }
    }
    check(crossing.has_value(), "The central window has a way west");
    const auto wandering = western_answer(heard, {"Parley", "YES", "Fight"});
    travel_to(town, party, 2, *crossing, wandering);
    travel(town, party, 6, wandering);
}

void visit_diogenes(Expedition &trip, std::string &heard)
{
    auto &[party, town] = trip;
    // The dragon Diogenes, asked for advice, sends the party after the
    // kobolds' silver bottle.
    heal(*party);
    travel_to(
        town, party, 10, 9,
        western_answer(heard, {"ENTER CAVE", "STATE NAME AND INTENT", "ASK DRAGON FOR ADVICE"}),
        [&]
        {
            return heard.find("SILVER BOTTLE OF GREAT POWER") != std::string::npos;
        });
    check(heard.find("MAGIC MOUTH") != std::string::npos &&
              heard.find("SILVER BOTTLE OF GREAT POWER") != std::string::npos &&
              town.snapshot().overland && town.snapshot().script_id == 25,
          "The dragon Diogenes gives his advice and the party leaves his cave");
}

void visit_zhentil_outpost(Expedition &trip, std::string &heard)
{
    auto &[party, town] = trip;
    // The Zhentil outpost: the riders escort the envoys in, the commandant
    // dines with them, and his guards come by night; the party escapes.
    heal(*party);
    travel_to(town, party, 3, 32, western_answer(heard, {"YES", "Parley", "Fight"}),
              [&]
              {
                  return !town.snapshot().overland;
              });
    check(town.snapshot().area_id == 28 && heard.find("HAND HIM THE PAPERS") != std::string::npos,
          "Zhentil riders escort the envoys into their outpost and its commandant");
    const auto guest = western_answer(
        heard, {"RELAX", "CITY", "NEW", "TALK", "STRONG", "YES", "SLEEP WITH A WATCH", "Fight"});
    route_explore(town, por::ExplorationCommand::look);
    settle(town, party, guest);
    check(heard.find("OFFICERS MESS") != std::string::npos &&
              heard.find("FOUR ARMED GUARDS BURST IN") != std::string::npos,
          "The commandant dines with the party, and his guards come by night");
    heal(*party);
    walk_to(town, party, 7, 0, guest, true);
    step(town, party, 0, guest);
    check(town.snapshot().overland && town.snapshot().script_id == 25,
          "The commotion lets the party out of the outpost's front gate");
}

void raid_buccaneers_base(Expedition &trip, std::string &heard)
{
    auto &[party, town] = trip;
    // The Buccaneers' base: the Bivant heir freed from the slave pen, the
    // buccaneers' waves and their captain fought, and the way out.
    heal(*party);
    const auto raiding = western_answer(heard, {"ENTER", "GET HIM", "RESCUE BOY", "ATTACK GUARDS",
                                                "ATTACK", "Fight", "Bash", "YES"});
    travel_to(town, party, 12, 31, raiding, [&] { return !town.snapshot().overland; });
    check(town.snapshot().area_id == 1 && heard.find("BUCCANEER") != std::string::npos,
          "Buccaneers escort the party into their base");
    heal(*party);
    walk_to(town, party, 6, 9, raiding, true);
    face(town, party, 0);
    route_explore(town, por::ExplorationCommand::look);
    settle(town, party, raiding);
    check(heard.find("HEART-SHAPED BIRTHMARK") != std::string::npos,
          "The Bivant heir waits among the slaves");
    heal(*party);
    const auto freed = [&] { return town.script_variable(por::EclAddress{0x4AA9}) == 254; };
    walk_to(town, party, 7, 7, raiding, true, false, "0", freed);
    check(freed(), "The pen's guards beaten, the party frees the boy");
    heal(*party);
    walk_to(town, party, 7, 0, raiding, true);
    step(town, party, 0, raiding);
    check(town.snapshot().overland && town.snapshot().script_id == 25 && freed(),
          "The party leaves the base with the Bivant heir");
}

// The western wilderness's sites (docs/PROJECT-REFERENCE.md): the dragon
// Diogenes's cave, the Zhentil outpost and the Buccaneers' base.
void play_western_sites(Expedition &trip)
{
    std::string heard;
    into_western_window(trip, heard);
    visit_diogenes(trip, heard);
    visit_zhentil_outpost(trip, heard);
    raid_buccaneers_base(trip, heard);
}

void western_sites(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 23000, "test:sites-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 7)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    // The party stands in for one City Hall sent to rescue the Bivant heir
    // from the Buccaneers (0x4A8C) and with a message for the Zhentil keep
    // (0x4A98).
    for (const auto commission : {0x4AA7, 0x4A8C, 0x4A98})
    {
        opengold::test::TourAccess::set_variable(town, por::EclAddress{std::uint16_t(commission)},
                                                 255);
    }
    play_western_sites(trip);
}

// Valjevo Castle (docs/PROJECT-REFERENCE.md): through Stojanow Gate and
// the old town, the castle's inner gate opened with its password, Al-Hyam
// Dazid's notes, the maze into the inner tower, the messenger and Genheeris,
// Tyranthraxus beaten in his audience hall, and the way back to the city.
void play_valjevo_castle(Expedition &trip, std::string &heard)
{
    auto &[party, town] = trip;
    walk_to(town, party, 4, 0, peaceful);
    step(town, party, 0, peaceful);
    walk_to(town, party, 3, 0, peaceful, true);
    const auto answering = [&heard](std::vector<std::string> labels) -> Answer
    {
        return [&heard, labels](const por::TourSnapshot &s)
        {
            heard += s.dialogue + "\n";
            return prefer(labels)(s);
        };
    };
    const auto fighting = answering({"ATTACK", "Fight", "Bash", "YES"});
    step(town, party, 0, fighting);
    check(town.snapshot().area_id == 3 && town.snapshot().script_id == 3,
          "The old town's north edge leads into Valjevo Castle");
    // The inner gate, met facing east, opens to its password.
    walk_to(town, party, 3, 7, fighting, true);
    step(town, party, 1, answering({"GIVE THE PASSWORD"}), "RHODIA");
    check(town.snapshot().pose.x == 4 && town.snapshot().script_id == 5,
          "The castle's inner gate opens to its password, RHODIA");
    // Al-Hyam Dazid, threatened, gives up his notes on the Pool of Radiance.
    recover_for_route(trip);
    unsigned threatened = 0;
    const Answer sparing = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        if (std::find(s.choices.begin(), s.choices.end(), "LET HIM GO") != s.choices.end())
        {
            return prefer({threatened++ == 0 ? "ATTACK HIM" : "LET HIM GO"})(s);
        }
        return prefer({"ATTACK", "Fight", "Bash", "YES"})(s);
    };
    walk_to(town, party, 5, 4, sparing, true);
    // Al-Hyam pleads for his life only when the party's fastest member who
    // is up keeps pace with him (encounter_turn); otherwise he gets away
    // with his notes, and a player reloads.
    if (earned_campaign && heard.find("ENTRY 30") == std::string::npos)
    {
        throw std::runtime_error("Al-Hyam Dazid gets away with his notes");
    }
    check(heard.find("ENTRY 30") != std::string::npos,
          "Al-Hyam Dazid leaves his notes on the Pool of Radiance");
    // East into the maze, whose disorientation squares send the party to one
    // of four places, two of them inside the inner tower's lower level.
    recover_for_route(trip);
    walk_to(town, party, 15, 4, fighting, true);
    step(town, party, 1, fighting);
    check(town.snapshot().area_id == 4 && town.snapshot().script_id == 5,
          "The maze runs on into the castle's northeast quarter");
    // Map 3's southeast corner, beside the tower's lower level and its stairs.
    const auto in_tower = [&]
    {
        const auto &p = town.snapshot().pose;
        return town.snapshot().area_id == 3 && p.x >= 11 && p.y >= 11;
    };
    // The quarters' disorientation squares (event 71, ECL5:5 0x9C95) send the
    // party to one another at random; standing on one, it steps off and back
    // on until it comes out on map 3's.
    for (unsigned tries = 0; tries < 40 && !in_tower(); ++tries)
    {
        recover_for_route(trip);
        const auto area = town.snapshot().area_id;
        const auto [x, y] = area == 4   ? std::pair{6u, 10u}
                            : area == 5 ? std::pair{3u, 4u}
                            : area == 6 ? std::pair{9u, 5u}
                                        : std::pair{12u, 11u};
        const auto &pose = town.snapshot().pose;
        if (pose.x == x && pose.y == y)
        {
            const auto &cell = town.map().at(x, y);
            unsigned side = 0;
            while (side < 3 && cell.walls[side] && cell.doors[side] != 1)
            {
                ++side;
            }
            step(town, party, side, fighting);
        }
        // A disorientation square moves the party elsewhere: the walk ends there.
        walk_to(town, party, x, y, fighting, true, false, "0",
                [&]
                {
                    return in_tower() || town.snapshot().area_id != area;
                });
    }
    check(in_tower(), "A disorientation square in the maze leads into the inner tower");
    // The stairs up from the tower's lower level, met facing east.
    recover_for_route(trip);
    walk_to(town, party, 13, 15, fighting, true);
    step(town, party, 1, fighting);
    check(town.snapshot().area_id == 7 && town.snapshot().script_id == 7,
          "Stairs lead up into the inner tower's upper level");
    // The upper level, not back down its stairs: the messenger spoken to
    // nicely is called away, and Genheeris, taking the party for Tyranthraxus's
    // assassins, turns on him and joins.
    const Answer upstairs = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        if (s.dialogue.find("DOWN THESE STAIRS") != std::string::npos)
        {
            return prefer({"NO"})(s);
        }
        return prefer({"Advance", "Parley", "NICE", "STAY", "YES", "Bash"})(s);
    };
    recover_for_route(trip);
    walk_to(town, party, 2, 6, upstairs, true);
    recover_for_route(trip);
    walk_to(town, party, 2, 5, upstairs, true);
    const auto &slots = party->state().slots;
    check(std::any_of(slots.begin(), slots.end(),
                      [&](const auto id)
                      {
                          return id && party->member(id).character.sheet().name == "Genheeris";
                      }),
          "Genheeris turns on Tyranthraxus and joins the party");
    // Down the stairs at (3,6) into Tyranthraxus's audience hall: his guards,
    // his offer, which the last member to vote accepts, and the dragon he
    // possesses beaten, with that member on its side.
    std::string convert;
    const Answer lair = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        if (s.dialogue.find("UP THESE STAIRS") != std::string::npos)
        {
            return prefer({"NO"})(s);
        }
        if (!earned_campaign && s.dialogue.find("HOW DO YOU VOTE?") != std::string::npos)
        {
            const auto voter = s.dialogue.substr(0, s.dialogue.find(" HOW DO YOU VOTE?"));
            const auto &party_slots = party->state().slots;
            const auto last =
                std::find_if(party_slots.rbegin(), party_slots.rend(),
                             [&](const auto id)
                             {
                                 if (!id || !party->member(id).npc_source.empty())
                                 {
                                     return false;
                                 }

                                 const auto slot =
                                     std::ranges::find(party_slots, id) - party_slots.begin();
                                 const auto record = opengold::test::TourAccess::character_reply(
                                     town, PartySlot{static_cast<unsigned>(slot)});
                                 const auto status =
                                     std::ranges::find(record.writes, por::ecl_character_status,
                                                       &por::EclMemoryWrite::address);
                                 // ECL5:7 A722 skips members whose status is not Okay.
                                 return status != record.writes.end() && status->value == 1;
                             });

            auto name =
                last != party_slots.rend() ? party->member(*last).character.sheet().name : "";
            std::ranges::transform(name, name.begin(),
                                   [](unsigned char c)
                                   {
                                       return static_cast<char>(std::toupper(c));
                                   });
            if (!name.empty() && voter.ends_with(name))
            {
                convert = party->member(*last).character.sheet().name;
                return prefer({"JOIN TYRANTHRAXUS"})(s);
            }
        }
        return prefer({"ATTACK", "YES", "Fight", "Bash"})(s);
    };
    recover_for_route(trip);
    walk_to(town, party, 3, 6, upstairs, true);
    if (earned_campaign)
    {
        // This tower's actual pre-camp script disables interruptions. Wake
        // and replenish the party here, then spend its real defensive spells.
        recover(town, party);
        buff_earned_party(party);
    }
    step(town, party, 2, lair);
    check(heard.find("AUDIENCE HALL OF TYRANTHRAXUS") != std::string::npos &&
              heard.find("You have won") != std::string::npos &&
              town.script_variable(por::EclAddress{0x4AFD}) == 255,
          "Tyranthraxus is beaten in his audience hall and the game is won");
    std::string upper_convert = convert;
    std::ranges::transform(upper_convert, upper_convert.begin(),
                           [](unsigned char c)
                           {
                               return static_cast<char>(std::toupper(c));
                           });
    check(earned_campaign ||
              (!convert.empty() &&
               heard.find(upper_convert + " HOW DO YOU VOTE?") != std::string::npos &&
               std::none_of(slots.begin(), slots.end(),
                            [&](const auto id)
                            {
                                return id && party->member(id).character.sheet().name == convert;
                            })),
          "A member who votes to join Tyranthraxus fights for him and leaves the party");
    const auto &story = opengold::test::TourAccess::closing_story(town);
    check(story.size() == 2 && heard.find(story[0]) != std::string::npos &&
              heard.find(story[1]) != std::string::npos,
          "The victory tells the original's closing story, read from GAME.OVR");
    check(town.snapshot().area_id == 0 && town.snapshot().script_id == 0 &&
              heard.find("YOU LEAVE THE CASTLE") != std::string::npos,
          "After the victory the party walks back to the civilized city");
}

// The square nearest the party whose map event is `event`.
std::optional<std::pair<unsigned, unsigned>> nearest_event(const por::RolfTourSession &town,
                                                           unsigned event)
{
    std::optional<std::pair<unsigned, unsigned>> best;
    const auto pose = town.snapshot().pose;

    const auto distance = [&](std::pair<unsigned, unsigned> at)
    {
        return std::abs(int(at.first) - int(pose.x)) + std::abs(int(at.second) - int(pose.y));
    };

    for (unsigned y = 0; y < 16; ++y)
    {
        for (unsigned x = 0; x < 16; ++x)
        {
            if (town.map().at(x, y).event_number() == event &&
                (!best || distance({x, y}) < distance(*best)))
            {
                best = std::pair{x, y};
            }
        }
    }

    return best;
}

// New Phlan's event 10 leads into the training hall; the hall's events count
// from 10, and its fifth, 14, is the arena.
constexpr unsigned training_hall_event = 10;
constexpr unsigned arena_event = 14;

// The training hall's arena (ECL3:11): the arena master's duel, which the
// first member takes against a copy of itself (CALL 0x8000). Won, it earns
// that member alone 100 experience a level; lost, it leaves it on 1 Hit Point.
void arena_duel(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    auto &[party, town] = trip;
    const auto hall = nearest_event(town, training_hall_event);
    check(hall.has_value(), "New Phlan has a way into the training hall");
    const auto lead = party->state().slots[0], other = party->state().slots[1];
    const auto level = static_cast<unsigned>(party->member(lead).character.sheet().level);
    const auto lead_xp = party->member(lead).experience, other_xp = party->member(other).experience;
    const auto fought = fights_started.size();
    std::string heard;
    const Answer dueling = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"YES", "Exit", "Cancel"})(s);
    };
    walk_to(town, party, hall->first, hall->second, dueling);
    check(town.snapshot().script_id == 11, "The party is in the training hall");
    const auto arena = nearest_event(town, arena_event);
    check(arena.has_value(), "The training hall has an arena");
    walk_to(town, party, arena->first, arena->second, dueling);
    check(heard.find("WISH TO DUEL") != std::string::npos && fights_started.size() == fought + 1,
          "The arena master's duel is fought");
    const auto &cells = fights_started.back().cells;
    check(cells.size() == 2 && cells.contains(lead) && cells.contains(1000),
          "The duelist alone fights one opponent, its copy");
    const auto &duelist = party->member(lead);
    check(
        party->member(other).experience == other_xp &&
            (duelist.experience == lead_xp + 100 * level ||
             (duelist.experience == lead_xp && duelist.vitals.hit_points == 1)),
        "A won duel earns the duelist 100 experience a level; a lost one leaves it on 1 Hit Point");
}

// Calls on the arena master for a partner (ECL3:11, past his duel): the party
// walks from the town into the training hall and up to him, turns the duel
// down and asks for a partner. It takes the first candidate whose offer
// `takes` accepts and declines the rest, asking for another until it has one
// or he has no more to name. Then it walks back out to where it started, so
// the next call is a new visit. Returns what was said.
std::string seek_partner(Expedition &trip, const std::function<bool(const std::string &)> &takes,
                         const std::function<void()> &before_arena = {})
{
    auto &[party, town] = trip;
    std::string heard;
    bool taken = false;

    const Answer hiring = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";

        const auto asks = [&](std::string_view question)
        {
            return s.dialogue.find(question) != std::string::npos;
        };

        if (asks("SEEK A PARTNER"))
        {
            return prefer({"YES"})(s);
        }

        if (asks("IS THIS ACCEPTABLE"))
        {
            const bool accepts = !taken && takes(s.dialogue);
            taken = taken || accepts;
            return prefer({accepts ? "YES" : "NO"})(s);
        }

        if (asks("CONSIDER SOMEONE ELSE"))
        {
            return prefer({taken ? "NO" : "YES"})(s);
        }

        return peaceful(s);
    };

    const auto outside = town.snapshot().pose;
    const auto hall = nearest_event(town, training_hall_event);
    check(hall.has_value(), "New Phlan has a way into the training hall");
    walk_to(town, party, hall->first, hall->second, hiring);
    check(town.snapshot().script_id == 11, "The party is in the training hall");
    const auto arena = nearest_event(town, arena_event);
    check(arena.has_value(), "The training hall has an arena");

    if (before_arena)
    {
        unsigned facing = 0;

        const auto at_door = [&]
        {
            const auto pose = town.snapshot().pose;
            const auto dx = int(arena->first) - int(pose.x);
            const auto dy = int(arena->second) - int(pose.y);

            if (std::abs(dx) + std::abs(dy) != 1)
            {
                return false;
            }

            facing = dx > 0 ? 1 : dx < 0 ? 3 : dy > 0 ? 2 : 0;
            const auto &cell = town.map().at(pose.x, pose.y);
            return cell.doors[facing] <= 1 && (!cell.walls[facing] || cell.doors[facing]);
        };

        walk_to(town, party, arena->first, arena->second, hiring, false, false, "0", at_door);
        check(at_door(), "The portrait fixture stops before the arena");
        face(town, party, facing);
        before_arena();
    }

    walk_to(town, party, arena->first, arena->second, hiring);
    walk_to(town, party, outside.x, outside.y, hiring);
    check(town.snapshot().script_id == 0, "The party is back in the town");
    return heard;
}

// The arena master's candidates, in the order his script rolls them (ECL3:11):
// the creature record it adds, the title and terms it offers, and who joins
// under the SRD's rules and under the original's.
struct Hireling
{
    unsigned record;
    std::string title, terms, srd, original;
};

const std::vector<Hireling> &hirelings()
{
    static const std::vector<Hireling> offered{
        {108, "ACOLYTE", "1 SHARE",
         "Acolyte, Human Male Neutral Good Cleric 1, morale 50; on mace shield "
         "chain_shirt; packed; prepared bless cure_wounds detect_magic shield_of_faith",
         "Acolyte, Human Male Neutral Good Cleric 1, morale 50; on 59 23 55; packed 71 85;"
         " prepared cleric:bless cleric:cure_light_wounds cleric:detect_magic"},
        {103, "WARRIOR", "1 SHARE",
         "Warrior, Human Male Lawful Evil Fighter 2, morale 55; on battleaxe shield "
         "splint; packed longbow; prepared",
         "Warrior, Human Male Lawful Evil Fighter 2, morale 55; on 59 1 57; packed 43; "
         "prepared"},
        {122, "EVOKER", "2 SHARES",
         "Evoker, Human Male Neutral Wizard 2, morale 60; on dagger; packed dart; prepared"
         " magic_missile protection_from_evil_and_good longstrider",
         "Evoker, Human Male True Neutral Magic-User 2, morale 60; on; packed 9 8; "
         "prepared magic_user:sleep magic_user:sleep"},
        {36, "SWORDSMAN", "3 SHARES",
         "Swordsman, Human Male Lawful Evil Fighter 3, morale 65; on longsword chain_mail;"
         " packed longbow; prepared",
         "Swordsman, Human Male Lawful Evil Fighter 3, morale 65; on 55 36; packed 43; "
         "prepared"},
        {111, "ROBBER", "3 SHARES PLUS A PICK OF SPECIAL ITEMS",
         "Robber, Human Male Chaotic Neutral Rogue 4, morale 70; on shortsword+1 "
         "leather+1; packed; prepared",
         "Robber, Human Male Chaotic Neutral Thief 4, morale 70; on 50 37; packed; prepared"},
        {112, "CURATE", "3 SHARES PLUS A PICK OF SPECIAL ITEMS",
         "Curate, Human Male Lawful Good Cleric 4, morale 75; on mace half_plate; packed; "
         "prepared inflict_wounds healing_word shield_of_faith blindness "
         "protection_from_evil_and_good command guiding_bolt",
         "Curate, Human Male Lawful Good Cleric 4, morale 75; on 23 58; packed; prepared "
         "cleric:bless cleric:bless cleric:cure_light_wounds cleric:cure_light_wounds "
         "cleric:cure_light_wounds cleric:hold_person cleric:hold_person "
         "cleric:slow_poison cleric:spiritual_hammer"},
        {109, "HERO", "4 SHARES",
         "Hero, Human Male Lawful Evil Fighter 4, morale 80; on greatsword+1 plate+1; "
         "packed longbow; prepared",
         "Hero, Human Male Lawful Evil Fighter 4, morale 80; on 38 58; packed 43; prepared"},
        {110, "THEURGIST", "4 SHARES",
         "Theurgist, Human Female Neutral Wizard 4, morale 85; on dagger "
         "ring_of_protection+1; packed dart; prepared magic_missile "
         "protection_from_evil_and_good longstrider scorching_ray blindness fog_cloud "
         "hold_person",
         "Theurgist, Human Female True Neutral Magic-User 4, morale 85; on 8 93; packed 9;"
         " prepared magic_user:read_magic magic_user:knock magic_user:sleep "
         "magic_user:sleep magic_user:stinking_cloud"}};
    return offered;
}

const PartyMember *hired(const CampaignParty &party, const Hireling &hireling)
{
    const auto &roster = party.state().roster;
    const auto found = std::ranges::find(roster, "por:MON3CHA:" + std::to_string(hireling.record),
                                         &PartyMember::npc_source);
    return found == roster.end() ? nullptr : &*found;
}

// Who a hired member is, what it has on, what it carries packed and the
// spells it has prepared.
std::string hired_as(const PartyMember &member)
{
    const auto &sheet = member.character.sheet();
    std::string worn, packed, prepared;

    for (const auto &item : member.character.inventory().items())
    {
        const bool on = std::ranges::find(member.equipped, item.id) != member.equipped.end();
        (on ? worn : packed) +=
            ' ' + (sheet.original ? std::to_string(item.original_type) : item.definition_id);
    }

    for (const auto &spell : sheet.prepared_spells)
    {
        prepared += ' ' + spell;
    }

    return sheet.name + ", " + sheet.race + ' ' + sheet.gender + ' ' + sheet.alignment + ' ' +
           sheet.character_class + ' ' + std::to_string(sheet.level) + ", morale " +
           std::to_string(member.morale) + "; on" + worn + "; packed" + packed + "; prepared" +
           prepared;
}

// The party turns every candidate down, hires each of the eight, making room
// as it fills, and gains no one while it is full.
void hire_everyone(Expedition &trip, std::string Hireling::*joins)
{
    auto &[party, town] = trip;

    const auto members = [&party = party]
    {
        std::vector<MemberId> ids;

        for (const auto &member : party->state().roster)
        {
            ids.push_back(member.id);
        }

        return std::pair{ids, party->state().slots};
    };

    const auto offer = [](const Hireling &hireling)
    {
        return "FINE " + hireling.title + " WHO WILL JOIN YOU FOR " + hireling.terms;
    };

    const auto alone = members();

    const auto declined = seek_partner(trip,
                                       [](const std::string &)
                                       {
                                           return false;
                                       });

    check(declined.find("IS THIS ACCEPTABLE") != std::string::npos && members() == alone,
          "A party that turns every candidate down gains no one");

    bool filled = false;
    // He names a few candidates at random on each visit.
    constexpr unsigned visit_limit = 80;

    for (unsigned visit = 0; members().first.size() < alone.first.size() + hirelings().size();
         ++visit)
    {
        check(visit < visit_limit, "The arena master offers every candidate in time");

        if (!party->has_room_for_npc())
        {
            const auto full = members();

            (void)seek_partner(trip,
                               [](const std::string &)
                               {
                                   return true;
                               });

            check(members() == full, "A full party gains no one");
            filled = true;
            party->remove(full.second.back());
        }

        (void)seek_partner(trip,
                           [&](const std::string &said)
                           {
                               return std::ranges::any_of(
                                   hirelings(),
                                   [&](const Hireling &hireling)
                                   {
                                       return !hired(*trip.party, hireling) &&
                                              said.find(offer(hireling)) != std::string::npos;
                                   });
                           });
    }

    check(filled, "The party was full at the hall");

    for (const auto &hireling : hirelings())
    {
        const auto *member = hired(*party, hireling);
        check(member != nullptr, "The accepted hireling is present: " + hireling.title);
        auto expected = hireling.*joins;

        if (joins == &Hireling::srd && hireling.record == 108)
        {
            const auto &draft = member->character.creation_data();
            const auto races = srd5::character_rules()->choices(rules::CreationField::race);
            check(std::ranges::find(races, draft.race, &rules::CreationChoice::id) != races.end(),
                  "The Acolyte's unspecified race is a campaign choice");
            expected.replace(expected.find("Human"), 5, member->character.sheet().race);
        }

        check(hired_as(*member) == expected,
              "The accepted hireling has its identity, equipment and spells: " + hireling.title);
        check(member->character.sheet().original.has_value() == (joins == &Hireling::original),
              "Only the Original Rules hireling keeps its native record: " + hireling.title);
    }
}

// New Phlan's hiring hall (#1465): each of the arena master's eight
// candidates joins under the SRD's rules as the character its record converts
// to, and is the same in a saved game; under the original's as its record.
void hiring_hall(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    hire_everyone(trip, &Hireling::srd);
    const opengold::test::TemporaryDirectory folder{"opengold-hiring-hall"};
    const auto save = folder.path() / "hired.ogs";
    write_campaign_file(
        save, encode_campaign(*trip.party, &trip.town, campaign_asset_identity(directory)));
    const auto loaded = load_expedition(save, directory);

    for (const auto &hireling : hirelings())
    {
        const auto *member = hired(*loaded.party, hireling);
        check(member && hired_as(*member) == hired_as(*hired(*trip.party, hireling)),
              "A saved hireling is the same when loaded: " + hireling.title);
    }

    auto party = original_fighters(directory);
    Expedition original{
        party, por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters())};
    original.town.companion_rules(party->character_rules(), repository_companions());
    original.town.campaign_party(party);
    settle(original.town, party);
    hire_everyone(original, &Hireling::original);
}

void valjevo_castle(const std::filesystem::path &directory)
{
    std::string heard;
    auto trip = through_stojanow_gate(directory, 9, heard);
    play_valjevo_castle(trip, heard);
}

// Valhingen Graveyard (docs/PROJECT-REFERENCE.md): the way in from
// the city's north edge, the mystic who joins, the black marble crypt's coffin
// sanctified, the vampire in its pit and, fled to its coffin, destroyed there,
// and the way back out to the wilderness.
void play_valhingen_graveyard(Expedition &trip)
{
    auto &[party, town] = trip;
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"WEST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    std::string heard;
    const Answer noting = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"GRAVEYARD", "LET HIM JOIN", "YES", "SANCTIFY", "Fight", "Bash"})(s);
    };
    travel_to(town, party, 13, 26, noting, [&] { return !town.snapshot().overland; });
    check(town.snapshot().area_id == 10 && town.snapshot().pose.x == 0 &&
              town.snapshot().pose.y == 4 && town.snapshot().thunder > 0,
          "The city's north edge leads into Valhingen Graveyard, under a storm's thunder");
    const auto graveyard = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    // The spectres behind the brass doors, met facing east, and in the tower
    // at (9,7); with them beaten the mystic comes.
    heal(*party);
    walk_to(town, party, 8, 1, noting, true);
    step(town, party, 1, noting);
    check(graveyard(0x4A42) == 2, "Spectres flow from between the brass doors");
    heal(*party);
    walk_to(town, party, 9, 7, noting, true);
    check(graveyard(0x4A42) == 3, "A spectre haunts the tower's lower chamber");
    // The mystic, who joins and names the vampire behind the undead.
    heal(*party);
    walk_to(town, party, 8, 9, noting, true);
    const auto &slots = party->state().slots;
    const auto mystic = std::find_if(slots.begin(), slots.end(),
                                     [&](const auto id)
                                     {
                                         return id && party->member(id).character.sheet().name ==
                                                          "Mystic";
                                     });
    check(graveyard(0x4A42) == 250 && mystic != slots.end() &&
              town.snapshot().dialogue.find("NORTHEAST CORNER") != std::string::npos,
          "The mystic joins the party and tells it of the vampire");
    const auto &sheet = party->member(*mystic).character.sheet();
    check(sheet.level == 6 && sheet.scores[rules::Ability::intelligence] == 15 &&
              sheet.scores[rules::Ability::constitution] == 10 &&
              sheet.scores[rules::Ability::strength] == 10 &&
              party->member(*mystic).equipped.size() == 1,
          "The mystic is a level-6 Wizard with his record's scores, his ring worn");
    const auto mystic_id = *mystic;
    const auto fights_before = fights_started.size();
    // The black marble crypt: the scroll read and the coffin sanctified.
    heal(*party);
    walk_to(town, party, 12, 4, noting, true);
    check(graveyard(0x4A43) == 251 && heard.find("ENTRY 43") != std::string::npos,
          "The coffin in the black marble crypt is sanctified after its scroll is read");
    // The party carries the efreeti Samir Ahwahl's bottle from the kobold
    // caves: he fights the vampire beside it.
    check(por::party_has_item(*party, 82), "The party carries Samir Ahwahl's brass bottle");
    // The vampire's pit, down the wooden stairs.
    heal(*party);
    const auto allies = allies_fought.size();
    walk_to(town, party, 15, 0, noting, true);
    check(heard.find("TALL, PALE MAN") != std::string::npos && graveyard(0x4A41) == 250,
          "Beaten in its pit, the vampire flees as a vapor cloud");
    check(allies_fought.size() == allies + 1 && allies_fought.back() == "efreeti" &&
              std::any_of(fights_started.back().cells.begin(), fights_started.back().cells.end(),
                          [](const auto &unit)
                          {
                              return opengold::is_ally(unit.first);
                          }),
          "Samir Ahwahl fights the vampire on the party's side");
    // As the Cluebook warns, the mystic turns on the party and fights for the
    // vampire: the original makes record 24 hostile as it joins.
    const bool mystic_fought = std::any_of(
        fights_started.begin() + static_cast<std::ptrdiff_t>(fights_before), fights_started.end(),
        [&](const auto &fight)
        {
            return std::any_of(fight.cells.begin(), fight.cells.end(),
                               [&](const auto &unit)
                               {
                                   return unit.first == mystic_id;
                               });
        });
    check(mystic_fought && std::ranges::find(slots, mystic_id) == slots.end(),
          "The mystic fights against the party and leaves it");
    // Back at its sanctified coffin, the vampire is destroyed.
    heal(*party);
    walk_to(town, party, 12, 4, noting, true);
    check(heard.find("THERE IS A VAMPIRE HERE") != std::string::npos &&
              graveyard(0x4A41) == 255,
          "The vampire, weakened by its sanctified coffin, is destroyed there");
    // Out by the west edge.
    heal(*party);
    walk_to(town, party, 0, 4, noting, true);
    step(town, party, 3, prefer({"LEAVE"}));
    // The north edge is (12,26) and (13,26); the party comes out where it went in.
    check(town.snapshot().overland &&
              (town.snapshot().overland_x == 12 || town.snapshot().overland_x == 13) &&
              town.snapshot().overland_y == 26,
          "The graveyard's west edge leads back to the city's north edge");
}

void valhingen_graveyard(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    buy_and_equip(trip);
    auto &[party, town] = trip;
    party->award_experience(6 * 34000, "test:graveyard-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->member(id).character.sheet().level < 8)
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AA7}, 255);
    // The kobold caves' brass bottle (item list 50 of ITEM8), as a party
    // that played them carries it.
    const auto &bottle = opengold::test::TourAccess::item_list(town, 13, 50);
    check(party->award_loot({}, bottle, "test:samir-bottle"), "The party takes the brass bottle");
    play_valhingen_graveyard(trip);
}

// Mendor's Library (docs/PROJECT-REFERENCE.md), east of the Cadorna
// Textile House: entered by the house's east edge and saved there, the
// wizard-locked doors opened with Knock, a book of history found by looking in
// the stacks, the basilisk fought for its treasure, the jar and the buried
// Manual of Bodily Health found by looking, the kobolds spared for their map,
// the mad fighter invited along, the Specter that guards the books met on the
// way out, and the way back west.
void mendors_library(Expedition &trip, const std::filesystem::path &folder,
                     const std::filesystem::path &directory)
{
    auto &[party, town] = trip;
    check(town.snapshot().area_id == 15 && town.snapshot().script_id == 15,
          "Leaving the Cadorna Textile House eastward enters Mendor's Library");
    const auto save = folder / "mendors-library.ogs";
    write_campaign_file(save, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    check(load_expedition(save, directory).town.snapshot().area_id == 15,
          "A save in Mendor's Library loads back there");
    const auto books = [&]
    {
        return town.script_variable(por::EclAddress{0x4A2F});
    };
    const auto cleared = [&]
    {
        return town.script_variable(por::EclAddress{0x4A31});
    };
    const auto fight_them = prefer({"Bash", "COMBAT", "Fight", "YES"});
    // The library's doors are wizard locked; Knock opens the north one. Camp
    // until the wizard can cast it again, whatever fights came before.
    walk_to(town, party, 8, 1);
    rest_until(town, party, [&] { return party->can_try_door(DoorMethod::knock); },
               "The wizard regains a slot for Knock by camping");
    face(town, party, 2);
    route_explore(town, por::ExplorationCommand::forward);
    settle(town, party, prefer({"Knock"}));
    check(town.snapshot().pose.x == 8 && town.snapshot().pose.y == 2,
          "Knock opens the library's wizard-locked north door");

    // The history stacks: looking finds a book worth copying into the journal.
    heal(*party);
    visit(town, party, 11, 4, fight_them);
    check(look_until(town, party, [&] { return (books() & (4 | 8 | 16)) != 0; }, fight_them),
          "Looking through the history stacks finds a book for the journal");

    // The rhetoric stacks hide the basilisk.
    heal(*party);
    visit(town, party, 5, 4, fight_them);
    check((cleared() & 64) && carried(*party, "cloak_of_displacement"),
          "The basilisk falls and its treasure holds the Cloak of Displacement");

    // The mad fighter, asked nicely and urged twice, joins a party with room:
    // Skullcrusher leaves, as the party has room for two companions.
    for (const auto id : party->state().slots)
    {
        if (id && party->member(id).npc_source == "por:MON4CHA:27")
        {
            party->remove(id);
            break;
        }
    }
    visit(town, party, 11, 12, prefer({"Bash", "PARLAY", "NICE", "YES"}));
    const auto &slots = party->state().slots;
    const auto joined = std::find_if(slots.begin(), slots.end(),
                                     [&](MemberId id)
                                     {
                                         return id &&
                                                party->member(id).npc_source == "por:MON2CHA:25";
                                     });
    check((cleared() & 2) && joined != slots.end(), "The mad fighter joins the party");
    const auto &sheet = party->member(*joined).character.sheet();
    check(sheet.level == 1 && sheet.character_class == "Fighter" &&
              sheet.scores[rules::Ability::strength] == 17 &&
              sheet.scores[rules::Ability::constitution] == 10,
          "The mad fighter is a level-1 Fighter with his record's Strength 17");

    // A jar under the floorboards beside the bones, and a book in the study's
    // trash, are found by looking.
    heal(*party);
    visit(town, party, 8, 11, fight_them);
    check(look_until(town, party, [&] { return (books() & 32) != 0; }, fight_them),
          "Looking beside the bones finds the jar of potions");
    visit(town, party, 13, 13, fight_them);
    check(look_until(town, party, [&] { return (books() & 64) != 0; }, fight_them) &&
              carried(*party, "manual_of_bodily_health"),
          "Looking in the study's trash finds the Manual of Bodily Health");

    // The kobolds in the storeroom are spared for what they know.
    // Met across the room, the party advances and parleys.
    visit(town, party, 12, 10, prefer({"Bash", "Advance", "Parley", "YES"}));
    check(cleared() & 128, "The kobolds are spared and sketch a map");

    // Leaving with books, the party meets the Specter at the north door.
    heal(*party);
    walk_to(town, party, 8, 2, fight_them, true);
    step(town, party, 0, fight_them);
    check(cleared() & 32, "The Specter that guards the books is destroyed");
    const auto west = edge_opening(town.map(), town.snapshot().pose, 3);
    walk_to(town, party, west.x, west.y, fight_them);
    step(town, party, 3);
    check(town.snapshot().area_id == 2, "The library's west edge leads back to the textile house");
}

// The Cadorna Textile House's quest chain after a save and reload (issue #4):
// the silenced drum, Grishnak, the ogre chief, the sealed box and Skullcrusher
// are all still done, and walking back through their rooms fights nobody,
// finds no second treasure and recruits no second Skullcrusher.
void reload_cadorna_chain(const std::filesystem::path &save, const std::filesystem::path &directory)
{
    auto trip = load_expedition(save, directory);
    auto &[party, town] = trip;
    const auto chain = [&]
    {
        std::vector<std::uint16_t> flags;
        for (const std::uint16_t address :
             std::initializer_list<std::uint16_t>{0x4A73, 0x4A74, 0x4A75, 0x4AC8})
        {
            flags.push_back(town.script_variable(por::EclAddress{address}));
        }
        return flags;
    };
    const auto skullcrushers = [&]
    {
        const auto &slots = party->state().slots;
        return std::count_if(slots.begin(), slots.end(),
                             [&](MemberId id)
                             {
                                 return id && party->member(id).npc_source == "por:MON4CHA:27";
                             });
    };
    check(chain() == std::vector<std::uint16_t>{255, 2, 255, 1} && skullcrushers() == 1,
          "The reloaded save keeps every step of the textile house's chain");
    heal(*party);
    const auto fights = enemies_fought.size();
    const auto wealth = party->state().wealth;
    for (const auto &[x, y] :
         std::array<std::pair<unsigned, unsigned>, 4>{{{4, 10}, {3, 11}, {12, 14}, {2, 15}}})
    {
        visit(town, party, x, y, peaceful);
    }
    check(enemies_fought.size() == fights && party->state().wealth == wealth &&
              chain() == std::vector<std::uint16_t>{255, 2, 255, 1} && skullcrushers() == 1,
          "Revisiting the chain's rooms after the reload repeats none of it");
}

// The Cadorna Textile House (docs/PROJECT-REFERENCE.md), south of
// Podol Plaza: a save there, its exits to areas not in the game yet refused,
// a fall down the dry well, the courtyard's drum, Grishnak and her treasure,
// the ogre chief and Cadorna's box taken sealed, Skullcrusher unchained with
// the Brass Key and joining the party, and the way back north. Nine roaming fights are counted done
// (0x4AE4 = 9), so none meets the party in the streets while the chief lives.
void cadorna_textile_house(Expedition &trip, const std::filesystem::path &folder,
                           const std::filesystem::path &directory)
{
    auto &[party, town] = trip;
    walk_to(town, party, 4, 15, peaceful);
    step(town, party, 2);
    check(town.snapshot().area_id == 2 && town.snapshot().script_id == 2,
          "Leaving Podol Plaza southward enters the Cadorna Textile House");
    const auto save = folder / "cadorna-textile-house.ogs";
    write_campaign_file(save, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    check(load_expedition(save, directory).town.snapshot().area_id == 2,
          "A save in the Cadorna Textile House loads back there");
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4AE4}, 9);
    const auto west = edge_opening(town.map(), town.snapshot().pose, 3);
    walk_to(town, party, west.x, west.y);
    out_to_city_edge(town, party, 3, "SOUTH");
    check(town.snapshot().area_id == 2 && !town.snapshot().overland,
          "The textile house's west edge leads onto the wilderness map and back by the south entrance");

    // A fighter who climbs down the dry well falls 15d6; the party is put back
    // as it was after.
    const auto before_fall = party->checkpoint();
    const auto climber = party->state().slots[0];
    const auto hit_points = party->member(climber).vitals.hit_points;
    bool fell = false;
    walk_to(town, party, 1, 3,
            [&](const por::TourSnapshot &s) -> std::size_t
            {
                fell = fell || s.dialogue.find("YOU BEGIN A LONG FALL") != std::string::npos;
                for (std::size_t n = 0; n < s.choices.size(); ++n)
                {
                    if (s.choices[n] == "CLIMB DOWN")
                    {
                        return n;
                    }
                }
                return peaceful(s);
            });
    const auto &fallen = party->member(climber);
    check(fell && (fallen.vitals.dead || fallen.vitals.hit_points < hit_points),
          "A fighter climbing down the dry well falls and is hurt");
    party->restore(before_fall);

    // Garrisons are fought and locked doors bashed.
    const Answer fight_them = [](const por::TourSnapshot &s) -> std::size_t
    {
        if (!s.choices.empty() && s.choices[0] == "Bash")
        {
            return 0;
        }
        return s.choices.size() == 4 && s.choices[0] == "Fight" ? 0 : peaceful(s);
    };
    const auto fought = [&](std::string_view definition)
    {
        return std::find(enemies_fought.begin(), enemies_fought.end(), definition) !=
               enemies_fought.end();
    };
    heal(*party);
    visit(town, party, 4, 10, fight_them);
    check(town.script_variable(por::EclAddress{0x4A74}) == 1,
          "The courtyard's hobgoblins are beaten and the drum falls silent");
    heal(*party);
    visit(town, party, 3, 11, fight_them);
    const auto brass_key = [&]
    {
        for (const auto &member : party->state().roster)
        {
            for (const auto &[id, source] : member.item_sources)
            {
                if (source.stored.type == 75)
                {
                    return true;
                }
            }
        }
        return false;
    };
    check(fought("grishnak") && town.script_variable(por::EclAddress{0x4A74}) == 2 && brass_key(),
          "Grishnak falls and her treasure holds the Brass Key");
    heal(*party);
    visit(town, party, 12, 14, fight_them);
    check(fought("ogre") && town.script_variable(por::EclAddress{0x4A75}) == 255 &&
              town.script_variable(por::EclAddress{0x4AC8}) == 1,
          "The ogre chief falls and the party takes Cadorna's box sealed");
    // Unlocked, a polite word and a yes: Skullcrusher joins the party.
    heal(*party);
    visit(town, party, 2, 15,
          [&](const por::TourSnapshot &s) -> std::size_t
          {
              for (const auto *wanted : {"FREE", "UNLOCK", "PARLAY", "NICE", "YES"})
              {
                  for (std::size_t n = 0; n < s.choices.size(); ++n)
                  {
                      if (s.choices[n] == wanted)
                      {
                          return n;
                      }
                  }
              }
              return fight_them(s);
          });
    const auto &slots = party->state().slots;
    const auto joined = std::find_if(slots.begin(), slots.end(),
                                     [&](MemberId id)
                                     {
                                         return id &&
                                                party->member(id).npc_source == "por:MON4CHA:27";
                                     });
    const auto companion = joined == slots.end() ? MemberId{} : *joined;
    check(town.script_variable(por::EclAddress{0x4A73}) == 255 && companion,
          "The Brass Key unlocks Skullcrusher's padlocks and he joins the party");
    const auto &sheet = party->member(companion).character.sheet();
    check(sheet.name == "Skullcrusher" && sheet.level == 4 &&
              sheet.character_class == "Fighter" &&
              sheet.scores[rules::Ability::strength] == 18 &&
              sheet.scores[rules::Ability::dexterity] == 16 &&
              sheet.scores[rules::Ability::constitution] == 18 &&
              sheet.scores[rules::Ability::intelligence] == 10 &&
              sheet.scores[rules::Ability::wisdom] == 8 &&
              sheet.scores[rules::Ability::charisma] == 12 &&
              party->member(companion).character.inventory().items().empty(),
          "Skullcrusher is a level-4 Fighter with his record's scores and nothing carried");
    const auto joined_save = folder / "cadorna-skullcrusher.ogs";
    write_campaign_file(joined_save,
                        encode_campaign(*party, &town, campaign_asset_identity(directory)));
    reload_cadorna_chain(joined_save, directory);
    const auto east = edge_opening(town.map(), town.snapshot().pose, 1);
    walk_to(town, party, east.x, east.y, fight_them);
    write_campaign_file(folder / "cadorna-east-edge.ogs",
                        encode_campaign(*party, &town, campaign_asset_identity(directory)));
    step(town, party, 1);
    mendors_library(trip, folder, directory);
    const auto north = edge_opening(town.map(), town.snapshot().pose, 0);
    walk_to(town, party, north.x, north.y, fight_them);
    step(town, party, 0);
    check(town.snapshot().area_id == 18, "The textile house's north edge leads back to Podol Plaza");
}

// Podol Plaza's roaming group table, roll by roll (docs/PROJECT-REFERENCE.md):
// from the save made on entering, each of the nine group rolls (0x9F86) is
// forced by reseeding the script's dice, and the group met on the next plaza
// step must be the one the script's tables give for that roll.
void podol_group_rolls(const std::filesystem::path &save, const std::filesystem::path &directory)
{
    struct Group
    {
        std::string_view name, soldier, leader;
        unsigned divisor, morale, threshold, leaders;
    };

    // The six group types (0xB269 records, 0xB275 divisors, 0xB281 morale,
    // 0xB287 leader thresholds, 0xB28D leaders) and which type each roll
    // picks (0xB260).
    const std::array<Group, 6> types{
        {{"GOBLINS", "slums-goblin", "slums-goblin-leader", 1, 30, 40, 5},
         {"GOBLINS", "slums-goblin", "slums-goblin-leader", 1, 35, 40, 5},
         {"ORCS", "slums-orc", "slums-orc-leader", 1, 40, 30, 4},
         {"ORCS", "slums-orc", "slums-orc-leader", 1, 45, 30, 4},
         {"HOBGOBLINS", "slums-hobgoblin", "slums-hobgoblin", 2, 45, 20, 3},
         {"OGRES", "ogre", "ogre", 4, 50, 11, 0}}};
    static constexpr std::array<unsigned, 9> type_of_roll{0, 0, 1, 1, 2, 2, 3, 4, 5};
    for (unsigned roll = 0; roll < type_of_roll.size(); ++roll)
    {
        auto trip = load_expedition(save, directory);
        auto &[party, town] = trip;
        // Row 9 is open plaza (event 0) from (5,9) to (11,9).
        walk_to(town, party, 11, 9);
        face(town, party, 3);
        // The step's first die is the plaza's 0-25 (a group on 0), its second
        // the group's 0-8.
        std::uint32_t seed = 0;
        for (;; ++seed)
        {
            opengold::test::TourAccess::seed_dice(town, seed);
            auto dice = opengold::test::TourAccess::machine(town);
            if (dice.engine_random(26) == 0 && dice.engine_random(9) == roll)
            {
                break;
            }
        }
        const auto &group = types[type_of_roll[roll]];
        const auto fight_them = [](const por::TourSnapshot &s) -> std::size_t
        {
            return s.choices.size() == 4 && s.choices[0] == "Fight" ? 0 : peaceful(s);
        };
        const auto fights = fights_started.size();
        const auto strength = por::party_strength(*party);
        step(town, party, 3, fight_them);
        // The name the script prints: "<n> GOBLINS RUSH TO ATTACK."
        const auto name = opengold::test::TourAccess::machine(town).string(por::EclAddress{0x9800});
        check(name == " " + std::string(group.name) && fights_started.size() == fights + 1 &&
                  last_encounter,
              "Group roll " + std::to_string(roll) + " meets " + std::string(group.name));
        // The script's group: n to 2n for n = strength / divisor / 3, from 2
        // to 50, with leaders once it reaches the type's threshold.
        const unsigned size = town.script_variable(por::EclAddress{0x4A01});
        const unsigned leaders = town.script_variable(por::EclAddress{0x4A03});
        const auto n = strength / group.divisor / 3;
        check(size >= std::max(n, 2U) && size <= std::min(std::max(2 * n, 2U), 50U) &&
                  leaders == (size >= group.threshold ? group.leaders : 0U),
              "Group roll " + std::to_string(roll) + " sizes the group by its type");
        // The fight is that group, fitted to the party's XP budget.
        const auto &enemies = last_encounter->enemies;
        check(!enemies.empty() && enemies.size() <= size + leaders &&
                  std::all_of(enemies.begin(), enemies.end(),
                              [&](const rules::Participant &enemy)
                              {
                                  // An orc leader whose art holds a bow is its archer form.
                                  return enemy.definition == group.soldier ||
                                         enemy.definition == group.leader ||
                                         enemy.definition == std::string(group.leader) + "-archer";
                              }),
              "Group roll " + std::to_string(roll) + " brings only its own creatures");
        check(last_encounter->morale == group.morale + (leaders ? 10 : 0),
              "Group roll " + std::to_string(roll) + " sets its type's morale");
    }
}

// Podol Plaza (docs/PROJECT-REFERENCE.md), off the council's mission:
// entered by Kuto's Well's west edge, Stojanow Gate north and back, a
// roaming group met on the plaza, the robed orc fought for his holy symbols,
// a camp made, and the way back east to Kuto's Well.
void podol_plaza(Expedition &trip, const std::filesystem::path &folder,
                 const std::filesystem::path &directory)
{
    auto &[party, town] = trip;
    check(town.snapshot().area_id == 29, "The party starts in Kuto's Well");
    // The audit expects a party of about level 4 here; the expedition's is 2.
    party->award_experience(6 * 2700, "test:podol-plaza-level");
    for (const auto id : party->state().slots)
    {
        while (id && party->can_advance(id))
        {
            party->advance(id, party->default_advancement(id));
        }
    }
    heal(*party);
    const auto kuto = folder / "kutos-well-level-4.ogs";
    write_campaign_file(kuto, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    podol_mission(kuto, directory);
    enter_podol(trip);
    const auto save = folder / "podol-plaza.ogs";
    write_campaign_file(save, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    check(load_expedition(save, directory).town.snapshot().area_id == 18,
          "A save in Podol Plaza loads back there");
    podol_pitt(save, directory);
    podol_group_rolls(save, directory);
    // Every edge has openings at 4 and 11: north to Stojanow Gate and back.
    walk_to(town, party, 4, 0, peaceful);
    step(town, party, 0);
    check(town.snapshot().area_id == 9, "Podol Plaza's north edge leads to Stojanow Gate");
    step(town, party, 2);
    check(town.snapshot().area_id == 18, "Stojanow Gate's south edge leads back to Podol Plaza");
    walk_to(town, party, 0, 4, peaceful);
    out_to_city_edge(town, party, 3, "NORTH");
    check(town.snapshot().area_id == 18 && !town.snapshot().overland,
          "Podol Plaza's west edge leads onto the wilderness map and back by the north entrance");
    // Off the mission, a roaming group comes on one plaza step in 26; the
    // party flees it or fights. Nine wins in one visit clear the plaza; the
    // count (0x4A34) starts at eight so one fight stands for the first eight.
    const auto fight_them = [](const por::TourSnapshot &s) -> std::size_t
    {
        return s.choices.size() == 4 && s.choices[0] == "Fight" ? 0 : peaceful(s);
    };
    opengold::test::TourAccess::set_variable(town, por::EclAddress{0x4A34}, 8);
    const auto met = fights_started.size();
    const auto lead = party->state().slots[0];
    const auto experience = party->member(lead).experience;
    for (unsigned crossing = 0; crossing < 60 && fights_started.size() == met; ++crossing)
    {
        walk_to(town, party, crossing % 2 ? 5 : 11, 9, fight_them);
    }
    check(fights_started.size() > met && party->member(lead).experience > experience,
          "A roaming group meets the party on the plaza, and the party wins its XP");
    // The next plaza step marks the plaza cleared (0xB241).
    walk_to(town, party, town.snapshot().pose.x == 5 ? 11 : 5, 9, fight_them);
    check(town.script_variable(por::EclAddress{0x4AE7}) == 254,
          "The ninth win in one visit clears the plaza");
    // Camping on a cleared plaza: no roaming group comes to interrupt it.
    heal(*party);
    const auto cleared = fights_started.size();
    check(route_camp(town, RestKind::short_rest), "Camp starts on the plaza");
    settle(town, party, fight_them);
    check(fights_started.size() == cleared,
          "No roaming group interrupts a camp on a cleared plaza");
    if (party->state().short_rest)
    {
        party->finish_short_rest(party->state().short_rest->ticket);
    }
    // The robed orc in the Bane shrine fights a party that is not disguised;
    // he guards six leather holy symbols, the Temple of Bane's password.
    const auto holy_symbols = [&]
    {
        unsigned count = 0;
        for (const auto &member : party->state().roster)
        {
            for (const auto &[id, source] : member.item_sources)
            {
                if (source.stored.type == 74)
                {
                    count += member.character.inventory().find(id)->get().quantity;
                }
            }
        }
        return count;
    };
    heal(*party);
    const auto before = fights_started.size();
    visit(town, party, 14, 8,
          [](const por::TourSnapshot &s) -> std::size_t
          {
              if (s.dialogue.find("DO YOU TAKE IT?") != std::string::npos)
              {
                  return 0;
              }
              return peaceful(s);
          });
    check(fights_started.size() == before + 1 && holy_symbols() == 6 &&
              town.script_variable(por::EclAddress{0x4A38}) == 2,
          "The party defeats the robed orc and takes his six leather holy symbols");
    heal(*party);
    podol_temple(trip);
    cadorna_textile_house(trip, folder, directory);
    walk_to(town, party, 15, 4, peaceful);
    step(town, party, 1);
    check(town.snapshot().area_id == 29, "Podol Plaza's east edge leads back to Kuto's Well");
}

void slums_set_encounters(const std::filesystem::path &save, const std::filesystem::path &directory)
{
    const Answer fight_them = [](const por::TourSnapshot &s) -> std::size_t
    {
        for (std::size_t n = 0; n < s.choices.size(); ++n)
        {
            if (s.choices[n] == "Fight" || s.choices[n] == "Bash")
            {
                return n;
            }
        }
        return peaceful(s);
    };
    const auto fought = [](std::string_view definition)
    {
        return std::find(enemies_fought.begin(), enemies_fought.end(), definition) !=
               enemies_fought.end();
    };
    auto trip = load_expedition(save, directory);
    auto &[party, town] = trip;
    if (town.snapshot().area_id == 0)
    {
        walk_to(town, party, 0, 4);
        step(town, party, 3);
    }
    enemies_fought.clear();
    visit(town, party, 0, 2, fight_them);
    check(fought("slums-hobgoblin"), "The party fights the hobgoblins arguing over gold");
    visit(town, party, 1, 5, fight_them);
    check(fought("ogre") && fought("gnoll-warrior"),
          "The party fights the gathering of monster leaders");

    auto troll_trip = load_expedition(save, directory);
    auto &[troll_party, trolls] = troll_trip;
    if (trolls.snapshot().area_id == 0)
    {
        walk_to(trolls, troll_party, 0, 4);
        step(trolls, troll_party, 3);
    }
    // The trolls' room at (0, 14) opens only to the south.
    walk_to(trolls, troll_party, 0, 15, fight_them, true, true);
    face(trolls, troll_party, 0);
    trolls.explore(por::ExplorationCommand::forward);
    for (unsigned n = 0; n < 200 && trolls.snapshot().phase != por::TourPhase::combat; ++n)
    {
        if (trolls.snapshot().phase == por::TourPhase::awaiting_continue)
        {
            check(trolls.choose(trolls.snapshot().continue_ticket, 0), "The story continues");
        }
        else
        {
            trolls.advance(.5);
        }
    }
    if (trolls.monster_picture())
    {
        check(trolls.start_encounter(), "The monster close-up is dismissed");
    }
    const auto &enemies = trolls.pending_encounter().value().enemies;
    const auto has = [&](std::string_view definition)
    {
        return std::any_of(enemies.begin(), enemies.end(),
                           [&](const auto &e)
                           {
                               return e.definition == definition;
                           });
    };
    check(has("troll") && has("ogre") && trolls.script_diagnostics().empty(),
          "The trolls and ogres and their treasure reach combat");
}

// The same save with every member advanced to level four, as the campaign
// simulator's arena does, so a play-test can win the fight and see what
// follows: monsters breaking, victory, treasure. Written beside it as
// NAME-strong.ogs.
void write_strong_fixture(const std::filesystem::path &save, const std::filesystem::path &directory)
{
    auto trip = load_expedition(save, directory);
    auto &party = *trip.party;
    party.award_experience(party.rule_module().experience_for_level(4), "play-test:strong");
    for (const auto id : party.state().slots)
    {
        if (id)
        {
            while (party.can_advance(id))
            {
                party.advance(id, party.default_advancement(id));
            }
        }
    }
    auto strong = save;
    strong.replace_filename(save.stem().string() + "-strong.ogs");
    write_campaign_file(strong,
                        encode_campaign(party, &trip.town, campaign_asset_identity(directory)));
}

void write_rank_loot_fixture(const std::filesystem::path &folder,
                             const std::filesystem::path &directory)
{
    auto [party, town] = load_expedition(folder / "orcs-light-loot.ogs", directory);
    const auto original_spoils = town.plan_treasure_pickup(false)(nullptr);
    check(town.collect_treasure(town.snapshot().continue_ticket, original_spoils) > 0 &&
              town.treasure_pile().empty(),
          "Start the rank fixture at the open post-combat dialog with an empty pile");
    auto state = party->checkpoint();
    for (auto &member : state.roster)
    {
        member.character.replace_inventory({});
        member.equipped.clear();
        member.item_sources.clear();
    }
    party->restore(std::move(state));
    party->remove(party->state().slots[5]);
    const auto wizard = party->add_pc(knock_wizard());
    check(party->state().slots[5] == wizard, "The party's only wizard is in the rear rank");

    // Leave space for one dagger in front and two per rear member. The wizard
    // also has room for the scroll.
    constexpr unsigned dagger_weight = 10; // Coins of weight, one pound.
    static constexpr std::array spare{
        dagger_weight, 0U, 0U, 2 * dagger_weight, 2 * dagger_weight, 2 * dagger_weight + 5U};
    por::Equipment dagger;
    dagger.stored.type = 8;
    dagger.base = town.resources()->item_templates.at(dagger.stored.type);
    dagger.stored.magic_bonus = 1;
    dagger.stored.stored_name = "Valuable dagger";
    dagger.stored.weight = dagger_weight;
    dagger.stored.value = 100;
    dagger.stored.write_item_fields();
    por::Equipment supplies;
    supplies.stored.type = 250;
    supplies.stored.stored_name = "Expedition supplies";
    for (unsigned slot = 0; slot < spare.size(); ++slot)
    {
        const auto member = party->state().slots[slot];
        supplies.stored.weight =
            static_cast<std::uint16_t>(party->carrying_capacity(member) * 10U - spare[slot]);
        supplies.stored.write_item_fields();
        party->take_item(member, supplies);
    }
    auto cheap = dagger;
    cheap.stored.magic_bonus = 0;
    cheap.stored.stored_name = "Plain dagger";
    cheap.stored.value = 2;
    cheap.stored.write_item_fields();
    check(party->appraise_loot(cheap, {}).value < party->appraise_loot(dagger, {}).value &&
              !party->appraise_loot(dagger, {}).restricted,
          "Any member can carry a valuable dagger, worth more than the plain dagger");
    por::Equipment scroll;
    scroll.stored.type = 61;
    scroll.stored.stored_name = "Fireball scroll";
    scroll.stored.effect_codes = {47, 0, 0};
    scroll.stored.value = 1000;
    scroll.stored.weight = 1;
    scroll.stored.write_item_fields();
    check(party->appraise_loot(scroll, {}).eligible == std::vector<MemberId>{wizard},
          "Only the rear-rank wizard can use the Fireball scroll");
    // Put the plain dagger first so a roster-order fill would leave better loot.
    opengold::test::TourAccess::add_pile_item(town, cheap);
    for (unsigned index = 0; index < 7; ++index)
    {
        opengold::test::TourAccess::add_pile_item(town, dagger);
    }
    opengold::test::TourAccess::add_pile_item(town, scroll);
    write_campaign_file(folder / "orcs-rank-loot.ogs",
                        encode_campaign(*party, &town, campaign_asset_identity(directory)));
}

void write_rebalanced_loot_fixture(const std::filesystem::path &folder,
                                   const std::filesystem::path &directory)
{
    auto [party, town] = load_expedition(folder / "orcs-light-loot.ogs", directory);
    const auto original_spoils = town.plan_treasure_pickup(false)(nullptr);
    check(town.collect_treasure(town.snapshot().continue_ticket, original_spoils) > 0 &&
              town.treasure_pile().empty(),
          "Start with an open post-combat loot dialog");
    const auto original_slots = party->state().slots;
    for (const auto id : original_slots)
    {
        if (id)
        {
            party->remove(id);
        }
    }
    std::array<MemberId, 3> wizards{};
    for (auto &wizard : wizards)
    {
        wizard = party->add_pc(knock_wizard());
    }
    const auto unit = party->carrying_capacity(wizards.front()) / 2U;
    const auto parcel = [unit](std::string name, unsigned weight, std::uint16_t value)
    {
        por::Equipment item;
        item.stored.type = 250;
        item.stored.stored_name = std::move(name);
        item.stored.weight = static_cast<std::uint16_t>(weight * unit);
        item.stored.value = value;
        item.stored.name_components[1] = 0xa2;
        item.stored.hidden_name_words = 2;
        item.stored.write_item_fields();
        return item;
    };
    // Each capacity is 20 units. The old allocation gave 12 to the first
    // wizard and 9 + 8 to the second, leaving the third out. No move or pair
    // swap improved the shares, but fitting 9 / 12 / 8 gives a better result.
    static constexpr std::array<unsigned, 3> held{4, 2, 11};
    for (std::size_t i = 0; i < wizards.size(); ++i)
    {
        party->take_item(wizards[i], parcel("Starting supplies", held[i], 1));
    }
    opengold::test::TourAccess::add_pile_item(town, parcel("Large parcel", 12, 120));
    opengold::test::TourAccess::add_pile_item(town, parcel("Medium parcel", 9, 90));
    opengold::test::TourAccess::add_pile_item(town, parcel("Small parcel", 8, 80));
    opengold::test::TourAccess::add_pile_item(town, parcel("Oversized crate", 21, 1));
    write_campaign_file(folder / "orcs-rebalanced-loot.ogs",
                        encode_campaign(*party, &town, campaign_asset_identity(directory)));
}

void write_loot_fixture(const std::filesystem::path &folder, const std::filesystem::path &directory)
{
    auto [party, town] = load_expedition(folder / "orcs-strong.ogs", directory);
    opengold::test::TourAccess::set_dialogue(town, "The watchman points toward the gate.");
    write_campaign_file(folder / "orcs-with-dialogue.ogs",
                        encode_campaign(*party, &town, campaign_asset_identity(directory)));
    por::Equipment parcel;
    parcel.stored.type = 250;
    parcel.stored.stored_name = "Loot parcel";
    parcel.stored.weight = 250;
    parcel.stored.value = 200;
    auto blocking = parcel;
    blocking.stored.stored_name = "Heavy ballast";
    blocking.stored.weight = 9500;
    blocking.stored.value = 2;
    // The supplies' contents are unknown, so any member may carry them.
    parcel.stored.name_components[1] = 0xa2;
    parcel.stored.hidden_name_words = 2;
    auto load = parcel;
    load.stored.stored_name = "Expedition supplies";
    for (unsigned slot = 0; slot < 6; ++slot)
    {
        load.stored.weight = static_cast<std::uint16_t>(200U + 33U * slot);
        party->take_item(party->state().slots.at(slot), load);
    }
    por::Equipment scroll;
    scroll.stored.type = 61;
    scroll.stored.stored_name = "Fireball scroll";
    scroll.stored.effect_codes = {47, 0, 0}; // Pool of Radiance's Fireball.
    scroll.stored.value = 1000;
    const auto approval = party->appraise_loot(scroll, {});
    check(approval.known && approval.restricted && approval.eligible.empty(),
          "No fighter in the loot fixture can use the known Fireball scroll");
    check(!party->appraise_loot(parcel, {}).restricted,
          "The unknown parcels are available to every carrier");

    for (unsigned step = 0; step < 60 && !town.pending_encounter(); ++step)
    {
        const auto &snapshot = town.snapshot();
        if (snapshot.phase == por::TourPhase::completed)
        {
            check(town.explore(por::ExplorationCommand::forward), "Approach the orcs");
        }
        else if (snapshot.phase == por::TourPhase::awaiting_continue)
        {
            const auto attack = std::ranges::find(snapshot.choices, "Fight");
            check(town.choose(snapshot.continue_ticket,
                              attack == snapshot.choices.end()
                                  ? 0U
                                  : std::size_t(attack - snapshot.choices.begin())),
                  "Choose to fight the orcs");
        }
        else
        {
            town.advance(.5);
        }
    }
    fight(town, party);
    check(town.collecting_combat_loot() && !town.treasure_pile().empty(),
          "The victorious party can collect the orcs' equipment");

    // A second fixture uses the same post-combat event with enough room to
    // take all the recognizable spoils. Leave its script and loot intact.
    const auto packed = party->checkpoint();
    auto unpacked = packed;
    for (auto &member : unpacked.roster)
    {
        member.character.replace_inventory({});
        member.equipped.clear();
        member.item_sources.clear();
    }
    party->restore(std::move(unpacked));
    check(town.plan_treasure_pickup(false)(nullptr).size() == town.treasure_pile().size(),
          "The light-loot fixture can carry the entire pile in one Take All");
    write_campaign_file(folder / "orcs-light-loot.ogs",
                        encode_campaign(*party, &town, campaign_asset_identity(directory)));
    party->restore(packed);

    for (unsigned index = 0; index < 18; ++index)
    {
        opengold::test::TourAccess::add_pile_item(town, parcel);
    }
    for (unsigned index = 0; index < 14; ++index)
    {
        opengold::test::TourAccess::add_pile_item(town, blocking);
    }
    opengold::test::TourAccess::add_pile_item(town, std::move(scroll));
    write_campaign_file(folder / "orcs-mixed-loot.ogs",
                        encode_campaign(*party, &town, campaign_asset_identity(directory)));
    write_rank_loot_fixture(folder, directory);
    write_rebalanced_loot_fixture(folder, directory);
}

// Saves for tests/playtest_slums.gd: the party in the Slums beside the
// arguing hobgoblins, beside the monster leaders and south of the trolls' room.
void step_to_roaming_encounter(por::RolfTourSession &town)
{
    route_explore(town, por::ExplorationCommand::forward);
    for (unsigned waits = 0; waits < 100 && town.snapshot().phase == por::TourPhase::running;
         ++waits)
    {
        town.advance(.5);
    }
}

// A Slums square without an event of its own that looks down a street far
// enough for monsters to stand at their farthest after one step forward.
std::vector<por::PartyPose> long_streets(const por::GeoMap &map)
{
    constexpr unsigned farthest = 2;
    static constexpr std::array<int, 4> dx{0, 1, 0, -1}, dy{-1, 0, 1, 0};
    std::vector<por::PartyPose> streets;
    for (unsigned y = 1; y + 1 < map.height; ++y)
    {
        for (unsigned x = 1; x + 1 < map.width; ++x)
        {
            for (unsigned facing = 0; facing < 4; ++facing)
            {
                const auto way = por::MapDirection{facing};
                const auto ahead_x = static_cast<unsigned>(static_cast<int>(x) + dx.at(facing));
                const auto ahead_y = static_cast<unsigned>(static_cast<int>(y) + dy.at(facing));
                if (map.at(x, y).event_number() == 0 &&
                    map.at(ahead_x, ahead_y).event_number() == 0 &&
                    por::open_squares_ahead(map, {x, y, way}) >= farthest &&
                    por::open_squares_ahead(map, {ahead_x, ahead_y, way}) >= farthest)
                {
                    streets.push_back({x, y, way});
                }
            }
        }
    }
    return streets;
}

// The party at the first of those streets it can walk to: some are past doors
// or fights the route has not opened.
Expedition stand_on_long_street(const std::filesystem::path &entry,
                                const std::filesystem::path &directory)
{
    const auto streets = long_streets(load_expedition(entry, directory).town.map());
    for (const auto &place : streets)
    {
        auto trip = load_expedition(entry, directory);
        try
        {
            walk_to(trip.town, trip.party, place.x, place.y, peaceful, true, true);
            face(trip.town, trip.party, static_cast<unsigned>(index(place.facing)));
            return trip;
        }
        catch (const std::exception &)
        {
            continue;
        }
    }
    throw std::runtime_error("The party can walk to a long street in the Slums");
}

// Reseed and reload a real street save until a normal step reaches the
// intended branch of the roaming encounter table.
void write_roaming_fixture(const std::filesystem::path &entry, const std::filesystem::path &path,
                           const std::filesystem::path &directory,
                           bool (*matches)(const por::TourSnapshot &))
{
    constexpr unsigned most_tries = 2000;
    const auto here = path.string() + ".candidate";
    auto street = stand_on_long_street(entry, directory);
    for (unsigned seed = 1; seed <= most_tries; ++seed)
    {
        test::TourAccess::seed_dice(street.town, seed);
        write_campaign_file(
            here, encode_campaign(*street.party, &street.town, campaign_asset_identity(directory)));
        auto trial = load_expedition(here, directory);
        step_to_roaming_encounter(trial.town);
        if (matches(trial.town.snapshot()))
        {
            std::filesystem::rename(here, path);
            return;
        }
    }
    throw std::runtime_error("No roaming encounter for " + path.filename().string());
}

void write_slums_fixtures(const std::filesystem::path &save, const std::filesystem::path &folder,
                          const std::filesystem::path &directory)
{
    std::filesystem::create_directories(folder);
    const Answer bash = [](const por::TourSnapshot &s) -> std::size_t
    {
        for (std::size_t n = 0; n < s.choices.size(); ++n)
        {
            if (s.choices[n] == "Bash")
            {
                return n;
            }
        }
        return peaceful(s);
    };
    auto trip = load_expedition(save, directory);
    auto &[party, town] = trip;
    if (town.snapshot().area_id == 0)
    {
        walk_to(town, party, 0, 4);
        step(town, party, 3);
    }
    const auto entry = folder / "slums-entry.ogs";
    write_campaign_file(entry, encode_campaign(*party, &town, campaign_asset_identity(directory)));
    write_approach_fixture(entry, 1, 5, folder / "leaders.ogs", directory, true, bash);
    write_roaming_fixture(entry, folder / "goblins.ogs", directory,
                          [](const por::TourSnapshot &s)
                          {
                              return s.choices.size() == 4 && s.choices.back() == "Advance" &&
                                     s.approach && s.sprite_frame == 2 &&
                                     s.dialogue.find("GOBLINS") != std::string::npos;
                          });
    write_roaming_fixture(entry, folder / "orc-surprise.ogs", directory,
                          [](const por::TourSnapshot &s)
                          {
                              return s.choices.size() == 1 &&
                                     s.dialogue.find("YOU ARE SURPRISED BY") != std::string::npos &&
                                     s.dialogue.find("ORC") != std::string::npos;
                          });
    // The four orcs, who carry swords and bows, argue at (13, 1). The route
    // has fought them, so a new party meets them, heading west from the gate.
    {
        auto orcs = create_party(directory);
        walk_to(orcs.town, orcs.party, 0, 4);
        step(orcs.town, orcs.party, 3);
        walk_to(orcs.town, orcs.party, 14, 1);
        face(orcs.town, orcs.party, 3);
        write_campaign_file(
            folder / "orcs.ogs",
            encode_campaign(*orcs.party, &orcs.town, campaign_asset_identity(directory)));
    }
    // The hobgoblins argue at (0, 2) and are met coming south from (0, 1).
    {
        auto hobgoblins = load_expedition(entry, directory);
        walk_to(hobgoblins.town, hobgoblins.party, 0, 1, bash, true, true);
        face(hobgoblins.town, hobgoblins.party, 2);
        write_campaign_file(folder / "hobgoblins.ogs",
                            encode_campaign(*hobgoblins.party, &hobgoblins.town,
                                            campaign_asset_identity(directory)));
        namespace fx = srd5::detail;
        auto state = hobgoblins.party->checkpoint();
        // Cora and Darin have healthy counterparts with matching HP. Poison
        // both so at least one can be checked while someone else is acting.
        for (const auto slot : {2U, 3U})
        {
            const auto id = state.slots.at(slot);
            const auto member = std::ranges::find(state.roster, id, &PartyMember::id);
            check(member != state.roster.end(),
                  "the Slums condition fixture keeps both party members");
            opengold::test::set_condition(
                hobgoblins.party->rule_module(), *member, member->vitals.hit_points, false,
                [](fx::EffectState &effects)
                {
                    // The approach uses the six-second step setting, leaving
                    // one round of venom to see on the combat card.
                    fx::apply_poisoned(effects, {.scope = 9, .actor = 99}, "Venom", 12'000);
                });
        }
        hobgoblins.party->restore(std::move(state));
        write_campaign_file(folder / "hobgoblins-conditions.ogs",
                            encode_campaign(*hobgoblins.party, &hobgoblins.town,
                                            campaign_asset_identity(directory)));
    }
    // The trolls' room at (0, 14) opens only to the south.
    walk_to(town, party, 0, 15, bash, true, true);
    face(town, party, 0);
    write_campaign_file(folder / "trolls.ogs",
                        encode_campaign(*party, &town, campaign_asset_identity(directory)));
    for (const auto *name : {"hobgoblins.ogs", "leaders.ogs", "orcs.ogs", "trolls.ogs"})
    {
        write_strong_fixture(folder / name, directory);
    }
    write_loot_fixture(folder, directory);
}

// Monsters meet the party at a distance only where it can see that far: turns
// the party the way with the longest view.
void face_longest_view(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party)
{
    const auto pose = town.snapshot().pose;
    unsigned longest = 0;
    for (unsigned facing = 1; facing < 4; ++facing)
    {
        if (por::open_squares_ahead(town.map(), {pose.x, pose.y, por::MapDirection{facing}}) >
            por::open_squares_ahead(town.map(), {pose.x, pose.y, por::MapDirection{longest}}))
        {
            longest = facing;
        }
    }
    face(town, party, longest);
}

// Camps on a Slums street until monsters interrupt with the encounter menu,
// then answers it with `answer` until the event ends. Returns the menus shown.
std::vector<por::TourSnapshot> meet_camp_monsters(
    Expedition &trip, const Answer &answer,
    const std::function<bool(const std::vector<por::TourSnapshot> &)> &enough =
        [](const auto &shown)
    {
        return !shown.empty();
    })
{
    auto &[party, town] = trip;
    if (town.snapshot().area_id == 0)
    {
        walk_to(town, party, 0, 4);
        step(town, party, 3);
    }
    walk_to(town, party, 14, 4);
    face_longest_view(town, party);
    std::vector<por::TourSnapshot> shown;
    for (unsigned tries = 0; tries < 200 && !enough(shown); ++tries)
    {
        check(route_camp(town, RestKind::short_rest), "Camp starts");
        while (town.snapshot().phase == por::TourPhase::running ||
               town.snapshot().phase == por::TourPhase::awaiting_continue)
        {
            const auto &s = town.snapshot();
            if (s.phase == por::TourPhase::running)
            {
                town.advance(.5);
                continue;
            }
            const bool menu =
                !s.choices.empty() && (s.choices[0] == "Fight" || s.choices[0] == "HAUGHTY");
            if (menu)
            {
                shown.push_back(s);
            }
            check(route_choose(town, s.continue_ticket, menu ? answer(s) : peaceful(s)),
                  "Answer accepted");
        }
        // Monsters who surprise the camp fight without a menu, and a menu may
        // end in a fight.
        if (town.snapshot().phase == por::TourPhase::combat && !enough(shown))
        {
            settle(town, party, peaceful);
        }
        if (!enough(shown))
        {
            if (const auto &spending = party->state().short_rest)
            {
                party->finish_short_rest(spending->ticket);
            }
        }
    }
    check(!shown.empty(), "Monsters interrupt a camp on a Slums street");
    return shown;
}

// The pre-combat menu offers Advance while the monsters are at a distance and
// Parley once they are adjacent; the leader parleys with its Charisma, and a
// meeting that ends without a fight says how.
void slums_encounter_menu(const std::filesystem::path &save, const std::filesystem::path &directory)
{
    auto talkers = load_expedition(save, directory);
    MemberId charming{};
    for (const auto id : talkers.party->state().slots)
    {
        if (id && (!charming ||
                   talkers.party->member(id).character.sheet().scores[rules::Ability::charisma] >
                       talkers.party->member(charming)
                           .character.sheet()
                           .scores[rules::Ability::charisma]))
        {
            charming = id;
        }
    }
    talkers.party->make_leader(charming);
    unsigned reaction_score = 0;
    MemberId speaker{};
    bool leader_could_speak = false;
    const auto menus = meet_camp_monsters(
        talkers,
        [&](const por::TourSnapshot &s) -> std::size_t
        {
            if (s.choices[0] != "HAUGHTY")
            {
                return 3; // Advance until Parley, then Abusive.
            }
            reaction_score = talkers.town.script_variable(por::EclAddress{0x6DCF});
            speaker = talkers.party->spokesman();
            leader_could_speak = talkers.party->member(charming).vitals.hit_points > 0;
            return 4;
        },
        [](const std::vector<por::TourSnapshot> &shown)
        {
            // Not every group lets the party come close.
            return std::any_of(shown.begin(), shown.end(),
                               [](const auto &menu)
                               {
                                   return menu.choices[0] == "HAUGHTY";
                               });
        });
    check(menus.front().choices == std::vector<std::string>{"Fight", "Wait", "Flee", "Advance"},
          "Distant monsters can be advanced on, not parleyed with");
    const auto parley = std::find_if(menus.begin(), menus.end(),
                                     [](const auto &s)
                                     {
                                         return s.choices[0] == "HAUGHTY";
                                     });
    check(parley != menus.end() && parley[-1].choices.back() == "Parley",
          "Adjacent monsters can be parleyed with");
    check(!leader_could_speak || speaker == charming, "The leader speaks for the party if able");
    const auto &speaker_sheet = talkers.party->member(speaker).character.sheet();
    check(parley->dialogue.ends_with("\n" + speaker_sheet.name + " speaks for the party.") &&
              reaction_score == por::reaction_score(speaker_sheet.scores[rules::Ability::charisma]),
          "Whoever speaks for the party does so with the original's score for its Charisma");

    auto waiting = load_expedition(save, directory);
    (void)meet_camp_monsters(
        waiting,
        [](const por::TourSnapshot &) -> std::size_t
        {
            return 1;
        },
        // Some groups do not wait: the party camps until one leaves.
        [&](const std::vector<por::TourSnapshot> &shown)
        {
            return !shown.empty() && waiting.town.snapshot().dialogue.find(
                                         "The monsters go on their way.") != std::string::npos;
        });
    check(waiting.town.snapshot().dialogue.find("The monsters go on their way.") !=
              std::string::npos,
          "Waiting monsters that leave say so");
    auto fleeing = load_expedition(save, directory);
    (void)meet_camp_monsters(
        fleeing,
        [&](const por::TourSnapshot &) -> std::size_t
        {
            // A member who is down cannot escape on foot, so nobody would. The
            // dead are carried, so one does not hold the party back.
            heal(*fleeing.party);
            auto state = fleeing.party->checkpoint();
            state.roster[1].vitals.hit_points = 0;
            state.roster[1].vitals.dead = true;
            fleeing.party->restore(std::move(state));
            return 2;
        },
        // The walk to the street may already have fled a group.
        [&](const std::vector<por::TourSnapshot> &shown)
        {
            return !shown.empty() && fleeing.town.snapshot().dialogue.starts_with("You get away.");
        });
    check(fleeing.town.snapshot().dialogue.starts_with("You get away."),
          "A party that escapes, carrying its dead, says so");
}

// A parley with street monsters that reaches `outcome` (its first option, such
// as "PAY" or "STAY") and answers it with `option` (and `amount` when gold is
// asked for). The leader is the most charming member and parleys Abusive. Each
// try gives the script's dice a different seed, to reach the outcome wanted.
struct ParleyResult
{
    Expedition trip;
    std::uint64_t gold_before{};
    std::vector<std::string> said;
};

std::uint64_t party_gold(const CampaignParty &party)
{
    std::uint64_t gold = 0;
    for (const auto id : party.state().slots)
    {
        if (id)
        {
            gold += party.state().wealth[3];
        }
    }
    return gold;
}

std::optional<ParleyResult> parley_once(const std::filesystem::path &save,
                                        const std::filesystem::path &directory, unsigned paces,
                                        std::string_view outcome, std::string_view option,
                                        std::string_view amount)
{
    ParleyResult result{load_expedition(save, directory)};
    auto &[party, town] = result.trip;
    // Each try rolls its own dice: on the same ones, walking further can meet
    // the same monsters every time.
    opengold::test::TourAccess::seed_dice(town, paces + 1);
    MemberId charming{};
    for (const auto id : party->state().slots)
    {
        if (id && (!charming ||
                   party->member(id).character.sheet().scores[rules::Ability::charisma] >
                       party->member(charming).character.sheet().scores[rules::Ability::charisma]))
        {
            charming = id;
        }
    }
    party->make_leader(charming);
    if (town.snapshot().area_id == 0)
    {
        walk_to(town, party, 0, 4);
        step(town, party, 3);
    }
    walk_to(town, party, 14, 4);
    opengold::test::TourAccess::seed_dice(town, paces + 1);
    result.gold_before = party_gold(*party);
    bool parleyed = false, answered = false;
    for (unsigned camps = 0; camps < 80; ++camps)
    {
        check(route_camp(town, RestKind::short_rest), "Camp starts");
        for (unsigned n = 0;
             n < 2000 && (town.snapshot().phase == por::TourPhase::running ||
                          town.snapshot().phase == por::TourPhase::awaiting_continue ||
                          town.snapshot().phase == por::TourPhase::awaiting_input);
             ++n)
        {
            const auto &s = town.snapshot();
            if (s.phase == por::TourPhase::running)
            {
                town.advance(.5);
                continue;
            }
            if (s.phase == por::TourPhase::awaiting_input)
            {
                check(route_input(town, s.continue_ticket, amount), "The offer is typed");
                continue;
            }
            if (parleyed)
            {
                result.said.push_back(s.dialogue);
            }
            std::size_t pick = peaceful(s);
            if (s.choices.size() == 4 && s.choices[0] == "Fight")
            {
                pick = 3; // Advance until Parley.
            }
            else if (s.choices.size() == 5 && s.choices[0] == "HAUGHTY")
            {
                pick = 4;
                parleyed = true;
            }
            else if (parleyed && !answered && s.choices.size() > 1)
            {
                if (std::find(s.choices.begin(), s.choices.end(), outcome) == s.choices.end())
                {
                    return std::nullopt;
                }
                pick = std::size_t(std::find(s.choices.begin(), s.choices.end(), option) -
                                   s.choices.begin());
                answered = true;
            }
            check(route_choose(town, s.continue_ticket, pick), "Answer accepted");
        }
        if (parleyed)
        {
            if (!answered)
            {
                return std::nullopt;
            }
            result.said.push_back(town.snapshot().dialogue);
            return result;
        }
        if (town.snapshot().phase == por::TourPhase::combat)
        {
            return std::nullopt;
        }
        if (const auto &spending = party->state().short_rest)
        {
            party->finish_short_rest(spending->ticket);
        }
    }
    return std::nullopt;
}

ParleyResult parley(const std::filesystem::path &save, const std::filesystem::path &directory,
                    std::string_view outcome, std::string_view option,
                    std::string_view amount = "0",
                    const std::function<bool(const ParleyResult &)> &wanted = {})
{
    for (unsigned paces = 0; paces < 100; ++paces)
    {
        auto result = parley_once(save, directory, paces, outcome, option, amount);
        if (result && (!wanted || wanted(*result)))
        {
            return std::move(*result);
        }
    }
    throw std::runtime_error("No parley reached the " + std::string(outcome) + " outcome");
}

bool said(const ParleyResult &result, std::string_view text)
{
    return std::any_of(result.said.begin(), result.said.end(),
                       [&](const auto &line)
                       {
                           return line.find(text) != std::string::npos;
                       });
}

// A parley that goes well enough asks a toll or orders the party out; each
// answer reaches the original script's outcome with real coins and moves.
void slums_parley_outcomes(const std::filesystem::path &save,
                           const std::filesystem::path &directory)
{
    const auto fought = [](const ParleyResult &r)
    {
        return r.trip.town.snapshot().phase == por::TourPhase::combat;
    };
    const auto moved = [](const ParleyResult &r)
    {
        const auto pose = r.trip.town.snapshot().pose;
        return pose.x != 14 || pose.y != 4;
    };
    auto cheap = parley(save, directory, "PAY", "PAY", "1");
    check(said(cheap, "CHEAPSKATES") && fought(cheap) &&
              party_gold(*cheap.trip.party) == cheap.gold_before,
          "Too small a toll starts a fight and costs nothing");
    auto paid = parley(save, directory, "PAY", "PAY", "500");
    check(said(paid, "PAW THROUGH YOUR COINS") && !fought(paid) && !moved(paid) &&
              party_gold(*paid.trip.party) <= paid.gold_before / 2 + 6,
          "A large enough toll costs half the party's coins");
    auto surrendered = parley(save, directory, "PAY", "SURRENDER");
    check(said(surrendered, "ROB AND BLINDFOLD") && moved(surrendered) &&
              party_gold(*surrendered.trip.party) == 0 && !said(surrendered, "You get away."),
          "Surrender costs every coin and sends the party elsewhere");
    // Whether running works depends on the monsters met: faster ones catch the party.
    auto ran = parley(save, directory, "PAY", "RUN", "0",
                      [&](const ParleyResult &r)
                      {
                          return !fought(r);
                      });
    check(!fought(ran) && moved(ran) && said(ran, "You get away."),
          "Running from a toll as fast as the monsters gets away");
    auto left = parley(save, directory, "STAY", "LEAVE");
    check(!fought(left) && !moved(left), "Leaving when ordered out ends the meeting");
    auto stayed = parley(save, directory, "STAY", "STAY");
    check(fought(stayed), "Staying when ordered out starts a fight");
}

// The party meets street monsters on a camp and runs for the field's edge:
// those who get away rejoin it, those left on the field are lost, and the
// original script hears that the party fled.
void slums_flight(const std::filesystem::path &save, const std::filesystem::path &directory)
{
    auto trip = load_expedition(save, directory);
    auto &[party, town] = trip;
    if (town.snapshot().area_id == 0)
    {
        walk_to(town, party, 0, 4);
        step(town, party, 3);
    }
    walk_to(town, party, 14, 4);
    face_longest_view(town, party);
    for (unsigned camps = 0; camps < 80 && town.snapshot().phase != por::TourPhase::combat; ++camps)
    {
        check(route_camp(town, RestKind::short_rest), "Camp starts");
        while (town.snapshot().phase == por::TourPhase::running ||
               town.snapshot().phase == por::TourPhase::awaiting_continue)
        {
            const auto &s = town.snapshot();
            if (s.phase == por::TourPhase::running)
            {
                town.advance(.5);
            }
            else
            {
                check(route_choose(town, s.continue_ticket, stand_and_fight(s)), "Answer accepted");
            }
        }
        if (town.snapshot().phase != por::TourPhase::combat)
        {
            if (const auto &spending = party->state().short_rest)
            {
                party->finish_short_rest(spending->ticket);
            }
        }
    }
    check(town.snapshot().phase == por::TourPhase::combat, "Monsters attack the camp");
    if (town.monster_picture())
    {
        check(town.start_encounter(), "The monster close-up is dismissed");
    }
    const auto experience = party->member(party->state().slots[0]).experience;
    // A member that fails its flight stays and fights; the monsters wait for
    // what they see (AI-1). A seed whose fight ends with the party away, and
    // no monster killed, is used.
    std::unique_ptr<CombatDemo> fight;
    const auto before_flight = party->checkpoint();
    for (std::uint64_t seed = 42; seed < 242; ++seed)
    {
        fight.reset();
        party->restore(before_flight);
        fight = std::make_unique<CombatDemo>(module());
        auto &combat = *fight;
        combat.campaign_party(party);
        combat.encounter(*town.pending_encounter(), seed);
        const auto board = combat.combat().snapshot().battlefield;
        std::vector<rules::Cell> edges;
        for (int y = 0; y < board.height; ++y)
        {
            for (int x = 0; x < board.width; ++x)
            {
                if ((x == 0 || y == 0 || x == board.width - 1 || y == board.height - 1) &&
                    board.at({x, y}) != rules::Terrain::obstacle)
                {
                    edges.push_back({x, y});
                }
            }
        }
        const auto to_edge = [&](rules::Cell from)
        {
            int best = 1000;
            for (const auto edge : edges)
            {
                best =
                    std::min(best, std::max(std::abs(edge.x - from.x), std::abs(edge.y - from.y)));
            }
            return best;
        };
        for (unsigned n = 0;
             n < 2000 && combat.combat().snapshot().outcome == rules::Outcome::ongoing; ++n)
        {
            const auto s = combat.combat().snapshot();
            const auto offered = combat.combat().legal_commands();
            const auto mover = std::find_if(s.combatants.begin(), s.combatants.end(),
                                            [&](const auto &u)
                                            {
                                                return u.id == s.actor;
                                            });
            std::optional<rules::Command> pick;
            // A member that failed its flight fights on, as in the Flee mode.
            if (mover != s.combatants.end() && mover->side == rules::Side::party &&
                mover->can_flee && !s.reaction_pending)
            {
                for (const auto &c : offered)
                {
                    if (c.verb == "flee")
                    {
                        pick = c;
                    }
                }
                int closest = to_edge(mover->cell);
                if (!pick)
                {
                    for (const auto &c : offered)
                    {
                        if (c.verb == "move" && to_edge(c.destination) < closest)
                        {
                            pick = c;
                            closest = to_edge(c.destination);
                        }
                    }
                }
                if (!pick)
                {
                    for (const auto &c : offered)
                    {
                        if (c.verb == "end")
                        {
                            pick = c;
                        }
                    }
                }
            }
            check(combat.submit(pick ? *pick
                                     : choose_demo_command(combat.combat(), Searching::party)),
                  "Combat accepts the command");
        }
        const auto end = combat.combat().snapshot();
        if (end.outcome == rules::Outcome::fled &&
            std::none_of(end.combatants.begin(), end.combatants.end(),
                         [](const auto &unit)
                         {
                             return unit.side == rules::Side::opposition && unit.hit_points <= 0;
                         }))
        {
            break;
        }
    }
    auto &combat = *fight;
    const auto result = combat.combat().snapshot();
    check(result.outcome == rules::Outcome::fled, "The party flees the fight");
    check(town.resolve_combat(result), "Exploration accepts the flight");
    check(town.snapshot().phase != por::TourPhase::faulted &&
              town.script_variable(por::ecl_combat_result) == 129,
          "The original script hears that the party fled");
    bool someone_got_away = false;
    for (const auto &unit : result.combatants)
    {
        if (unit.side == rules::Side::party)
        {
            const auto &member = party->member(unit.id);
            const bool in_party =
                std::find(party->state().slots.begin(), party->state().slots.end(), unit.id) !=
                party->state().slots.end();
            if (unit.fled)
            {
                someone_got_away = true;
                check(in_party && !member.vitals.dead &&
                          member.vitals.hit_points == unit.hit_points &&
                          member.experience == experience,
                      "One who got away rejoins with its wounds and no experience for no kills");
            }
            else
            {
                check(!in_party && member.vitals.dead, "One left on the field is lost for good");
            }
        }
    }
    check(someone_got_away, "Someone got away");
}

// Tops every member up to `level` with the experience the lowest one lacks
// and advances them, standing in for the roaming fights and training halls a
// player meets between areas.
void reach_level(CampaignParty &party, int level, const std::string &reason)
{
    static constexpr std::array<unsigned, 11> experience_for{0,     0,     300,   900,   2700, 6500,
                                                             14000, 23000, 34000, 48000, 64000};
    unsigned lacking = 0;
    for (const auto id : party.state().slots)
    {
        if (id && !party.member(id).vitals.dead)
        {
            const auto has = party.member(id).experience;
            const auto needs = experience_for.at(static_cast<std::size_t>(level));
            lacking = std::max(lacking, needs > has ? needs - has : 0u);
        }
    }
    if (lacking)
    {
        party.award_experience(lacking, "test:whole-map-" + reason);
    }
    for (const auto id : party.state().slots)
    {
        while (id && party.can_advance(id) && party.member(id).character.sheet().level < level)
        {
            party.advance(id, party.default_advancement(id));
            keep_rest_choices(party);
        }
    }
}

// Brings the party home to New Phlan: from Kuto's Well through the Slums, or
// from the wilderness by its boats.
void go_home(Expedition &trip)
{
    auto &[party, town] = trip;
    // An opening in the east edge, one reachable without forcing a door if
    // there is one; locked doors on the way are bashed.
    const auto through_east_edge = [&](const Answer &answer)
    {
        std::optional<unsigned> way_out;
        for (unsigned y = 0; y < 16; ++y)
        {
            const auto &cell = town.map().at(15, y);
            if ((cell.walls[1] && cell.doors[1] != 1) ||
                (way_out && reachable(town.map(), town.snapshot().pose, 15, *way_out)))
            {
                continue;
            }
            way_out = y;
        }
        check(way_out.has_value(), "The area has a way out east");
        walk_to(town, party, 15, *way_out, peaceful, true);
        step(town, party, 1, answer);
    };
    // From Stojanow Gate, its passage opens south from the north side, and
    // its south edge leads to Podol Plaza.
    if (town.snapshot().area_id == 9 && !town.snapshot().overland)
    {
        walk_to(town, party, 4, 15, peaceful, true);
        step(town, party, 2, peaceful);
    }
    // Podol Plaza, Kuto's Well and the Slums lead east to New Phlan; the Temple of Bane's
    // block east to the street before it, and that east to the city's eastern
    // edge, where a boat goes home.
    for (const auto area : {18u, 29u, 20u, 24u, 31u})
    {
        if (town.snapshot().area_id == area && !town.snapshot().overland)
        {
            through_east_edge(area == 31 ? prefer({"BOAT"}) : peaceful);
        }
    }
    if (town.snapshot().overland && town.snapshot().script_id == 25)
    {
        const auto &world = opengold::test::TourAccess::overland_world(town);
        std::optional<unsigned> east;
        for (unsigned y = 35; y > 0 && !east; --y)
        {
            if (por::overland_passage(world.at(15, y)) == por::OverlandPassage::open &&
                por::overland_passage(world.at(16, y)) == por::OverlandPassage::open &&
                overland_heading(town, town.snapshot().overland_x, town.snapshot().overland_y, 15,
                                 y))
            {
                east = y;
            }
        }
        check(east.has_value(), "The western window has a way east");
        travel_to(town, party, 15, *east);
        travel(town, party, 2);
    }
    const auto ashore = [&]
    {
        return !town.snapshot().overland;
    };
    if (town.snapshot().overland && town.snapshot().script_id == 27)
    {
        travel_to(town, party, 9, 29, prefer({"TAKE BOAT"}), ashore);
    }
    if (town.snapshot().overland && town.snapshot().script_id == 26)
    {
        travel_to(town, party, 7, 29, prefer({"TAKE BOAT"}), ashore);
    }
    check(town.snapshot().area_id == 0 && !town.snapshot().overland,
          "The party comes home to New Phlan");
}

// A night at New Phlan's inn, south of (4,11): eight hours' Long Rest.
void stay_at_inn(Expedition &trip)
{
    auto &[party, town] = trip;
    walk_to(town, party, 4, 11);
    int confirmations = 0;
    const auto rates = party->coin_rates();
    const auto fee = static_cast<unsigned>(rates.worth[4] / rates.worth[rates.price_coin]);
    step(town, party, 2, inn_answer(true, fee, confirmations));
    check(confirmations == 1, "The inn asks once whether to stay");
    keep_rest_choices(*party);
    InnRestRequest stay;
    if (earned_campaign)
    {
        stay.until_healed = true;
        stay.use_healing_spells = true;
        stay.wake_minute = 6 * 60;
    }
    check(town.start_inn_rest(stay), "The party rests in its paid room");
    settle(town, party);
    if (town.snapshot().pose.y == 12)
    {
        step(town, party, 0);
    }
}

// Calls on City Hall's clerk, who pays the rewards due and names up to three
// commissions, each accepted; returns what was said.
std::string call_on_city_hall(Expedition &trip)
{
    auto &[party, town] = trip;
    std::string said;
    // The town script locks the hall from the fourteenth hour to midnight;
    // the party waits at the inn.
    for (unsigned nights = 0; town.script_variable(por::ecl_clock_hour) >= 14; ++nights)
    {
        check(nights < 3, "The party waits at the inn until City Hall opens");
        stay_at_inn(trip);
    }
    visit_city_hall_clerk(town, party,
                          [&](const por::TourSnapshot &s)
                          {
                              said += s.dialogue + "\n";
                              return prefer({"YES", "ACCEPT"})(s);
                          });
    // Out of the hall, so a later call is a new visit.
    walk_to(town, party, 2, 4);
    return said;
}

// The council's auction commission (0x4AB0 = 1): through the Slums and
// Kuto's Well to Podol Plaza, where the party sneaks to the auction at (7,7);
// the crowd notices it and the auction is called off, which is the mission
// done (254). A roaming group that blows its cover first means another visit.
void attend_the_auction(Expedition &trip)
{
    auto &[party, town] = trip;
    const auto flag = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    const Answer fight = [](const por::TourSnapshot &s) -> std::size_t
    {
        return s.choices.size() == 4 && s.choices[0] == "Fight" ? 0 : prefer({"Bash"})(s);
    };
    const auto to_kutos_well = [&]
    {
        walk_to(town, party, 0, 4);
        step(town, party, 3);
        check(town.snapshot().area_id == 20, "New Phlan's west gate leads into the Slums");
        unsigned edge = 16;
        for (unsigned y = 0; y < 16 && edge == 16; ++y)
        {
            if (town.map().at(0, y).doors[3] == 1)
            {
                edge = y;
            }
        }
        walk_to(town, party, 0, edge, fight, true);
        step(town, party, 3, fight);
        check(town.snapshot().area_id == 29, "The Slums' west doorway leads into Kuto's Well");
    };
    const auto sneaking = prefer({"SNEAK, REMAINING UNSEEN", "HAUGHTY", "Fight", "MOVE IN CLOSER"});
    for (unsigned visits = 0; visits < 10 && flag(0x4AB0) != 254; ++visits)
    {
        if (town.snapshot().area_id == 18)
        {
            go_home(trip);
        }
        if (town.snapshot().area_id == 0)
        {
            to_kutos_well();
        }
        recover_for_route(trip);
        enter_podol(trip, sneaking);
        visit(town, party, 7, 7, sneaking);
    }
    check(flag(0x4AB0) == 254, "On the council's mission the party learns of the auction");
    go_home(trip);
}

// In Valjevo Castle's northeast quarter, the scribes' building at its
// southeast corner (event 137, (13..15,12..15) of map 4): searched after a
// first visit, one search in nine finds the evidence that Cadorna sought the
// Pool of Radiance for himself (0x4ABE = 254, ECL5:4 0xADA6). From Stojanow
// Gate's north side, by the old town and the castle's northwest grounds, and
// back.
void find_cadorna_evidence(Expedition &trip, std::string &heard)
{
    auto &[party, town] = trip;
    const auto flag = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    const Answer fighting = [&heard](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"ATTACK", "Fight", "Bash", "YES"})(s);
    };
    walk_to(town, party, 4, 0, peaceful);
    step(town, party, 0, peaceful);
    walk_to(town, party, 3, 0, peaceful, true);
    step(town, party, 0, fighting);
    const auto east = edge_opening(town.map(), town.snapshot().pose, 1);
    walk_to(town, party, east.x, east.y, fighting, true);
    step(town, party, 1, fighting);
    check(town.snapshot().area_id == 4 && town.snapshot().script_id == 4,
          "The castle's northwest grounds lead east into its northeast quarter");
    heal(*party);
    walk_to(town, party, 14, 12, fighting, true);
    route_set_searching(town, true);
    for (unsigned n = 0; n < 200 && flag(0x4ABE) < 254; ++n)
    {
        heal(*party);
        walk_to(town, party, n % 2 ? 15 : 13, n % 2 ? 15 : 14, fighting, true);
    }
    route_set_searching(town, false);
    check(flag(0x4ABE) == 254 && heard.find("HARD EVIDENCE") != std::string::npos,
          "Searching the scribes' building finds the evidence of Cadorna's treachery");
    heal(*party);
    const auto west = edge_opening(town.map(), town.snapshot().pose, 3);
    walk_to(town, party, west.x, west.y, fighting, true);
    step(town, party, 3, fighting);
    walk_to(town, party, 3, 15, fighting, true);
    step(town, party, 2, fighting);
    walk_to(town, party, 4, 15, peaceful, true);
    step(town, party, 2, peaceful);
    check(town.snapshot().area_id == 9, "The old town's south edge leads back to Stojanow Gate");
}

// From New Phlan by the harbor's western boat and Podol Plaza to Stojanow
// Gate, taken, and through it onto its north side.
void through_taken_gate(Expedition &trip)
{
    auto &[party, town] = trip;
    walk_to(town, party, 11, 2);
    step(town, party, 0, prefer({"WEST"}));
    walk_to(town, party, 14, 1);
    step(town, party, 1, prefer({"STAY"}));
    travel_to(town, party, 11, 28, prefer({"NORTH"}),
              [&]
              {
                  return !town.snapshot().overland;
              });
    walk_to(town, party, 4, 0, peaceful);
    step(town, party, 0, peaceful);
    check(town.snapshot().area_id == 9, "Podol Plaza's north edge leads to Stojanow Gate");
    walk_to(town, party, 7, 12, peaceful);
    for (unsigned steps = 0; steps < 8 && town.snapshot().pose.y > 6; ++steps)
    {
        step(town, party, 0, peaceful);
    }
    check(town.snapshot().pose.y <= 6, "The taken gate lets the party through to its north side");
}

// The whole map with one party (issue #4): from Mendor's Library, where the
// expedition chain leaves it in Kuto's Well, through every area as the
// council's commissions open them, to Tyranthraxus's fall and the walk home.
// Between areas the party goes home and calls on City Hall; reach_level()
// brings it to the level each area's audit plays. Each stage starts with a
// save in `folder`; `first` skips the stages before it, to play on from one.
void whole_map(Expedition &trip, const std::filesystem::path &directory,
               const std::filesystem::path &folder, std::string_view first = {})
{
    auto &[party, town] = trip;
    const auto flag = [&](std::uint16_t address)
    {
        return town.script_variable(por::EclAddress{address});
    };
    std::string heard;
    const std::vector<std::pair<std::string_view, std::function<void()>>> stages{
        {"home",
         [&]
         {
             go_home(trip);
             call_on_city_hall(trip);
         }},
        {"auction",
         [&]
         {
             attend_the_auction(trip);
             call_on_city_hall(trip);
             check(flag(0x4AB0) == 255, "City Hall pays for the auction mission");
         }},
        {"sokal",
         [&]
         {
             play_sokal_keep(trip, directory);
             call_on_city_hall(trip);
             check(flag(0x4AA7) == 255, "City Hall pays for Sokal Keep");
         }},
        {"temple",
         [&]
         {
             reach_level(*party, 5, "temple");
             play_temple_of_bane(trip, directory);
             go_home(trip);
         }},
        {"nomads",
         [&]
         {
             play_nomad_camp(trip);
             go_home(trip);
         }},
        {"kovel",
         [&]
         {
             // The wizard rests to cast Knock on the guild's cabinet again;
             // the days on the wilderness map make the party eligible.
             stay_at_inn(trip);
             play_kovel_mansion(trip, directory);
             go_home(trip);
             call_on_city_hall(trip);
         }},
        {"pyramid",
         [&]
         {
             reach_level(*party, 6, "pyramid");
             play_pyramid(trip);
             go_home(trip);
         }},
        {"kobolds",
         [&]
         {
             reach_level(*party, 7, "kobolds");
             play_kobold_caves(trip);
             go_home(trip);
         }},
        {"lizards",
         [&]
         {
             play_lizard_keep(trip);
             go_home(trip);
         }},
        {"graveyard",
         [&]
         {
             reach_level(*party, 8, "graveyard");
             call_on_city_hall(trip);
             play_valhingen_graveyard(trip);
             go_home(trip);
         }},
        {"sites",
         [&]
         {
             call_on_city_hall(trip);
             check(flag(0x4A8C) == 255, "City Hall sends the party for the Bivant heir");
             std::string western;
             into_western_window(trip, western);
             visit_diogenes(trip, western);
             raid_buccaneers_base(trip, western);
             go_home(trip);
             call_on_city_hall(trip);
         }},
        // A party that opened Cadorna's family treasure is never offered his
        // commissions; the castle's evidence against him brings the
        // council's message for the Zhentil keep instead, which the clerk no
        // longer gives once Tyranthraxus is beaten.
        {"evidence",
         [&]
         {
             reach_level(*party, 9, "castle");
             drive_through_stojanow_gate(trip, heard);
             find_cadorna_evidence(trip, heard);
             // Back south through the gate, its towers' garrisons and the
             // bugbears beyond its passage beaten: the gate is taken.
             play_stojanow_gate(trip, heard);
             go_home(trip);
         }},
        {"outpost",
         [&]
         {
             call_on_city_hall(trip);
             check(flag(0x4A98) == 255, "City Hall sends the party to the Zhentil keep");
             std::string western;
             into_western_window(trip, western);
             visit_zhentil_outpost(trip, western);
             go_home(trip);
         }},
        {"castle",
         [&]
         {
             // The mystic who joined against the graveyard's undead stays
             // behind, leaving an NPC place for Genheeris.
             for (const auto id : party->state().slots)
             {
                 if (id && party->member(id).character.sheet().name == "Mystic")
                 {
                     party->remove(id);
                 }
             }
             // Tyranthraxus's Legendary Actions (MONSTER-2) beat a level-9
             // party worn by his guards' fight, which no rest separates.
             reach_level(*party, 10, "castle");
             through_taken_gate(trip);
             play_valjevo_castle(trip, heard);
         }},
        // The old town's alarms (0x4A6A bits 1 and 2), raised by its temple
        // and smithy and never cleared, keep the castle's inner gate from
        // asking its password; the old town and the gate's towers come after
        // the victory.
        {"south", [&]
         {
             through_taken_gate(trip);
             play_valjevo_old_town(trip, heard);
             go_home(trip);
         }}};
    bool playing = first.empty();
    // The mad man who joined in New Phlan attacks passers-by and brings the
    // watch; Tyr's priest asks the party to leave him in the temple's care.
    for (const auto id : party->state().slots)
    {
        if (id && party->member(id).character.sheet().name == "Mad Man")
        {
            party->remove(id);
        }
    }
    for (const auto &[name, play] : stages)
    {
        playing = playing || name == first;
        if (!playing)
        {
            continue;
        }
        write_campaign_file(folder / ("whole-map-" + std::string(name) + ".ogs"),
                            encode_campaign(*party, &town, campaign_asset_identity(directory)));
        std::cout << "Whole map: " << name << '\n';
        route.stage(name);
        play();
    }
    check(playing, "The whole map plays from the named stage");
    check(flag(0x4AFD) == 255 && town.snapshot().area_id == 0,
          "One party plays the whole map from Mendor's Library to the victory");
}

// A new Original Rules party: the actual creation rolls fund its purchases,
// and the original's legal Modify controls set its starting scores and HP.
Expedition create_earned_party(const std::filesystem::path &directory)
{
    auto party =
        new_campaign_party({GameRules::Set::original, original::default_aging}, rules_files());
    const std::array classes{"fighter", "fighter", "fighter", "cleric", "cleric", "magic_user"};
    const std::array names{"Arden", "Bryn", "Cora", "Darin", "Elin", "Fenn"};
    for (std::size_t slot = 0; slot < classes.size(); ++slot)
    {
        CharacterCreator creator(party->character_rules(), slot + 1);
        creator.select(rules::CreationField::race, "human");
        creator.select(rules::CreationField::character_class, classes[slot]);
        creator.name(names[slot]);
        for (int page = 0; page < 3; ++page)
        {
            creator.next();
        }
        creator.roll();
        const auto gold = creator.starting_gold();
        auto draft = creator.draft();
        for (const auto row :
             {rules::ModifyRow::strength, rules::ModifyRow::intelligence, rules::ModifyRow::wisdom,
              rules::ModifyRow::dexterity, rules::ModifyRow::constitution,
              rules::ModifyRow::charisma, rules::ModifyRow::hit_points})
        {
            for (unsigned step = 0; step < 150; ++step)
            {
                const auto next = creator.rules().modified(draft, row, rules::ModifyStep::raise);
                if (next.rules_data == draft.rules_data)
                {
                    break;
                }
                draft = next;
            }
        }
        for (int page = 0; page < 3; ++page)
        {
            creator.next();
        }
        const auto id = party->add_pc(creator.create_character());
        party->modify(id, draft);
        party->add_coins(Coin::gold, gold);
        check(party->member(id).experience == 0, "The earned campaign starts with no experience");
    }
    auto town = por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
    use_shop_data(town);
    town.companion_rules(party->character_rules(), repository_companions());
    town.campaign_party(party);
    settle(town, party);
    return {party, std::move(town)};
}

void walk_to_earned_arms_shop(Expedition &trip)
{
    auto &[party, town] = trip;
    const auto hour = town.script_variable(por::ecl_clock_hour);
    if (hour < 6 || hour >= 11)
    {
        // Regular business hours leave enough time to walk across town.
        const auto until_morning = (8 + 24 - hour) % 24;
        check(town.wait_for(std::chrono::hours{until_morning}),
              "The party waits until morning to visit the arms shop");
    }
    walk_into_shop(town, party, 13, 8);
}

void buy_earned_gear(Expedition &trip, bool armor_upgrade = false)
{
    auto &[party, town] = trip;
    walk_to_earned_arms_shop(trip);
    check(town.snapshot().phase == por::TourPhase::shopping,
          "The earned party enters the arms shop");
    for (unsigned slot = 0; slot < 6; ++slot)
    {
        party->select(PartySlot{slot});
        const auto weapon = slot < 3 ? 36U : slot < 5 ? 23U : 33U;
        const std::vector<unsigned> types =
            armor_upgrade ? (slot < 5 ? std::vector<unsigned>{58} : std::vector<unsigned>{})
                          : (slot < 5 ? std::vector<unsigned>{weapon, 55, 59}
                                      : std::vector<unsigned>{weapon});
        for (const auto type : types)
        {
            const auto &stock = town.shop_stock();
            const auto found = std::ranges::find_if(stock,
                                                    [&](const por::Equipment &item)
                                                    {
                                                        return item.stored.type == type;
                                                    });
            check(found != stock.end(), "The original shop has the requested starting equipment");
            check(route_buy(town, town.snapshot().continue_ticket, found - stock.begin()),
                  "The available gold pays for actual equipment");
            const auto id = party->selected();
            const auto gained = party->member(id).character.inventory().items().back().id;
            (void)party->auto_equip(id, gained, UnidentifiedMagic::equip);
        }
    }
    check(route_leave_shop(town, town.snapshot().continue_ticket),
          "The earned party leaves the shop");
    settle(town, party);
    party->select(PartySlot{0});
}

bool walk_to_door(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
                  unsigned x, unsigned y, const std::string &kind, const Answer &answer,
                  bool bash_doors, bool camp_when_hurt, std::optional<unsigned> only_facing,
                  std::string *failures);

void raise_earned_dead(Expedition &trip)
{
    auto &[party, town] = trip;
    const auto dead = [&]
    {
        return std::ranges::any_of(party->state().slots,
                                   [&](MemberId id)
                                   {
                                       return id && party->member(id).vitals.dead;
                                   });
    };
    if (!dead())
    {
        return;
    }
    // Reload an early loss instead of spending the whole training fund
    // on resurrection. Later recoveries still use the actual temple service.
    if (party->purse_gold() < 15000)
    {
        throw std::runtime_error("The earned party cannot afford recovery");
    }
    check(walk_to_door(town, party, 11, 3, "temple", peaceful, false, false, {}, nullptr),
          "The earned party visits Tyr's temple after casualties");
    check(route_explore(town, por::ExplorationCommand::forward), "The party enters the temple");
    settle(town, party,
           [&](const por::TourSnapshot &s)
           {
               if (s.dialogue.find("gold cannot pay") != std::string::npos ||
                   std::ranges::any_of(s.choices,
                                       [](const std::string &choice)
                                       {
                                           return choice.find("beyond Raise Dead") !=
                                                  std::string::npos;
                                       }))
               {
                   throw std::runtime_error("The earned party cannot afford recovery");
               }
               if (dead())
               {
                   for (std::size_t n = 0; n < s.choices.size(); ++n)
                   {
                       if (s.choices[n].starts_with("Raise Dead (") || s.choices[n] == "Pay")
                       {
                           return n;
                       }
                       for (const auto id : party->state().slots)
                       {
                           if (id && party->member(id).vitals.dead &&
                               s.choices[n] == party->member(id).character.sheet().name)
                           {
                               return n;
                           }
                       }
                   }
               }
               return prefer({"Leave", "Back", "YES"})(s);
           });
    check(!dead(), "Actual temple services restore the earned party's dead");
}

// Sell spare weapons and armor through the same shop service as the UI.
// Arena funding also sells unused magic: known scrolls first provide
// identification fees for the more valuable, still-hidden items.
void sell_earned_spares(Expedition &trip, bool training_funds = false)
{
    auto &[party, town] = trip;
    walk_to_earned_arms_shop(trip);
    check(town.snapshot().phase == por::TourPhase::shopping, "The merchant opens for earned sales");
    const SaleMarket market{town.shop_stock(), town.town_stock()};
    std::vector<std::pair<MemberId, std::uint64_t>> all_spares;
    for (const auto id : party->state().slots)
    {
        if (!id)
        {
            continue;
        }
        const auto &member = party->member(id);
        // A quest companion's pack may hold their only weapon, still unready.
        if (!member.npc_source.empty())
        {
            continue;
        }
        std::vector<std::uint64_t> spares;
        for (const auto &[item, source] : member.item_sources)
        {
            if (std::getenv("OPENGOLD_TRACE"))
            {
                std::cerr << "TRACE earned inventory " << member.character.sheet().name << ' '
                          << unsigned(source.stored.type) << " value " << source.stored.value
                          << " bonus " << source.stored.magic_bonus << " offer "
                          << party->sale_offer(id, item, market) << '\n';
            }
            if (std::ranges::find(member.equipped, item) == member.equipped.end() &&
                ((source.stored.type >= 1 && source.stored.type <= 46) ||
                 (source.stored.type >= 51 && source.stored.type <= 59) ||
                 (training_funds && source.stored.magic_bonus > 0)) &&
                source.stored.magic_bonus >= 0 && !source.stored.cursed_raw)
            {
                spares.push_back(item);
            }
        }
        for (const auto item : spares)
        {
            all_spares.emplace_back(id, item);
        }
    }
    std::stable_sort(all_spares.begin(), all_spares.end(),
                     [&](const auto &a, const auto &b)
                     {
                         const auto &left = party->member(a.first).item_sources.at(a.second);
                         const auto &right = party->member(b.first).item_sources.at(b.second);
                         return std::pair{!left.identified() && left.stored.magic_bonus > 0,
                                          left.stored.magic_bonus} <
                                std::pair{!right.identified() && right.stored.magic_bonus > 0,
                                          right.stored.magic_bonus};
                     });
    for (const auto &[id, item] : all_spares)
    {
        const auto source = party->member(id).item_sources.at(item);
        if (!source.identified() && source.stored.magic_bonus > 0)
        {
            if (party->purse_gold() < 200 || source.stored.value < 1000)
            {
                continue;
            }
            check(party->identify_at_shop(id, item), "The party pays to identify a valuable spare");
        }
        (void)party->sell(id, item, market);
    }
    check(route_leave_shop(town, town.snapshot().continue_ticket),
          "The party leaves after selling spares");
    settle(town, party);
}

// Walk through each real training hall. Only its own offered, affordable
// training is selected; magic-users learn through the actual spell menu.
void train_earned_party(Expedition &trip, std::optional<MemberId> only = {})
{
    auto &[party, town] = trip;
    keep_rest_choices(*party);
    check(town.snapshot().area_id == 0, "Earned training starts back in New Phlan");
    std::set<std::pair<MemberId, int>> tried;
    const auto rank = [&](MemberId id)
    {
        const auto &sheet = party->member(id).character.sheet();
        const auto &levels = sheet.original->class_levels;
        return std::pair{sheet.level, levels[0] ? 0 : levels[5] ? 1 : 2};
    };
    for (unsigned visits = 0; visits < 60 && party->purse_gold() >= 1000; ++visits)
    {
        std::optional<MemberId> trainee;
        for (const auto id : party->state().slots)
        {
            if (id && (!only || id == *only) && party->ready_to_advance(id) &&
                !party->member(id).vitals.dead &&
                !tried.contains({id, party->member(id).character.sheet().level}) &&
                (!trainee || rank(id) < rank(*trainee)))
            {
                trainee = id;
            }
        }
        if (!trainee)
        {
            return;
        }
        const auto id = *trainee;
        const auto level = party->member(id).character.sheet().level;
        const auto name = party->member(id).character.sheet().name;
        const auto &levels = party->member(id).character.sheet().original->class_levels;
        const unsigned x = levels[0] ? 5 : levels[5] ? 7 : 8;
        tried.emplace(id, level);
        bool selected = false;
        const Answer answer = [&](const por::TourSnapshot &s)
        {
            // Reach the correct guild, declining other halls and the arena.
            if (s.pose.x != x || s.pose.y != 0)
            {
                return prefer({"NO", "Cancel", "Back"})(s);
            }
            if (s.dialogue.find("Choose a spell") != std::string::npos)
            {
                // Learn Fireball at level five for the Temple of Bane's orc horde.
                for (const char *spell :
                     {"Stinking Cloud", "Knock", "Fireball", "Haste", "Magic Missile"})
                {
                    const auto found = std::ranges::find(s.choices, spell);
                    if (found != s.choices.end())
                    {
                        return static_cast<std::size_t>(found - s.choices.begin());
                    }
                }
                return std::size_t{0};
            }
            if (party->member(id).character.sheet().level == level)
            {
                const auto train = std::ranges::find(s.choices, "Train");
                if (train != s.choices.end())
                {
                    return static_cast<std::size_t>(train - s.choices.begin());
                }
                const auto member = std::ranges::find(s.choices, name);
                if (!selected && member != s.choices.end())
                {
                    selected = true;
                    return static_cast<std::size_t>(member - s.choices.begin());
                }
            }
            return prefer({"Cancel", "Exit", "Back", "YES"})(s);
        };
        walk_to(town, party, x, 1, answer);
        walk_to(town, party, x, 0, answer);
        if (party->member(id).character.sheet().level == level)
        {
            check(route_explore(town, por::ExplorationCommand::look),
                  "The earned party visits a training hall");
            settle(town, party, answer);
        }
        walk_to(town, party, x, 1);
    }
}

// The original arena pays only the champion 100 XP per level on a win.
// These are actual mirror fights, including losses and recovery at the inn;
// no experience is supplied by setup or by a direct award call.
void practice_earned_party(Expedition &trip, const std::filesystem::path &directory,
                           const std::filesystem::path &folder, bool spell_study = false,
                           bool basic_practice = false)
{
    sell_earned_spares(trip, true);
    const auto assets = campaign_asset_identity(directory);
    const auto ready = [&](MemberId id)
    {
        const auto &sheet = trip.party->member(id).character.sheet();
        if (spell_study)
        {
            return !sheet.original->class_levels[5] || sheet.level >= 4;
        }
        return sheet.level >= (basic_practice ? (sheet.original->class_levels[2] ? 4 : 5)
                                              : (sheet.original->class_levels[2] ? 7 : 6));
    };
    for (unsigned duels = 0; duels < 1800; ++duels)
    {
        std::optional<MemberId> trainee;
        for (const auto id : trip.party->state().slots)
        {
            if (id && trip.party->member(id).npc_source.empty() && !ready(id))
            {
                trainee = id;
                break;
            }
        }
        if (!trainee)
        {
            for (MemberId id = 1; id <= 6; ++id)
            {
                trip.party->move_member(id, id - 1);
            }
            return;
        }
        stay_at_inn(trip);
        const auto before_training = trip.party->purse_gold();
        if (!spell_study || trip.party->ready_to_advance(*trainee))
        {
            train_earned_party(trip, trainee);
        }
        if (ready(*trainee))
        {
            continue;
        }
        if (trip.party->purse_gold() != before_training)
        {
            // Leave the hall after training, so the arena master gets a
            // fresh visit rather than the earlier declined offer.
            stay_at_inn(trip);
        }
        check(trip.party->purse_gold() >= 1000,
              "Earned sales still fund the required guild training");
        trip.party->move_member(*trainee, 0);
        trip.party->select(PartySlot{0});
        const auto checkpoint = folder / "arena-practice.ogs";
        write_campaign_file(checkpoint, encode_campaign(*trip.party, &trip.town, assets));
        bool played = false;
        for (unsigned attempt = 0; attempt < 40 && !played; ++attempt)
        {
            if (attempt)
            {
                trip = load_expedition(checkpoint, directory, 52000 + duels * 40 + attempt);
            }
            auto &[party, town] = trip;
            const auto nearest = [&](unsigned event)
            {
                std::optional<std::pair<unsigned, unsigned>> best;
                const auto pose = town.snapshot().pose;
                const auto distance = [&](std::pair<unsigned, unsigned> at)
                {
                    return std::abs(int(at.first) - int(pose.x)) +
                           std::abs(int(at.second) - int(pose.y));
                };
                for (unsigned y = 0; y < 16; ++y)
                {
                    for (unsigned x = 0; x < 16; ++x)
                    {
                        if (town.map().at(x, y).event_number() == event &&
                            (!best || distance({x, y}) < distance(*best)))
                        {
                            best = std::pair{x, y};
                        }
                    }
                }
                check(best.has_value(), "The original training hall and arena are on the map");
                return *best;
            };
            const Answer duel = [&](const por::TourSnapshot &s)
            {
                if (s.dialogue.find("SEEK A PARTNER") != std::string::npos)
                {
                    return prefer({"NO"})(s);
                }
                return prefer({"YES", "Exit", "Cancel"})(s);
            };
            try
            {
                const auto fought = fights_started.size();
                const auto hall = nearest(10);
                walk_to(town, party, hall.first, hall.second, duel);
                check(town.snapshot().script_id == 11,
                      "The earned trainee enters the actual guild hall");
                const auto arena = nearest(14);
                walk_to(town, party, arena.first, arena.second, duel);
                check(fights_started.size() > fought && fights_started.back().cells.size() == 2 &&
                          fights_started.back().cells.contains(*trainee) &&
                          fights_started.back().cells.contains(1000),
                      "The trainee plays a real arena duel against its mirror");
                played = true;
            }
            catch (const std::runtime_error &error)
            {
                if (std::string_view(error.what()) != "The party wins its fight")
                {
                    throw;
                }
            }
        }
        check(played, "The earned arena attempt completes through actual play");
        if (duels % 25 == 0)
        {
            const auto &member = trip.party->member(*trainee);
            std::cout << "Arena " << duels << ": " << member.character.sheet().name << " level "
                      << member.character.sheet().level << ", xp " << member.experience << ", gold "
                      << trip.party->purse_gold() << '\n'
                      << std::flush;
        }
    }
    throw std::runtime_error("The earned party completes its bounded arena practice");
}

// A reproducible, player-command campaign. Checkpoints are real campaign
// saves; retries reload an entire stage, including its exploration state,
// through the same Normal-difficulty reseeding service the game uses.
void original_campaign(const std::filesystem::path &directory, const std::filesystem::path &folder,
                       std::string_view first = {})
{
    earned_campaign = true;
    std::filesystem::create_directories(folder);
    auto trip = first.empty() ? create_earned_party(directory)
                              : load_expedition(folder / (std::string(first) + ".ogs"), directory);
    if (!first.empty() && trip.town.snapshot().area_id == 0)
    {
        stay_at_inn(trip);
    }
    const auto home = [&]
    {
        go_home(trip);
        (void)call_on_city_hall(trip);
        sell_earned_spares(trip);
        const auto slots = trip.party->state().slots;
        for (const auto id : slots)
        {
            if (id && !trip.party->member(id).npc_source.empty() &&
                trip.party->member(id).vitals.dead)
            {
                trip.party->remove(id);
            }
        }
        raise_earned_dead(trip);
        stay_at_inn(trip);
        train_earned_party(trip);
        stay_at_inn(trip);
        recover(trip.town, trip.party);
    };
    const std::vector<std::pair<std::string_view, std::function<void()>>> stages{
        {"opening",
         [&]
         {
             buy_earned_gear(trip);
             check(std::ranges::all_of(trip.party->state().roster,
                                       [](const PartyMember &member)
                                       {
                                           return member.experience == 0;
                                       }),
                   "Purchasing starting equipment grants no unearned experience");
             stay_at_inn(trip);
             auto &[party, town] = trip;
             walk_to(town, party, 0, 4);
             step(town, party, 3);
             walk_to(town, party, 12, 1);
             check(town.script_variable(por::ecl_slums_orc_victory) == 255,
                   "The earned party defeats the four orcs");
             home();
         }},
        {"ohlo",
         [&]
         {
             // Report the first victory and recover in town before the longer
             // journey to Ohlo and the Old Rope Guild.
             auto &[party, town] = trip;
             walk_to(town, party, 0, 4);
             step(town, party, 3);
             (void)enter_ohlo_room(trip, 250);
             walk_to(town, party, 14, 12, quest_answer, true, true);
             step(town, party, 1, quest_answer, "OHLO");
             (void)enter_ohlo_room(trip, 255);
             home();
         }},
        {"slums",
         [&]
         {
             auto &[party, town] = trip;
             walk_to(town, party, 0, 4);
             step(town, party, 3);
             const auto fighting = prefer({"Bash", "Fight", "ATTACK", "FIGHT", "YES"});
             // The supplied cluebook's first lairs and hidden caches. Search
             // is a real exploration control, including its time and risks.
             route_set_searching(town, true);
             for (const auto &[x, y] : std::array<std::pair<unsigned, unsigned>, 7>{
                      {{5, 2}, {9, 1}, {7, 1}, {2, 3}, {0, 3}, {3, 10}, {4, 10}}})
             {
                 walk_to(town, party, x, y, fighting, true, true);
                 for (unsigned search = 0; search < 3; ++search)
                 {
                     check(route_explore(town, por::ExplorationCommand::look),
                           "The party searches a Slums lair");
                     settle(town, party, fighting);
                 }
                 recover(town, party);
             }
             walk_to(town, party, 1, 0, fighting, true, true);
             step(town, party, 3, fighting);
             check(town.snapshot().pose.x == 0 && town.snapshot().pose.y == 0,
                   "The party walks through the secret room's illusory wall");
             check(route_explore(town, por::ExplorationCommand::look),
                   "The party searches the secret treasure room");
             settle(town, party, fighting);
             step(town, party, 1, fighting);
             route_set_searching(town, false);
             visit(town, party, 1, 5, fighting);
             for (unsigned pace = 0;
                  pace < 250 && town.script_variable(por::EclAddress{0x4A80}) < 15; ++pace)
             {
                 walk_to(town, party, pace % 2 ? 14 : 12, 4, fighting, true, true);
             }
             home();
         }},
        {"kuto",
         [&]
         {
             auto &[party, town] = trip;
             enter_kutos_well(trip, folder, directory);
             walk_to(town, party, 7, 7, catacomb_answer("FIGHT"), false, true);
             walk_to(town, party, 10, 3, catacomb_answer("FIGHT"));
             check(town.script_variable(por::EclAddress{0x4A24}) == 255,
                   "The earned party defeats Norris");
             walk_to(town, party, 13, 1, catacomb_answer("FIGHT"), false, true);
             walk_to(
                 town, party, 7, 7,
                 [](const por::TourSnapshot &s)
                 {
                     return prefer({s.dialogue.find("CLIMB UP") != std::string::npos ? "YES" : "NO",
                                    "Bash"})(s);
                 },
                 true);
             home();
         }},
        {"sokal",
         [&]
         {
             play_sokal_keep(trip, directory);
             home();
         }},
        {"auction",
         [&]
         {
             attend_the_auction(trip);
             home();
         }},
        {"cadorna",
         [&]
         {
             home();
             auto &[party, town] = trip;
             visit_city_hall_clerk(town, party, prefer({"YES", "ACCEPT"}));
             walk_to(town, party, 0, 4);
             step(town, party, 3);
             auto edge = edge_opening(town.map(), town.snapshot().pose, 3);
             walk_to(town, party, edge.x, edge.y, peaceful, true, true);
             step(town, party, 3);
             check(town.snapshot().area_id == 29, "The earned party walks west to Kuto's Well");
             enter_podol(trip);
             walk_to(town, party, 4, 15);
             step(town, party, 2);
             check(town.snapshot().area_id == 2, "The earned party enters the textile house");
             const auto fighting = prefer({"Bash", "Fight", "FIGHT", "ATTACK"});
             for (const auto &[x, y] :
                  std::array<std::pair<unsigned, unsigned>, 3>{{{4, 10}, {3, 11}, {12, 14}}})
             {
                 recover(town, party);
                 walk_to(town, party, x, y, fighting, true);
             }
             check(town.script_variable(por::EclAddress{0x4AC8}) == 1,
                   "The earned party retrieves Cadorna's box sealed");
             walk_to(town, party, 2, 15,
                     prefer({"Bash", "FREE", "UNLOCK", "PARLAY", "NICE", "YES"}), true);
             edge = edge_opening(town.map(), town.snapshot().pose, 0);
             walk_to(town, party, edge.x, edge.y, fighting, true);
             step(town, party, 0);
             check(town.snapshot().area_id == 18, "The earned party walks back to Podol Plaza");
             home();
         }},
        {"study",
         [&]
         {
             practice_earned_party(trip, directory, folder, true);
             home();
         }},
        {"kovel",
         [&]
         {
             play_kovel_mansion(trip, directory);
             home();
         }},
        {"practice",
         [&]
         {
             practice_earned_party(trip, directory, folder, false, true);
             home();
         }},
        {"temple",
         [&]
         {
             // Like a player facing the temple's horde of orcs, the party
             // first spends its gold on plate mail for every armored member.
             buy_earned_gear(trip, true);
             play_temple_of_bane(trip, directory);
             home();
         }},
        {"mastery",
         [&]
         {
             practice_earned_party(trip, directory, folder);
             home();
         }},
        {"castle", [&]
         {
             stay_at_inn(trip);
             std::string heard;
             drive_through_stojanow_gate(trip, heard);
             play_valjevo_castle(trip, heard);
         }}};
    bool playing = first.empty();
    for (const auto &[name, play] : stages)
    {
        playing = playing || name == first;
        if (!playing)
        {
            continue;
        }
        const auto checkpoint = folder / (std::string(name) + ".ogs");
        write_campaign_file(checkpoint, encode_campaign(*trip.party, &trip.town,
                                                        campaign_asset_identity(directory)));
        std::cout << "Earned campaign: " << name << " at " << trip.town.snapshot().area_id << '\n'
                  << std::flush;
        bool won_stage = false;
        for (unsigned attempt = 0; attempt < 40 && !won_stage; ++attempt)
        {
            earned_stage_retry = attempt;
            if (attempt)
            {
                trip = load_expedition(checkpoint, directory, 42000 + attempt);
                std::cout << "Reload stage " << name << ": " << attempt << '\n' << std::flush;
            }
            try
            {
                play();
                won_stage = true;
            }
            catch (const std::runtime_error &error)
            {
                if (std::string_view(error.what()) != "The party wins its fight" &&
                    std::string_view(error.what()) != "The earned party cannot afford recovery" &&
                    std::string_view(error.what()) !=
                        "The earned party recovers through actual camp actions" &&
                    std::string_view(error.what()) != "Al-Hyam Dazid gets away with his notes")
                {
                    throw;
                }

                std::cout << "Stage " << name << " attempt failed the check \"" << error.what()
                          << "\"\n"
                          << std::flush;
            }
        }
        check(won_stage, "The earned party completes the stage through actual play");
        for (const auto id : trip.party->state().slots)
        {
            if (id)
            {
                const auto &member = trip.party->member(id);
                std::cout << member.character.sheet().name << ": level "
                          << member.character.sheet().level << ", xp " << member.experience
                          << ", hp " << member.vitals.hit_points << '\n';
            }
        }
        std::cout << "Gold: " << trip.party->purse_gold() << '\n' << std::flush;
        check(!std::getenv("OPENGOLD_ORIGINAL_STOP_AFTER") ||
                  name != std::getenv("OPENGOLD_ORIGINAL_STOP_AFTER"),
              "Diagnostic stop: the unassisted campaign has not finished");
    }
    check(playing && earned_tyrant_defeated &&
              trip.town.script_variable(por::EclAddress{0x4AFD}) == 255 &&
              trip.town.snapshot().area_id == 0,
          "The unassisted Original Rules party wins Pool of Radiance and returns home");
}

// Teleport (TELEPORT-1) after the whole map, which has been on every map with
// a spot: a level-13 Wizard takes the party to each spot in turn. Each map's own way in runs, and
// the party stands on the spot.
void teleport_everywhere(Expedition &trip, const std::filesystem::path &directory)
{
    auto &[party, town] = trip;
    MemberId last{};
    for (const auto id : party->state().slots)
    {
        last = id && party->member(id).npc_source.empty() ? id : last;
    }
    party->remove(last);
    const auto wizard = party->add_pc(test::teleport_wizard(module()));
    // Kuto's Well's catacombs, where this party has not been, are refused and
    // cost nothing.
    const auto vitals = party->member(wizard).vitals;
    bool refused = false;
    try
    {
        town.teleport(wizard, "teleport", 32);
    }
    catch (const std::runtime_error &)
    {
        refused = true;
    }
    check(refused && party->member(wizard).vitals == vitals,
          "Teleport goes only where the party has been, and a refusal spends nothing");
    // The expedition went down into the catacombs before this party took
    // over; it stood on that map's spot.
    test::TourAccess::mark_visited(town, 32, por::teleport_spot(32)->x, por::teleport_spot(32)->y);
    // The castle's upper floor (map 5) is walked past the spot only when the
    // maze sends the party that way.
    test::TourAccess::mark_visited(town, 5, por::teleport_spot(5)->x, por::teleport_spot(5)->y);
    const auto destinations = town.teleport_destinations();
    std::string missing;
    for (const auto &spot : por::teleport_spots)
    {
        if (std::find(destinations.begin(), destinations.end(), spot.map) == destinations.end())
        {
            missing += " " + std::to_string(spot.map);
        }
    }
    check(missing.empty(),
          "The whole map has been on every map with a Teleport spot; not on" + missing);

    // Some maps allow no camping (the Pyramid's), so the Wizard gets back the
    // slots it joined with, standing in for the rest a player takes between
    // casts.
    const auto rested = party->member(wizard).vitals.resources;
    for (const auto map : destinations)
    {
        auto state = party->checkpoint();
        for (auto &member : state.roster)
        {
            if (member.id == wizard)
            {
                member.vitals.resources = rested;
            }
        }
        party->restore(std::move(state));
        town.teleport(wizard, "teleport", map);
        // A group met on landing is fought: fleeing would leave the spot.
        settle(town, party,
               [](const por::TourSnapshot &s) -> std::size_t
               {
                   return !s.choices.empty() && s.choices[0] == "Fight" ? 0 : peaceful(s);
               });
        const auto &s = town.snapshot();
        const auto &spot = *por::teleport_spot(map);
        check(s.area_id == map && s.pose.x == spot.x && s.pose.y == spot.y,
              "Teleport lands on map " + std::to_string(map) + "'s spot, not on map " +
                  std::to_string(s.area_id) + " at " + std::to_string(s.pose.x) + "," +
                  std::to_string(s.pose.y));
    }
    std::cout << "Teleport reached all " << destinations.size() << " maps' spots\n";
    // A save with the Wizard rested, for a look at Teleport's places in the
    // game's Cast menu.
    if (const auto *fixture = std::getenv("OPENGOLD_TELEPORT_FIXTURE"))
    {
        auto state = party->checkpoint();
        for (auto &member : state.roster)
        {
            if (member.id == wizard)
            {
                member.vitals.resources = rested;
            }
        }
        party->restore(std::move(state));
        write_campaign_file(fixture,
                            encode_campaign(*party, &town, campaign_asset_identity(directory)));
    }
}

// The Combat Sprite Catalog's export (#274) in the four-orc fight. A renamed
// creature fights under its new name, in its new art for the weapon set it
// readies, standing as the catalog previews it; one without exported art
// keeps its original icon, now with its action pose. An original item the
// export leaves out is not carried, so it is not left behind.
void exported_monsters(const std::filesystem::path &directory)
{
    const auto orc_fight = [&](std::shared_ptr<const por::MonsterBundle> monsters)
    {
        auto trip = create_party(directory, std::move(monsters));
        walk_to(trip.town, trip.party, 0, 4);
        step(trip.town, trip.party, 3);
        walk_to(trip.town, trip.party, 12, 1);
        check(last_encounter && orc_rewards(*trip.party) == 2, "The four orcs are fought");
        return std::pair{*last_encounter, party_items(*trip.party)};
    };
    const auto [original, original_items] = orc_fight({});
    auto bundle = por::load_monster_bundle(
        std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/monsters",
        std::filesystem::path(OPENGOLD_SOURCE_DIR) / "asset-pack/monsters", test::png_size_only);
    auto &tusker = bundle.monsters.at("MON2CHA.DAX:13");
    tusker.name = "TUSKER";
    std::erase_if(tusker.equipment,
                  [](const auto &item)
                  {
                      return item.source_index >= 0;
                  });
    check(std::ranges::find(tusker.equipment, "scimitar", &por::MonsterItem::name)->source_type == 30,
          "The catalog added the orc's scimitar as the original's item type 30");
    bundle.monsters.erase("MON2CHA.DAX:4");
    const auto tusker_art = tusker;
    const auto [exported, exported_items] =
        orc_fight(std::make_shared<const por::MonsterBundle>(std::move(bundle)));
    check(original.enemies.size() == exported.enemies.size(), "The same orcs are fought");
    bool renamed = false;
    for (std::size_t n = 0; n < exported.enemies.size(); ++n)
    {
        const auto &enemy = exported.enemies[n];
        const auto &art = exported.art[n];
        check(art.action.has_value(), "Every orc has an action pose");
        if (enemy.name.starts_with("TUSKER "))
        {
            renamed = true;
            check(art.planted && art.planted->scale == por::art_scale(tusker_art) && art.image.width == 128 &&
                      art.action->width == 128,
                  "The renamed orc stands in its new art, scaled as the catalog previews it");
            check(enemy.melee_weapon == "scimitar" &&
                      enemy.ranged_weapon == rules::no_ranged_weapon,
                  "The renamed orc fights with the scimitar the catalog gave it, and has no bow");
            check(art.original && art.original->image.width < 128 && art.original->action,
                  "Its original icon and action pose stay for the Combat art setting");
        }
        else
        {
            check(!art.planted && !art.original,
                  enemy.name + " has no exported art and keeps its original icon");
            check(enemy.melee_weapon.empty(), enemy.name + " keeps its stat block's attacks");
        }
    }
    check(renamed, "The renamed orc fights under its new name");
    check(exported_items == original_items,
          "The renamed orc leaves its added scimitar behind, but not its scroll");

    // The shipped orcs carry a sword and shield and a bow (#274). Each file's
    // stand-in image starts with a hash of the file, so sets can be told apart.
    const auto marked = [](std::span<const std::uint8_t> bytes)
    {
        auto image = test::png_size_only(bytes);
        if (image)
        {
            const auto mark = std::hash<std::string_view>{}(
                std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size()));
            auto pixels = image->rgba.bytes();
            std::memcpy(pixels.data(), &mark, sizeof mark);
            image->rgba = std::move(pixels);
        }
        return image;
    };
    const auto [shipped, shipped_items] =
        orc_fight(std::make_shared<const por::MonsterBundle>(por::load_monster_bundle(
            std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/monsters",
            std::filesystem::path(OPENGOLD_SOURCE_DIR) / "asset-pack/monsters", marked)));
    bool armed_both_ways = false;
    for (const auto &art : shipped.art)
    {
        if (art.melee && art.ranged)
        {
            armed_both_ways = true;
            check(art.melee->image.rgba == art.image.rgba &&
                      art.melee->action.rgba == art.action->rgba &&
                      art.ranged->image.rgba != art.image.rgba && art.ranged->action.width == 128,
                  "An orc stands with its sword and shield and holds its bow to shoot");
        }
    }
    check(armed_both_ways, "The orcs fight with their sword and shield or their bow");
}

// Plays the chain from the new party to the whole map's end, writing the route
// for the window play-through (tests/playtest_campaign.gd).
void record_route(const std::filesystem::path &directory, const std::filesystem::path &out)
{
    const auto folder = scratch_folder("opengold-route");
    const auto assets = campaign_asset_identity(directory);
    const auto save = folder / "expedition.ogs";
    auto trip = create_party(directory);
    route.start(out, trip.town, trip.party, assets);
    route.stage("first-expedition");
    buy_and_equip(trip);
    defeat_four_orcs(trip);
    rest_at_inn(trip);
    accept_commission(trip);
    fetch_potion(trip, assets);
    return_to_ohlo(trip);
    hand_in_potion(trip);
    write_campaign_file(save, encode_campaign(*trip.party, &trip.town, assets));

    auto explorer = load_expedition(save, directory);
    route.start(out, explorer.town, explorer.party, assets);
    route.stage("kutos-well");
    enter_kutos_well(explorer, folder, directory);
    kutos_well_catacombs(explorer, folder, directory);

    auto podol = load_expedition(folder / "kutos-well.ogs", directory);
    route.start(out, podol.town, podol.party, assets);
    route.stage("podol-plaza");
    podol_plaza(podol, folder, directory);
    whole_map(podol, directory, folder);
    std::filesystem::remove_all(folder);
}

// An override in data/encounters/overrides.json changes what a script loads
// (dev_tools/combat_sprite_catalog/README.md), and the game refuses one
// that does not match the player's script. The Slums orcs at (13,1) are one of
// record 13 (ECL2:20 0x9E5E) and three of record 4 (0x9E65).
void encounter_overrides(const std::filesystem::path &directory)
{
    const auto with = [](por::EncounterOverride change)
    {
        auto encounters = repository_encounters();
        encounters.overrides.push_back(std::move(change));
        return encounters;
    };
    const por::EncounterSite orcs{2, 20, 0x9E65};
    const por::EncounterOverride goblins{orcs, 4, 3, 2, 2, 2, "Goblins in place of three orcs"};
    auto trip = create_party(directory, game_monsters(), with(goblins));
    walk_to(trip.town, trip.party, 0, 4);
    step(trip.town, trip.party, 3);
    walk_to(trip.town, trip.party, 12, 1);
    const auto met = [](std::string_view definition)
    {
        return std::count_if(last_encounter->enemies.begin(), last_encounter->enemies.end(),
                             [&](const auto &enemy)
                             {
                                 return enemy.definition == definition;
                             });
    };
    check(last_encounter.has_value(), "The party meets the overridden fight");
    check(met("slums-orc") == 1 && met("slums-goblin") >= 1 && met("slums-goblin") <= 2,
          "The overridden instruction loads at most two goblins beside the other orc");
    auto mismatched = goblins;
    mismatched.original_count = 2;
    auto elsewhere = goblins;
    elsewhere.site.address = 0x9C74; // a COMPARE
    auto unconverted = goblins;
    unconverted.record = 200;
    auto wrong_bank = goblins;
    wrong_bank.site.bank = 3;
    for (const auto &[change, message] :
         {std::pair{mismatched, "An override whose original the script does not load is refused"},
          std::pair{elsewhere, "An override at no LOAD MONSTER is refused"},
          std::pair{unconverted, "An override to a record the area does not convert is refused"},
          std::pair{wrong_bank, "An override names its script's own bank"}})
    {
        check(throws(
                  [&]
                  {
                      (void)por::RolfTourSession::load(directory, with(change));
                  }),
              message);
    }
}

// data/encounters/chances.json changes the numbers an original script sets a
// wandering encounter's chance with, checked against the player's script. The
// Slums roll RANDOM 13 at ECL2:20 0x9B3A and meet a group above 12 (0x9B60);
// a camp there is checked against SAVE 24 into the rest chance (0x9A42).
void encounter_chances(const std::filesystem::path &directory)
{
    const auto with = [](std::vector<por::ChanceOverride> chances)
    {
        auto encounters = repository_encounters();
        encounters.chances = std::move(chances);
        return encounters;
    };
    const por::ChanceOverride never{{2, 20, 0x9B3A}, 0, 13, 0, "No roll above 0"};
    const por::ChanceOverride threshold{{2, 20, 0x9B60}, 1, 12, 13, "A group only above 13"};
    const por::ChanceOverride rest{{2, 20, 0x9A42}, 0, 24, 50, "Half of camps interrupted"};
    const auto town = por::RolfTourSession::load(directory, with({never, threshold, rest}));
    const auto slums = test::TourAccess::program(town, 20);
    check(slums->instruction(0x9B3A).operands[0].value == 0 &&
              slums->instruction(0x9B60).operands[1].value == 13 &&
              slums->instruction(0x9A42).operands[0].value == 50,
          "The script reads the changed numbers");
    check(slums->raw() == test::TourAccess::program(
                              por::RolfTourSession::load(directory, repository_encounters()), 20)
                              ->raw(),
          "The script's bytes, which saves keep, stay the original's");
    por::EclMachine camp(slums);
    camp.bind_variable(por::ecl_rest_interruption_chance, 0);
    check(camp.start_at_for_inspection(0x9A42), "The camp profile is an instruction");
    (void)camp.run(1);
    check(camp.variable(por::ecl_rest_interruption_chance) == 50,
          "A camp in the Slums is interrupted at the changed chance");
    bool rolled_above_zero = false;
    for (std::uint32_t seed = 0; seed < 20; ++seed)
    {
        por::EclMachine original(test::TourAccess::program(
            por::RolfTourSession::load(directory, repository_encounters()), 20));
        por::EclMachine changed(slums);
        for (auto *machine : {&original, &changed})
        {
            machine->seed_random(seed);
            machine->bind_variable(por::EclAddress{0x980F}, 0);
            check(machine->start_at_for_inspection(0x9B3A), "The step roll is an instruction");
            (void)machine->run(1);
        }
        rolled_above_zero |= original.variable(por::EclAddress{0x980F}) > 0;
        check(changed.variable(por::EclAddress{0x980F}) == 0, "The changed roll is always 0");
    }
    check(rolled_above_zero, "The original roll goes above 0");
    auto mismatched = never;
    mismatched.original = 12;
    auto not_a_chance = never;
    not_a_chance.site.address = 0x9B47; // ADD 4 in Search mode
    not_a_chance.original = 4;
    auto destination = never;
    destination.operand = 1;
    for (const auto &[chance, message] :
         {std::pair{mismatched, "A chance whose original the script does not hold is refused"},
          std::pair{not_a_chance, "Only a RANDOM, COMPARE or rest SAVE sets a chance"},
          std::pair{destination, "A RANDOM's range is its only chance operand"}})
    {
        check(throws(
                  [&]
                  {
                      (void)por::RolfTourSession::load(directory, with({chance}));
                  }),
              message);
    }
}

// Walks one step from the door of the place at (x, y) and faces it, from a
// street square the party can reach (some squares beside a door are inside the
// building). False, with a note, for an inner room with no door to the street.
bool walk_to_door(por::RolfTourSession &town, const std::shared_ptr<CampaignParty> &party,
                  unsigned x, unsigned y, const std::string &kind, const Answer &answer = peaceful,
                  bool bash_doors = false, bool camp_when_hurt = false,
                  std::optional<unsigned> only_facing = std::nullopt,
                  std::string *failures = nullptr)
{
    static constexpr std::array<int, 4> dx{0, 1, 0, -1}, dy{-1, 0, 1, 0};
    std::string tried;
    for (const bool street : {true, false})
    {
        for (unsigned d = 0; d < 4; ++d)
        {
            if (only_facing && d != *only_facing)
            {
                continue;
            }
            const int nx = int(x) - dx[d], ny = int(y) - dy[d];
            if (nx < 0 || ny < 0 || nx >= 16 || ny >= 16)
            {
                continue;
            }
            const auto &from = town.map().at(unsigned(nx), unsigned(ny));
            // A locked door is a way in for a party that bashes doors.
            const bool locked = bash_doors && from.walls[d] && from.doors[d] == 2;
            const bool open = locked || !(from.doors[d] > 1 || (from.walls[d] && !from.doors[d]));
            if (!open || street != (from.event_number() == 0))
            {
                continue;
            }
            try
            {
                walk_to(town, party, unsigned(nx), unsigned(ny), answer, bash_doors,
                        camp_when_hurt);
                face(town, party, d);
                return true;
            }
            catch (const std::exception &e)
            {
                tried += " (" + std::to_string(nx) + "," + std::to_string(ny) + "): " + e.what();
            }
        }
    }
    if (!only_facing)
    {
        std::cout << "No street door: " << kind << " (" << x << "," << y << ");" << tried << '\n';
    }
    if (failures)
    {
        *failures += tried;
    }
    return false;
}

void fleeing_tavern_brawl_clears_encounter(const std::filesystem::path &directory)
{
    for (const auto outcome : {rules::Outcome::victory, rules::Outcome::fled})
    {
        bool met_brawl = false;
        for (unsigned seed = 0; seed < 32 && !met_brawl; ++seed)
        {
            auto party = original_fighters(directory);
            auto town =
                por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
            town.campaign_party(party);
            settle(town, party);
            check(walk_to_door(town, party, 10, 8, "tavern"), "Reach the New Phlan tavern");
            test::TourAccess::seed_dice(town, seed);
            check(route_explore(town, por::ExplorationCommand::forward), "Enter the tavern");
            bool saw_goblin = false;
            for (unsigned frame = 0; frame < 150; ++frame)
            {
                const auto &screen = town.snapshot();
                if (screen.phase == por::TourPhase::completed)
                {
                    break;
                }
                if (screen.dialogue.find("DRUNKEN BRAWL") != std::string::npos)
                {
                    saw_goblin |= screen.sprite_frame >= 0 &&
                                  town.sprites().at(screen.sprite_frame).width > 0;
                }
                if (screen.phase == por::TourPhase::combat)
                {
                    if (town.monster_picture())
                    {
                        check(town.start_encounter(), "Dismiss the brawl close-up");
                    }
                    check(saw_goblin && town.pending_encounter(),
                          "The real brawl shows its goblin");
                    CombatDemo combat(fight_module(*party));
                    combat.campaign_party(party);
                    combat.encounter(*town.pending_encounter(), seed);
                    auto result = combat.combat().snapshot();
                    result.outcome = outcome;
                    for (auto &unit : result.combatants)
                    {
                        if (outcome == rules::Outcome::fled && unit.side == rules::Side::party)
                        {
                            unit.fled = true;
                        }
                        if (outcome == rules::Outcome::victory &&
                            unit.side == rules::Side::opposition)
                        {
                            unit.hit_points = 0;
                        }
                    }
                    party->apply_combat(result);
                    party->end_combat();
                    check(town.resolve_combat(result),
                          "The tavern script accepts the brawl result");
                    met_brawl = true;
                    break;
                }
                if (screen.phase == por::TourPhase::awaiting_continue)
                {
                    check(route_choose(town, screen.continue_ticket, peaceful(screen)),
                          "Continue through the tavern and decline gambling");
                }
                else
                {
                    town.advance(.5);
                }
            }
            if (!met_brawl)
            {
                continue;
            }
            bool fled_watch = false;
            settle(town, party,
                   [&](const por::TourSnapshot &screen)
                   {
                       auto run = std::ranges::find(screen.choices, "RUN");
                       if (run == screen.choices.end())
                       {
                           return peaceful(screen);
                       }
                       check(screen.sprite_frame >= 0 &&
                                 town.sprites().at(screen.sprite_frame).width > 0,
                             "The city watch is visible before Run");
                       fled_watch = true;
                       return static_cast<std::size_t>(run - screen.choices.begin());
                   });
            check(fled_watch == (outcome == rules::Outcome::victory),
                  "Winning the brawl leads to the watch, fleeing it exits directly");
            check(town.snapshot().phase == por::TourPhase::completed &&
                      town.snapshot().sprite_frame == -1,
                  "The encounter sprite is absent on the first exploration view after fleeing");
            check(route_explore(town, por::ExplorationCommand::turn_right),
                  "The party can turn immediately after fleeing");
            settle(town, party);
            check(town.snapshot().sprite_frame == -1, "The old sprite does not return on turning");
        }
        check(met_brawl, "The New Phlan tavern rolls its authentic brawl");
    }
}

// On Hard, a temple offers no Resurrection, and its Raise Dead list names
// those it cannot help, dead too long or dust, with the reason (TEMPLE-1).
void temple_on_hard(const std::filesystem::path &directory)
{
    namespace fx = srd5::detail;
    static constexpr fx::EffectSource foe{.scope = 9, .actor = 99};
    auto trip = create_party(directory);
    auto &[party, town] = trip;
    town.difficulty(opengold::Difficulty::hard);
    check(walk_to_door(town, party, 11, 3, "temple"), "The Temple of Tyr's door");
    const auto doorstep = town.snapshot().pose;
    auto state = party->checkpoint();
    opengold::test::set_condition(party->rule_module(), state.roster.at(0), 0, true,
                                  [](fx::EffectState &effects)
                                  {
                                      fx::apply_spell_benefit(effects, foe, "Foe",
                                                              fx::EffectKind::deceased, 0);
                                  });
    opengold::test::set_condition(party->rule_module(), state.roster.at(1), 0, true);
    party->restore(std::move(state));
    const auto choice = [&](std::string_view prefix)
    {
        const auto &choices = town.snapshot().choices;
        const auto found = std::find_if(choices.begin(), choices.end(),
                                        [&](const auto &c)
                                        {
                                            return c.starts_with(prefix);
                                        });
        return found == choices.end() ? std::optional<std::size_t>{}
                                      : std::optional<std::size_t>{std::size_t(found - choices.begin())};
    };
    // Accept the temple's offer of healing as far as its Heal list.
    const auto open_services = [&](por::ExplorationCommand action)
    {
        check(route_explore(town, action), "Approach the temple services");
        for (unsigned n = 0; n < 400 && !choice("Raise Dead ("); ++n)
        {
            const auto &s = town.snapshot();
            if (s.phase == por::TourPhase::running)
            {
                town.advance(.5);
                continue;
            }
            check(s.phase == por::TourPhase::awaiting_continue, "The temple's questions");
            check(route_choose(town, s.continue_ticket, choice("YES").value_or(0)),
                  "Answer the temple");
        }
        check(choice("Raise Dead (").has_value(), "The temple services are visible");
    };
    open_services(por::ExplorationCommand::forward);
    const auto inside = town.snapshot().pose;
    const auto pick = [&](std::string_view prefix)
    {
        const auto found = choice(prefix);
        check(found.has_value(), "The temple offers " + std::string(prefix));
        check(route_choose(town, town.snapshot().continue_ticket, *found), "Choose it");
    };
    check(!choice("Resurrection (").has_value(),
          "On Hard the temple offers Raise Dead and no Resurrection");
    pick("Raise Dead (");
    check(choice("Arden").has_value() && choice("Bryn (beyond Raise Dead)").has_value(),
          "Raise Dead lists the newly dead and, apart, one dead too long");
    pick("Bryn (beyond Raise Dead)");
    check(town.snapshot().dialogue.find("Raise Dead cannot bring back Bryn") != std::string::npos,
          "The temple says why it cannot raise Bryn");
    pick("Back");
    // A temple's script can leave a picture up while its native services run.
    opengold::test::TourAccess::show_encounter_picture(town, town.observe_view());
    check(town.picture().has_value(), "The temple picture is still up before leaving");
    pick("Leave");
    settle(town, party);
    const auto outside = town.snapshot().pose;
    check(outside.x == doorstep.x && outside.y == doorstep.y &&
              outside.facing == por::reversed(doorstep.facing) && town.can_leave(),
          "Leaving the Temple of Tyr puts the party outside its entrance facing the street");
    check(!town.picture(),
          "Leaving services clears the script's close-up before exploration resumes");

    opengold::test::TourAccess::place(town, inside);
    open_services(por::ExplorationCommand::look);
    pick("Leave");
    settle(town, party);
    check(town.snapshot().pose == outside && !town.picture(),
          "A party already on the temple square can Look and exit through the same door");
}

void city_watch_punishment(Expedition &trip);

// A party that stays when the city watch rousts it from a New Phlan street
// fights the watch (the original's Nomad record), and is then refused all
// service: Tyr's priests send it away, and Tempus's attack it with their
// clerics and fighters.
void city_watch_fight(const std::filesystem::path &directory)
{
    auto trip = create_party(directory);
    auto &[party, town] = trip;
    check(route_camp(town, RestKind::long_rest), "Camp in a New Phlan street");
    settle(town, party, prefer({"STAY"}));
    check(last_encounter &&
              std::any_of(last_encounter->enemies.begin(), last_encounter->enemies.end(),
                      [](const auto &enemy)
                      {
                          return enemy.definition == "wilderness-bandit";
                      }),
          "The party fights the city watch");
    check(town.script_variable(attacked_the_watch) == 1, "The fight marks the party");

    std::string heard;
    const auto listen = [&](const por::TourSnapshot &s)
    {
        heard += s.dialogue + "\n";
        return prefer({"YES"})(s);
    };
    check(walk_to_door(town, party, 11, 3, "temple"), "The Temple of Tyr's door");
    const auto purse = party->state().wealth;
    check(route_explore(town, por::ExplorationCommand::forward), "Step into Tyr's temple");
    settle(town, party, listen);
    // The refusal needs no answer: it is what the screen shows afterwards.
    heard += town.snapshot().dialogue;
    check(heard.find("WE REFUSE YOU ALL SERVICE") != std::string::npos &&
              party->state().wealth == purse,
          "Tyr's temple refuses the party");

    // The watch now hunts the party through the streets; a fresh party is
    // marked at Tempus's door instead.
    auto marked = create_party(directory);
    check(walk_to_door(marked.town, marked.party, 0, 12, "temple"), "The Temple of Tempus's door");
    opengold::test::TourAccess::set_variable(marked.town, attacked_the_watch, 1);
    city_watch_punishment(marked);
}

// Tempus's priests attack a party that fought the city watch, with their
// clerics and fighters.
void city_watch_punishment(Expedition &trip)
{
    auto &[party, town] = trip;
    check(route_explore(town, por::ExplorationCommand::forward), "Step into Tempus's temple");
    for (unsigned n = 0; n < 400 && town.snapshot().phase != por::TourPhase::combat; ++n)
    {
        const auto &s = town.snapshot();
        if (s.phase == por::TourPhase::running)
        {
            town.advance(.5);
            continue;
        }
        check(s.phase == por::TourPhase::awaiting_continue,
              "Tempus's priests speak: " + s.diagnostic);
        check(route_choose(town, s.continue_ticket, 0), "Hear Tempus's priests");
    }
    if (town.monster_picture())
    {
        check(town.start_encounter(), "The close-up is dismissed");
    }
    check(town.script_diagnostics().empty() && town.pending_encounter().has_value(),
          "Tempus's priests attack");
    std::set<std::string> attackers;
    for (const auto &enemy : town.pending_encounter()->enemies)
    {
        attackers.insert(enemy.definition);
    }
    check(attackers.contains("bane-priest") && attackers.contains("nomad-guard") &&
              attackers.contains("castle-knight"),
          "Tempus sends its clerics and its fighters");
}

// The Slums events check (tests/area_events_tests.gd) loads a level-4 party
// one step from a door of each of the Slums' events, facing it, as
// "slums-<event>-<x>-<y>.ogs". It enters by the west gate and walks there
// as the route does, bashing locked doors and camping when hurt.
void write_slums_event_fixtures(const std::filesystem::path &directory,
                                const std::filesystem::path &folder, const std::string &assets)
{
    std::filesystem::create_directories(folder);
    const Answer bash = [](const por::TourSnapshot &s) -> std::size_t
    {
        for (std::size_t n = 0; n < s.choices.size(); ++n)
        {
            if (s.choices[n] == "Bash")
            {
                return n;
            }
        }
        return peaceful(s);
    };
    const auto strong_party = [&]
    {
        auto trip = create_party(directory);
        auto &party = *trip.party;
        party.award_experience(party.rule_module().experience_for_level(4), "slums-events:strong");
        for (const auto id : party.state().slots)
        {
            while (id && party.can_advance(id))
            {
                party.advance(id, party.default_advancement(id));
            }
        }
        walk_to(trip.town, trip.party, 0, 4);
        step(trip.town, trip.party, 3);
        return trip;
    };
    std::map<unsigned, std::vector<std::pair<unsigned, unsigned>>> events;
    {
        const auto probe = strong_party();
        for (unsigned y = 0; y < 16; ++y)
        {
            for (unsigned x = 0; x < 16; ++x)
            {
                if (const auto event = probe.town.map().at(x, y).event_number())
                {
                    events[event].push_back({x, y});
                }
            }
        }
    }
    // Ohlo's commission accepted, and with the potion fetched, outside his
    // door (13, 10), facing west.
    {
        auto trip = strong_party();
        check(walk_to_door(trip.town, trip.party, 13, 10, "Ohlo's door", bash, true, true, 3),
              "Ohlo's door");
        step(trip.town, trip.party, 3, prefer({"Bash", "TALK", "MEEK", "ACCEPT THE COMMISSION"}));
        check(walk_to_door(trip.town, trip.party, 13, 10, "Ohlo's door", bash, true, true, 3),
              "Back at Ohlo's door");
        write_campaign_file(folder / "slums-3-13-10-3-commission.ogs",
                            encode_campaign(*trip.party, &trip.town, assets));
        walk_to(trip.town, trip.party, 14, 12, quest_answer, true, true);
        step(trip.town, trip.party, 1, quest_answer, "ohlo");
        check(trip.town.script_variable(por::EclAddress{0x4A81}) == 250, "The potion is fetched");
        check(walk_to_door(trip.town, trip.party, 13, 10, "Ohlo's door", bash, true, true, 3),
              "Back at Ohlo's door with the potion");
        write_campaign_file(folder / "slums-3-13-10-3-potion.ogs",
                            encode_campaign(*trip.party, &trip.town, assets));
    }
    // Every square of every event, from each side a party can step in from:
    // an event may say something only on some of its squares, or only to a
    // party arriving one way ("...-<x>-<y>-<facing>.ogs", 0 north to 3 west).
    // OPENGOLD_SLUMS_EVENT_SAMPLE=8 writes every eighth, as the suite does.
    const auto *sampled = std::getenv("OPENGOLD_SLUMS_EVENT_SAMPLE");
    const unsigned sample = sampled ? std::max(1, std::atoi(sampled)) : 1;
    unsigned candidate = 0;
    for (const auto &[event, cells] : events)
    {
        for (const auto &[x, y] : cells)
        {
            for (unsigned facing = 0; facing < 4; ++facing)
            {
                if (candidate++ % sample != 0)
                {
                    continue;
                }
                auto trip = strong_party();
                if (walk_to_door(trip.town, trip.party, x, y,
                                 "Slums event " + std::to_string(event), bash, true, true, facing))
                {
                    write_campaign_file(folder / ("slums-" + std::to_string(event) + "-" +
                                                  std::to_string(x) + "-" + std::to_string(y) +
                                                  "-" + std::to_string(facing) + ".ogs"),
                                        encode_campaign(*trip.party, &trip.town, assets));
                }
            }
        }
    }
}

// Every event of every map but New Phlan's and the Slums' (which have their
// own checks), for tests/area_events_tests.gd: from the map's arrival save,
// the party walks to each square of each event, from each side it can step
// in from ("area<map>-<event>-<x>-<y>-<facing>.ogs", 0 north to 3 west).
// OPENGOLD_AREA_EVENT_SAMPLE=N writes every Nth square's, starting at
// OPENGOLD_AREA_EVENT_OFFSET (0 by default), so that N processes with offsets
// 0 to N-1 write them all between them. A square the party cannot
// reach from the arrival, or that an event on the way carries it off the map
// from, is reported and left out.
void write_area_event_fixtures(const std::filesystem::path &directory,
                               const std::filesystem::path &folder, const std::string &assets)
{
    std::filesystem::create_directories(folder);
    const Answer bash = [](const por::TourSnapshot &s) -> std::size_t
    {
        for (std::size_t n = 0; n < s.choices.size(); ++n)
        {
            if (s.choices[n] == "Bash")
            {
                return n;
            }
        }
        return peaceful(s);
    };
    const auto *sampled = std::getenv("OPENGOLD_AREA_EVENT_SAMPLE");
    const unsigned sample = sampled ? std::max(1, std::atoi(sampled)) : 1;
    const auto *offset_set = std::getenv("OPENGOLD_AREA_EVENT_OFFSET");
    const unsigned offset =
        offset_set ? static_cast<unsigned>(std::max(0, std::atoi(offset_set))) : 0;
    // OPENGOLD_AREA_EVENT_MAPS ("15,5") writes only those maps'.
    const std::string only =
        std::getenv("OPENGOLD_AREA_EVENT_MAPS") ? std::getenv("OPENGOLD_AREA_EVENT_MAPS") : "";
    unsigned candidate = 0, written = 0, unreachable = 0, placed = 0;
    const auto saves = arrivals.finish();
    for (const auto &[map, save] : saves)
    {
        if (map == 0 || map == 20 ||
            (!only.empty() &&
             ("," + only + ",").find("," + std::to_string(map) + ",") == std::string::npos))
        {
            continue;
        }
        std::map<unsigned, std::vector<std::pair<unsigned, unsigned>>> events;
        {
            const auto probe = load_expedition(save, directory);
            for (unsigned y = 0; y < 16; ++y)
            {
                for (unsigned x = 0; x < 16; ++x)
                {
                    if (const auto event = probe.town.map().at(x, y).event_number())
                    {
                        events[event].push_back({x, y});
                    }
                }
            }
        }
        for (const auto &[event, cells] : events)
        {
            for (const auto &[x, y] : cells)
            {
                if (candidate++ % sample != offset % sample)
                {
                    continue;
                }
                bool reached = false;
                const auto placed_before = placed;
                std::string failures;
                for (unsigned facing = 0; facing < 4; ++facing)
                {
                    auto trip = load_expedition(save, directory);
                    const auto name = "area" + std::to_string(map) + "-" + std::to_string(event) +
                                      "-" + std::to_string(x) + "-" + std::to_string(y) + "-" +
                                      std::to_string(facing);
                    try
                    {
                        if (!walk_to_door(trip.town, trip.party, x, y, name, bash, true, true,
                                          facing, &failures))
                        {
                            continue;
                        }
                        if (trip.town.snapshot().area_id != map)
                        {
                            failures += " (side " + std::to_string(facing) + "): carried to map " +
                                        std::to_string(trip.town.snapshot().area_id);
                            continue;
                        }
                    }
                    catch (const std::exception &e)
                    {
                        std::cout << "Area event walk failed: " << name << ": " << e.what() << '\n';
                        continue;
                    }
                    write_campaign_file(folder / (name + ".ogs"),
                                        encode_campaign(*trip.party, &trip.town, assets));
                    reached = true;
                    ++written;
                }
                // No walk gets there: the party is stood on each open side
                // instead ("...-placed.ogs"), as a save made there would be.
                static constexpr std::array<int, 4> dx{0, 1, 0, -1}, dy{-1, 0, 1, 0};
                for (unsigned facing = 0; facing < 4 && !reached; ++facing)
                {
                    const int nx = int(x) - dx[facing], ny = int(y) - dy[facing];
                    if (nx < 0 || ny < 0 || nx >= 16 || ny >= 16)
                    {
                        continue;
                    }
                    auto trip = load_expedition(save, directory);
                    const auto &from = trip.town.map().at(unsigned(nx), unsigned(ny));
                    const bool locked = from.walls[facing] && from.doors[facing] == 2;
                    if (!locked &&
                        (from.doors[facing] > 1 || (from.walls[facing] && !from.doors[facing])))
                    {
                        continue;
                    }
                    opengold::test::TourAccess::place(
                        trip.town,
                        {unsigned(nx), unsigned(ny), static_cast<por::MapDirection>(facing)});
                    write_campaign_file(folder / ("area" + std::to_string(map) + "-" +
                                                  std::to_string(event) + "-" + std::to_string(x) +
                                                  "-" + std::to_string(y) + "-" +
                                                  std::to_string(facing) + "-placed.ogs"),
                                        encode_campaign(*trip.party, &trip.town, assets));
                    ++written;
                    ++placed;
                }
                if (!reached && placed_before == placed)
                {
                    ++unreachable;
                    std::cout << "Area event square not reached: map " << map << " event " << event
                              << " (" << x << "," << y << ")" << failures.substr(0, 300) << "\n";
                }
            }
        }
    }
    std::cout << "Area event fixtures: " << written << " saves from the "
              << (candidate + sample - 1 - offset % sample) / sample << " of " << candidate
              << " event squares this run takes, on " << saves.size() << " arrival maps; " << placed
              << " placed by no walk; " << unreachable << " squares not reached\n";
}

// The town services check (tests/town_services_tests.gd) loads a party one
// step from each New Phlan shop, temple and inn, facing its door: shoppers
// with gold for the whole stock, a temple's patients (each needing one
// service, or dead), and a wounded party for the inn. Files are named
// "<kind>-<x>-<y>[-<party>].ogs".
void write_town_service_fixtures(const std::filesystem::path &directory,
                                 const std::filesystem::path &folder, const std::string &assets)
{
    namespace fx = srd5::detail;
    static constexpr fx::EffectSource foe{.scope = 9, .actor = 99};
    const auto benefit = [](fx::EffectKind kind, int value = 0)
    {
        return [kind, value](fx::EffectState &effects)
        {
            fx::apply_spell_benefit(effects, foe, "Foe", kind, value);
        };
    };
    // Blindness and venom last a minute, the longest of their kinds, so the
    // party still has them one step later (the check sets a step to six
    // seconds, tests/town_services.cmake).
    static constexpr fx::RepeatingSave unshakable{.dc = 38, .first_save_ms = fx::round_ms};
    const auto blind = [](fx::EffectState &effects)
    {
        fx::apply_blindness(effects, foe, "Foe", unshakable);
    };
    const auto venom = [](fx::EffectState &effects)
    {
        fx::apply_repeating_condition(effects, fx::EffectKind::envenomed, foe, "Foe", unshakable);
    };
    // The members of each party, in roster order: hit points (0 dead, -1 at
    // full) and conditions.
    struct Patient
    {
        int hit_points;
        bool dead;
        std::function<void(fx::EffectState &)> change;
    };
    const std::map<std::string, std::vector<Patient>> parties{
        {"sick",
         {{1, false, {}},
          {-1, false, blind},
          {-1, false, venom},
          {-1, false, benefit(fx::EffectKind::contagion, 2)},
          {-1, false, benefit(fx::EffectKind::cursed)},
          {-1, false, benefit(fx::EffectKind::petrified, 1)}}},
        {"dead",
         {{0, true, benefit(fx::EffectKind::deceased)},
          {0, true,
           [](fx::EffectState &effects)
           {
               fx::apply_spell_benefit(effects, foe, "Foe", fx::EffectKind::deceased, 0);
               fx::apply_spell_benefit(effects, foe, "Foe", fx::EffectKind::dust, 0);
           }},
          {0, true, {}},
          {1, false, {}}}},
        {"wounded", {{1, false, {}}, {1, false, {}}, {1, false, {}}, {1, false, {}}}},
    };
    std::filesystem::create_directories(folder);
    const auto gold = [](std::uint32_t pieces)
    {
        return Purse{0, 0, 0, pieces, 0, 0, 0};
    };
    // `who` names the file's party, `patients` its members' conditions.
    const auto write = [&](unsigned x, unsigned y, const std::string &kind, const std::string &who,
                           Purse wealth, const std::string &patients_of)
    {
        auto trip = create_party(directory);
        auto &[party, town] = trip;
        if (kind == "shop" && x == 11 && y == 12)
        {
            // The sixth shopper sees a different usable armor list from the fifth.
            party->remove(party->state().slots[5]);
            (void)party->add_pc(character("Fenn", 6, "wizard"));
        }
        if (!walk_to_door(town, party, x, y, kind))
        {
            return;
        }
        auto state = party->checkpoint();
        const auto patients = parties.find(patients_of);
        for (std::size_t n = 0; patients != parties.end() && n < patients->second.size(); ++n)
        {
            auto &member = state.roster.at(n);
            const auto &patient = patients->second[n];
            opengold::test::set_condition(
                party->rule_module(), member,
                patient.hit_points < 0 ? member.character.sheet().hit_points : patient.hit_points,
                patient.dead, patient.change);
        }
        state.wealth = wealth;
        party->restore(std::move(state));
        if (who == "outlaw")
        {
            opengold::test::TourAccess::set_variable(town, attacked_the_watch, 1);
        }
        if (who == "identify")
        {
            const auto id = party->state().slots.front();
            por::Equipment sword;
            sword.stored.type = 36;
            sword.stored.weight = 60;
            sword.stored.value = 15;
            sword.stored.write_item_fields();
            party->take_item(id, sword);

            sword.stored.value = 2000;
            sword.stored.name_components = {0, 162, 36};
            sword.stored.magic_bonus = 1;
            sword.stored.hidden_name_words = 2;
            sword.stored.write_item_fields();
            sword.bonuses.weapon_to_hit = 1;
            sword.decoded_name = "Long Sword +1";
            sword.unidentified_name = "Long Sword";
            party->take_item(id, sword);
        }
        const auto name = kind + "-" + std::to_string(x) + "-" + std::to_string(y) +
                          (who.empty() ? std::string{} : "-" + who) + ".ogs";
        write_campaign_file(folder / name, encode_campaign(*party, &town, assets));
    };
    {
        auto party =
            new_campaign_party({GameRules::Set::original, original::default_aging}, rules_files());
        RandomState random{55};
        const auto add_caster = [&](std::string name, std::string profession)
        {
            rules::CharacterDraft draft;
            draft.name = std::move(name);
            draft.race = "human";
            draft.gender = "female";
            draft.character_class = std::move(profession);
            draft.alignment = "lawful_good";
            party->character_rules()->roll_in_place(draft, random);
            return party->add_pc(Character(*party->character_rules(), draft, {}));
        };
        const auto priest = add_caster("Healer", "cleric");
        const auto wizard = add_caster("Sleep caster", "magic_user");
        party->award_experience(2501, "inn-preparation-fixture");
        party->advance(wizard, party->default_advancement(wizard));
        party->set_spell_plan(priest, {original::spell_id(3)});
        party->set_spell_plan(wizard, {"magic_user:sleep", "magic_user:sleep#2"});
        party->add_coins(Coin::gold, 1000);
        auto town =
            por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
        use_shop_data(town);
        town.campaign_party(party);
        settle(town, party);
        check(walk_to_door(town, party, 4, 12, "inn spell preparation"),
              "The original rules spellcasters reach the inn");
        write_campaign_file(folder / "inn-4-12-memorize.ogs",
                            encode_campaign(*party, &town, assets));
    }
    {
        auto [party, town] = create_party(directory);
        for (const auto &[record, name] :
             {std::pair{108, "First Hireling"}, {103, "Second Hireling"}})
        {
            auto companion = party->member(party->state().slots.front()).character;
            companion.rename(name);
            (void)party->recruit("por:MON3CHA:" + std::to_string(record), std::move(companion), 70);
        }
        check(party->state().slots[6] && party->state().slots[7], "Fill the extra hireling slots");
        write_campaign_file(folder.parent_path() / "roster-overflow.ogs",
                            encode_campaign(*party, &town, assets));
    }
    auto probe = create_party(directory);
    por::MapKnowledge known;
    known.set();
    const auto &map = probe.town.map();
    const auto landmarks =
        minimap_landmarks(0, map, known, known, probe.town.shops(), probe.town.temples(),
                          {.classes_trained = [](TrainingHall)
                           {
                               return std::vector<std::string>{};
                           }});
    std::set<std::string> taverns;
    for (unsigned y = 0; y < map.height; ++y)
    {
        for (unsigned x = 0; x < map.width; ++x)
        {
            const auto &landmark = landmarks[y * map.width + x];
            if (!landmark || landmark->category != LandmarkCategory::tavern ||
                taverns.contains(landmark->name))
            {
                continue;
            }
            static constexpr std::array<int, 4> dx{0, 1, 0, -1}, dy{-1, 0, 1, 0};
            for (unsigned d = 0; d < dx.size(); ++d)
            {
                const auto from_x = static_cast<int>(x) - dx[d];
                const auto from_y = static_cast<int>(y) - dy[d];
                if (from_x < 0 || from_y < 0 ||
                    in_new_phlan_tavern(0, static_cast<unsigned>(from_x),
                                        static_cast<unsigned>(from_y)))
                {
                    continue;
                }
                auto [party, town] = create_party(directory);
                if (walk_to_door(town, party, x, y, landmark->name, peaceful, false, false, d))
                {
                    write_campaign_file(
                        folder / ("tavern-" + std::to_string(x) + "-" + std::to_string(y) + ".ogs"),
                        encode_campaign(*party, &town, assets));
                    taverns.insert(landmark->name);
                    break;
                }
            }
        }
    }
    check(taverns.size() == 4, "The tavern fixtures start outside all four New Phlan taverns");
    {
        auto [party, town] = create_party(directory);
        walk_to(town, party, 4, 5);
        face(town, party, static_cast<unsigned>(index(por::MapDirection::east)));
        write_campaign_file(folder / "office-5-5.ogs", encode_campaign(*party, &town, assets));
    }
    {
        auto [party, town] = create_party(directory);
        test::TourAccess::place(town, {11, 5, por::MapDirection::west});
        write_campaign_file(folder / "temple-10-5-bishop.ogs",
                            encode_campaign(*party, &town, assets));
    }
    for (const std::uint16_t commission : std::array<std::uint16_t, 2>{0, 1})
    {
        auto [party, town] = create_party(directory);
        check(walk_to_door(town, party, 3, 4, "proclamation wall"),
              "Reach the street beside the proclamation wall");
        // The wall's seen flag survives a visit and can already be set in a save.
        test::TourAccess::set_variable(town, por::EclAddress{0x4A13}, 1);
        test::TourAccess::set_variable(town, por::EclAddress{0x4AC1}, commission);
        write_campaign_file(folder / ("notice-3-4-" + std::to_string(commission) + ".ogs"),
                            encode_campaign(*party, &town, assets));
    }
    // The places whose minimap tooltip tells what they offer now: the halls'
    // shared entrance, two of the halls, the gate, and the docks before and
    // after Sokal Keep is free.
    for (const auto &[x, y, sokal_keep] :
         {std::tuple{6u, 1u, 0}, std::tuple{8u, 0u, 0}, std::tuple{9u, 0u, 0},
          std::tuple{0u, 4u, 0}, std::tuple{11u, 2u, 0}, std::tuple{11u, 2u, 254}})
    {
        auto [party, town] = create_party(directory);
        if (y == 0)
        {
            walk_to(town, party, x, 1);
            face(town, party, 0);
        }
        else
        {
            check(walk_to_door(town, party, x, y, "landmark"), "Reach the landmark's door");
        }
        test::TourAccess::set_variable(town, por::ecl_sokal_keep_commission,
                                       static_cast<std::uint16_t>(sokal_keep));
        write_campaign_file(folder / ("landmark-" + std::to_string(x) + "-" + std::to_string(y) +
                                      (sokal_keep ? "-free" : "") + ".ogs"),
                            encode_campaign(*party, &town, assets));
    }
    for (unsigned y = 0; y < 16; ++y)
    {
        for (unsigned x = 0; x < 16; ++x)
        {
            const auto event = probe.town.map().at(x, y).event_number();
            // New Phlan's events: 19 general store, 21 jeweler, 22 arms and
            // armor, 23 silver; 6 Tyr, 7 Sune and 24 Tempus; 9 the inn.
            if (event == 19 || event == 21 || event == 22 || event == 23)
            {
                write(x, y, "shop", "", gold(1'000'000), "");
            }
            if (event == 6 || event == 7 || event == 24)
            {
                write(x, y, "temple", "sick", gold(100'000), "sick");
                write(x, y, "temple", "dead", gold(100'000), "dead");
            }
            if (event == 9)
            {
                write(x, y, "inn", "wounded", gold(100), "wounded");
            }
        }
    }
    // Too poor for the general store's oil or the temple's cheapest Cure.
    write(15, 8, "shop", "poor", gold(0), "");
    write(9, 13, "shop", "identify", gold(500), "");
    write(11, 3, "temple", "poor", gold(50), "sick");
    write(4, 12, "inn", "poor", gold(9), "wounded");
    // Platinum pays any price, with change (no gold at all).
    write(15, 8, "shop", "platinum", {0, 0, 0, 0, 5'000, 0, 0}, "");
    write(11, 3, "temple", "platinum", {0, 0, 0, 0, 20'000, 0, 0}, "sick");
    write(4, 12, "inn", "platinum", {0, 0, 0, 0, 2, 0, 0}, "wounded");
    // After a fight with the city watch.
    for (const auto &[x, y, kind] :
         {std::tuple{15u, 8u, "shop"}, std::tuple{8u, 10u, "shop"}, std::tuple{13u, 8u, "shop"},
          std::tuple{11u, 10u, "shop"}, std::tuple{11u, 3u, "temple"}, std::tuple{1u, 1u, "temple"},
          std::tuple{0u, 12u, "temple"}, std::tuple{4u, 12u, "inn"}})
    {
        write(x, y, kind, "outlaw", gold(100'000), "sick");
    }
}

Expedition original_party_in_slums(const std::filesystem::path &directory, bool elf_leader = false)
{
    auto party = original_fighters(directory, elf_leader);
    auto town = por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
    town.campaign_party(party);
    settle(town, party);
    walk_to(town, party, 0, 4);
    step(town, party, 3);
    check(town.snapshot().area_id == 20, "The Original Rules party reaches the Slums");
    return {std::move(party), std::move(town)};
}

// Six armored fighters can win the large native orc fight at Slums (3, 3).
// Their limited packs force Take All to leave some of the battlefield's gear.
void write_slums_take_all_fixture(const std::filesystem::path &directory,
                                  const std::filesystem::path &fixture, const std::string &assets)
{
    auto [party, town] = original_party_in_slums(directory);
    party->award_experience(party->rule_module().experience_for_level(4), "slums-1371:strong");
    party->add_coins(Coin::gold, 100'000);
    for (const auto id : party->state().slots)
    {
        if (!id)
        {
            continue;
        }
        while (party->member(id).character.sheet().level < 4)
        {
            party->train_by_sting(id, {});
        }
        for (const auto &[type, weight] : {std::pair{58u, 450u}, std::pair{59u, 1u}})
        {
            por::Equipment armor;
            armor.stored.type = static_cast<std::uint8_t>(type);
            armor.stored.weight = static_cast<std::uint16_t>(weight);
            armor.stored.write_item_fields();
            armor.base = town.resources()->item_templates.at(type);
            party->take_item(id, armor);
            party->equip(id, party->member(id).character.inventory().items().back().id,
                         rules::EquipmentOperation::equip);
        }
    }
    test::TourAccess::place(town, {3, 4, por::MapDirection::north});
    heal(*party);
    write_campaign_file(fixture, encode_campaign(*party, &town, assets));
}

// Slums' north-west cache (ECL2:20 AB2F, ITEM2:41) before the party enters.
void write_slums_treasure_fixture(const std::filesystem::path &directory,
                                  const std::filesystem::path &fixture, const std::string &assets)
{
    {
        auto [elves, elf_town] = original_party_in_slums(directory, true);
        test::TourAccess::place(elf_town, {2, 0, por::MapDirection::west});
        for (const bool find : {false, true})
        {
            auto state = elves->checkpoint();
            for (std::uint64_t seed = 1;; ++seed)
            {
                RandomState dice{seed};
                if ((roll_die(dice, 6) == 1) == find)
                {
                    state.random_state = RandomState{seed};
                    break;
                }
            }
            elves->restore(std::move(state));
            const auto file =
                find ? "slums-passive-search-finds.ogs" : "slums-passive-search-misses.ogs";
            write_campaign_file(fixture.parent_path() / file,
                                encode_campaign(*elves, &elf_town, assets));
        }
    }
    {
        auto [party, town] = original_party_in_slums(directory);
        const auto save_kuto_edge = [&](unsigned map, por::PartyPose pose, std::string_view name)
        {
            test::TourAccess::stand_in_script(town, 29, map, pose);
            test::TourAccess::mark_visited(town, map, pose.x, pose.y);
            const auto x = static_cast<unsigned>(static_cast<int>(pose.x) + step_x(pose.facing));
            const auto y = static_cast<unsigned>(static_cast<int>(pose.y) + step_y(pose.facing));
            test::TourAccess::mark_visited(town, map, x, y);
            write_campaign_file(fixture.parent_path() / name,
                                encode_campaign(*party, &town, assets));
        };
        save_kuto_edge(29, {1, 5, por::MapDirection::east}, "kuto-plaza-portal.ogs");
        save_kuto_edge(29, {0, 12, por::MapDirection::south}, "kuto-archway-portal.ogs");
        save_kuto_edge(29, {6, 0, por::MapDirection::east}, "kuto-rubble.ogs");
        save_kuto_edge(32, {10, 4, por::MapDirection::north}, "kuto-catacomb-portal.ogs");
        save_kuto_edge(32, {5, 7, por::MapDirection::south}, "kuto-secret-door.ogs");
    }
    {
        auto [party, town] = original_party_in_slums(directory);
        // Kovel Mansion's gas trap uses a real native Poison save (ECL3:14,
        // 9ADDh, event 4). Stage the party on an open approach to that square.
        test::TourAccess::stand_in_script(town, 14, 14, {15, 4, por::MapDirection::west});
        const auto &map = town.map();
        std::optional<por::PartyPose> approach;
        for (unsigned y = 1; y < 15 && !approach; ++y)
        {
            for (unsigned x = 1; x < 15 && !approach; ++x)
            {
                if (map.at(x, y).event_number() != 4)
                {
                    continue;
                }
                for (unsigned edge = 0; edge < 4; ++edge)
                {
                    const auto direction = por::MapDirection{edge};
                    const auto nx = static_cast<unsigned>(static_cast<int>(x) + step_x(direction));
                    const auto ny = static_cast<unsigned>(static_cast<int>(y) + step_y(direction));
                    const auto toward = por::MapDirection{(edge + 2) % 4};
                    if (!map.at(x, y).walls[edge] && !map.at(nx, ny).walls[por::index(toward)])
                    {
                        approach = por::PartyPose{nx, ny, toward};
                        break;
                    }
                }
            }
        }
        check(approach.has_value(), "Kovel's gas trap has an open approach");
        test::TourAccess::place(town, *approach);
        write_campaign_file(fixture.parent_path() / "kovel-save-roll.ogs",
                            encode_campaign(*party, &town, assets));
    }
    auto [party, town] = original_party_in_slums(directory);
    check(town.snapshot().area_id == 20 && town.map().at(0, 0).event_number() == 12,
          "The party reaches the Slums map with its original cache");
    test::TourAccess::place(town, {9, 14, por::MapDirection::north});
    write_campaign_file(fixture.parent_path() / "slums-archway.ogs",
                        encode_campaign(*party, &town, assets));
    test::TourAccess::place(town, {10, 13, por::MapDirection::east});
    write_campaign_file(fixture.parent_path() / "slums-vertical-archway.ogs",
                        encode_campaign(*party, &town, assets));
    test::TourAccess::place(town, {15, 4, por::MapDirection::east});
    write_campaign_file(fixture.parent_path() / "slums-east-portal.ogs",
                        encode_campaign(*party, &town, assets));
    test::TourAccess::place(town, {6, 11, por::MapDirection::north});
    write_campaign_file(fixture.parent_path() / "slums-real-door.ogs",
                        encode_campaign(*party, &town, assets));
    test::TourAccess::place(town, {1, 0, por::MapDirection::west});

    // One member has room, one has a full pack, and one can carry no more weight.
    const auto full = party->state().slots[1];
    const auto burdened = party->state().slots[2];
    por::Equipment supplies;
    supplies.stored.type = 8;
    supplies.base = town.resources()->item_templates.at(supplies.stored.type);
    supplies.stored.stored_name = "Dagger";
    supplies.stored.weight = 1;
    supplies.stored.write_item_fields();
    while (party->member(full).character.inventory().items().size() < 16)
    {
        party->take_item(full, supplies);
    }
    supplies.stored.weight = static_cast<std::uint16_t>(party->carrying_capacity(burdened) * 10 -
                                                        party->carried_weight(burdened) / 10);
    supplies.stored.write_item_fields();
    party->take_item(burdened, supplies);
    check(party->carried_weight(full) < party->carrying_capacity(full) * 100 - 500 &&
              party->carried_weight(burdened) == party->carrying_capacity(burdened) * 100,
          "The fixture separates pack capacity from carrying weight");
    // Every human rolls once on a failed Look. Choose a saved dice state
    // with a failure followed by a success, so the UI exercises both results.
    auto state = party->checkpoint();
    const auto ready = std::ranges::count_if(state.slots,
                                             [](MemberId id)
                                             {
                                                 return id != 0;
                                             });
    for (std::uint64_t seed = 1;; ++seed)
    {
        RandomState probe{seed};
        unsigned finds[2]{};
        for (auto &count : finds)
        {
            for (int member = 0; member < ready; ++member)
            {
                count += roll_die(probe, 6) == 1 ? 1u : 0u;
            }
        }
        if (!finds[0] && finds[1])
        {
            state.random_state = RandomState{seed};
            break;
        }
    }
    party->restore(std::move(state));
    write_campaign_file(fixture, encode_campaign(*party, &town, assets));
    const auto hides_the_door = [&]
    {
        return town.map().at(1, 0).doors[por::index(por::MapDirection::west)] == 0 &&
               town.map().at(0, 0).doors[por::index(por::MapDirection::east)] == 0;
    };
    check(hides_the_door(), "The Slums cache starts concealed on both faces");
    for (const bool found : {false, true})
    {
        check(route_explore(town, por::ExplorationCommand::look), "Search for the concealed cache");
        settle_or_rollback(town);
        check(town.snapshot().secret_door_found == found && hides_the_door() != found,
              found ? "A successful search reveals the Slums cache"
                    : "A failed search leaves the Slums cache concealed");
    }

    const auto purse_before = party->state().wealth;
    for (unsigned step = 0; step < 100 && town.snapshot().phase != por::TourPhase::treasure; ++step)
    {
        const auto &view = town.snapshot();
        if (view.phase == por::TourPhase::running)
        {
            town.advance(.5);
        }
        else if (view.phase == por::TourPhase::awaiting_continue)
        {
            const auto bash = std::ranges::find(view.choices, "Bash");
            const auto choice = bash == view.choices.end()
                                    ? 0u
                                    : static_cast<std::size_t>(bash - view.choices.begin());
            check(route_choose(town, view.continue_ticket, choice),
                  "Continue into the Slums cache");
        }
        else
        {
            check(view.phase == por::TourPhase::completed &&
                      route_explore(town, por::ExplorationCommand::forward),
                  "Enter the Slums cache from its door");
        }
    }
    const auto &pile = town.treasure_pile();
    const auto count = [&](Coin kind)
    {
        return std::ranges::count_if(pile,
                                     [kind](const por::Equipment &item)
                                     {
                                         return por::valuable_kind(GoldBoxGame::pool_of_radiance,
                                                                   item) == kind &&
                                                item.stored.value == 0;
                                     });
    };
    check(pile.size() == 8 && town.treasure_money() == 842 && count(Coin::gems) == 4 &&
              count(Coin::jewelry) == 2 && party->state().wealth == purse_before,
          "The Slums cache offers the bow, ammunition, coins and unappraised valuables");
    const auto is_short_bow = [](const por::Equipment &item)
    {
        return por::item_type_name(item.stored.type) == "Short bow";
    };
    const auto bow = std::ranges::find_if(pile, is_short_bow);
    check(bow != pile.end() && bow->label() == "Short Bow +1" && bow->identified() &&
              bow->bonuses.weapon_to_hit == 1 && bow->bonuses.weapon_damage == 1 &&
              bow->stored.value == 3500,
          "The Slums cache offers an identified Short Bow +1 worth 3500 GP before appraisal");
    const auto appraisal = town.appraise_treasure(static_cast<std::size_t>(bow - pile.begin()));
    check(appraisal.known && appraisal.value > 100,
          "Loot appraises the bow as a known magic weapon");
    const auto &shared_list = test::TourAccess::item_list(town, 20, 41);
    const auto shared_bow = std::ranges::find_if(shared_list, is_short_bow);
    check(shared_bow != shared_list.end() && !shared_bow->identified() &&
              shared_bow->stored.value == 3500,
          "Other rewards from the same list keep the original unknown bow");
    const auto purse_at_limit = [&]
    {
        auto value = purse_before;
        coins(value, Coin::gold) = purse_limit;
        return value;
    }();
    party->set_wealth(purse_at_limit);
    const auto full_ticket = town.snapshot().continue_ticket;
    check(!town.take_treasure(full_ticket, pile.size()) && town.treasure_money() == 842 &&
              party->state().wealth == purse_at_limit,
          "A full purse leaves the pending gold available");
    party->set_wealth(purse_before);
    party->select(PartySlot{2});
    auto gold_taken = purse_before;
    coins(gold_taken, Coin::gold) += 842;
    check(town.take_treasure(full_ticket, pile.size()) && !town.treasure_money() &&
              party->state().wealth == gold_taken,
          "Coins go directly to the shared purse even when the selected pack cannot take gear");
    const auto gem = std::ranges::find_if(
        pile,
        [](const auto &item)
        {
            return por::valuable_kind(GoldBoxGame::pool_of_radiance, item) == Coin::gems;
        });
    ++coins(gold_taken, Coin::gems);
    check(gem != pile.end() &&
              town.take_treasure(town.snapshot().continue_ticket,
                                 static_cast<std::size_t>(gem - pile.begin())) &&
              party->state().wealth == gold_taken,
          "Taking a gem credits a single unappraised gem without needing pack space");
    const auto arrows = std::ranges::find_if(pile,
                                             [](const por::Equipment &item)
                                             {
                                                 return item.stored.type == original_item::arrows;
                                             });
    check(arrows != pile.end() && arrows->stored.stack_size == 10 &&
              arrows->stored.magic_bonus == 1 && arrows->stored.value == 150,
          "The cache offers ten Arrows +1 at the stored bundle value of 150 GP");
    const auto arden = party->state().slots.front();
    party->select(PartySlot{0});
    check(town.take_treasure(town.snapshot().continue_ticket,
                             static_cast<std::size_t>(arrows - pile.begin())),
          "Arden takes the arrows from the Slums cache");
    const auto &member = party->member(arden);
    const auto &taken = member.character.inventory().items().back();
    const auto &stored = member.item_sources.at(taken.id).stored;
    check(taken.quantity == 10 && stored.magic_bonus == 1 && stored.value == 150,
          "Taking the cache arrows retains their quantity, enchantment and stored value");
    const auto jewelry = std::ranges::find_if(
        pile,
        [](const por::Equipment &item)
        {
            return por::valuable_kind(GoldBoxGame::pool_of_radiance, item) == Coin::jewelry;
        });
    check(jewelry != pile.end() &&
              town.take_treasure(town.snapshot().continue_ticket,
                                 static_cast<std::size_t>(jewelry - pile.begin())),
          "Arden takes a piece of jewelry into their pack");
    const auto jewel_id = member.character.inventory().items().back().id;
    check(party->unappraised_valuable(arden, jewel_id) && party->state().wealth == gold_taken &&
              throws(
                  [&]
                  {
                      (void)party->sell(arden, jewel_id, {});
                  }) &&
              member.character.inventory().find(jewel_id),
          "An unappraised piece is held personally and cannot be sold as ordinary gear");
    using por::LootFilter;
    check(town.treasure_entry_count(LootFilter::valuables) == 4,
          "The combined valuables filter includes three gems and the remaining jewelry");
    const auto valuables = town.plan_treasure_pickup(false, LootFilter::valuables)(nullptr);
    coins(gold_taken, Coin::gems) += 3;
    check(town.collect_treasure(town.snapshot().continue_ticket, valuables,
                                LootFilter::valuables) == 4 &&
              town.treasure_entry_count() == 1 && party->state().wealth == gold_taken &&
              town.treasure_matches(0, LootFilter::weapons),
          "Exploration Take All collects the matching valuables but leaves the bow");
    const auto remaining_bow = std::ranges::find_if(pile, is_short_bow);
    check(remaining_bow != pile.end() &&
              town.take_treasure(town.snapshot().continue_ticket,
                                 static_cast<std::size_t>(remaining_bow - pile.begin())),
          "Arden takes the cache's Short Bow +1");
    const auto &bow_holder = party->member(arden);
    const auto &bow_entry = bow_holder.character.inventory().items().back();
    const auto &taken_bow = bow_holder.item_sources.at(bow_entry.id);
    check(taken_bow.identified() && taken_bow.label() == "Short Bow +1" &&
              taken_bow.stored.value == 3500 && taken_bow.bonuses.weapon_to_hit == 1 &&
              taken_bow.bonuses.weapon_damage == 1,
          "The bow keeps its known enchantment and value in the recipient's pack");
}

void installed_first_expedition(const std::filesystem::path &executable,
                                const std::filesystem::path &directory)
{
    const auto assets = campaign_asset_identity(directory);
    const auto folder = scratch_folder("opengold-expedition");
    const auto save = folder / "expedition.ogs";
    const auto *area_events = std::getenv("OPENGOLD_AREA_EVENT_FIXTURES");
    if (area_events)
    {
        arrivals.start(std::filesystem::path(area_events) / "arrivals", assets);
    }

    if (const auto *fixture = std::getenv("OPENGOLD_ROPE_GUILD_FIXTURE"))
    {
        auto [party, town] = original_party_in_slums(directory);
        test::TourAccess::place(town, {6, 10, por::MapDirection::south});
        check(!town.position_hidden(), "The Slums fixture is outside the Old Rope Guild");
        write_campaign_file(fixture, encode_campaign(*party, &town, assets));
        written_fixtures.insert("OPENGOLD_ROPE_GUILD_FIXTURE");
        if (requested_fixtures_written())
        {
            return;
        }
    }
    if (const auto *fixture = std::getenv("OPENGOLD_SLUMS_TREASURE_FIXTURE"))
    {
        write_slums_treasure_fixture(directory, fixture, assets);
        write_slums_take_all_fixture(
            directory, std::filesystem::path(fixture).parent_path() / "slums-take-all.ogs", assets);
        written_fixtures.insert("OPENGOLD_SLUMS_TREASURE_FIXTURE");
        if (requested_fixtures_written())
        {
            return;
        }
    }
    if (const auto *fixtures = std::getenv("OPENGOLD_SLUMS_EVENT_FIXTURES"))
    {
        write_slums_event_fixtures(directory, fixtures, assets);
        written_fixtures.insert("OPENGOLD_SLUMS_EVENT_FIXTURES");
    }
    if (const auto *fixtures = std::getenv("OPENGOLD_TOWN_SERVICE_FIXTURES"))
    {
        write_town_service_fixtures(directory, fixtures, assets);
        written_fixtures.insert("OPENGOLD_TOWN_SERVICE_FIXTURES");
    }
    // The game's shop list is checked by tests/shop_disclosure_tests.gd from a
    // separate party facing the jeweler's door from the adjacent shop.
    if (const auto *fixture = std::getenv("OPENGOLD_SHOP_FIXTURE"))
    {
        auto shopper = create_party(directory);
        check(walk_to_door(shopper.town, shopper.party, 8, 10, "jeweler"),
              "The party reaches the jeweler's door");
        const auto &slots = shopper.party->state().slots;
        shopper.party->add_coins(Coin::gems, 2);
        shopper.party->add_coins(Coin::jewelry, 1);
        shopper.party->take_item(slots[0],
                                 test::TourAccess::valuable(shopper.town, Coin::jewelry, 0));
        shopper.party->take_item(slots[1],
                                 test::TourAccess::valuable(shopper.town, Coin::jewelry, 150));
        for (unsigned gem = 0; gem < 8; ++gem)
        {
            shopper.party->take_item(slots[gem % 2],
                                     test::TourAccess::valuable(shopper.town, Coin::gems, 0));
        }
        write_campaign_file(fixture, encode_campaign(*shopper.party, &shopper.town, assets));
        written_fixtures.insert("OPENGOLD_SHOP_FIXTURE");
    }

    // The portrait check walks into the real arena master's next visit. The
    // Acolyte has no preset SRD race; the others retain the records' identities.

    if (const auto *fixtures = std::getenv("OPENGOLD_RECRUIT_FIXTURES"))
    {
        const auto recruits_folder = std::filesystem::path(fixtures);
        std::filesystem::create_directories(recruits_folder);

        for (const auto &[title, native] : {std::pair{"ACOLYTE", false},
                                            {"WARRIOR", false},
                                            {"THEURGIST", true},
                                            {"ROBBER", true}})
        {
            auto recruit_party =
                native ? original_fighters(directory) : create_party(directory).party;
            Expedition recruitment{recruit_party,
                                   por::RolfTourSession::load(directory, repository_encounters(),
                                                              {}, game_monsters())};
            use_shop_data(recruitment.town);
            const std::shared_ptr<const rules::CharacterRules> recruit_rules =
                native ? recruit_party->character_rules()
                       : std::shared_ptr<const rules::CharacterRules>{srd5::character_rules()};
            recruitment.town.companion_rules(recruit_rules, repository_companions());
            recruitment.town.campaign_party(recruit_party);
            settle(recruitment.town, recruit_party);
            bool written = false;
            std::string before_visit;

            for (unsigned visit = 0; !written && visit < 80; ++visit)
            {
                (void)seek_partner(
                    recruitment,
                    [&](const std::string &offer)
                    {
                        if (!written &&
                            offer.find(std::string("FINE ") + title + " WHO") != std::string::npos)
                        {
                            write_campaign_file(recruits_folder / (std::string(title) + ".ogs"),
                                                before_visit);
                            written = true;
                        }

                        return false;
                    },

                    [&]
                    {
                        before_visit = encode_campaign(*recruit_party, &recruitment.town, assets);
                    });
            }

            check(written, "The arena master offers the portrait fixture's candidate");
        }

        written_fixtures.insert("OPENGOLD_RECRUIT_FIXTURES");
    }

    // tests/training_hall_view_tests.gd steps north into the Fighters' hall at
    // (8,0) of the training area, with a party in three states: Arden can buy
    // a session, Bryn must advance first and Cora bought this level's session.
    if (const auto *fixture = std::getenv("OPENGOLD_HALL_FIXTURE"))
    {
        auto trainees = create_party(directory);
        walk_to(trainees.town, trainees.party, 8, 1);
        settle(trainees.town, trainees.party);
        while (trainees.town.snapshot().pose.facing != por::MapDirection::north)
        {
            trainees.town.explore(por::ExplorationCommand::turn_right);
            settle(trainees.town, trainees.party);
        }
        auto state = trainees.party->checkpoint();
        state.roster.at(0).experience = 150;
        state.roster.at(1).experience = 300;
        state.roster.at(2).hall_experience_level = 1;
        trainees.party->restore(std::move(state));
        write_campaign_file(fixture, encode_campaign(*trainees.party, &trainees.town, assets));
        written_fixtures.insert("OPENGOLD_HALL_FIXTURE");
    }
    // tests/sting_view_tests.gd steps into the same hall with the original
    // rules' new fighters, whom the hall turns away unless STING trains them.
    if (const auto *fixture = std::getenv("OPENGOLD_ORIGINAL_HALL_FIXTURE"))
    {
        const auto party = original_fighters(directory);
        auto town =
            por::RolfTourSession::load(directory, repository_encounters(), {}, game_monsters());
        use_shop_data(town);
        town.companion_rules(party->character_rules(), repository_companions());
        town.campaign_party(party);
        settle(town, party);
        walk_to(town, party, 8, 1);
        face(town, party, 0);
        write_campaign_file(fixture, encode_campaign(*party, &town, assets));
        written_fixtures.insert("OPENGOLD_ORIGINAL_HALL_FIXTURE");
    }

    // tests/training_hall_picker_tests.gd enters each hall from its own save:
    // the mixed party of hall_trainees() at three doors, and at the Fighters'
    // six fighters who can all train, a list long enough to scroll.
    if (const auto *fixtures = std::getenv("OPENGOLD_HALL_PICKER_FIXTURES"))
    {
        const std::filesystem::path hall_folder(fixtures);
        std::filesystem::create_directories(hall_folder);

        const auto trainees = hall_trainees(
            []
            {
                return true;
            });

        const auto fighters = original_fighters(directory);
        set_experience(*fighters, {2600, 2600, 2600, 2600, 2600, 2600});

        for (const auto &hall : {clerics_hall, magic_users_hall, fighters_hall, thieves_hall})
        {
            const auto &party = hall.x == fighters_hall.x ? fighters : trainees;
            auto town = at_hall_door(directory, party, hall);
            write_campaign_file(hall_folder / hall.save, encode_campaign(*party, &town, assets));
        }

        written_fixtures.insert("OPENGOLD_HALL_PICKER_FIXTURES");
    }

    // A level-3 Hunter Ranger and a level-3 Circle of the Land Druid saved
    // right after a Long Rest ("-long.ogs") and a Short Rest ("-short.ogs"),
    // with the choices those rests can change still open, for screenshots.
    if (const auto *fixture = std::getenv("OPENGOLD_REST_CHOICE_FIXTURE"))
    {
        auto party = std::make_shared<CampaignParty>(module(), GoldBoxGame::pool_of_radiance);
        auto ranger = character("Bryn", 3, "ranger").creation_data();
        ranger.training["class:ranger:weapon_mastery"] = {"longsword", "shortbow"};
        const auto bryn = party->add_pc(Character(*srd5::character_rules(), ranger, {}));
        const auto elin = party->add_pc(character("Elin", 4, "druid"));
        party->award_experience(1800, "rest-choices");
        for (unsigned level = 2; level <= 3; ++level)
        {
            auto ranger_advancement = party->default_advancement(bryn);
            auto druid = party->default_advancement(elin);
            if (level == 3)
            {
                ranger_advancement.training["subclass:ranger:hunter"] = {"colossus_slayer"};
                druid.training["subclass:druid:land"] = {"arid"};
            }
            party->advance(bryn, ranger_advancement);
            party->advance(elin, druid);
        }
        auto town = por::RolfTourSession::load(directory, repository_encounters());
        town.campaign_party(party);
        settle(town, party);
        const auto base = std::filesystem::path(fixture);
        const auto after_rest = party->checkpoint();
        check(bool(party->rest(RestKind::long_rest)), "The fixture party takes a Long Rest");
        for (const auto id : {bryn, elin})
        {
            if (party->state().spell_rest)
            {
                party->keep_rest_spells(id);
            }
        }
        write_campaign_file(std::filesystem::path(base).concat("-long.ogs"),
                            encode_campaign(*party, &town, assets));
        party->restore(after_rest);
        check(bool(party->rest(RestKind::short_rest)), "The fixture party takes a Short Rest");
        party->finish_short_rest(party->state().short_rest->ticket);
        write_campaign_file(std::filesystem::path(base).concat("-short.ogs"),
                            encode_campaign(*party, &town, assets));
        written_fixtures.insert("OPENGOLD_REST_CHOICE_FIXTURE");
    }
    if (requested_fixtures_written())
    {
        return;
    }
    general_store_gear(directory);
    charm_at_the_general_store(directory);
    temple_on_hard(directory);
    city_watch_fight(directory);
    city_hall_rewards(directory);
    cadorna_payment(directory);
    exported_monsters(directory);
    auto trip = create_party(directory);
    buy_and_equip(trip);
    defeat_four_orcs(trip);
    const auto after_return = encode_campaign(*trip.party, &trip.town, assets);
    write_campaign_file(save, after_return);
    // Back at New Phlan's west gate: tests/area_crossing_tests.gd walks from
    // here into the Slums and back with the game's own controls.
    if (const auto *fixture = std::getenv("OPENGOLD_GATE_FIXTURE"))
    {
        write_campaign_file(fixture, after_return);
        written_fixtures.insert("OPENGOLD_GATE_FIXTURE");
        if (requested_fixtures_written())
        {
            return;
        }
    }
    if (const auto *fixture = std::getenv("OPENGOLD_FORTUNE_FIXTURE"))
    {
        auto fortune = load_expedition(save, directory);
        step(fortune.town, fortune.party, 3);
        const auto bash = prefer({"Bash"});
        check(
            walk_to_door(fortune.town, fortune.party, 3, 5, "fortune-teller", bash, true, true, 2),
            "Walk to the fortune-teller's door");
        write_campaign_file(fixture, encode_campaign(*fortune.party, &fortune.town, assets));
        written_fixtures.insert("OPENGOLD_FORTUNE_FIXTURE");
        if (requested_fixtures_written())
        {
            return;
        }
    }
    rest_at_inn(trip);
    write_campaign_file(save, encode_campaign(*trip.party, &trip.town, assets));
    check(read_campaign_file(std::filesystem::path(save).concat(".bak")) == after_return,
          "Replacing a save keeps the previous one as a backup");
    accept_commission(trip);
    const auto accepted = encode_campaign(*trip.party, &trip.town, assets);
    write_campaign_file(checkpoint_save(folder, "accepted"), accepted);
    if (const auto *fixture = std::getenv("OPENGOLD_OHLO_ACCEPTED_FIXTURE"))
    {
        write_campaign_file(fixture, accepted);
        written_fixtures.insert("OPENGOLD_OHLO_ACCEPTED_FIXTURE");
        if (requested_fixtures_written())
        {
            return;
        }
    }
    fetch_potion(trip, assets);
    const auto potion = encode_campaign(*trip.party, &trip.town, assets);
    write_campaign_file(checkpoint_save(folder, "potion"), potion);
    return_to_ohlo(trip);
    const auto at_ohlo_door = encode_campaign(*trip.party, &trip.town, assets);
    // The game's own save controls load this fixture in tests/ohlo_save_route_tests.gd.
    if (const auto *fixture = std::getenv("OPENGOLD_OHLO_FIXTURE"))
    {
        write_campaign_file(fixture, at_ohlo_door);
        written_fixtures.insert("OPENGOLD_OHLO_FIXTURE");
        if (requested_fixtures_written())
        {
            return;
        }
    }
    hand_in_potion(trip);
    write_campaign_file(save, encode_campaign(*trip.party, &trip.town, assets));
    {
        if (const auto *fixtures = std::getenv("OPENGOLD_SLUMS_FIXTURES"))
        {
            write_slums_fixtures(save, fixtures, directory);
            written_fixtures.insert("OPENGOLD_SLUMS_FIXTURES");
            if (requested_fixtures_written())
            {
                return;
            }
        }
        slums_set_encounters(save, directory);
        slums_encounter_menu(save, directory);
        slums_parley_outcomes(save, directory);
        slums_flight(save, directory);
        sokal_keep(directory);
        central_wilderness(directory);
        kovel_mansion(directory);
        temple_of_bane(directory);
        nomad_camp(directory);
        pyramid(directory);
        western_wilderness(directory);
        eastern_wilderness(directory);
        kobold_caves(directory);
        lizard_keep(directory);
        valhingen_graveyard(directory);
        stojanow_gate(directory);
        valjevo_old_town(directory);
        valjevo_castle(directory);
        arena_duel(directory);
        western_sites(directory);
        auto explorer = load_expedition(save, directory);
        enter_kutos_well(explorer, folder, directory);
        kutos_well_catacombs(explorer, folder, directory);
        auto podol = load_expedition(folder / "kutos-well.ogs", directory);
        podol_plaza(podol, folder, directory);
        // Back in Kuto's Well after Mendor's Library: --whole-map plays on from here.
        if (const auto *fixture = std::getenv("OPENGOLD_WHOLE_MAP_FIXTURE"))
        {
            write_campaign_file(fixture, encode_campaign(*podol.party, &podol.town, assets));
            written_fixtures.insert("OPENGOLD_WHOLE_MAP_FIXTURE");
            if (requested_fixtures_written())
            {
                return;
            }
        }
        whole_map(podol, directory, folder);
        teleport_everywhere(podol, directory);
        std::cout << "Wilderness fights checked for facing and distance: " << wilderness_fights
                  << '\n';
        if (area_events)
        {
            write_area_event_fixtures(directory, area_events, assets);
        }
    }

    const auto program = "\"" + executable.string() + "\"";
    const auto resume = [&](std::string_view checkpoint)
    {
        const auto resumed = checkpoint_save(folder, checkpoint);
        check(run(program + " --resume " + std::string(checkpoint) + " \"" + resumed.string() +
                  "\"") == 0,
              "A fresh process loads the Slums save and plays on");
        return read_campaign_file(resume_result(resumed));
    };
    check(resume("accepted") == potion,
          "Fetching the potion after a reload matches fetching it without one");
    check(resume("potion") == at_ohlo_door,
          "Returning to Ohlo after a reload matches returning without one");
    check(run(program + " --revisit \"" + save.string() + "\"") == 0,
          "A fresh process reloads and revisits the event");
    revisit_orcs(trip);
    revisit_ohlo(trip);
    slums_camp_ambush(trip);
    check(read_campaign_file(revisit_result(save)) ==
              encode_campaign(*trip.party, &trip.town, assets),
          "Continuing after a reload, camp interruptions included, matches continuing without one");
    std::filesystem::remove_all(folder);
    std::cout
        << "Installed first expedition: created, equipped, defeated the four orcs, "
           "returned, paid the inn with change, rested, delivered Ohlo's potion, finished "
           "it again from each Slums save, reloaded, revisited and camped in the Slums, fought its "
           "hobgoblins and monster leaders, advanced on, parleyed with, paid, surrendered to, "
           "waited for and fled from its street monsters, met its trolls, won fights in "
           "Kuto's Well, "
           "defeated Norris and surrendered to him from a save, and went on west into Podol "
           "Plaza, its roaming groups and the robed orc.\n";
}

} // namespace

int main(int argc, char **argv)
{
    try
    {
        const auto directory =
            opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
        replays_part_of_the_route = argc > 1;
        if (argc >= 2 && argc <= 4 && std::string_view(argv[1]) == "--original-campaign")
        {
            if (directory.empty())
            {
                std::cout << "Skipped: installed Pool of Radiance files are required.\n";
                return 0;
            }
            const auto folder = argc >= 3 ? std::filesystem::path(argv[2])
                                          : scratch_folder("opengold-earned-campaign");
            original_campaign(directory, folder, argc == 4 ? argv[3] : "");
            std::cout << "Unassisted Original Rules campaign passed\n";
            return 0;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--original-rules")
        {
            if (directory.empty())
            {
                std::cout << "Pool of Radiance's files are not here; skipped.\n";
                return 0;
            }
            original_hall_tests();
            original_hall_lists_who_it_trains();
            new_phlan_halls_greet_and_list(directory);
            hall_cancel_returns_to_the_question(directory);
            original_hall_sting_tests();
            staged_monster_records(directory);
            original_rules_orcs(directory);
            post_battle_loot_save(directory);
            original_script_treasure_experience();
            original_inn(directory);
            fleeing_tavern_brawl_clears_encounter(directory);
            original_inn_memorization();
            wait_for_time_gated_shop();
            flight_experience(directory);
            npc_treasure_share(directory);
            trap_door_glance_stones_on_a_failed_save(directory);
            std::cout << "Original-rules campaign tests passed\n";
            return 0;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--temple-exit")
        {
            if (directory.empty())
            {
                std::cout << "Skipped: Pool of Radiance's files are not here.\n";
                return 0;
            }
            temple_on_hard(directory);
            return 0;
        }
        if (argc == 3 && std::string_view(argv[1]) == "--slums-events")
        {
            if (directory.empty())
            {
                std::cout << "Skipped: Pool of Radiance's files are not here.\n";
                return 0;
            }
            write_slums_event_fixtures(directory, argv[2], campaign_asset_identity(directory));
            return 0;
        }
        if (argc == 3 && std::string_view(argv[1]) == "--resave")
        {
            if (directory.empty() || !std::filesystem::is_directory(argv[2]))
            {
                std::cout << "Skipped: Pool of Radiance's files or the saves are not here.\n";
                return 0;
            }
            resaves_byte_for_byte(argv[2], directory);
            return 0;
        }
        if (argc == 3 && std::string_view(argv[1]) == "--revisit")
        {
            reload_and_revisit(argv[2], directory);
            return 0;
        }
        if (argc == 4 && std::string_view(argv[1]) == "--verify-hand-in")
        {
            verify_hand_in(argv[2], argv[3], directory);
            std::cout << "Ohlo hand-in save verified.\n";
            return 0;
        }
        if (argc == 4 && std::string_view(argv[1]) == "--verify-gate-crossing")
        {
            verify_gate_crossing(argv[2], argv[3], directory);
            std::cout << "Gate crossing save verified.\n";
            return 0;
        }
        // Plays Podol Plaza alone, from a save in Kuto's Well.
        if (argc == 3 && std::string_view(argv[1]) == "--podol")
        {
            const auto folder = scratch_folder("opengold-podol");
            auto trip = load_expedition(argv[2], directory);
            podol_plaza(trip, folder, directory);
            std::filesystem::remove_all(folder);
            return 0;
        }
        // Plays the Cadorna Textile House alone, from a save in Podol Plaza.
        if (argc == 2 && std::string_view(argv[1]) == "--cadorna-payment")
        {
            cadorna_payment(directory);
            return 0;
        }
        if (argc == 3 && std::string_view(argv[1]) == "--cadorna")
        {
            const auto folder = scratch_folder("opengold-cadorna");
            cadorna_payment(directory);
            auto trip = load_expedition(argv[2], directory);
            cadorna_textile_house(trip, folder, directory);
            std::filesystem::remove_all(folder);
            return 0;
        }
        // Plays Mendor's Library alone, from a save at the Cadorna Textile
        // House's east edge after Skullcrusher joined (cadorna-east-edge.ogs).
        if (argc == 3 && std::string_view(argv[1]) == "--library")
        {
            const auto folder = scratch_folder("opengold-library");
            auto trip = load_expedition(argv[2], directory);
            step(trip.town, trip.party, 1);
            mendors_library(trip, folder, directory);
            std::filesystem::remove_all(folder);
            return 0;
        }
        // Plays the whole map on from a save the expedition chain writes after
        // Mendor's Library (OPENGOLD_WHOLE_MAP_FIXTURE).
        // A stage name plays on from that stage's save (whole-map-<stage>.ogs).
        if ((argc == 3 || argc == 4) && std::string_view(argv[1]) == "--whole-map")
        {
            const auto folder = scratch_folder("opengold-whole-map");
            std::cout << "Stage saves: " << folder.string() << '\n';
            auto trip = load_expedition(argv[2], directory);
            whole_map(trip, directory, folder, argc == 4 ? argv[3] : "");
            teleport_everywhere(trip, directory);
            return 0;
        }
        if (argc == 3 && std::string_view(argv[1]) == "--record-route")
        {
            record_route(directory, argv[2]);
            return 0;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--encounter-overrides")
        {
            if (directory.empty())
            {
                std::cout << "Skipped: no original game files\n";
                return 0;
            }
            encounter_overrides(directory);
            encounter_chances(directory);
            pool_script_fixes(directory);
            std::cout << "Encounter override tests passed.\n";
            return 0;
        }
        // Plays the Central Wilderness alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--wilderness")
        {
            central_wilderness(directory);
            return 0;
        }
        // Plays the western wilderness's sites alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--sites")
        {
            western_sites(directory);
            return 0;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--arena")
        {
            arena_duel(directory);
            return 0;
        }

        if (argc == 2 && std::string_view(argv[1]) == "--hiring-hall")
        {
            if (directory.empty())
            {
                std::cout << "Skipped: Pool of Radiance's files are not here.\n";
                return 0;
            }

            hiring_hall(directory);
            return 0;
        }

        // Plays Valjevo Castle alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--castle")
        {
            valjevo_castle(directory);
            return 0;
        }
        // Plays Valjevo's old town alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--old-town")
        {
            valjevo_old_town(directory);
            return 0;
        }
        // Plays Stojanow Gate alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--gate")
        {
            stojanow_gate(directory);
            return 0;
        }
        // Plays Valhingen Graveyard alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--graveyard")
        {
            valhingen_graveyard(directory);
            return 0;
        }
        // Plays the lizard men's keep alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--lizards")
        {
            lizard_keep(directory);
            return 0;
        }
        // Plays the kobold caves alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--kobolds")
        {
            kobold_caves(directory);
            return 0;
        }
        // Plays the eastern wilderness alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--east")
        {
            eastern_wilderness(directory);
            return 0;
        }
        // Plays the western wilderness alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--west")
        {
            western_wilderness(directory);
            return 0;
        }
        // Plays the Pyramid alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--pyramid")
        {
            pyramid(directory);
            return 0;
        }
        // Plays the nomad camp alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--nomads")
        {
            nomad_camp(directory);
            return 0;
        }
        // Plays the Temple of Bane alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--temple")
        {
            temple_of_bane(directory);
            return 0;
        }
        // Plays Kovel Mansion alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--kovel")
        {
            kovel_mansion(directory);
            return 0;
        }
        // Plays Sokal Keep alone with a new party.
        if (argc == 2 && std::string_view(argv[1]) == "--sokal")
        {
            sokal_keep(directory);
            return 0;
        }
        if (argc == 4 && std::string_view(argv[1]) == "--resume")
        {
            resume_quest(argv[2], argv[3], directory);
            return 0;
        }
        armor_conversion_tests();
        coin_purse_tests();
        script_payment_tests();
        victory_program_tests();
        party_surprise_tests();
        encounter_table_tests();
        hall_event_tests();
        random_treasure_tables();
        secret_and_champions_random_treasure_tables();
        script_treasure_tests();
        deferred_treasure_tests();
        scanned_slot_save_tests();
        locked_door_tests();
        opened_doors_survive_map_changes_and_load();
        if (!directory.empty())
        {
            installed_first_expedition(std::filesystem::absolute(argv[0]), directory);
        }
        std::cout << (requested_fixtures_written() ? "Expedition fixtures written.\n"
                                                   : "Expedition tests passed.\n");
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
