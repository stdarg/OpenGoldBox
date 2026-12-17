#include "opengold/appraisal_service.h"
#include "opengold/temple_service.h"
#include "opengold/town_service_host.h"
#include "host_services.h"

#include <algorithm>

namespace opengold::por
{
using namespace host_services;

namespace
{
// The temple's priced sentences, kept whole per coin because the translations
// differ in more than the coin word: Krynn prices in steel, the Realms in gp.
struct TemplePriceTexts
{
    const char *cast_offer;
    const char *service_label;
    const char *cannot_pay;
};

[[nodiscard]] const TemplePriceTexts &temple_price_texts(GoldBoxGame game) noexcept
{
    static constexpr TemplePriceTexts steel{
        "The clerics will cast {spell} on {name} for {fee} steel.", "{spell} ({fee} steel)",
        "The party's steel cannot pay {fee} steel."};
    static constexpr TemplePriceTexts gold{"The clerics will cast {spell} on {name} for {fee} gp.",
                                           "{spell} ({fee} gp)",
                                           "The party's gold cannot pay {fee} gp."};
    return krynn_game(game) ? steel : gold;
}

// Krynn's RaiseDead explicitly permits an ineffective attempt, after a
// warning. Champions then asks whether to pay its usual steel fee.
bool offers_ineffective_raise(TownServiceHost &host, opengold::rules::TempleService service)
{
    return service == opengold::rules::TempleService::raise_dead && krynn_game(host.game()) &&
           host.campaign()->rule_module().plays_original_records();
}

} // namespace

void TempleService::open_temple(TownServiceHost &host, std::uint64_t request)
{
    // The temple data/shops places on this square, else the original's list.
    auto offerings = opengold::original_temple_offerings(host.game());
    const auto &rules = host.campaign()->rule_module();
    if (host.game() == GoldBoxGame::champions_of_krynn && rules.plays_original_records())
    {
        // Champions' ten ConfirmCureCost calls (temple.pas) ask half the
        // catalogue amount in steel. A configured site's fees already use steel.
        for (auto &offering : offerings)
        {
            offering.price_gp /= 2;
        }
    }
    if (host.game() == GoldBoxGame::death_knights_of_krynn && rules.plays_original_records())
    {
        // The eleventh entry of Death Knights' HealMenu (temple.pas, case 10).
        offerings.push_back({opengold::rules::TempleService::restoration, 0});
    }
    for (const auto &site : temples_)
    {
        if (host.standing_at(site.archive, site.record, site.markers))
        {
            offerings = site.offerings;
        }
    }
    // Resurrection is for Easy and Normal only, and none under rules that
    // have no such service (the original's).
    std::erase_if(offerings,
                  [&](const auto &offering)
                  {
                      return !rules.offers_temple_service(offering.service) ||
                             (offering.service == opengold::rules::TempleService::resurrection &&
                              host.played_difficulty() > opengold::Difficulty::normal);
                  });
    // Secret's HealMenu takes no money. Daggerford's released Eldath
    // priests also waive every donation (ECL1:39, rescue flag 265h).
    const bool freed_eldath = host.game() == GoldBoxGame::treasures_of_the_savage_frontier &&
                              host.screen().area_id == 39 &&
                              host.script_machine().variable(EclAddress{0x265}) != 0;
    if (host.game() == GoldBoxGame::secret_of_the_silver_blades ||
        host.game() == GoldBoxGame::death_knights_of_krynn ||
        host.game() == GoldBoxGame::dark_queen_of_krynn || freed_eldath)
    {
        for (auto &offering : offerings)
        {
            offering.price_gp = 0;
        }
    }
    temple_visit_ = TempleVisit{request, std::move(offerings), {}, 0, {}};
    show_temple(host, {});
}

void TempleService::show_temple(TownServiceHost &host, std::vector<Message> notice)
{
    using opengold::rules::TempleService;
    auto &visit = *temple_visit_;
    auto dialogue = std::move(notice);
    std::vector<Message> choices;
    visit.choices.clear();
    const auto add = [&](Message label, TempleChoice choice)
    {
        choices.push_back(std::move(label));
        visit.choices.push_back(std::move(choice));
    };
    const auto spell = [](const opengold::TempleOffering &offering)
    {
        return opengold::rules::MessageArgument{
            "spell", std::string(opengold::temple_service_info(offering.service).name), true};
    };
    if (visit.asking_anyway)
    {
        dialogue.push_back(
            {"Raise Dead cannot help {name}. Try anyway?",
             {{"name", host.campaign()->member(visit.member).character.sheet().name}}});
        add({"Yes", {}}, {TempleChoice::Kind::try_anyway, visit.member, *visit.chosen});
        add({"No", {}}, {TempleChoice::Kind::back});
    }
    else if (visit.member)
    {
        const auto &offering = *visit.chosen;
        dialogue.push_back({temple_price_texts(host.game()).cast_offer,
                            {spell(offering),
                             {"name", host.campaign()->member(visit.member).character.sheet().name},
                             {"fee", amount(offering.price_gp)}}});
        add({"Pay", {}}, {TempleChoice::Kind::confirm, visit.member, offering});
        add({"Back", {}}, {TempleChoice::Kind::back});
    }
    else if (visit.chosen)
    {
        const auto &offering = *visit.chosen;
        if (dialogue.empty())
        {
            dialogue.push_back({"Choose who receives {spell}.", {spell(offering)}});
        }
        for (const auto id : host.campaign()->state().slots)
        {
            if (!id)
            {
                continue;
            }
            const auto name = host.campaign()->member(id).character.sheet().name;
            if (host.campaign()->temple_service_helps(id, offering.service))
            {
                add({"{name}", {{"name", name}}}, {TempleChoice::Kind::member, id, offering});
            }
            else if (offers_ineffective_raise(host, offering.service))
            {
                add({"{name}", {{"name", name}}},
                    {TempleChoice::Kind::ineffective_member, id, offering});
            }
            else if (offering.service == TempleService::raise_dead &&
                     host.campaign()->temple_service_helps(id, TempleService::resurrection))
            {
                add({"{name} (beyond Raise Dead)", {{"name", name}}},
                    {TempleChoice::Kind::beyond_raising, id, offering});
            }
        }
        add({"Back", {}}, {TempleChoice::Kind::back});
    }
    else
    {
        if (dialogue.empty())
        {
            dialogue.push_back({"The clerics will cast these spells for the party.", {}});
        }
        for (const auto &offering : visit.offerings)
        {
            add({temple_price_texts(host.game()).service_label,
                 {spell(offering), {"fee", amount(offering.price_gp)}}},
                {TempleChoice::Kind::service, 0, offering});
        }
        if (host.campaign()->rule_module().offers_temple_repair())
        {
            add({"Repair", {}}, {TempleChoice::Kind::repair});
        }
        // These native temple menus dispatch Appraise in addition to the shop command.
        if (host.game() == GoldBoxGame::gateway_to_the_savage_frontier ||
            (host.campaign()->rule_module().plays_original_records() &&
             (pool_appraisal_table(host.game()) || host.game() == GoldBoxGame::secret_of_the_silver_blades ||
              host.game() == GoldBoxGame::champions_of_krynn || host.game() == GoldBoxGame::death_knights_of_krynn)))
        {
            add({"Appraise gems and jewelry", {}}, {TempleChoice::Kind::appraise});
        }
        add({"Leave", {}}, {TempleChoice::Kind::leave});
    }
    host.show_host_menu(std::move(dialogue), std::move(choices));
}

bool TempleService::appraisal_chosen(std::size_t choice) const
{
    return temple_visit_ && choice < temple_visit_->choices.size() &&
           temple_visit_->choices[choice].kind == TempleChoice::Kind::appraise;
}

void TempleService::show_again(TownServiceHost &host)
{
    show_temple(host, {});
}

bool TempleService::choose_at_temple(TownServiceHost &host, std::size_t choice)
{
    auto &visit = *temple_visit_;
    const auto picked = visit.choices.at(choice);
    const auto name = picked.member ? host.campaign()->member(picked.member).character.sheet().name
                                    : std::string{};
    const opengold::rules::MessageArgument spell{
        "spell", std::string(opengold::temple_service_info(picked.offering.service).name), true};
    switch (picked.kind)
    {
    case TempleChoice::Kind::leave:
    {
        auto reply = host.character_reply(host.selected_character());
        reply.writes.push_back({host.game_cell(ecl_temple_service), 0});
        if (!host.script_machine().resume_host(visit.request, reply))
        {
            throw EclError("Temple reply rejected");
        }
        temple_visit_.reset();
        host.screen().host_dialogue.clear();
        host.screen().host_choices.clear();
        host.screen().choices.clear();
        host.screen().dialogue.clear();
        host.screen().phase = TourPhase::running;
        ++host.screen().revision;
        return true;
    }
    case TempleChoice::Kind::back:
        visit.asking_anyway = false;
        if (visit.member)
        {
            visit.member = 0;
        }
        else
        {
            visit.chosen.reset();
        }
        show_temple(host, {});
        return true;
    case TempleChoice::Kind::service:
    {
        const auto slots = host.campaign()->state().slots;
        const bool needed = std::any_of(
            slots.begin(), slots.end(),
            [&](opengold::MemberId id)
            {
                return id &&
                       (host.campaign()->temple_service_helps(id, picked.offering.service) ||
                        (picked.offering.service == opengold::rules::TempleService::raise_dead &&
                         host.campaign()->temple_service_helps(
                             id, opengold::rules::TempleService::resurrection)));
            });
        if (!needed && !offers_ineffective_raise(host, picked.offering.service))
        {
            show_temple(host, {{"No one in the party needs {spell}.", {spell}}});
            return true;
        }
        visit.chosen = picked.offering;
        show_temple(host, {});
        return true;
    }
    case TempleChoice::Kind::repair:
        host.campaign()->repair_at_temple();
        show_temple(host, {});
        return true;
    case TempleChoice::Kind::beyond_raising:
        show_temple(host,
                    {{"Raise Dead cannot bring back {name}, who has been dead too long or is dust.",
                      {{"name", name}}}});
        return true;
    case TempleChoice::Kind::ineffective_member:
        visit.member = picked.member;
        visit.asking_anyway = true;
        show_temple(host, {});
        return true;
    case TempleChoice::Kind::try_anyway:
        visit.asking_anyway = false;
        if (!picked.offering.price_gp)
        {
            visit.member = 0;
            visit.chosen.reset();
            show_temple(host, {{"Raise Dead has no effect on {name}.", {{"name", name}}}});
            return true;
        }
        [[fallthrough]];
    case TempleChoice::Kind::member:
        if (host.campaign()->purse_gold() < picked.offering.price_gp)
        {
            visit.member = 0;
            show_temple(host, {{temple_price_texts(host.game()).cannot_pay,
                                {{"fee", amount(picked.offering.price_gp)}}}});
            return true;
        }
        visit.member = picked.member;
        show_temple(host, {});
        return true;
    case TempleChoice::Kind::appraise:
        // The tour's AppraisalService serves it (appraisal_chosen).
        return false;
    case TempleChoice::Kind::confirm:
        if (offers_ineffective_raise(host, picked.offering.service) &&
            !host.campaign()->temple_service_helps(picked.member, picked.offering.service))
        {
            auto &party = *host.campaign();
            if (party.purse_gold() < picked.offering.price_gp)
            {
                visit.member = 0;
                show_temple(host, {{temple_price_texts(host.game()).cannot_pay,
                                    {{"fee", amount(picked.offering.price_gp)}}}});
                return true;
            }
            party.set_wealth(
                pay_gold(party.state().wealth, picked.offering.price_gp, party.coin_rates()).purse);
            visit.member = 0;
            visit.chosen.reset();
            show_temple(host, {{"Raise Dead has no effect on {name}.", {{"name", name}}}});
            return true;
        }
        if (picked.offering.service == opengold::rules::TempleService::stone_to_flesh &&
            host.campaign()->stone_to_flesh_blocked(picked.member))
        {
            host.campaign()->temple_service(picked.member, picked.offering.service,
                                            picked.offering.price_gp);
            visit.member = 0;
            visit.chosen.reset();
            show_temple(host, {{"The spell has no effect on {name}.", {{"name", name}}}});
            return true;
        }
        host.campaign()->temple_service(picked.member, picked.offering.service,
                                        picked.offering.price_gp);
        visit.member = 0;
        visit.chosen.reset();
        show_temple(host, {{"The clerics cast {spell} on {name}.", {spell, {"name", name}}}});
        return true;
    }
    return false;
}

} // namespace opengold::por
