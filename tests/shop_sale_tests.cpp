// What New Phlan's shops pay for the original's items (SELL-1): half the
// town's price, bargained by Charisma, 25% less at a shop that sells nothing
// of the item's base type, and half the unenchanted price for an item not yet
// identified. Needs the installed game (installed_games.h); without it the
// test passes.
#include "opengold/random_treasure.h"
#include "opengold/rolf_tour.h"
#include "opengold/default_party.h"
#include "opengold/srd5.h"
#include "opengold/shop_data.h"
#include "opengold/shop_sale.h"
#include "repository_data.h"
#include "installed_games.h"
#include "test_support.h"
#include "tour_access.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <random>
#include <string>

using namespace opengold;
using namespace opengold::por;
using opengold::test::check;

namespace
{
constexpr std::uint8_t long_sword = 36, short_sword = 37, leather = 50;
constexpr std::uint8_t plus_one = 0xA2;

// The market of the shop `id` names, in a town whose shops are data/shops'.
SaleMarket market_at(const RolfTourSession &town, std::string_view id)
{
    const auto &sites = town.shops();
    const auto site = std::find_if(sites.begin(), sites.end(),
                                   [&](const auto &shop)
                                   {
                                       return shop.id == id;
                                   });
    check(site != sites.end(), "data/shops has " + std::string(id));
    return {.shop = town.town_stock()[static_cast<std::size_t>(site - sites.begin())],
            .town = town.town_stock()};
}

// The first item any creature carries that `wanted` picks.
template <typename Predicate>
Equipment carried(const std::vector<Equipment> &gear, Predicate wanted, const std::string &what)
{
    const auto found = std::find_if(gear.begin(), gear.end(), wanted);
    check(found != gear.end(), "A creature carries " + what);
    return *found;
}

void monster_gear(const RolfTourSession &town)
{
    const auto gear = test::TourAccess::creature_equipment(town);
    const auto armory = market_at(town, "phlan-arms-13-08");
    const auto general_store = market_at(town, "phlan-general-09-10");
    const auto rogue_shop = market_at(town, "phlan-rogue-04-13");
    check(std::ranges::any_of(armory.shop,
                              [](const auto &item)
                              {
                                  return item.label() == "2 Javelin" && item.stored.stack_size == 2;
                              }),
          "The shop keeps the original bundle count in the name of its javelins");

    const auto cheap_sword = carried(
        gear,
        [](const auto &item)
        {
            return item.stored.type == short_sword && !item.stored.magic_bonus &&
                   item.stored.value < 8 &&
                   item.stored.name_components == std::array<std::uint8_t, 3>{0, 0, short_sword};
        },
        "a plain Short Sword its record values under 8 gp");
    check(cheap_sword.label() == "Short Sword", "An unnamed monster weapon uses Pool's words");
    check(shop_offer(cheap_sword, 1, 0, armory, GoldBoxGame::pool_of_radiance) == 4,
          "The armory pays half its 8 gp for a monster's Short Sword");
    check(shop_offer(cheap_sword, 1, 0, general_store, GoldBoxGame::pool_of_radiance) == 3,
          "The general store pays 25% less for it");
    check(shop_offer(cheap_sword, 1, 3, armory, GoldBoxGame::pool_of_radiance) == 6,
          "Charisma +3 gets 6 gp for it");

    // A creature's magic gear comes with its "+N" hidden.
    const auto found_leather = carried(
        gear,
        [](const auto &item)
        {
            return item.stored.type == leather && item.stored.magic_bonus == 1 &&
                   item.stored.name_components[0] == plus_one;
        },
        "Leather Armor +1");
    check(!found_leather.identified() &&
              shop_offer(found_leather, 1, 0, rogue_shop, GoldBoxGame::pool_of_radiance) == 2,
          "Unidentified, it fetches half of plain leather's 2.5 gp");
    auto known_leather = found_leather;
    known_leather.identify();
    check(shop_offer(known_leather, 1, 0, rogue_shop, GoldBoxGame::pool_of_radiance) == 2000,
          "Identified, the Rogue's Shop pays half its 4,000 gp for it");

    const auto magic_sword = carried(
        gear,
        [](const auto &item)
        {
            return item.stored.type == long_sword && item.stored.magic_bonus == 1;
        },
        "a Long Sword +1");
    auto known_sword = magic_sword;
    known_sword.identify();
    check(shop_offer(known_sword, 1, 0, armory, GoldBoxGame::pool_of_radiance) ==
              static_cast<unsigned>(known_sword.stored.value / 2),
          "No shop sells a Long Sword +1: the armory pays half its own value");
}

// Random treasure's enchanted Long Sword, its "+N" hidden, fetches half what
// the armory pays for a plain Long Sword (7 gp): 3 gp.
void unidentified(const RolfTourSession &town)
{
    std::mt19937 dice(7);
    const DieRoller roll = [&](unsigned sides)
    {
        return std::uniform_int_distribution<unsigned>(1, sides)(dice);
    };
    for (int tries = 0; tries < 10000; ++tries)
    {
        for (auto &record : random_treasure_items(1, roll, GoldBoxGame::pool_of_radiance))
        {
            if (record.type != long_sword)
            {
                continue;
            }
            Equipment sword;
            sword.stored = std::move(record);
            check(!sword.identified(), "Random treasure's Long Sword comes unidentified");
            check(shop_offer(sword, 1, 0, market_at(town, "phlan-arms-13-08"),
                             GoldBoxGame::pool_of_radiance) == 4,
                  "An unidentified Long Sword fetches half of a Long Sword's 7 gp");
            return;
        }
    }
    check(false, "Random treasure rolled a Long Sword");
}

void a_sale_can_be_reversed_without_repricing(const RolfTourSession &town)
{
    const auto data = std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data";
    CampaignParty party(srd5::load(data / "rules/srd-5.2.1/combat.rules"), srd5::character_rules(),
                        GoldBoxGame::pool_of_radiance);
    add_default_party(party, load_default_party(data / "default_parties/POOLRAD.json"));
    const auto seller = party.state().slots[0];
    const auto market = market_at(town, "phlan-arms-13-08");
    const auto bundle = std::ranges::find_if(market.shop,
                                             [](const Equipment &item)
                                             {
                                                 return item.label() == "2 Javelin";
                                             });
    check(bundle != market.shop.end(), "Use a priced stack with an original item record");
    auto goods = *bundle;
    goods.stored.value = 50;
    goods.stored.write_item_fields();
    party.take_item(seller, goods);
    const auto item = party.member(seller).character.inventory().items().back();
    const auto stock_price = party.sale_offer(seller, item.id, {});
    const auto sale = party.sell_with_receipt(seller, item.id, {});
    check(stock_price > 0 && sale.amount == stock_price &&
              !party.member(seller).character.inventory().find(item.id),
          "The receipt keeps the original quote after selling the whole stack");
    party.set_wealth({});
    opengold::test::rejects(
        [&]
        {
            (void)party.undo_shop_sale(sale);
        },
        "An unaffordable undo is rejected");
    check(party.purse_gold() == 0 && !party.member(seller).character.inventory().find(item.id),
          "A rejected undo changes neither the carry list nor the purse");
    party.set_wealth({0, 0, 0, sale.amount, 0, 0, 0});
    party.select(PartySlot{1});
    const auto restored = party.undo_shop_sale(sale);
    const auto &owner = party.member(seller);
    const auto returned = owner.character.inventory().find(restored);
    check(returned && returned->get().quantity == item.quantity &&
              returned->get().definition_id == item.definition_id &&
              owner.item_sources.at(restored).stored.raw == goods.stored.raw &&
              party.purse_gold() == 0,
          "Undo returns the complete stack to its original seller and takes back the sale price");
}
} // namespace

int main()
{
    const auto directory =
        opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
    if (directory.empty() || !std::filesystem::exists(directory))
    {
        std::cout << "Shop sale checks skipped: Pool of Radiance's files are not here\n";
        return 0;
    }

    try
    {
        auto town = RolfTourSession::load(directory, repository_encounters());
        town.shops(load_shop_data(std::filesystem::path(OPENGOLD_SOURCE_DIR) / "data/shops").shops);
        monster_gear(town);
        unidentified(town);
        a_sale_can_be_reversed_without_repricing(town);
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }

    std::cout << "Shop sale checks passed\n";
    return 0;
}
