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
struct AppraisalText
{
    const char *gem, *jewelry, *sale, *sold, *unit;
};

const AppraisalText &appraisal_text(GoldBoxGame game)
{
    static constexpr AppraisalText gold{"The gem is valued at {value} gp.",
                                        "The jewelry is valued at {value} gp.",
                                        "Sell for {platinum} pp", "Sold for {platinum} pp.", " gp"};
    static constexpr AppraisalText platinum{
        "The gem is valued at {value} pp.", "The jewelry is valued at {value} pp.",
        "Sell for {platinum} pp", "Sold for {platinum} pp.", " pp"};
    static constexpr AppraisalText steel{
        "The gem is valued at {value} steel.", "The jewelry is valued at {value} steel.",
        "Sell for {platinum} steel", "Sold for {platinum} steel.", " steel"};
    if (krynn_game(game))
        return steel;
    return vga_engine(game) ? platinum : gold;
}

// Early games and Secret quote gold and pay one platinum per five gold.
unsigned sale_price(unsigned value, GoldBoxGame game)
{
    return pool_appraisal_table(game) || game == GoldBoxGame::secret_of_the_silver_blades
               ? value / 5
               : value;
}

// The most items a character carries (C_Item.MAX_CARRIED_ITEMS).
constexpr std::size_t most_carried_items = 16;

[[nodiscard]] Equipment kept_gem(const TownServiceHost &host, Coin kind, unsigned value)
{
    const auto &resources = host.town_resources();
    const bool early = pool_appraisal_table(host.game());
    const std::uint8_t kept_gem_type = early ? 70 : 47;
    const std::uint8_t gem_word = early ? 101 : 122, jewelry_word = early ? 214 : 123;
    if (kept_gem_type >= resources.item_templates.size())
    {
        throw std::runtime_error("The game has no item type for a kept gem");
    }
    Equipment item;
    item.stored.type = kept_gem_type;
    item.stored.name_components = {0, 0, kind == Coin::gems ? gem_word : jewelry_word};
    item.stored.weight = 1;
    item.stored.value = static_cast<std::uint16_t>(
        host.game() == GoldBoxGame::dark_queen_of_krynn ? 2 * value : value);
    item.stored.write_item_fields();
    item.base = resources.item_templates[kept_gem_type];
    item.bonuses = equipment_bonuses(item.stored, item.base);
    item.decoded_name =
        item_name(item.stored,
                  resources.dark_queen ? resources.dark_queen->item_words : resources.item_words);
    item.unidentified_name = item.decoded_name;
    return item;
}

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
        const auto value = std::to_string(appraised_->value);
        const auto &text = appraisal_text(host.game());
        dialogue.push_back(
            {appraised_->kind == Coin::gems ? text.gem : text.jewelry, {{"value", value}}});
        labels.push_back(
            {text.sale,
             {{"platinum", std::to_string(sale_price(appraised_->value, host.game()))}}});
        choices_.push_back(Choice::sell);
        const auto keeper = party.selected();
        if (can_keep(party, keeper))
        {
            labels.push_back({"Keep", {}});
            choices_.push_back(Choice::keep);
        }
        host.show_host_menu(std::move(dialogue), std::move(labels));
        return;
    }
    const auto gems = coins(party.state().wealth, Coin::gems);
    const auto jewelry = coins(party.state().wealth, Coin::jewelry);
    if (gems == 0 && jewelry == 0)
    {
        dialogue.push_back({"The party has no gems or jewelry.", {}});
    }
    else
    {
        dialogue.push_back({"The party has a fine collection of:", {}});
    }
    if (gems != 0)
    {
        dialogue.push_back(
            {gems == 1 ? "1 gem" : "{count} gems", {{"count", std::to_string(gems)}}});
        labels.push_back({"Appraise a gem", {}});
        choices_.push_back(Choice::gem);
    }
    if (jewelry != 0)
    {
        dialogue.push_back({jewelry == 1 ? "1 piece of jewelry" : "{count} pieces of jewelry",
                            {{"count", std::to_string(jewelry)}}});
        labels.push_back({"Appraise a piece of jewelry", {}});
        choices_.push_back(Choice::jewelry);
    }
    labels.push_back({"Back", {}});
    choices_.push_back(Choice::back);
    host.show_host_menu(std::move(dialogue), std::move(labels));
}

bool AppraisalService::choose(TownServiceHost &host, std::size_t choice)
{
    auto &party = *host.campaign();
    switch (choices_.at(choice))
    {
    case Choice::gem:
    case Choice::jewelry:
    {
        const auto kind = choices_.at(choice) == Choice::gem ? Coin::gems : Coin::jewelry;
        appraised_ = Appraised{kind, party.appraise_gem(kind, host.game())};
        host.log_player("has " + std::string(kind == Coin::gems ? "a gem" : "a piece of jewelry") +
                        " appraised at " + std::to_string(appraised_->value) +
                        appraisal_text(host.game()).unit);
        show(host, {});
        return true;
    }
    case Choice::sell:
    {
        const auto platinum = sale_price(appraised_->value, host.game());
        party.add_coins(Coin::platinum, platinum);
        appraised_.reset();
        show(host, {{appraisal_text(host.game()).sold, {{"platinum", std::to_string(platinum)}}}});
        return true;
    }
    case Choice::keep:
    {
        const auto keeper = party.selected();
        party.take_item(keeper, kept_gem(host, appraised_->kind, appraised_->value));
        appraised_.reset();
        show(host, {{"{name} keeps it.", {{"name", party.member(keeper).character.sheet().name}}}});
        return true;
    }
    case Choice::back:
        close();
        return false;
    }
    return false;
}
} // namespace opengold::por
