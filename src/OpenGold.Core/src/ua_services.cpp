// The event kinds of an Unlimited Adventures design that offer a town's
// services, test or bill a member, guide the party or bring an NPC along
// (docs/PROJECT-REFERENCE.md, Events). Their menus are the kit's own words, which the
// snapshot carries as host messages for the view to translate; the
// designer's texts are shown as written.
#include "opengold/ua_session.h"
#include "opengold/authored_items.h"

#include "opengold/coin_purse.h"
#include "opengold/original_rules.h"
#include "ua_event_fields.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string>
#include <utility>

namespace opengold::ua
{
namespace
{

using detail::long_at;
using detail::word_at;
using por::TourPhase;
using rules::Message;

[[nodiscard]] std::string upper(std::string_view text)
{
    std::string result;
    for (const char c : text)
    {
        result += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    const auto first = result.find_first_not_of(' ');
    const auto last = result.find_last_not_of(' ');
    return first == std::string::npos ? std::string{} : result.substr(first, last - first + 1);
}

// The menu's options of a menu text, as menu_event reads them.
[[nodiscard]] std::vector<std::string> menu_words(const std::string &menu)
{
    auto options = detail::menu_options(menu);
    for (auto &option : options)
    {
        option = upper(option);
    }

    return options;
}

// ITEM.DAT numbers a shop's stock masks pick from: a mask's high four bits
// choose the row, its twenty low bits the items (shop.c, item_classes).
[[nodiscard]] unsigned stock_item(unsigned row, unsigned bit)
{
    struct Row
    {
        unsigned first, count;
    };

    // Most rows are a run of numbers; three join two runs, one ends out of order.
    static constexpr std::array<Row, 16> runs{{{0x01, 20},
                                               {0x15, 11},
                                               {0x20, 13},
                                               {0x32, 20},
                                               {0x50, 20},
                                               {0x6E, 20},
                                               {0x8C, 20},
                                               {0xAA, 20},
                                               {0x46, 10},
                                               {0x82, 10},
                                               {0xBE, 10},
                                               {0xCE, 16},
                                               {0xDF, 10},
                                               {0xEE, 5},
                                               {0xF3, 6},
                                               {0xF9, 7}}};
    if (row == 2 && bit == 13)
    {
        return 0x31;
    }
    if (row == 8 && bit >= 10)
    {
        return 0x64 + bit - 10;
    }
    if (row == 9 && bit >= 10)
    {
        return 0xA0 + bit - 10;
    }
    if (row == 10 && bit >= 10)
    {
        return bit < 14 ? 0x2D + bit - 10 : 0xC8 + bit - 14;
    }
    if (row == 11 && bit >= 16)
    {
        return bit == 16 ? 0xE9 : bit == 17 ? 0xDE : 0;
    }
    if (row == 12 && bit >= 10)
    {
        return bit < 14 ? 0xEA + bit - 10 : 0;
    }
    return bit < runs[row].count ? runs[row].first + bit : 0;
}

// A temple's services in its Heal menu's order: the temple level that offers
// each and its list price in platinum (temple.c). Restoration casts the
// spell on the member (restore_levels).
struct TempleOffer
{
    rules::TempleService service;
    std::string_view name;
    unsigned level, price;
};

constexpr std::array<TempleOffer, 12> temple_offers{{
    {rules::TempleService::cure_light_wounds, "Cure Light Wounds", 1, 20},
    {rules::TempleService::cure_blindness, "Cure Blindness", 3, 200},
    {rules::TempleService::cure_disease, "Cure Disease", 3, 200},
    {rules::TempleService::remove_curse, "Remove Curse", 3, 700},
    {rules::TempleService::neutralize_poison, "Neutralize Poison", 4, 200},
    {rules::TempleService::cure_serious_wounds, "Cure Serious Wounds", 4, 70},
    {rules::TempleService::cure_critical_wounds, "Cure Critical Wounds", 5, 120},
    {rules::TempleService::raise_dead, "Raise Dead", 5, 1100},
    {rules::TempleService::heal, "Heal", 6, 1000},
    {rules::TempleService::stone_to_flesh, "Stone to Flesh", 6, 400},
    {rules::TempleService::restoration, "Restoration", 7, 1500},
    {rules::TempleService::resurrection, "Resurrection", 7, 2000},
}};

// The kit's class bits of a training hall (combtab.c), by the original
// rules' class IDs.
constexpr std::array<std::pair<unsigned, std::string_view>, 6> hall_class_bits{{
    {0x01, "magic_user"},
    {0x02, "cleric"},
    {0x04, "thief"},
    {0x08, "fighter"},
    {0x10, "paladin"},
    {0x20, "ranger"},
}};

// What the shop asks for an item: its value, at least 1, for the whole
// bundle, at the shop's rate.
[[nodiscard]] unsigned shop_price(const por::Equipment &item, unsigned rate)
{
    const unsigned count = std::max<unsigned>(item.stored.stack_size, 1);
    return rated_price(std::max<unsigned>(item.stored.value, 1) * count, rate);
}

} // namespace

// The kit's price of `price` at a rate (temple.c, rate_price): 0 free, 1 to
// 8 a hundredth to a half, 9 two thirds, 10 the price, 11 half again, 12 to
// 19 two to a hundred times.
unsigned rated_price(unsigned price, unsigned rate)
{
    static constexpr std::array<unsigned, 8> divisors{100, 50, 20, 10, 5, 4, 3, 2};
    static constexpr std::array<unsigned, 8> multipliers{2, 3, 4, 5, 10, 20, 50, 100};
    // The kit reads past its table above rate 19; the highest rate stands in
    // (docs/CAMPAIGN-GUIDE.md, Bugs).
    rate = std::min(rate, 19U);
    price = std::max(price, 1U);
    if (rate == 0)
    {
        return 0;
    }
    if (rate <= 8)
    {
        return std::max(price / divisors[rate - 1], 1U);
    }
    switch (rate)
    {
    case 9:
        return std::max(price * 2 / 3, 1U);
    case 10:
        return price;
    case 11:
        return price * 3 / 2;
    default:
        return price * multipliers[rate - 12];
    }
}

// What the kit says, as a host message the view translates; the designer's
// words already said join it as they are.
void UaSession::say_kit(Message message)
{
    if (snapshot_.host_dialogue.empty() && !snapshot_.dialogue.empty())
    {
        snapshot_.host_dialogue.push_back({"{text}", {{"text", snapshot_.dialogue}}});
    }
    if (!snapshot_.dialogue.empty())
    {
        snapshot_.dialogue += '\n';
    }
    snapshot_.dialogue += english(message);
    snapshot_.host_dialogue.push_back(std::move(message));
}

void UaSession::ask_kit(std::vector<Message> choices, std::function<void(std::size_t)> then)
{
    std::vector<std::string> words;
    for (const auto &choice : choices)
    {
        words.push_back(english(choice));
    }
    ask(std::move(words), std::move(then));
    snapshot_.host_choices = std::move(choices);
}

void UaSession::type_answer(bool number, std::function<void(std::string_view)> then)
{
    pending_.wait = Wait::typing;
    pending_.resume = [then = std::move(then)](std::size_t, std::string_view typed)
    {
        then(typed);
    };
    snapshot_.phase = TourPhase::awaiting_input;
    snapshot_.number_input = number;
    snapshot_.choices.clear();
    snapshot_.host_choices.clear();
    snapshot_.continue_ticket = next_ticket_++;
    ++snapshot_.prompts;
}

// The party's members by name and the kit's Exit; `then` takes the member
// picked, or none for Exit.
void UaSession::pick_member(Picking picking, std::function<void(MemberId)> then)
{
    const auto members = party_members();
    std::vector<Message> choices;
    for (const auto id : members)
    {
        choices.push_back({"{name}", {{"name", party_->member(id).character.sheet().name}}});
    }
    if (picking == Picking::optional)
    {
        choices.push_back({"Exit", {}});
    }

    ask_kit(std::move(choices),
            [members, then = std::move(then)](std::size_t choice)
            {
                then(choice < members.size() ? members[choice] : MemberId{});
            });
}

std::string UaSession::member_name(MemberId id) const
{
    return party_->member(id).character.sheet().name;
}

bool UaSession::member_active(MemberId id) const
{
    const auto &vitals = party_->member(id).vitals;
    return !vitals.dead && vitals.hit_points > 0;
}

// The kit's prices are platinum; the party's purse pays them at its rates.
bool UaSession::pay_platinum(unsigned amount)
{
    const auto rates = party_->coin_rates();
    const auto gold = std::uint64_t{amount} * rates.worth[4] / rates.worth[3];
    if (gold_value(party_->state().wealth, rates) < gold)
    {
        return false;
    }
    party_->set_wealth(pay_gold(party_->state().wealth, gold, rates).purse);
    return true;
}

std::uint64_t UaSession::platinum_in_gold(unsigned amount) const
{
    const auto rates = party_->coin_rates();
    return std::uint64_t{amount} * rates.worth[4] / rates.worth[rates.price_coin];
}

// How a service event ends on its own: its step back (byte 7, bit 2) and
// the event it chose. Inside a small town the town's menu comes back instead.
UaSession::ServiceEnd UaSession::service_end(const EventRecord &event)
{
    return [this, step_back = (event[7] & 4) != 0](unsigned next)
    {
        step_back_due_ = step_back_due_ || step_back;
        finish_kind(next);
    };
}

// Kind 6: a hall training the classes of byte 8's bits for a fee in
// platinum, 1,000 at byte 9's rate (evcmds.c, event_train; train.c).
void UaSession::training_event(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    const auto open = [this, event, end]
    {
        say_kit({"Does the party want to train?", {}});
        ask_yes_no(
            [this, event, end](bool yes)
            {
                if (!yes)
                {
                    end(0);
                    return;
                }
                hall_menu(event, end);
            });
    };
    if (in_town)
    {
        open();
        return;
    }
    show_event_text(event, open);
}

void UaSession::hall_menu(const EventRecord &event, const ServiceEnd &end)
{
    const auto fee = rated_price(1000, event[9]);
    say_kit({"Training costs {fee} gp. Who will train?",
             {{"fee", std::to_string(platinum_in_gold(fee))}}});

    struct Action
    {
        MemberId member;
        bool change_class;
    };

    std::vector<Action> actions;
    std::vector<Message> choices;
    for (const auto id : party_members())
    {
        const auto &member = party_->member(id);
        const auto &sheet = member.character.sheet();
        choices.push_back({"{name}", {{"name", sheet.name}}});
        actions.push_back({id, false});
        if (event[8] != 0 && original::changes_class(sheet, member.vitals) &&
            !original::class_change_options(sheet).empty())
        {
            choices.push_back({"{name}: change class", {{"name", sheet.name}}});
            actions.push_back({id, true});
        }
    }
    choices.push_back({"Exit", {}});
    ask_kit(std::move(choices),
            [this, event, end, fee, actions = std::move(actions)](std::size_t index)
            {
                if (index >= actions.size())
                {
                    end(0);
                }
                else if (actions[index].change_class)
                {
                    choose_class(event, end, actions[index].member);
                }
                else
                {
                    train_member(event, end, fee, actions[index].member);
                }
            });
}

void UaSession::choose_class(const EventRecord &event, const ServiceEnd &end, MemberId id)
{
    const auto &sheet = party_->member(id).character.sheet();
    const auto options = original::class_change_options(sheet);
    say_kit({"Pick a new class for {name}.", {{"name", sheet.name}}});
    std::vector<Message> choices;
    for (const auto slot : options)
    {
        choices.push_back(
            {"{class}", {{"class", std::string(original::class_slot_label(slot)), true}}});
    }
    choices.push_back({"Back", {}});
    ask_kit(std::move(choices),
            [this, event, end, id, options](std::size_t index)
            {
                if (index < options.size())
                {
                    party_->keep_class_change(id, original::class_change(options[index]));
                    say_kit({"{name} is now a 1st level {class}.",
                             {{"name", member_name(id)},
                              {"class", std::string(original::class_slot_label(options[index])),
                               true}}});
                }
                hall_menu(event, end);
            });
}

void UaSession::train_member(const EventRecord &event, const ServiceEnd &end, unsigned fee,
                             MemberId id)
{
    const auto again = [this, event, end]
    {
        wait_for_return(
            [this, event, end]
            {
                hall_menu(event, end);
            });
    };
    const auto &sheet = party_->member(id).character.sheet();
    std::vector<std::string> taught;
    for (const auto &[bit, klass] : hall_class_bits)
    {
        if (event[8] & bit)
        {
            taught.emplace_back(klass);
        }
    }
    const auto here = [&taught](const std::string &klass)
    {
        return std::ranges::find(taught, klass) != taught.end();
    };
    std::vector<std::string> rising;
    for (auto &klass : party_->rule_module().classes_to_train(sheet, party_->member(id).experience))
    {
        if (here(klass))
        {
            rising.push_back(std::move(klass));
        }
    }
    if (!member_active(id))
    {
        say_kit({"We only train conscious people.", {}});
    }
    else if (std::ranges::none_of(sheet.level_classes, here))
    {
        say_kit({"We don't train that class here.", {}});
    }
    else if (rising.empty())
    {
        say_kit({"Not enough experience.", {}});
    }
    else if (!pay_platinum(fee))
    {
        say_kit({"Training costs {fee} gp.", {{"fee", std::to_string(platinum_in_gold(fee))}}});
    }
    else
    {
        auto choice = party_->default_advancement(id);
        choice.training["hall"] = taught;
        // A magic-user's level picks a spell, and so does a ranger's past 8
        // (the rules offer it then); the kit's ranger past 8 picked one
        // whichever class rose (docs/CAMPAIGN-GUIDE.md, Bugs).
        const auto rises = [&rising](std::string_view klass)
        {
            return std::ranges::find(rising, klass) != rising.end();
        };
        const auto spells = rises("magic_user") || rises("ranger")
                                ? party_->advancement_options(id, choice).spells
                                : std::vector<rules::AdvancementOption>{};
        if (!spells.empty())
        {
            std::vector<Message> labels;
            for (const auto &spell : spells)
            {
                labels.push_back({"{spell}", {{"spell", spell.label, true}}});
            }
            say_kit({"Choose a spell for {name} to learn.", {{"name", member_name(id)}}});
            ask_kit(std::move(labels),
                    [this, id, choice, spells, again](std::size_t picked) mutable
                    {
                        choice.spells = {spells[picked].id};
                        party_->advance(id, choice);
                        say_kit({"Congratulations... {name} has trained.",
                                 {{"name", member_name(id)}}});
                        again();
                    });
            return;
        }
        party_->advance(id, choice);
        say_kit({"Congratulations... {name} has trained.", {{"name", member_name(id)}}});
    }
    again();
}

// Kind 7: a tavern's drinks, tales and brawl (mapevent.c, event_tavern).
void UaSession::tavern_event(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    drunkenness_ = 0;
    const auto open = [this, event, in_town, end]
    {
        tavern_menu(event, in_town, end);
    };
    if (word_at(event, 4) == 0 || in_town)
    {
        say_kit({"The party enters a tavern.", {}});
        open();
        return;
    }
    say(text(word_at(event, 4)));
    open();
}

void UaSession::tavern_menu(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    std::vector<std::string> tales;
    for (std::size_t at = 8; at < 16; at += 2)
    {
        if (const auto slot = word_at(event, at); slot != 0)
        {
            tales.push_back(text(slot));
        }
    }
    for (const auto &tale : tavern_tales_)
    {
        if (!tale.empty())
        {
            tales.push_back(tale);
        }
    }
    enum class Pick
    {
        drink,
        talk,
        fight,
        leave
    };
    std::vector<Message> choices;
    std::vector<Pick> picks;
    const auto offer = [&](bool shown, std::string_view label, Pick pick)
    {
        if (shown)
        {
            choices.push_back({std::string(label), {}});
            picks.push_back(pick);
        }
    };
    offer((event[7] & 0x20) != 0, "Drink", Pick::drink);
    offer(!tales.empty(), "Talk", Pick::talk);
    offer((event[7] & 0x10) != 0, "Fight", Pick::fight);
    offer(true, "Leave", Pick::leave);
    const auto again = [this, event, in_town, end]
    {
        wait_for_return(
            [this, event, in_town, end]
            {
                tavern_menu(event, in_town, end);
            });
    };
    ask_kit(std::move(choices),
            [this, event, in_town, end, tales, picks, again](std::size_t choice)
            {
                switch (picks[choice])
                {
                case Pick::talk:
                {
                    const auto count = static_cast<unsigned>(tales.size());
                    const auto n = (event[7] & 8) ? roll(count) - 1 : tavern_tale_next_++ % count;
                    say(tales[n]);
                    again();
                    return;
                }
                case Pick::fight:
                    if (event[0x12] != 0 && !in_town)
                    {
                        end(event[0x12]);
                        return;
                    }
                    say_kit({"Everyone runs away. There's no one to fight!", {}});
                    again();
                    return;
                case Pick::drink:
                    drink(event, in_town, end);
                    return;
                case Pick::leave:
                    end(0);
                    return;
                }
            });
}

void UaSession::drink(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    const auto again = [this, event, in_town, end]
    {
        wait_for_return(
            [this, event, in_town, end]
            {
                tavern_menu(event, in_town, end);
            });
    };
    const auto menu = word_at(event, 0x10);
    const auto drinks =
        menu == 0 || in_town ? std::vector<std::string>{} : menu_words(text(menu, false));
    if (drinks.empty())
    {
        say_kit({"The party orders a local drink.", {}});
        again();
        return;
    }
    say_kit({"What's your pleasure?", {}});
    ask(drinks,
        [this, event, end, again](std::size_t choice)
        {
            // Each drink is stronger than the one before it (mapevent.c).
            static constexpr std::array<unsigned, 5> strength{0, 6, 10, 15, 30};
            drunkenness_ += strength[std::min<std::size_t>(choice, 4)];
            if (drunkenness_ >= 60 && event[0x13] != 0)
            {
                end(event[0x13]);
                return;
            }
            say_kit({"The party has a drink.", {}});
            again();
        });
}

// Kind 8: a shop whose stock four masks pick from ITEM.DAT, at byte 5's rate
// (mapevent.c, event_shop; shop.c).
void UaSession::shop_event(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    shop_stock_.clear();
    for (std::size_t mask = 8; mask < 20; mask += 3)
    {
        const unsigned row = event[mask] >> 4;
        for (unsigned bit = 0; bit < 20; ++bit)
        {
            const std::size_t byte = mask + 2 - bit / 8;
            if (event[byte] & (1U << (bit % 8)))
            {
                if (const auto number = stock_item(row, bit); number != 0)
                {
                    shop_stock_.push_back(number);
                }
            }
        }
    }
    if (in_town)
    {
        say_kit({"The party enters a local shop.", {}});
    }
    else
    {
        say(text(word_at(event, 4)));
        say_kit({"May I help you?", {}});
    }
    shop_menu(event, end);
}

void UaSession::shop_menu(const EventRecord &event, const ServiceEnd &end)
{
    std::vector<Message> choices;
    if (!shop_stock_.empty())
    {
        choices.push_back({"Buy", {}});
    }
    choices.push_back({"Sell", {}});
    choices.push_back({"Identify", {}});
    choices.push_back({"Appraise", {}});
    choices.push_back({"Exit", {}});
    const bool buys = !shop_stock_.empty();
    ask_kit(std::move(choices),
            [this, event, end, buys](std::size_t choice)
            {
                const auto action = choice + (buys ? 0 : 1);
                if (action == 0)
                {
                    shop_buy(event, end);
                }
                else if (action == 1)
                {
                    shop_sell(event, end, false);
                }
                else if (action == 2)
                {
                    shop_sell(event, end, true);
                }
                else if (action == 3)
                {
                    appraise(
                        [this, event, end]
                        {
                            shop_menu(event, end);
                        });
                }
                else
                {
                    end(0);
                }
            });
    shop_menu_ticket_ = snapshot_.continue_ticket;
}

void UaSession::shop_buy(const EventRecord &event, const ServiceEnd &end)
{
    std::vector<Message> choices;
    std::vector<por::Equipment> wares;
    for (const auto number : shop_stock_)
    {
        auto item = number == 0xFF ? random_scroll() : design_item(items_, number, true);
        if (!item || original_item::excludes_ammunition(
                         GoldBoxGame::unlimited_adventures, item->stored,
                         party_ && party_->rule_module().plays_original_records()))
        {
            continue;
        }
        const auto price = shop_price(*item, event[5]);
        choices.push_back(
            {"{item} / {price} gp",
             {{"item", item->label()}, {"price", std::to_string(platinum_in_gold(price))}}});
        wares.push_back(std::move(*item));
    }
    choices.push_back({"Exit", {}});
    ask_kit(std::move(choices),
            [this, event, end, wares](std::size_t choice)
            {
                const auto back = [this, event, end]
                {
                    wait_for_return(
                        [this, event, end]
                        {
                            shop_menu(event, end);
                        });
                };
                if (choice >= wares.size())
                {
                    shop_menu(event, end);
                    return;
                }
                const auto &item = wares[choice];
                const auto buyer = party_->selected();
                // Charge the full displayed price, including when it exceeds a DOS word.
                const auto quote = platinum_in_gold(shop_price(item, event[5]));
                if (party_->shop_balance() < quote)
                {
                    say_kit({"Not enough money.", {}});
                    back();
                    return;
                }
                try
                {
                    party_->purchase(buyer, item, quote);
                }
                catch (const std::runtime_error &)
                {
                    say_kit({"{name} is overloaded.", {{"name", member_name(buyer)}}});
                    back();
                    return;
                }
                say_kit({"{name} buys {item}.",
                         {{"name", member_name(buyer)}, {"item", item.label()}}});
                back();
            });
}

// Sells, or identifies for 20 platinum, an item the selected member carries.
void UaSession::shop_sell(const EventRecord &event, const ServiceEnd &end, bool identify)
{
    const auto seller = party_->selected();
    const auto &items = party_->member(seller).character.inventory().items();
    std::vector<Message> choices;
    std::vector<std::uint64_t> ids;
    for (const auto &item : items)
    {
        if (identify || can_sell_item(seller, item.id))
        {
            choices.push_back({"{item}", {{"item", item.name}}});
            ids.push_back(item.id);
        }
    }
    choices.push_back({"Exit", {}});
    ask_kit(std::move(choices),
            [this, event, end, identify, seller, ids](std::size_t choice)
            {
                if (choice >= ids.size() || party_->selected() != seller)
                {
                    shop_menu(event, end);
                    return;
                }
                quote_shop_service(event, end, identify, seller, ids[choice]);
            });
}

bool UaSession::can_sell_item(MemberId seller, std::uint64_t item) const
{
    const auto &holder = party_->member(seller);
    return (holder.npc_source.empty() || !member_active(seller)) &&
           std::ranges::find(holder.equipped, item) == holder.equipped.end() &&
           holder.character.inventory().find(item).has_value();
}

void UaSession::quote_shop_service(const EventRecord &event, const ServiceEnd &end, bool identify,
                                   MemberId seller, std::uint64_t item)
{
    const auto &holder = party_->member(seller);
    const auto carried = holder.character.inventory().find(item);
    const auto found = holder.item_sources.find(item);
    const auto back = [this, event, end] { shop_menu(event, end); };
    if (!carried || (!identify && !can_sell_item(seller, item)))
    {
        back();
        return;
    }
    const auto &name = carried->get().name;
    unsigned offer = 0;
    if (identify)
    {
        if (found != holder.item_sources.end() && found->second.stored.type == 0x49)
        {
            say_kit({"Remove the items from the bundle first.", {}});
            wait_for_return(back);
            return;
        }
        say_kit({"Identify {item} for {price} gp?",
                 {{"item", name}, {"price", std::to_string(party_->identification_fee())}}});
    }
    else
    {
        if (found != holder.item_sources.end() && found->second.stored.value != 0 &&
            found->second.stored.cursed_raw == 0)
        {
            const auto price =
                rated_price(found->second.stored.value * carried->get().quantity, event[5]);
            const auto gold = platinum_in_gold(price);
            offer = static_cast<unsigned>(std::min<std::uint64_t>(
                purse_limit, price > 1 ? whole_coins(gold, 2, CoinRounding::up) : gold));
        }
        if (offer)
        {
            say_kit({"Sell {item} for {price} gp?",
                     {{"item", name}, {"price", std::to_string(offer)}}});
        }
        else
        {
            say_kit({"I can pay nothing for {item}. Shall I dispose of it?", {{"item", name}}});
        }
    }
    ask_yes_no([this, identify, seller, item, offer, back](bool accepted)
    {
        if (!accepted || party_->selected() != seller ||
            !party_->member(seller).character.inventory().find(item) ||
            (!identify && !can_sell_item(seller, item)))
        {
            back();
            return;
        }
        if (identify)
        {
            if (gold_value(party_->state().wealth, party_->coin_rates()) < platinum_in_gold(20))
            {
                say_kit({"Not enough money.", {}});
            }
            else if (party_->identify_at_shop(seller, item))
            {
                say_kit({"The item is identified.", {}});
            }
            else
            {
                say_kit({"I can tell you nothing new about that item.", {}});
            }
        }
        else
        {
            try
            {
                party_->sell_for(seller, item, Coin::gold, offer);
                say_kit({"Sold for {price} gp.", {{"price", std::to_string(offer)}}});
            }
            catch (const std::runtime_error &error)
            {
                say_kit({error.what(), {}});
            }
        }
        wait_for_return(back);
    });
}

// Kind 9: a temple's cures at byte 4's level and byte 5's rate, and the
// donations that may run event 0Ch (evcmds.c, event_temple; temple.c).
void UaSession::temple_event(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    temple_child_on_leave_ = 0;
    const auto welcome = in_town ? 0 : word_at(event, 0xD);
    if (welcome != 0)
    {
        say(text(welcome));
    }
    else
    {
        say_kit({"\"Welcome to our temple.\"", {}});
    }
    temple_menu(event, in_town, end);
}

void UaSession::temple_menu(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    const auto greeting = in_town ? 0 : word_at(event, 0xF);
    if (greeting != 0)
    {
        say(text(greeting));
    }
    else
    {
        say_kit({"What is your wish?", {}});
    }
    const bool donations = (event[7] & 8) != 0;
    // The kit appraises at a temple that charges (byte 5's rate above 0) or
    // takes donations (temple.c, temple_shop).
    const bool appraises = event[5] != 0 || donations;
    std::vector<Message> choices{{"Heal", {}}};
    if (donations)
    {
        choices.push_back({"Donate", {}});
    }
    if (appraises)
    {
        choices.push_back({"Appraise", {}});
    }
    // temple_shop exposes Repair only in a standalone, free temple of level seven or higher.
    const bool repairs =
        !in_town && event[4] >= 7 && event[5] == 0 && party_->rule_module().offers_temple_repair();
    const auto repair_at = choices.size();
    if (repairs)
    {
        choices.push_back({"Repair", {}});
    }
    choices.push_back({"Leave", {}});
    ask_kit(
        std::move(choices),
        [this, event, in_town, end, donations, appraises, repairs, repair_at](std::size_t choice)
        {
            const std::size_t donate_at = donations ? 1 : 0;
            const std::size_t appraise_at = donate_at + (appraises ? 1 : 0);
            if (choice == 0)
            {
                temple_heal(event, in_town, end);
            }
            else if (donations && choice == donate_at)
            {
                donate(event, in_town, end);
            }
            else if (appraises && choice == appraise_at)
            {
                appraise(
                    [this, event, in_town, end]
                    {
                        temple_menu(event, in_town, end);
                    });
            }
            else if (repairs && choice == repair_at)
            {
                party_->repair_at_temple();
                temple_menu(event, in_town, end);
            }
            else
            {
                looking_ = false;
                end(std::exchange(temple_child_on_leave_, 0));
            }
        });
}

void UaSession::temple_heal(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    std::vector<Message> choices;
    std::vector<TempleOffer> offered;
    for (const auto &offer : temple_offers)
    {
        if (offer.level <= event[4])
        {
            const auto price = rated_price(offer.price, event[5]);
            choices.push_back({"{service} / {price} gp",
                               {{"service", std::string(offer.name), true},
                                {"price", std::to_string(platinum_in_gold(price))}}});
            offered.push_back(offer);
        }
    }
    choices.push_back({"Exit", {}});
    ask_kit(std::move(choices),
            [this, event, in_town, end, offered](std::size_t choice)
            {
                if (choice >= offered.size())
                {
                    temple_menu(event, in_town, end);
                    return;
                }
                const auto offer = offered[choice];
                say_kit({"Who is to be cured?", {}});
                pick_member(
                    Picking::optional,
                    [this, event, in_town, end, offer](MemberId id)
                    {
                        const auto price = rated_price(offer.price, event[5]);
                        const auto finish = [this, event, in_town, end, offer, price, id](bool accepted)
                        {
                            if (id && accepted)
                            {
                                cure(offer.service, price, id);
                            }
                            wait_for_return(
                                [this, event, in_town, end]
                                {
                                    temple_menu(event, in_town, end);
                                });
                        };
                        // temple.c, temple_pay: free treatment needs no payment confirmation.
                        if (id && price && party_->temple_service_helps(id, offer.service))
                        {
                            say_kit({"{service} costs {price} gp. Pay for the cure?",
                                     {{"service", std::string(offer.name), true},
                                      {"price", std::to_string(platinum_in_gold(price))}}});
                            ask_yes_no(finish);
                        }
                        else
                        {
                            finish(true);
                        }
                    });
            });
}

void UaSession::cure(rules::TempleService service, unsigned price, MemberId id)
{
    if (!party_->temple_service_helps(id, service))
    {
        say_kit({"{name} has no need of it.", {{"name", member_name(id)}}});
        return;
    }
    if (gold_value(party_->state().wealth, party_->coin_rates()) < platinum_in_gold(price))
    {
        say_kit({"Not enough money.", {}});
        return;
    }
    party_->temple_service(id, service, static_cast<unsigned>(platinum_in_gold(price)));
    say_kit({"{name} is cured.", {{"name", member_name(id)}}});
}

void UaSession::donate(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    say_kit({"How much gold do you donate?", {}});
    type_answer(true,
                [this, event, in_town, end](std::string_view typed)
                {
                    unsigned amount = 0;
                    for (const char c : typed)
                    {
                        if (c >= '0' && c <= '9' && amount < 1000000)
                        {
                            amount = amount * 10 + static_cast<unsigned>(c - '0');
                        }
                    }
                    const auto rates = party_->coin_rates();
                    if (amount != 0 && gold_value(party_->state().wealth, rates) >= amount)
                    {
                        party_->set_wealth(pay_gold(party_->state().wealth, amount, rates).purse);
                        donated_ += amount;
                        if (!in_town && event[0xC] != 0 &&
                            donated_ >= std::uint64_t{long_at(event, 8)} * platinum_in_gold(1))
                        {
                            donated_ = 0;
                            temple_child_on_leave_ = event[0xC];
                        }
                        say_kit({"Thank you for your generous donation.", {}});
                    }
                    else if (amount != 0)
                    {
                        say_kit({"Not enough money.", {}});
                    }
                    wait_for_return(
                        [this, event, in_town, end]
                        {
                            temple_menu(event, in_town, end);
                        });
                });
}

// Appraise (money.c, appraise): the party's gems and jewels one at a time,
// each valued by the kit's tables, then sold for its value in platinum or
// kept by the selected member.
void UaSession::appraise(std::function<void()> back)
{
    const auto &wealth = party_->state().wealth;
    const auto gems = wealth[static_cast<std::size_t>(Coin::gems)];
    const auto jewels = wealth[static_cast<std::size_t>(Coin::jewelry)];
    if (gems == 0 && jewels == 0)
    {
        say_kit({"No Gems or Jewelry", {}});
        wait_for_return(std::move(back));
        return;
    }
    say_kit({"You have a fine collection of:", {}});
    say_kit({"gems : {count}", {{"count", std::to_string(gems)}}});
    say_kit({"jewelry : {count}", {{"count", std::to_string(jewels)}}});
    std::vector<Message> choices;
    std::vector<bool> kinds;
    if (gems != 0)
    {
        choices.push_back({"Gems", {}});
        kinds.push_back(true);
    }
    if (jewels != 0)
    {
        choices.push_back({"Jewelry", {}});
        kinds.push_back(false);
    }
    choices.push_back({"Exit", {}});
    ask_kit(std::move(choices),
            [this, kinds, back = std::move(back)](std::size_t choice)
            {
                if (choice >= kinds.size())
                {
                    back();
                    return;
                }
                appraise_one(kinds[choice], back);
            });
}

namespace
{

// A gem's value in platinum by a d100 (money.c, appraise).
[[nodiscard]] unsigned gem_value(unsigned roll)
{
    static constexpr std::array<std::pair<unsigned, unsigned>, 6> table{
        {{25, 5}, {50, 25}, {70, 50}, {90, 250}, {99, 500}, {100, 2500}}};
    return std::ranges::find_if(table,
                                [roll](const auto &row)
                                {
                                    return roll <= row.first;
                                })
        ->second;
}

// A jewel's: a d100 picks a base and a span, the value the base and a roll
// below the span.
struct JewelValue
{
    unsigned highest_roll, base, span;
};

constexpr std::array<JewelValue, 7> jewel_values{{{10, 50, 450},
                                                  {20, 100, 500},
                                                  {40, 150, 750},
                                                  {50, 250, 1500},
                                                  {70, 500, 2500},
                                                  {90, 1000, 3000},
                                                  {100, 1000, 5000}}};

// What a kept gem or jewel is: an item of type 2Fh named "Gem" or "Jewelry"
// (the item words 7Ah and 7Bh), weighing 1 and worth twice its value, so a
// shop pays the value back.
constexpr std::uint8_t kept_gem_type = 0x2F, gem_word = 0x7A, jewelry_word = 0x7B;
// Its weight of 1 in hundredths of a pound, ten coins to the pound.
constexpr unsigned kept_gem_hundredths = 10;

} // namespace

void UaSession::appraise_one(bool gem, std::function<void()> back)
{
    auto wealth = party_->state().wealth;
    --wealth[static_cast<std::size_t>(gem ? Coin::gems : Coin::jewelry)];
    party_->set_wealth(wealth);
    unsigned value = 0;
    if (gem)
    {
        value = gem_value(roll(100));
    }
    else
    {
        const unsigned dice = roll(100);
        const auto &row = *std::ranges::find_if(jewel_values,
                                                [dice](const JewelValue &v)
                                                {
                                                    return dice <= v.highest_roll;
                                                });
        value = row.base + roll(row.span) - 1;
    }
    const auto gold = platinum_in_gold(value);
    const auto valued = std::to_string(gold);
    say_kit({gem ? "The gem is valued at {value} gp." : "The jewel is valued at {value} gp.",
             {{"value", valued}}});
    por::ItemRecord stored;
    stored.type = kept_gem_type;
    stored.name_components = {0, 0, gem ? gem_word : jewelry_word};
    stored.weight = 1;
    stored.value = static_cast<std::uint16_t>(std::min(value * 2, 0xFFFFU));
    const auto kept = item_from_record(stored);
    // Only a member who can carry one more keeps it.
    const auto keeper = party_->selected();
    const bool can_keep = party_->carried_weight(keeper) + kept_gem_hundredths <=
                          party_->carrying_capacity(keeper) * 100;
    std::vector<Message> choices{{"Sell", {}}};
    if (can_keep)
    {
        choices.push_back({"Keep", {}});
    }
    ask_kit(std::move(choices),
            [this, gold, kept, keeper, back = std::move(back)](std::size_t choice)
            {
                if (choice == 1)
                {
                    party_->take_item(keeper, kept);
                }
                else
                {
                    party_->add_coins(Coin::gold, static_cast<unsigned>(gold));
                }
                appraise(back);
            });
}

// Kind 24: a vault the party's money is left in and taken from.
void UaSession::vault_event(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    if (!in_town && word_at(event, 4) != 0)
    {
        say(text(word_at(event, 4)));
    }
    else
    {
        say_kit({"The party enters the vault.", {}});
    }
    vault_menu(end);
}

namespace
{

// The vault's coins, by the party's purse.
// Both directions transfer all denominations and valuables atomically.
bool transfer_vault_money(Purse &from, Purse &to)
{
    auto combined = to;
    for (std::size_t i = 0; i < combined.size(); ++i)
    {
        if (from[i] > purse_limit - combined[i])
        {
            return false;
        }
        combined[i] += from[i];
    }
    to = combined;
    from = {};
    return true;
}
// The most items a vault holds (charview.c, the vault's Items).
constexpr std::size_t vault_capacity = 50;

} // namespace

// The vault (shop.c, vault_menu): Money leaves the party's money in it,
// Items one of the selected member's items, and Take brings back what it
// holds.
void UaSession::vault_menu(const ServiceEnd &end)
{
    say_kit({"The vault holds {amount} gp, {gems} gems and {jewelry} jewelry.",
             {{"amount", std::to_string(gold_value(vault_, party_->coin_rates()))},
              {"gems", std::to_string(coins(vault_, Coin::gems))},
              {"jewelry", std::to_string(coins(vault_, Coin::jewelry))}}});
    if (!vault_items_.empty())
    {
        say_kit({"And {count} items.", {{"count", std::to_string(vault_items_.size())}}});
    }
    ask_kit({{"Money", {}}, {"Items", {}}, {"Take", {}}, {"Exit", {}}},
            [this, end](std::size_t choice)
            {
                if (choice == 1)
                {
                    vault_leave_item(end);
                    return;
                }
                if (choice == 2)
                {
                    vault_take(end);
                    return;
                }
                if (choice == 3)
                {
                    end(0);
                    return;
                }
                auto wealth = party_->state().wealth;
                if (transfer_vault_money(wealth, vault_))
                {
                    party_->set_wealth(wealth);
                }
                else
                {
                    say_kit({"There is no room for that money.", {}});
                }
                vault_menu(end);
            });
}

// One of the selected member's items left in the vault, while it has room.
void UaSession::vault_leave_item(const ServiceEnd &end)
{
    const auto owner = party_->selected();
    const auto &member = party_->member(owner);
    std::vector<Message> choices;
    std::vector<std::uint64_t> ids;
    for (const auto &item : member.character.inventory().items())
    {
        if (member.item_sources.contains(item.id))
        {
            choices.push_back({"{item}", {{"item", item.name}}});
            ids.push_back(item.id);
        }
    }
    choices.push_back({"Exit", {}});
    ask_kit(std::move(choices),
            [this, end, owner, ids](std::size_t choice)
            {
                if (choice >= ids.size())
                {
                    vault_menu(end);
                    return;
                }
                if (vault_items_.size() >= vault_capacity)
                {
                    say_kit({"Vault is full!", {}});
                    wait_for_return(
                        [this, end]
                        {
                            vault_menu(end);
                        });
                    return;
                }
                const auto &source = party_->member(owner).item_sources.at(ids[choice]);
                say_kit({"Your {item} will be left in the vault.", {{"item", source.label()}}});
                auto stored = source.stored;
                stored.readied_raw = 0;
                vault_items_.push_back(stored);
                party_->drop(owner, ids[choice]);
                wait_for_return(
                    [this, end]
                    {
                        vault_menu(end);
                    });
            });
}

// Take (postcmbt.c, loot_take, on the vault's pool): its money, or with
// items there too, the money or an item, as the treasure menu asks.
void UaSession::vault_take(const ServiceEnd &end)
{
    const auto take_money = [this]
    {
        auto wealth = party_->state().wealth;
        if (transfer_vault_money(vault_, wealth))
        {
            party_->set_wealth(wealth);
        }
        else
        {
            say_kit({"There is no room for that money.", {}});
        }
    };
    if (vault_items_.empty())
    {
        take_money();
        vault_menu(end);
        return;
    }
    say_kit({"Take:", {}});
    ask_kit({{"Money", {}}, {"Items", {}}, {"Exit", {}}},
            [this, end, take_money](std::size_t choice)
            {
                if (choice == 0)
                {
                    take_money();
                }
                if (choice == 1)
                {
                    vault_take_item(end);
                    return;
                }
                vault_menu(end);
            });
}

// An item of the vault's, by name, to the selected member; an overloaded
// member takes nothing.
void UaSession::vault_take_item(const ServiceEnd &end)
{
    std::vector<Message> choices;
    for (const auto &stored : vault_items_)
    {
        choices.push_back({"{item}", {{"item", item_from_record(stored).label()}}});
    }
    choices.push_back({"Exit", {}});
    ask_kit(std::move(choices),
            [this, end](std::size_t choice)
            {
                if (choice >= vault_items_.size())
                {
                    vault_menu(end);
                    return;
                }
                const auto taker = party_->selected();
                try
                {
                    party_->take_item(taker, item_from_record(vault_items_[choice]));
                }
                catch (const std::runtime_error &)
                {
                    say_kit({"{name} is overloaded.", {{"name", member_name(taker)}}});
                    wait_for_return(
                        [this, end]
                        {
                            vault_menu(end);
                        });
                    return;
                }
                vault_items_.erase(vault_items_.begin() + static_cast<std::ptrdiff_t>(choice));
                vault_menu(end);
            });
}

// Kind 29: an inn, where the party rests with no encounter.
void UaSession::inn_event(const EventRecord &event, bool in_town, const ServiceEnd &end)
{
    if (!in_town && word_at(event, 4) != 0)
    {
        say(text(word_at(event, 4)));
    }
    else
    {
        say_kit({"The party enters a local Inn.", {}});
    }
    if (!party_)
    {
        end(0);
        return;
    }
    // Lodging is safe from rest encounters and returns to the enclosing event.
    camp_end_ = [end]
    {
        end(0);
    };
    snapshot_.inn_rest_offered = true;
    pending_.wait = Wait::inn;
    snapshot_.phase = por::TourPhase::completed;
    snapshot_.choices.clear();
    snapshot_.host_choices.clear();
    snapshot_.continue_ticket = 0;
}

unsigned UaSession::inn_clock_minute() const
{
    return static_cast<unsigned>((party_ ? party_->state().time_minutes : clock_minutes_) %
                                 (24 * 60));
}

bool UaSession::start_inn_rest(const InnRestRequest &request)
{
    if (!snapshot_.inn_rest_offered || !party_)
    {
        return false;
    }
    const auto result = party_->rest_at_inn(request, inn_clock_minute());
    say_kit(result.injured
                ? Message{"Inn rest complete. Some party members still need healing.", {}}
                : Message{"Inn rest complete. The party is fully healed.", {}});
    decline_inn_rest();
    return true;
}

void UaSession::decline_inn_rest()
{
    snapshot_.inn_rest_offered = false;
    if (camp_end_)
    {
        auto end = std::exchange(camp_end_, {});
        pending_ = {};
        end();
        pump();
    }
}

// Kind 22: a small town's services, each built from the town's own bytes
// (mapevent.c, event_town).
void UaSession::town_event(const EventRecord &event)
{
    say(text(word_at(event, 4)));

    struct Service
    {
        std::string_view label;
        unsigned bit;
    };

    static constexpr std::array<Service, 6> services{{{"Temple", 0x01},
                                                      {"Hall", 0x02},
                                                      {"Shop", 0x04},
                                                      {"Inn", 0x08},
                                                      {"Pub", 0x10},
                                                      {"Vault", 0x20}}};
    std::vector<Message> choices;
    std::vector<unsigned> bits;
    for (const auto &service : services)
    {
        if (event[7] & service.bit)
        {
            choices.push_back({std::string(service.label), {}});
            bits.push_back(service.bit);
        }
    }
    choices.push_back({"Leave", {}});
    ask_kit(std::move(choices),
            [this, event, bits](std::size_t choice)
            {
                if (choice >= bits.size())
                {
                    return;
                }
                const ServiceEnd back = [this, event](unsigned)
                {
                    town_event(event);
                };
                EventRecord service{};
                service[0] = static_cast<std::uint8_t>(EventKind::small_town);
                switch (bits[choice])
                {
                case 0x01:
                    service[4] = static_cast<std::uint8_t>((event[9] & 0xE0) >> 5);
                    service[5] = event[0xC] & 0x1F;
                    temple_event(service, true, back);
                    return;
                case 0x02:
                    service[8] = event[8];
                    service[9] = event[0xC] & 0x1F;
                    training_event(service, true, back);
                    return;
                case 0x04:
                    service[5] = event[9] & 0x1F;
                    std::copy(event.begin() + 0xE, event.end(), service.begin() + 0xE);
                    shop_event(service, true, back);
                    return;
                case 0x08:
                    inn_event(service, true, back);
                    return;
                case 0x10:
                    service[7] = 0x20;
                    service[8] = event[0xA];
                    service[9] = event[0xB];
                    tavern_event(service, true, back);
                    return;
                default:
                    vault_event(service, true, back);
                    return;
                }
            });
}

// Kind 12: the party led along a path of turns and steps, through walls,
// with two texts on the way (evcmds.c 1637-1708).
void UaSession::tour_event(const EventRecord &event)
{
    if (area_.overland())
    {
        return;
    }
    rerun_square_ = (event[7] & 0x20) != 0;
    if (event[7] & 0x10)
    {
        move_party(std::min<unsigned>(event[5], area_.area.columns - 1U),
                   std::min<unsigned>(event[4], area_.area.rows - 1U),
                   por::MapDirection{((event[7] & 0xCU) >> 1) / 2 % 4});
    }
    party_moved_ = true;
    tour_step(event, 0);
}

void UaSession::tour_step(const EventRecord &event, unsigned step)
{
    for (; step <= event[6]; ++step)
    {
        for (const auto &[at, words] : {std::pair{0xE, 0x10}, std::pair{0xF, 0x12}})
        {
            if (event[at] == step && word_at(event, words) != 0 && !tour_text_shown_[at - 0xE])
            {
                tour_text_shown_[at - 0xE] = true;
                say(text(word_at(event, words)));
                wait_for_return(
                    [this, event, step]
                    {
                        tour_step(event, step);
                    });
                return;
            }
        }
        tour_text_shown_ = {};
        if (step == event[6])
        {
            break;
        }
        auto &pose = snapshot_.pose;
        step_back_pose_ = pose;
        switch ((event[8 + step / 4] >> (step % 4 * 2)) & 3)
        {
        case 1:
            pose.facing = por::turned_left(pose.facing);
            break;
        case 2:
            pose.facing = por::turned_right(pose.facing);
            break;
        case 3:
        {
            const int columns = area_.area.columns, rows = area_.area.rows;
            const auto x =
                (static_cast<int>(pose.x) + por::step_x(pose.facing) + columns) % columns;
            const auto y = (static_cast<int>(pose.y) + por::step_y(pose.facing) + rows) % rows;
            move_party(static_cast<unsigned>(x), static_cast<unsigned>(y), pose.facing);
            advance_minutes(1);
            break;
        }
        default:
            break;
        }
    }
    tour_text_shown_ = {};
}

// MONST record `number` as a member of the party under the kit's rules.
std::optional<Character> UaSession::npc_character(unsigned number) const
{
    const auto record = files_.data("MONST", number);
    const auto monster = record ? decode_monster(*record) : std::nullopt;
    const auto &creation = party_->character_rules();
    if (!monster || !creation)
    {
        return std::nullopt;
    }
    const auto &raw = monster->raw;
    // The kit's races (0 elf, 1 half-elf, 2 dwarf, 3 gnome, 4 halfling, 5
    // human, 6 a monster, taken as human) by the original rules' numbers.
    static constexpr std::array<original::Race, 7> races{
        original::Race::elf,   original::Race::half_elf, original::Race::dwarf,
        original::Race::gnome, original::Race::halfling, original::Race::human,
        original::Race::human};
    rules::CharacterSheet sheet;
    sheet.name = monster->name;
    sheet.gender = "Male";
    rules::CharacterSheet::Original numbers;
    for (std::size_t slot = 0; slot < 7; ++slot)
    {
        numbers.class_levels[slot] = monster->levels[slot];
    }
    // The kit's knight (Krynn's) is a fighter; its slot 1 is the druid's.
    numbers.class_levels[2] = std::max(numbers.class_levels[2], numbers.class_levels[1]);
    numbers.class_levels[1] = 0;
    numbers.race = static_cast<int>(races[std::min<std::size_t>(raw[0x58], 6)]);
    numbers.profession = raw[0x59] == 1 ? 2 : std::min<int>(raw[0x59], 16);
    numbers.alignment = std::min<int>(raw[0x5D], 8);
    for (std::size_t level = 0; level < 8; ++level)
    {
        if (numbers.class_levels[level] > 0)
        {
            sheet.level_classes.emplace_back(hall_class_id(level));
        }
    }
    if (sheet.level_classes.empty())
    {
        numbers.class_levels[2] = 1;
        numbers.profession = 2;
        sheet.level_classes.emplace_back("fighter");
    }
    // The six abilities, a base and a current score each from +70h:
    // Strength, Intelligence, Wisdom, Dexterity, Constitution, Charisma.
    static constexpr std::array<rules::Ability, 6> abilities{
        rules::Ability::strength,  rules::Ability::intelligence, rules::Ability::wisdom,
        rules::Ability::dexterity, rules::Ability::constitution, rules::Ability::charisma};
    for (std::size_t n = 0; n < abilities.size(); ++n)
    {
        sheet.scores[abilities[n]] = std::clamp<int>(raw[0x71 + 2 * n], 3, 25);
    }
    sheet.base = sheet.scores;
    sheet.hit_points = std::max<int>(raw[0x81], 1);
    sheet.original = numbers;
    const auto experience =
        static_cast<unsigned>(raw[0x44] | raw[0x45] << 8 | raw[0x46] << 16 | raw[0x47] << 24);
    const auto draft = creation->imported_draft(sheet, experience);
    if (!draft)
    {
        return std::nullopt;
    }
    return Character(*creation, *draft, {});
}

std::string_view UaSession::hall_class_id(std::size_t slot)
{
    static constexpr std::array<std::string_view, 8> ids{
        "cleric", "druid", "fighter", "paladin", "ranger", "magic_user", "thief", "monk"};
    return ids[slot];
}

// The member a design's NPC (MONST `number`, 0 any of 70h to 7Fh) joined as.
MemberId UaSession::npc_member(unsigned number) const
{
    for (const auto id : party_members())
    {
        const auto &source = party_->member(id).npc_source;
        constexpr std::string_view prefix = "UA:MONST:";
        if (!source.starts_with(prefix))
        {
            continue;
        }
        const auto joined = static_cast<unsigned>(std::stoul(source.substr(prefix.size())));
        if (number == 0 ? joined >= 0x70 && joined <= 0x7F : joined == number)
        {
            return id;
        }
    }
    return {};
}

// Kind 13: an NPC (MONST byte 8) joins with byte 9's percent of its Hit
// Points, unless it is with the party already or the party is full.
void UaSession::add_npc_event(const EventRecord &event)
{
    if (!party_ || npc_member(event[8]))
    {
        return;
    }
    show_event_text(event,
                    [this, event]
                    {
                        const auto &slots = party_->state().slots;
                        if (std::ranges::count_if(slots,
                                                  [](MemberId id)
                                                  {
                                                      return static_cast<bool>(id);
                                                  }) >= 8)
                        {
                            return;
                        }
                        auto character = npc_character(event[8]);
                        if (!character)
                        {
                            diagnostics_.push_back("NPC " + std::to_string(event[8]) +
                                                   " cannot join under the kit's rules");
                            return;
                        }
                        // It keeps its record's morale, the low bits mon_add
                        // leaves as it sets the NPC flag (saveload.c).
                        const auto record = files_.data("MONST", event[8]);
                        const auto monster = record ? decode_monster(*record) : std::nullopt;
                        const unsigned morale = monster ? (monster->raw[0x93] & 0x7FU) * 2 : 100;
                        const auto roster_before = party_->state().roster.size();
                        const auto id =
                            party_->recruit(monster_key(event[8]), std::move(*character), morale);
                        // One who was with the party before keeps what it carries.
                        if (monster && party_->state().roster.size() > roster_before)
                        {
                            party_->keep_record_effects(id, monster_effects(*monster));
                        }
                        // The newcomer is the current character (mon_add).
                        party_->select(PartySlot{
                            static_cast<unsigned>(std::ranges::find(slots, id) - slots.begin())});
                        const int most = party_->hit_point_maximum(id);
                        const int wanted = std::clamp(most * event[9] / 100, 1, 250);
                        if (wanted < party_->member(id).vitals.hit_points)
                        {
                            rules::HazardAttack wound;
                            wound.automatic = true;
                            wound.damage_bonus = party_->member(id).vitals.hit_points - wanted;
                            (void)party_->hazard_attack(id, wound);
                        }
                    });
}

// Kind 32: an NPC leaves the party.
void UaSession::remove_npc_event(const EventRecord &event)
{
    if (!party_)
    {
        return;
    }
    if (const auto id = npc_member(event[8]))
    {
        party_->remove(id);
        show_event_text(event,
                        []
                        {
                        });
    }
}

// Kind 15: monsters met at a distance, approached, fled or fought, as the
// event's five buttons say (evcmds.c 1106-1196).
void UaSession::encounter_event(const EventRecord &event)
{
    say(text(word_at(event, 4)));
    encounter_range_ = (event[7] & 3) + 1;
    encounter_turn(event);
}

void UaSession::encounter_turn(const EventRecord &event)
{
    if (encounter_range_ == 0)
    {
        encounter_action(event, event[0xE] & 0xF);
        return;
    }
    static constexpr std::array<std::string_view, 5> labels{"Approach", "Retreat", "Fight", "Wait",
                                                            "Talk"};
    std::vector<Message> choices;
    std::vector<unsigned> actions;
    constexpr std::size_t approach = 0, fight = 2, talk = 4;
    for (std::size_t index = 0; index < labels.size(); ++index)
    {
        const auto button = event[9 + index];
        const bool enabled = (button & 8) != 0;
        const bool range_restricted = (button & 0x10) != 0;
        const bool out_of_range = (index == approach && encounter_range_ <= 1) ||
                                  ((index == fight || index == talk) && encounter_range_ >= 2);
        if (!enabled || (range_restricted && out_of_range))
        {
            continue;
        }
        choices.push_back({std::string(labels[index]), {}});
        actions.push_back(button & 7U);
    }
    if (choices.empty())
    {
        return;
    }
    ask_kit(std::move(choices),
            [this, event, actions](std::size_t choice)
            {
                encounter_action(event, actions[choice]);
            });
}

void UaSession::encounter_action(const EventRecord &event, unsigned action)
{
    // The party's slowest member, at half its movement, against the
    // monsters' speed (byte 8).
    unsigned slowest = 255;
    for (const auto id : party_members())
    {
        slowest = std::min<unsigned>(
            slowest, static_cast<unsigned>(std::max(party_->profile(id).movement_feet, 0)) / 5 / 2);
    }
    const bool monsters_faster = event[8] > slowest;
    switch (action)
    {
    case 0:
        if (encounter_range_ > 0)
        {
            --encounter_range_;
        }
        encounter_turn(event);
        return;
    case 1:
        encounter_surprise_ = monsters_faster ? Surprise::party : Surprise::none;
        finish_kind(event[0x11]);
        return;
    case 2:
        encounter_surprise_ = monsters_faster ? Surprise::none : Surprise::monsters;
        finish_kind(event[0x11]);
        return;
    case 3:
        encounter_surprise_ = Surprise::none;
        finish_kind(event[0x11]);
        return;
    case 4:
        finish_kind(event[0x12]);
        return;
    case 5:
        finish_kind(monsters_faster ? event[0x11] : event[0x13]);
        return;
    default:
        // At range 0 an action that does nothing would ask forever.
        if (encounter_range_ != 0)
        {
            encounter_turn(event);
        }
        return;
    }
}

// What a test's success or failure leads to (mapevent.c, event_outcome).
void UaSession::outcome(const EventRecord &event, bool passed)
{
    rerun_square_ = (event[0xA] & 0x40) != 0;
    const auto words = word_at(event, passed ? 0xD : 0xB);
    const unsigned action = passed ? (event[0xA] >> 2) & 3 : event[0xA] & 3;
    const auto act = [this, event, passed, action]
    {
        switch (action)
        {
        case 1:
            finish_kind(event[passed ? 0x10 : 0xF]);
            break;
        case 2:
            move_party(std::min<unsigned>(event[0x11], area_.area.columns - 1U),
                       std::min<unsigned>(event[0x12], area_.area.rows - 1U),
                       por::MapDirection{((event[0xA] & 0x30U) >> 3) / 2 % 4});
            party_moved_ = true;
            break;
        case 3:
            step_back_due_ = true;
            break;
        default:
            break;
        }
    };
    if (words == 0)
    {
        act();
        return;
    }
    say(text(words));
    wait_for_return(act);
}

// Kind 18: a member picked tries a test of an ability or a thief's skill.
void UaSession::who_tries_event(const EventRecord &event)
{
    tries_left_ = std::max<unsigned>(event[9], 1);
    try_once(event);
}

void UaSession::try_once(const EventRecord &event)
{
    say(text(word_at(event, 4)));
    // Someone must try: the kit's picker takes no Escape here (event_check).
    pick_member(
        Picking::required,
        [this, event](MemberId id)
        {
            if (!member_active(id))
            {
                say_kit({"{name} is in no condition to try.", {{"name", member_name(id)}}});
                wait_for_return(
                    [this, event]
                    {
                        try_once(event);
                    });
                return;
            }
            if (member_passes(event, id))
            {
                outcome(event, true);
                return;
            }
            if (--tries_left_ == 0)
            {
                outcome(event, false);
                return;
            }
            say_kit({"That attempt did not succeed.", {}});
            wait_for_return(
                [this, event]
                {
                    try_once(event);
                });
        });
}

bool UaSession::member_passes(const EventRecord &event, MemberId id)
{
    const unsigned test = (event[7] >> 2) & 0xF;
    if (test <= 1)
    {
        return test == 0;
    }
    const auto &sheet = party_->member(id).character.sheet();
    static constexpr std::array<rules::Ability, 6> abilities{
        rules::Ability::strength,  rules::Ability::intelligence, rules::Ability::wisdom,
        rules::Ability::dexterity, rules::Ability::constitution, rules::Ability::charisma};
    const bool skill = test >= 8;
    const int value = skill ? (sheet.original ? sheet.original->thief_skills[test - 8] : 0)
                            : sheet.scores[abilities[test - 2]];
    if (event[7] & 0x40)
    {
        // Strength 18 against 18 asks for exceptional Strength as well.
        if (test == 2 && value == 18 && event[8] == 18 && sheet.original)
        {
            return sheet.original->exceptional_strength >= 18;
        }
        return value >= event[8];
    }
    return static_cast<int>(roll(skill ? 100 : 20)) <= value;
}

// Kind 19: a member picked pays an amount of gems, jewelry or platinum.
void UaSession::who_pays_event(const EventRecord &event)
{
    say(text(word_at(event, 4)));
    pick_member(
        Picking::optional,
        [this, event](MemberId id)
        {
            const unsigned currency = (event[7] >> 2) & 3;
            if (!id || currency == 0)
            {
                outcome(event, false);
                return;
            }
            const auto amount = word_at(event, 8);
            auto wealth = party_->state().wealth;
            bool paid = false;
            if (currency == 3)
            {
                paid = pay_platinum(amount);
            }
            else
            {
                auto &count =
                    wealth[static_cast<std::size_t>(currency == 1 ? Coin::gems : Coin::jewelry)];
                if (count >= amount)
                {
                    count -= amount;
                    party_->set_wealth(wealth);
                    paid = true;
                }
            }
            if (paid)
            {
                outcome(event, true);
                return;
            }
            say_kit({"{name} doesn't have enough.", {{"name", member_name(id)}}});
            wait_for_return(
                [this, event]
                {
                    who_pays_event(event);
                });
        });
}

// Kind 20: a password typed, with byte 13h's tries.
void UaSession::password_event(const EventRecord &event)
{
    tries_left_ = event[0x13];
    ask_password(event);
}

void UaSession::ask_password(const EventRecord &event)
{
    if (tries_left_ == 0)
    {
        outcome(event, false);
        return;
    }
    say(text(word_at(event, 4)));
    type_answer(false,
                [this, event](std::string_view typed)
                {
                    if (upper(typed) == upper(text(word_at(event, 8), false)))
                    {
                        outcome(event, true);
                        return;
                    }
                    if (--tries_left_ == 0)
                    {
                        outcome(event, false);
                        return;
                    }
                    say_kit({"Wrong, try again.", {}});
                    wait_for_return(
                        [this, event]
                        {
                            ask_password(event);
                        });
                });
}

} // namespace opengold::ua
