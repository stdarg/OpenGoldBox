#include "opengold/appraisal_service.h"
#include "dark_queen_campaign.h"
#include "opengold/campaign_party.h"
#include "opengold/equipment.h"
#include "opengold/phlan_resources.h"
#include "opengold/pool_radiance.h"
#include "opengold/town_service_host.h"

#include <stdexcept>
#include <string>

namespace opengold::por
{
using opengold::rules::Message;

namespace
{
// Early appraisal tables use gold values. Later games use their native coin.
unsigned sale_price(unsigned value, const CampaignParty &party, GoldBoxGame game)
{
    const auto rates = party.coin_rates();
    const auto authored_unit = vga_engine(game) && !krynn_game(game)
                                   ? static_cast<std::size_t>(Coin::platinum)
                                   : rates.price_coin;
    return static_cast<unsigned>(whole_coins(value * rates.worth[authored_unit],
                                             rates.worth[rates.price_coin], CoinRounding::up));
}

struct ValuableRecord
{
    std::uint8_t type, gem, jewelry;
};

constexpr ValuableRecord valuable_record(GoldBoxGame game)
{
    return pool_appraisal_table(game) ? ValuableRecord{70, 101, 214} : ValuableRecord{47, 122, 123};
}
} // namespace

std::optional<Coin> valuable_kind(GoldBoxGame game, const Equipment &item) noexcept
{
    const auto record = valuable_record(game);
    const auto &[prefix, modifier, name] = item.stored.name_components;
    if (item.stored.type == record.type && prefix == 0 && modifier == 0)
    {
        if (name == record.gem)
        {
            return Coin::gems;
        }
        if (name == record.jewelry)
        {
            return Coin::jewelry;
        }
    }
    return std::nullopt;
}

unsigned valuable_sale_price(const CampaignParty &party, const Equipment &item)
{
    const auto scale = party.game() == GoldBoxGame::dark_queen_of_krynn ? 2U : 1U;
    return sale_price(item.stored.value / scale, party, party.game());
}

Equipment make_valuable(const TownServiceHost &host, Coin kind, unsigned value)
{
    const auto &resources = host.town_resources();
    const auto record = valuable_record(host.game());
    if (record.type >= resources.item_templates.size())
    {
        throw std::runtime_error("The game has no item type for a kept gem");
    }
    Equipment item;
    item.stored.type = record.type;
    item.stored.name_components = {0, 0, kind == Coin::gems ? record.gem : record.jewelry};
    item.stored.weight = 1;
    item.stored.value = static_cast<std::uint16_t>(
        host.game() == GoldBoxGame::dark_queen_of_krynn ? 2 * value : value);
    item.stored.write_item_fields();
    item.base = resources.item_templates[record.type];
    item.bonuses = equipment_bonuses(item.stored, item.base);
    item.decoded_name =
        item_name(item.stored,
                  resources.dark_queen ? resources.dark_queen->item_words : resources.item_words);
    item.unidentified_name = item.decoded_name;
    if (!value)
    {
        item.decoded_name = kind == Coin::gems ? "Unappraised gem" : "Unappraised jewelry";
    }
    return item;
}

namespace
{
// The most items a character carries (C_Item.MAX_CARRIED_ITEMS).
constexpr std::size_t most_carried_items = 16;

// Whether the member can carry one more item weighing a coin.
[[nodiscard]] bool can_keep(const CampaignParty &party, MemberId keeper)
{
    constexpr unsigned coin_hundredths = 10; // ten coins to the pound
    return keeper &&
           party.member(keeper).character.inventory().items().size() < most_carried_items &&
           party.carried_weight(keeper) + coin_hundredths <= party.carrying_capacity(keeper) * 100;
}
} // namespace

void AppraisalService::open(TownServiceHost &host)
{
    open_ = true;
    appraised_.reset();
    show(host, {});
}

void AppraisalService::show(TownServiceHost &host, std::vector<Message> notice)
{
    auto &party = *host.campaign();
    auto dialogue = std::move(notice);
    choices_.clear();
    std::vector<Message> labels;
    if (appraised_)
    {
        const auto value = std::to_string(appraised_->price);
        const bool steel =
            party.coin_rates().price_coin == static_cast<std::size_t>(Coin::platinum);
        const char *gem =
            steel ? "The gem is valued at {value} steel." : "The gem is valued at {value} gp.";
        const char *jewelry = steel ? "The jewelry is valued at {value} steel."
                                    : "The jewelry is valued at {value} gp.";
        dialogue.push_back({appraised_->kind == Coin::gems ? gem : jewelry, {{"value", value}}});
        labels.push_back(
            {steel ? "Sell for {value} steel" : "Sell for {value} gp", {{"value", value}}});
        choices_.push_back({Action::sell});
        const auto keeper = party.selected();
        if (appraised_->held.owner || can_keep(party, keeper))
        {
            labels.push_back({"Keep", {}});
            choices_.push_back({Action::keep});
        }
        host.show_host_menu(std::move(dialogue), std::move(labels));
        return;
    }
    const auto gems = coins(party.state().wealth, Coin::gems);
    const auto jewelry = coins(party.state().wealth, Coin::jewelry);
    if (gems != 0 || jewelry != 0)
    {
        dialogue.push_back({"The party has a fine collection of:", {}});
    }
    if (gems != 0)
    {
        dialogue.push_back(
            {gems == 1 ? "1 gem" : "{count} gems", {{"count", std::to_string(gems)}}});
        labels.push_back({"Appraise a gem", {}});
        choices_.push_back({Action::gem});
    }
    if (jewelry != 0)
    {
        dialogue.push_back({jewelry == 1 ? "1 piece of jewelry" : "{count} pieces of jewelry",
                            {{"count", std::to_string(jewelry)}}});
        labels.push_back({"Appraise a piece of jewelry", {}});
        choices_.push_back({Action::jewelry});
    }
    for (const auto owner : party.state().slots)
    {
        if (!owner)
        {
            continue;
        }
        const auto &member = party.member(owner);
        for (const auto &item : member.character.inventory().items())
        {
            const auto source = member.item_sources.find(item.id);
            if (source != member.item_sources.end() && valuable_kind(host.game(), source->second))
            {
                labels.push_back({"{name}: {item}",
                                  {{"name", member.character.sheet().name}, {"item", item.name}}});
                choices_.push_back({Action::carried, {owner, item.id}});
            }
        }
    }
    if (choices_.empty())
    {
        dialogue.push_back({"The party has no gems or jewelry.", {}});
    }
    labels.push_back({"Back", {}});
    choices_.push_back({Action::back});
    host.show_host_menu(std::move(dialogue), std::move(labels));
}

bool AppraisalService::choose(TownServiceHost &host, std::size_t choice)
{
    auto &party = *host.campaign();
    const auto selected = choices_.at(choice);
    switch (selected.action)
    {
    case Action::carried:
    {
        const auto held = selected.held;
        const auto &item = party.member(held.owner).item_sources.at(held.item);
        const auto kind = valuable_kind(host.game(), item).value();
        const auto price = party.appraise_valuable(held.owner, held.item);
        appraised_ = Appraised{.kind = kind, .price = price, .held = held};
        show(host, {});
        return true;
    }
    case Action::gem:
    case Action::jewelry:
    {
        const auto kind = selected.action == Action::gem ? Coin::gems : Coin::jewelry;
        const auto value = party.appraise_gem(kind, host.game());
        appraised_ = Appraised{
            .kind = kind, .price = sale_price(value, party, host.game()), .legacy_value = value};
        host.log_player("has " + std::string(kind == Coin::gems ? "a gem" : "a piece of jewelry") +
                        " appraised at " + std::to_string(appraised_->price));
        show(host, {});
        return true;
    }
    case Action::sell:
    {
        const auto value = appraised_->price;
        const auto coin = static_cast<Coin>(party.coin_rates().price_coin);
        if (const auto held = appraised_->held; held.owner)
        {
            party.sell_for(held.owner, held.item, coin, value);
        }
        else
        {
            party.add_coins(coin, value);
        }
        appraised_.reset();
        show(host, {{coin == Coin::platinum ? "Sold for {value} steel." : "Sold for {value} gp.",
                     {{"value", std::to_string(value)}}}});
        return true;
    }
    case Action::keep:
    {
        const auto keeper = appraised_->held.owner ? appraised_->held.owner : party.selected();
        if (!appraised_->held.owner)
        {
            party.take_item(keeper,
                            make_valuable(host, appraised_->kind, appraised_->legacy_value));
        }
        appraised_.reset();
        show(host, {{"{name} keeps it.", {{"name", party.member(keeper).character.sheet().name}}}});
        return true;
    }
    case Action::back:
        close();
        return false;
    }
    return false;
}
} // namespace opengold::por
