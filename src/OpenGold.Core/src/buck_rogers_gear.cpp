#include "opengold/rolf_tour.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_upkeep.h"
#include <algorithm>

namespace opengold::por
{
using rules::Message;

namespace
{
std::string gear_bytes(original::GroundRecord &record)
{
    const auto numbers =
        original::ground_numbers(record.creature, record.items, record.types, false);
    original::apply_ground_numbers(record.creature, numbers);
    return original::encode_ground_record(record);
}
} // namespace

bool RolfTourSession::can_open_buck_rogers_gear() const
{
    return is_buck_rogers(game()) && campaign_ && town_ && !campaign_->in_combat() &&
           (can_leave() || buck_rogers_menus_.selects_member());
}

bool RolfTourSession::open_buck_rogers_gear(MemberId owner, bool trade_credits)
{
    return can_open_buck_rogers_gear() && buck_rogers_menus_.open_gear(*this, owner, trade_credits);
}

bool BuckRogersMenuService::open_gear(TownServiceHost &host, MemberId owner, bool trade_credits)
{
    const auto &slots = host.campaign()->state().slots;
    if (!owner || std::ranges::find(slots, owner) == slots.end())
    {
        return false;
    }
    const auto record = original::buck_rogers_record_of(host.campaign()->game_record(owner));
    if (!record ||
        (trade_credits && (host.screen().solar_map || !original::may_trade_gear(record->creature))))
    {
        return false;
    }
    gear_.emplace();
    gear_->page = trade_credits ? GearMenu::Page::credit_recipient : GearMenu::Page::list;
    gear_->owner = owner;
    gear_->previous_dialogue = host.screen().dialogue;
    gear_->previous_host_dialogue = host.screen().host_dialogue;
    show_gear(host);
    return true;
}

Message BuckRogersMenuService::sale_prompt(const PhlanResources &town,
                                           const buck_rogers::Item &item)
{
    const auto price = original::sale_price(item);
    const auto name = buck_rogers_item_name(town, item);
    if (price == 0)
    {
        return {"I can pay nothing for {item}. Shall I dispose of it?", {{"item", name}}};
    }
    return {"I offer {price} credits for {item}. Will you sell?",
            {{"price", std::to_string(price)}, {"item", name}}};
}

void BuckRogersMenuService::show_gear(TownServiceHost &host, std::vector<Message> notice)
{
    using Page = GearMenu::Page;
    using Action = GearMenu::Action;
    auto &gear = *gear_;
    const auto record =
        original::buck_rogers_record_of(host.campaign()->game_record(gear.owner)).value();
    std::vector<Message> choices;
    gear.choices.clear();
    const auto add = [&](Message label, Action action, std::size_t index = 0)
    {
        choices.push_back(std::move(label));
        gear.choices.push_back({action, index});
    };
    if (gear.item_changed(record.items))
    {
        gear.page = Page::list;
    }
    const auto label = [&](const buck_rogers::Item &item)
    {
        const auto name = buck_rogers_item_name(host.town_resources(), item);
        if (item.quantity == 0)
        {
            return original::readied(item) ? Message{"{item} (readied)", {{"item", name}}}
                                           : Message{"{item}", {{"item", name}}};
        }
        if (original::readied(item))
        {
            return Message{"{item} (readied, quantity {count})",
                           {{"item", name}, {"count", std::to_string(item.quantity)}}};
        }
        return Message{"{item} (quantity {count})",
                       {{"item", name}, {"count", std::to_string(item.quantity)}}};
    };
    switch (gear.page)
    {
    case Page::list:
        notice.push_back({"{name}'s gear", {{"name", record.creature.name}}});
        for (std::size_t n = 0; n < record.items.size(); ++n)
        {
            add(label(record.items[n]), Action::select, n);
        }
        add({"Exit", {}}, Action::exit);
        break;
    case Page::item:
    {
        const auto &item = record.items[gear.index];
        notice.push_back(label(item));
        if (original::readied(item))
        {
            add({"Unready", {}}, Action::ready);
        }
        else
        {
            add({"Ready", {}}, Action::ready);
            if (original::may_trade_gear(record.creature) && !host.screen().solar_map)
            {
                add({"Trade", {}}, Action::trade);
            }
            add({"Drop", {}}, Action::drop);
            if (buck_rogers_menu_ && buck_rogers_menu_->kind == Kind::shop &&
                original::may_trade_gear(record.creature))
            {
                add({"Sell", {}}, Action::sell);
            }
        }
        if (record.items.size() < original::max_carried_items)
        {
            add({"Halve", {}}, Action::halve);
        }
        add({"Join", {}}, Action::join);
        add({"Back", {}}, Action::back);
        break;
    }
    case Page::credit_recipient:
    case Page::recipient:
        notice.push_back({"Trade with whom?", {}});
        for (const auto id : host.campaign()->state().slots)
        {
            if (id)
            {
                const auto target =
                    original::buck_rogers_record_of(host.campaign()->game_record(id));
                if (target)
                {
                    add({"{name}", {{"name", target->creature.name}}},
                        gear.page == Page::credit_recipient ? Action::choose_credit_recipient
                                                            : Action::give,
                        id);
                }
            }
        }
        add({"Back", {}}, gear.page == Page::credit_recipient ? Action::exit : Action::back);
        break;
    case Page::credit_amount:
    {
        const auto recipient =
            original::buck_rogers_record_of(host.campaign()->game_record(gear.credit_recipient))
                .value();
        notice.push_back({"{name} has {credits} credits. How many will you give to {recipient}?",
                          {{"name", record.creature.name},
                           {"credits", std::to_string(record.creature.credits)},
                           {"recipient", recipient.creature.name}}});
        break;
    }
    case Page::drop:
        notice.push_back(
            {"Drop {item} forever?",
             {{"item", buck_rogers_item_name(host.town_resources(), *gear.selected)}}});
        add({"No", {}}, Action::back);
        add({"Yes", {}}, Action::discard);
        break;
    case Page::sale:
        notice.push_back(sale_prompt(host.town_resources(), *gear.selected));
        add({"Yes", {}}, Action::accept_sale);
        add({"No", {}}, Action::back);
        break;
    }
    host.show_host_menu(std::move(notice), std::move(choices));
    auto &screen = host.screen();
    screen.taking_credits = gear.page == Page::credit_amount;
    if (screen.taking_credits)
    {
        screen.number_input = true;
        screen.phase = TourPhase::awaiting_input;
    }
}

void BuckRogersMenuService::leave_gear(TownServiceHost &host)
{
    auto &screen = host.screen();
    screen.taking_credits = false;
    screen.number_input = false;
    screen.dialogue = std::move(gear_->previous_dialogue);
    screen.host_dialogue = std::move(gear_->previous_host_dialogue);
    gear_.reset();
    if (buck_rogers_menu_)
    {
        show_buck_rogers_menu(host, buck_rogers_menu_->kind);
        return;
    }
    screen.host_choices.clear();
    screen.choices.clear();
    screen.continue_ticket = 0;
    screen.phase = TourPhase::completed;
    ++screen.revision;
}

bool BuckRogersMenuService::choose_gear(TownServiceHost &host, std::size_t choice)
{
    using Page = GearMenu::Page;
    using Action = GearMenu::Action;
    auto &gear = *gear_;
    if (choice >= gear.choices.size())
    {
        return false;
    }
    const auto picked = gear.choices[choice];
    auto &campaign = *host.campaign();
    auto record = original::buck_rogers_record_of(campaign.game_record(gear.owner)).value();
    const auto &types = host.town_resources().buck_rogers_item_types;
    std::vector<Message> notice;
    if (gear.item_changed(record.items))
    {
        gear.page = Page::list;
        show_gear(host);
        return true;
    }
    const auto keep = [&]
    {
        record.types = types;
        campaign.keep_game_record(gear.owner, gear_bytes(record));
        gear.page = Page::list;
    };
    switch (picked.action)
    {
    case Action::select:
        if (picked.index < record.items.size())
        {
            gear.index = picked.index;
            gear.selected = record.items[gear.index];
            gear.page = Page::item;
        }
        break;
    case Action::ready:
        if (original::may_ready(record.items, types, gear.index))
        {
            record.items[gear.index].flags ^= buck_rogers::Item::readied;
            keep();
        }
        else
        {
            notice.push_back({"That equipment slot is already in use.", {}});
        }
        break;
    case Action::halve:
        if (original::halve_item(record.items, gear.index))
        {
            keep();
        }
        else
        {
            notice.push_back({"Cannot halve that item.", {}});
        }
        break;
    case Action::join:
        original::join_item(record.items, gear.index);
        keep();
        break;
    case Action::choose_credit_recipient:
        if (picked.index == gear.owner)
        {
            leave_gear(host);
            return true;
        }
        gear.credit_recipient = static_cast<MemberId>(picked.index);
        gear.page = Page::credit_amount;
        break;
    case Action::trade:
        gear.page = Page::recipient;
        break;
    case Action::give:
    {
        const auto id = static_cast<MemberId>(picked.index);
        auto target = original::buck_rogers_record_of(campaign.game_record(id)).value();
        if (!original::may_trade_gear(record.creature) || host.screen().solar_map)
        {
            break;
        }
        if (!original::trade_gear(record.items, gear.index,
                                  id == gear.owner ? record.items : target.items))
        {
            notice.push_back({"{name} cannot carry any more.", {{"name", target.creature.name}}});
            break;
        }
        if (id == gear.owner)
        {
            keep();
        }
        else
        {
            record.types = types;
            target.types = types;
            campaign.keep_game_record_pair(gear.owner, gear_bytes(record), id, gear_bytes(target));
            gear.page = Page::list;
        }
        break;
    }
    case Action::drop:
        gear.page = Page::drop;
        break;
    case Action::discard:
        if (!original::readied(record.items[gear.index]))
        {
            record.items.erase(record.items.begin() + static_cast<std::ptrdiff_t>(gear.index));
            keep();
        }
        break;
    case Action::sell:
        gear.page = Page::sale;
        break;
    case Action::accept_sale:
    {
        original::TeamMember seller{record.creature, record.items, false, false};
        if (buck_rogers_menu_ && buck_rogers_menu_->kind == Kind::shop &&
            original::sell_item(seller, gear.index))
        {
            record.creature = std::move(seller.character);
            record.items = std::move(seller.items);
            keep();
        }
        break;
    }
    case Action::back:
        gear.page = gear.page == Page::item ? Page::list : Page::item;
        break;
    case Action::exit:
        leave_gear(host);
        return true;
    }
    show_gear(host, std::move(notice));
    return true;
}

bool BuckRogersMenuService::give_personal_credits(TownServiceHost &host, std::uint32_t amount)
{
    auto &gear = *gear_;
    auto &campaign = *host.campaign();
    auto from = original::buck_rogers_record_of(campaign.game_record(gear.owner)).value();
    if (amount > 0 && from.creature.credits > 0 && original::may_trade_gear(from.creature) &&
        !host.screen().solar_map)
    {
        auto to =
            original::buck_rogers_record_of(campaign.game_record(gear.credit_recipient)).value();
        original::give_credits(from.creature, to.creature, amount);
        campaign.keep_game_record_pair(gear.owner, original::encode_ground_record(from),
                                       gear.credit_recipient, original::encode_ground_record(to));
    }
    if (from.creature.credits == 0)
    {
        leave_gear(host);
        return true;
    }
    // TradeTreasureMenu repeats at the same recipient until zero or Escape.
    gear.page = amount == 0 ? GearMenu::Page::credit_recipient : GearMenu::Page::credit_amount;
    show_gear(host);
    return true;
}
} // namespace opengold::por
