#include "opengold/rolf_tour.h"
#include "opengold/shop_service.h"
#include "opengold/authored_items.h"
#include "opengold/diagnostic_log.h"
#include "opengold/magic_item_catalog.h"
#include "opengold/original_rules.h"

#include <cstdint>
#include <algorithm>

namespace opengold::por
{
namespace
{
// The original item a shop's record names, at the record's price. Its type
// must still match the list's, so a record made from other files fails here.
// An original item the shop sells with its record's enchantment added, and
// named by the record, such as "Leather Armor +1".
void enchant(Equipment &item, const opengold::ShopOffering &offering)
{
    auto &stored = item.stored;
    stored.magic_bonus += offering.magic_bonus;
    stored.raw[50] = static_cast<std::uint8_t>(static_cast<std::int8_t>(stored.magic_bonus));
    item.bonuses = equipment_bonuses(stored, item.base);
    item.decoded_name = offering.name;
    item.unidentified_name = offering.name;
}

Equipment original_offering(const PhlanResources &town, const opengold::ShopOffering &offering,
                            opengold::ShopStock stock)
{
    const std::map<unsigned, std::vector<Equipment>> *lists = nullptr;
    if (offering.archive == "ITEM3.DAX")
    {
        lists = &town.treasure;
    }
    for (const auto &[id, district] : town.districts)
    {
        if (offering.archive == "ITEM" + std::to_string(district->bank) + ".DAX")
        {
            lists = &district->treasure;
        }
    }
    if (lists)
    {
        const auto list = lists->find(offering.record);
        if (list != lists->end() && offering.index < list->second.size() &&
            list->second[offering.index].stored.type == offering.item_type)
        {
            auto item = list->second[offering.index];
            if (stock == opengold::ShopStock::modified)
            {
                item.stored.value = static_cast<std::uint16_t>(offering.price_gp);
            }
            if (offering.magic_bonus)
            {
                enchant(item, offering);
            }
            return item;
        }
    }
    throw EclError("A shop sells an item the game's lists lack: " + offering.name);
}

// Gear OpenGoldBox adds (authored_items.h), sold by the record's bundle.
Equipment authored_offering(const opengold::ShopOffering &offering)
{
    Equipment item;
    item.stored.type = static_cast<std::uint8_t>(offering.item_type);
    item.stored.stored_name = offering.name;
    item.stored.value = static_cast<std::uint16_t>(offering.price_gp);
    item.stored.stack_size = static_cast<std::uint8_t>(offering.bundle_quantity);
    return item;
}
} // namespace

void ShopService::shops(const PhlanResources *town, std::vector<opengold::ShopSite> sites,
                        opengold::ShopStock kept)
{
    const bool original = kept == opengold::ShopStock::original;
    if (original)
    {
        std::erase_if(sites,
                      [](const opengold::ShopSite &site)
                      {
                          return site.entrance.has_value();
                      });
    }
    std::vector<std::vector<Equipment>> stocks;
    for (const auto &site : sites)
    {
        auto &stock = stocks.emplace_back();
        for (const auto &offering : site.offerings)
        {
            // The original sold neither OpenGoldBox's gear nor enchanted items.
            if (original && (offering.archive.empty() || offering.magic_bonus != 0))
            {
                continue;
            }
            auto item = offering.archive.empty() ? authored_offering(offering)
                                                 : original_offering(*town, offering, kept);
            if (original_item::excludes_ammunition(GoldBoxGame::pool_of_radiance, item.stored,
                                                   original))
            {
                continue;
            }
            item.index = stock.size();
            // A shop says what it sells: the Rogue's Shop's magic weapons and
            // dust are known by their full names (SECRET-1).
            item.identify();
            // A plain item's stored shop name includes its bundle count.
            // Rebuilding it from just the name words drops that count.
            if (!item.decoded_name.empty() &&
                (item.stored.stored_name.empty() || is_magic(item.stored)))
            {
                item.stored.stored_name = item.decoded_name;
            }
            stock.push_back(std::move(item));
        }
    }
    kept_ = kept;
    shops_ = std::move(sites);
    shop_stocks_ = std::move(stocks);
}

void ShopService::enter_shop(TownServiceHost &host, std::uint64_t request,
                             std::optional<std::uint16_t> price_level)
{
    std::erase_if(treasure_,
                  [&host](const Equipment &item)
                  {
                      return original_item::excludes_ammunition(
                          host.game(), item.stored,
                          host.campaign() &&
                              host.campaign()->rule_module().plays_original_records());
                  });
    // Pool's ShopBuyMenu prepares every zero-value row at one gold before purchase.
    if (host.uses_original_pool_rules())
    {
        for (auto &item : treasure_)
        {
            if (!item.stored.value)
            {
                item.stored.value = 1;
                item.stored.raw[58] = 1;
            }
        }
    }
    shop_request_ = request;
    keeper_charmed_ = false;
    price_level_ = price_level;
    platinum_store_ = host.campaign() && host.campaign()->shop_currency() == ShopCurrency::platinum;
    host.screen().phase = TourPhase::shopping;
    host.screen().continue_ticket = host.new_ticket();
    host.screen().choices.clear();
    host.screen().diagnostic.clear();
    host.screen().shop_purchase.reset();
    ++host.screen().revision;
}

bool ShopService::step_aside(TownServiceHost &host, std::uint64_t ticket)
{
    if (host.screen().phase != TourPhase::shopping || !ticket ||
        ticket != host.screen().continue_ticket)
    {
        return false;
    }
    aside_dialogue_ = host.screen().dialogue;
    return true;
}

void ShopService::step_back(TownServiceHost &host)
{
    auto &shown = host.screen();
    shown.dialogue = std::exchange(aside_dialogue_, {});
    shown.host_dialogue.clear();
    shown.host_choices.clear();
    shown.choices.clear();
    shown.diagnostic.clear();
    shown.shop_purchase.reset();
    shown.phase = TourPhase::shopping;
    shown.continue_ticket = host.new_ticket();
    ++shown.revision;
}

namespace
{
std::uint32_t price_in_sixteenths(std::uint32_t worth, std::uint16_t level) noexcept
{
    switch (level)
    {
    case 0x01:
        return worth;
    case 0x02:
        return worth * 2;
    case 0x04:
        return worth * 4;
    case 0x08:
        return worth * 8;
    case 0x20:
        return worth * 32;
    case 0x40:
        return worth * 64;
    case 0x80:
        return worth * 128;
    default:
        return worth * 16;
    }
}

} // namespace

std::uint32_t ShopService::platinum_price(const Equipment &item, std::uint16_t level,
                                          const CoinRates &rates) noexcept
{
    const auto quantity = std::max(1U, static_cast<unsigned>(item.stored.stack_size));
    const auto price =
        std::max(16ULL, 1ULL * price_in_sixteenths(item.stored.value, level) * quantity);
    return static_cast<std::uint32_t>(
        whole_coins(price * rates.worth[static_cast<std::size_t>(Coin::platinum)],
                    16 * rates.worth[rates.price_coin]));
}

std::uint32_t ShopService::price(const Equipment &item, const CampaignParty *party) const noexcept
{
    const auto rates = party ? party->coin_rates() : srd_coin_rates;

    const auto discount = [this](std::uint32_t quote)
    {
        // Prices are charged in whole coins, rounding half a coin up.
        return keeper_charmed_ ? quote / 2 + quote % 2 : quote;
    };

    if (price_level_ && platinum_store_)
    {
        return discount(platinum_price(item, *price_level_, rates));
    }
    const auto stock_coin = party ? party->shop_rates().price_coin : rates.price_coin;
    const auto value = static_cast<unsigned>(item.stored.value);
    // Secret, Curse and Gateway raise a zero value before scaling.
    const auto scaled =
        price_level_ ? price_in_sixteenths(std::max(1U, value), *price_level_) : value * 16;
    return discount(static_cast<std::uint32_t>(
        whole_coins(scaled * rates.worth[stock_coin], 16 * rates.worth[rates.price_coin])));
}

bool ShopService::buy(TownServiceHost &host, std::uint64_t ticket, std::size_t item)
{
    if (host.screen().phase != TourPhase::shopping || !ticket ||
        ticket != host.screen().continue_ticket || item >= treasure_.size())
    {
        return false;
    }
    const auto &offered = treasure_[item];
    host.screen().shop_purchase.reset();
    host.log_player("buys " + offered.label() + " (item " + std::to_string(item + 1) + " of " +
                    std::to_string(treasure_.size()) + ")");
    if (auto *party = host.campaign())
    {
        host.screen().gear_changes.clear();
        const auto before = host.held_items();
        try
        {
            const auto buyer = party->selected();
            const auto label = offered.label();
            const auto quantity = std::max(1u, static_cast<unsigned>(offered.stored.stack_size));
            const auto prefix = std::to_string(quantity) + " ";
            ShopPurchaseNotice notice{
                .buyer = party->member(buyer).character.sheet().name,
                .item = label.starts_with(prefix) ? label.substr(prefix.size()) : label,
                .quantity = quantity,
                .price = price(offered, party),
                .revision = host.screen().revision + 1};
            party->purchase(buyer, offered, notice.price);
            host.screen().shop_purchase = std::move(notice);
            host.screen().diagnostic = "Bought " + label;
        }
        catch (const std::exception &e)
        {
            host.screen().diagnostic = e.what();
            ++host.screen().revision;
            return false;
        }
        host.equip_gained(before);
        ++host.screen().revision;
        return true;
    }
    const auto asked = price(offered, nullptr);
    if (host.town_party().inventory.size() >= 16 || gold_value(host.town_party().wealth) < asked)
    {
        host.screen().diagnostic = host.town_party().inventory.size() >= 16
                                       ? "Inventory is full (16 items)."
                                       : "Not enough gold.";
        ++host.screen().revision;
        return false;
    }
    auto purchased = offered;
    purchased.index = host.town_party().inventory.size();
    purchased.stored.readied_raw = 0;
    host.town_party().inventory.push_back(std::move(purchased)); // Allocate before charging.
    host.town_party().wealth = pay_gold(host.town_party().wealth, asked).purse;
    host.screen().diagnostic =
        "Bought " + offered.label() + " for " + std::to_string(asked) + " gp.";
    ++host.screen().revision;
    return true;
}

bool RolfTourSession::buy(std::uint64_t ticket, std::size_t item)
{
    return shop_service_.buy(*this, ticket, item);
}

bool RolfTourSession::leave_shop(std::uint64_t ticket)
{
    return shop_service_.leave_shop(*this, ticket);
}

bool RolfTourSession::appraises() const noexcept
{
    return pool_appraisal_table(game()) || game() == GoldBoxGame::secret_of_the_silver_blades ||
           (campaign_ && campaign_->rule_module().plays_original_records() &&
            (vga_engine(game()) || krynn_game(game())));
}

bool RolfTourSession::appraise_at_shop(std::uint64_t ticket)
{
    if (!appraises() || !campaign_ || !shop_service_.step_aside(*this, ticket))
    {
        return false;
    }
    log_player("asks the shop to appraise");
    appraisal_service_.open(*this);
    return true;
}

void RolfTourSession::trade_item(MemberId donor, std::uint64_t item, MemberId recipient)
{
    const auto before = auto_equip_ ? held_items() : HeldItems{};
    campaign_->trade_item(donor, item, recipient);
    snapshot_.gear_changes.clear();
    equip_gained(before);
}

TownServiceHost::HeldItems RolfTourSession::held_items() const
{
    HeldItems held;
    for (const auto &member : campaign_->state().roster)
    {
        for (const auto &item : member.character.inventory().items())
        {
            held.emplace_back(member.id, item.id);
        }
    }
    return held;
}

void RolfTourSession::equip_gained(const HeldItems &before)
{
    if (!auto_equip_)
    {
        return;
    }
    for (const auto &[member, item] : held_items())
    {
        if (std::find(before.begin(), before.end(), std::pair{member, item}) != before.end())
        {
            continue;
        }
        if (auto change = campaign_->auto_equip(member, item, *auto_equip_))
        {
            if (diagnostic_log_enabled())
            {
                std::string line = change->name;
                for (const auto &name : change->equipped)
                {
                    line += " equips " + name + ";";
                }
                for (const auto &name : change->unequipped)
                {
                    line += " packs " + name + ";";
                }
                if (!change->burned_by.empty())
                {
                    line += " is burned by " + change->burned_by + " for " +
                            std::to_string(change->burn_damage);
                }
                log_diagnostic(LogPriority::info, "auto-equip", line);
            }
            snapshot_.gear_changes.push_back(std::move(*change));
        }
    }
}

bool ShopService::leave_shop(TownServiceHost &host, std::uint64_t ticket)
{
    if (host.screen().phase != TourPhase::shopping || !ticket ||
        ticket != host.screen().continue_ticket)
    {
        return false;
    }
    host.log_player("leaves the shop");
    if (!shop_request_)
    {
        // OpenGoldBox's own shop: no script waits on it.
        host.step_out_of_shop();
        keeper_charmed_ = false;
        host.screen().continue_ticket = 0;
        host.screen().phase = TourPhase::completed;
        ++host.screen().revision;
        return true;
    }
    const auto selected = host.campaign() ? host.campaign()->state().selected_slot : PartySlot{};
    auto reply = host.character_reply(selected);
    reply.writes.push_back({host.game_cell(ecl_shop_service), 0});
    // Before the script goes on, which may walk the party out itself.
    const auto shop_pose = host.screen().pose;
    if (!host.script_machine().resume_host(shop_request_, reply))
    {
        return false;
    }
    host.select_character(selected);
    shop_request_ = 0;
    keeper_charmed_ = false;
    leave_after_script(shop_pose);
    host.screen().continue_ticket = 0;
    host.screen().phase = TourPhase::running;
    ++host.screen().revision;
    return true;
}

void RolfTourSession::step_out_of_shop()
{
    bind_pose(doorstep_for(snapshot_.pose));
}

bool RolfTourSession::shop_browse_offer() const
{
    return snapshot_.choices.size() >= 2 && snapshot_.choices[0] == "YES" &&
           snapshot_.choices[1] == "NO" &&
           std::ranges::any_of(shop_service_.shops(),
                               [this](const ShopSite &shop)
                               {
                                   return standing_at(shop.archive, shop.record, shop.markers);
                               });
}

bool RolfTourSession::shop_has_passage() const
{
    const auto &cell = map_.at(snapshot_.pose.x, snapshot_.pose.y);
    unsigned exits = 0;
    for (std::size_t direction = 0; direction < cell.walls.size(); ++direction)
    {
        const auto door = cell.doors[direction];
        if (door == 1 || (!door && !cell.walls[direction]))
        {
            ++exits;
        }
    }
    return exits > 1;
}

PartyPose RolfTourSession::doorstep_for(PartyPose inside) const
{
    // The square the party last stepped from (0x49F0, 0x49F1), when it is
    // beside the venue; otherwise the square behind the party, which came in
    // facing forward.
    const PartyPose from{machine_.variable(game_cell(EclAddress{0x49F0})),
                         machine_.variable(game_cell(EclAddress{0x49F1})), inside.facing};
    for (const auto side :
         {MapDirection::north, MapDirection::east, MapDirection::south, MapDirection::west})
    {
        const auto x = map_.wrapped_x(static_cast<int>(inside.x) + step_x(side));
        const auto y = map_.wrapped_y(static_cast<int>(inside.y) + step_y(side));
        if (static_cast<unsigned>(x) == from.x && static_cast<unsigned>(y) == from.y)
        {
            return {from.x, from.y, side};
        }
    }
    const auto behind = reversed(inside.facing);
    return {map_.wrapped_x(static_cast<int>(inside.x) + step_x(behind)),
            map_.wrapped_y(static_cast<int>(inside.y) + step_y(behind)), behind};
}

void ShopService::open_own_shop(TownServiceHost &host)
{
    for (std::size_t n = 0; n < shops_.size(); ++n)
    {
        if (!shops_[n].entrance ||
            !host.standing_at(shops_[n].archive, shops_[n].record, shops_[n].markers))
        {
            continue;
        }
        host.choose_shopper();
        treasure_ = shop_stocks_[n];
        enter_shop(host, 0, std::nullopt);
        return;
    }
}

bool ShopService::stock_from_site(const TownServiceHost &host)
{
    bool stocked = false;
    for (std::size_t n = 0; n < shops_.size(); ++n)
    {
        if (host.standing_at(shops_[n].archive, shops_[n].record, shops_[n].markers))
        {
            treasure_ = shop_stocks_[n];
            stocked = true;
        }
    }
    return stocked;
}

void RolfTourSession::choose_shopper()
{
    if (!campaign_ || member_chosen_)
    {
        return;
    }
    for (unsigned slot = 0; slot < 8; ++slot)
    {
        if (campaign_->state().slots[slot] && campaign_->state().slots[slot] == campaign_->leader())
        {
            campaign_->select(PartySlot{slot});
        }
    }
}

} // namespace opengold::por
