// Gateway to the Savage Frontier's campaign (docs/PROJECT-REFERENCE.md): its
// opening plays on the real files when Gateway's folder is found
// (installed_games.h).
#include "opengold/campaign_party.h"
#include "opengold/campaign_session.h"
#include "opengold/character_creator.h"
#include "opengold/coin_purse.h"
#include "opengold/combat_demo.h"
#include "opengold/ecl.h"
#include "opengold/ecl_machine.h"
#include "opengold/game_census.h"
#include "opengold/original.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "opengold/pool_radiance.h"
#include "opengold/overland.h"
#include "opengold/por_sound.h"
#include "installed_games.h"
#include "original_creation_support.h"
#include "test_support.h"
#include "tour_access.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
using opengold::GoldBoxGame;
using opengold::por::ExplorationCommand;
using opengold::por::TourPhase;
using opengold::test::check;

constexpr auto gateway_game = GoldBoxGame::gateway_to_the_savage_frontier;

std::filesystem::path gateway_folder()
{
    return opengold::test::installed_game_folder(gateway_game);
}

// A script of Gateway whose five entries run body, which is followed by EXIT.
std::shared_ptr<const opengold::por::EclProgram> script(std::vector<std::uint8_t> body)
{
    const auto start =
        static_cast<std::uint16_t>(opengold::por::ecl_memory(gateway_game).origin + 5 * 4);
    std::vector<std::uint8_t> record{0, 0};
    for (int entry = 0; entry < 5; ++entry)
    {
        record.insert(record.end(), {0x01, 0x01, static_cast<std::uint8_t>(start & 0xff),
                                     static_cast<std::uint8_t>(start >> 8)});
    }
    record.insert(record.end(), body.begin(), body.end());
    record.push_back(0x00);
    return std::make_shared<const opengold::por::EclProgram>(
        opengold::por::EclProgram::decode(record, "prompt", gateway_game));
}

// CALL 880Ah waits for Enter; CALL 880Dh asks Yes or No, stores the answer
// (Yes 0, No 1) in 7F79h and compares it with 1 (Gateway's EclCall).
void the_engine_prompts_are_menus()
{
    using opengold::por::EclAddress;
    using opengold::por::EclMachine;
    using opengold::por::EclState;
    const EclAddress answer{0x7F79}, said_no{0x7F7A};
    // CALL 880Dh; IF =; SAVE 7 to 7F7Ah.
    const std::vector<std::uint8_t> ask{0x2D, 0x02, 0x0C, 0x08, 0x16, 0x09,
                                        0x00, 0x07, 0x01, 0x7A, 0x7F};
    for (const std::size_t choice : {0U, 1U})
    {
        EclMachine machine(script(ask));
        machine.bind_variable(answer, 9);
        machine.bind_variable(said_no, 0);
        check(machine.start(4), "The script starts");
        const auto asked = machine.run();
        check(asked.state == EclState::waiting && asked.request &&
                  asked.request->choices == std::vector<std::string>{"YES", "NO"},
              "880Dh asks Yes or No");
        check(machine.resume(asked.request->id, choice), "The player answers");
        check(machine.run().state == EclState::completed, "The script goes on to its end");
        check(machine.variable(answer) == choice, "The answer is stored in 7F79h");
        check(machine.variable(said_no) == (choice == 1 ? 7 : 0),
              "No compares equal with 1, Yes does not");
    }
    EclMachine machine(script({0x2D, 0x02, 0x09, 0x08}));
    check(machine.start(4), "The script starts");
    const auto waiting = machine.run();
    check(waiting.state == EclState::waiting && waiting.request &&
              waiting.request->choices.size() == 1,
          "880Ah waits for Enter");
    check(machine.resume(waiting.request->id, 0) && machine.run().state == EclState::completed,
          "Enter goes on");
}

// CALL 8810h is one of Gateway's engine routines, run by the host: it changes
// the current character's coins up into larger ones, at the original's ten
// copper a silver, ten silver an electrum, two electrum a gold and five gold
// a platinum (Money.ConvertMoney(3)). The purse is worth what it was.
void coins_change_up_into_larger_ones()
{
    check(opengold::por::ecl_engine_routines(gateway_game).contains(0x080F),
          "CALL 8810h (address 080Fh) is an engine routine the host runs");
    const opengold::CoinRates original{{1, 10, 100, 200, 1000}};
    const opengold::Purse purse{25, 13, 3, 11, 0, 4, 2};
    const auto changed = opengold::change_coins_up(purse, original);
    check(changed == opengold::Purse{5, 5, 0, 3, 2, 4, 2},
          "Copper to silver, silver to electrum, electrum to gold, gold to platinum");
    check(opengold::gold_value(changed, original) == opengold::gold_value(purse, original),
          "The purse is worth what it was");
}

// The overland's pre-step script reads its barrier cache immediately after
// a map refresh. A stale town barrier must not block the boat's first step.
void map_refreshes_update_the_movement_barrier()
{
    using namespace opengold::por;
    for (const unsigned routine : {0x2E10U, 0xC01AU, 0xC01EU})
    {
        GeoMap map;
        map.cells[0].walls[0] = 1;
        map.cells[0].doors[0] = 1;
        map.cells[15 * 16].walls[0] = 1;
        map.cells[15 * 16].doors[0] = 3;
        const std::vector<std::uint8_t> body{9,
                                             0,
                                             0,
                                             1,
                                             0xE6,
                                             0x4B, // SAVE 0 to the in-dungeon cell.
                                             0x2D,
                                             2,
                                             static_cast<std::uint8_t>(routine & 255),
                                             static_cast<std::uint8_t>(routine >> 8)};
        RolfTourSession session(std::move(map), script(body), {}, 0x8014, {},
                                std::make_shared<PhlanResources>());
        for (unsigned n = 0; n < 50 && session.snapshot().phase == TourPhase::running; ++n)
        {
            session.advance(1.0);
        }
        check(session.snapshot().phase == TourPhase::completed,
              "The map refresh completes without a player turn");
        const auto barrier =
            opengold::test::TourAccess::machine(session).variable(EclAddress{0x4CF6});
        check(barrier == (routine == 0xC01E ? 3 : 1),
              "The refreshed map's actual barrier is available before the next step");
    }
}

// A party of six fighters made under Gateway's rules, for the events that
// need one.
std::shared_ptr<opengold::CampaignParty> gateway_party(const std::filesystem::path &folder)
{
    const auto content = opengold::load_original_content(folder, gateway_game);
    const std::shared_ptr<const opengold::rules::CharacterRules> creation =
        opengold::original::character_rules(opengold::original::default_aging, gateway_game);
    auto party = std::make_shared<opengold::CampaignParty>(
        opengold::original::rules_module(content), creation);
    for (unsigned n = 0; n < 6; ++n)
    {
        opengold::CharacterCreator creator(creation, 90 + n);
        creator.select(opengold::rules::CreationField::race, "human");
        creator.select(opengold::rules::CreationField::character_class, "fighter");
        creator.name("fighter " + std::to_string(n + 1));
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
    return party;
}

// A Gateway party of the given classes, humans made under its rules, that has
// played the opening to the inn's room in Yartar.
struct GatewayTown
{
    opengold::por::RolfTourSession session;
    std::shared_ptr<opengold::CampaignParty> party;
};

// Plays on while the session runs, pressing Enter on each screen and
// beating each fight, until it waits for the party to move.
void play_on(GatewayTown &town)
{
    auto &session = town.session;
    for (int step = 0; step < 400; ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (snapshot.phase == TourPhase::awaiting_continue)
        {
            check(session.choose(snapshot.continue_ticket, 0), "The screen goes on");
        }
        else if (snapshot.phase == TourPhase::combat && session.monster_picture())
        {
            (void)session.start_encounter();
        }
        else if (snapshot.phase == TourPhase::combat && session.pending_encounter())
        {
            opengold::rules::Snapshot won;
            won.identity = town.party->identity();
            won.outcome = opengold::rules::Outcome::victory;
            for (const auto id : town.party->state().slots)
            {
                if (id)
                {
                    opengold::rules::CombatantView member;
                    member.id = id;
                    member.side = opengold::rules::Side::party;
                    member.hit_points = town.party->member(id).vitals.hit_points;
                    member.persistent = town.party->member(id).vitals;
                    won.combatants.push_back(member);
                }
            }
            for (const auto &enemy : session.pending_encounter()->enemies)
            {
                opengold::rules::CombatantView beaten;
                beaten.id = enemy.id;
                beaten.side = opengold::rules::Side::opposition;
                beaten.dead = true;
                won.combatants.push_back(beaten);
            }
            check(session.resolve_combat(won), "The fight is won");
        }
        else
        {
            return;
        }
    }
    throw std::runtime_error("The event does not end: " + session.snapshot().dialogue);
}

std::optional<GatewayTown> gateway_town(const std::vector<std::string> &classes)
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        return std::nullopt;
    }
    const std::shared_ptr<const opengold::rules::CharacterRules> creation =
        opengold::original::character_rules(opengold::original::default_aging, gateway_game);
    GatewayTown town{
        opengold::load_campaign(folder, gateway_game),
        std::make_shared<opengold::CampaignParty>(
            opengold::original::rules_module(opengold::load_original_content(folder, gateway_game)),
            creation)};
    for (const auto &klass : classes)
    {
        opengold::CharacterCreator creator(
            creation, 70 + static_cast<unsigned>(town.party->state().roster.size()));
        creator.select(opengold::rules::CreationField::race, "human");
        creator.select(opengold::rules::CreationField::character_class, klass);
        creator.name(klass + " " + std::to_string(town.party->state().roster.size() + 1));
        opengold::test::walk_original_creation(creator);
        (void)town.party->add_pc(creator.create_character());
    }
    town.session.campaign_party(town.party);
    play_on(town);
    check(town.session.can_leave(), "The opening ends in Yartar");
    return town;
}

// The party member named `name`, if it is in the party.
opengold::MemberId member_named(const opengold::CampaignParty &party, std::string_view name)
{
    for (const auto id : party.state().slots)
    {
        if (id && party.member(id).character.sheet().name == name)
        {
            return id;
        }
    }
    return {};
}

// The value the record of the member at `slot` holds at `offset` (from 7C00h).
std::uint16_t record_cell(const GatewayTown &town, opengold::PartySlot slot, std::uint16_t offset)
{
    const auto reply = opengold::test::TourAccess::character_reply(town.session, slot);
    const opengold::por::EclAddress address{static_cast<std::uint16_t>(0x7C00 + offset)};
    for (const auto &write : reply.writes)
    {
        if (write.address == address)
        {
            return write.value;
        }
    }
    throw std::runtime_error("The record has no cell " + std::to_string(offset));
}

// Gives `id` Hit Points `hit_points` (0: unconscious), as a fight leaves it.
void set_hit_points(opengold::CampaignParty &party, opengold::MemberId id, int hit_points)
{
    auto changed = party.checkpoint();
    for (auto &member : changed.roster)
    {
        if (member.id == id)
        {
            member.vitals.hit_points = hit_points;
        }
    }
    party.restore(std::move(changed));
}

// The record a Gateway script reads (eclmenu.pas, SpecialReadZ1) holds the
// eight thief skills from A5h (Find/Remove Traps at A7h, which every map's
// search for secret passages rolls, ECL2:1 0x9C25), the class levels from
// C9h (a thief's at CBh, which the Kraken cell's grating asks, ECL2:2
// 0x879F), and its status at 100h: 1 for a member who can act, 80h for one
// who is down.
void the_record_holds_skills_levels_and_status()
{
    auto town = gateway_town({"fighter", "thief"});
    if (!town)
    {
        std::cout << "Gateway's files are not here; its records are not read.\n";
        return;
    }
    const opengold::PartySlot thief_slot{1};
    const auto thief = town->party->state().slots[thief_slot.index];
    const auto &numbers = *town->party->member(thief).character.sheet().original;
    for (std::uint16_t skill = 0; skill < 8; ++skill)
    {
        check(record_cell(*town, thief_slot, static_cast<std::uint16_t>(0xA5 + skill)) ==
                  std::max(numbers.thief_skills[skill], 0),
              "The record holds the thief's skill " + std::to_string(skill));
    }
    check(record_cell(*town, thief_slot, 0xA7) > 0, "The thief can find traps");
    constexpr auto thief_class = static_cast<std::size_t>(opengold::original::ClassSlot::thief);
    check(record_cell(*town, thief_slot, 0xCB) == numbers.class_levels[thief_class] &&
              record_cell(*town, thief_slot, 0xCB) > 0 &&
              record_cell(*town, opengold::PartySlot{0}, 0xCB) == 0,
          "CBh holds the thief's level, and only a thief's");
    check(record_cell(*town, thief_slot, 0x100) == 1, "A member who can act has status 1");
    set_hit_points(*town->party, thief, 0);
    check(record_cell(*town, thief_slot, 0x100) == 0x80, "An unconscious member has status 80h");
}

// Krevish joins as his record stands (AddCreatureToParty), with its 3,005
// experience, and is the current character (AddCharToParty). A party of
// four player characters has him fifth in its list though he stands in the
// first companion's place: the scripts' scan of the party for his name
// (ECL2:1 0x9D1E) finds him, and once he is down after the thugs' fight
// (0x97F4) he leaves the party (0x9D5F).
void krevish_is_found_and_leaves_when_down()
{
    auto town = gateway_town({"fighter", "thief", "cleric", "fighter"});
    if (!town)
    {
        std::cout << "Gateway's files are not here; Krevish does not join.\n";
        return;
    }
    using opengold::test::TourAccess;
    TourAccess::run_from(town->session, 1, 0x9A23);
    play_on(*town);
    const auto krevish = member_named(*town->party, "Krevish");
    check(krevish != opengold::MemberId{}, "Krevish joins: " + town->session.snapshot().dialogue);
    check(town->party->state().slots[6] == krevish, "Krevish takes the first companion's place");
    check(town->party->member(krevish).experience == 3005,
          "Krevish joins with his record's experience: " +
              std::to_string(town->party->member(krevish).experience));
    check(TourAccess::selected_character(town->session).index == 6,
          "Krevish is the current character");
    set_hit_points(*town->party, krevish, 0);
    // The fight's event starts with his record as he left the fight.
    TourAccess::reload_selected_record(town->session);
    TourAccess::run_from(town->session, 1, 0x97F4);
    play_on(*town);
    check(member_named(*town->party, "Krevish") == opengold::MemberId{},
          "Krevish, down after the fight, leaves the party");
    check(town->party->state().roster.size() == 5 &&
              std::ranges::count_if(town->party->state().slots,
                                    [](opengold::MemberId id)
                                    {
                                        return id != opengold::MemberId{};
                                    }) == 4,
          "The four player characters stay");
}

// After a won fight each companion who is up takes its record's shares of
// the coins first (postcbt.pas, NpcTreasureShare), scaled by the leader's
// Charisma: Krevish joins in the thugs' fight in Yartar (ECL2:1 0x942F) and
// takes his share of what they carried.
void krevish_takes_a_share_of_the_coins()
{
    auto town = gateway_town({"fighter", "fighter", "fighter", "fighter"});
    if (!town)
    {
        std::cout << "Gateway's files are not here; Krevish takes no share.\n";
        return;
    }
    opengold::test::TourAccess::run_from(town->session, 1, 0x942F);
    play_on(*town);
    const auto &snapshot = town->session.snapshot();
    check(member_named(*town->party, "Krevish") != opengold::MemberId{} &&
              snapshot.dialogue.find("Krevish takes ") != std::string::npos,
          "Krevish takes his share of the thugs' coins: " + snapshot.dialogue);
}

// Gateway's camp offers Fix (camp.pas, CampFixMenu): the party rests while
// its cleric's cure slots heal the wounded, and a party that has nothing to
// fix is told so. A stoned member's lost Hit Points are not counted, for the
// Fix cannot heal them (the original rested four times for them).
void the_camp_fixes_the_party()
{
    auto town = gateway_town({"cleric", "fighter"});
    if (!town)
    {
        std::cout << "Gateway's files are not here; its camp's Fix is not played.\n";
        return;
    }
    auto &session = town->session;
    auto &party = *town->party;
    opengold::test::TourAccess::set_variable(
        session,
        opengold::por::game_address(opengold::por::ecl_rest_interruption_chance, gateway_game), 0);
    check(session.camp_offers_fix(), "Gateway's camp offers Fix");
    const auto settle = [&session]
    {
        for (int step = 0; step < 50 && session.snapshot().phase == TourPhase::running; ++step)
        {
            session.advance(1.0);
        }
    };
    check(session.camp_fix(), "The Fix begins");
    settle();
    check(session.snapshot().dialogue.find("The party has nothing to fix.") != std::string::npos,
          "A party missing no Hit Points has nothing to fix: " + session.snapshot().dialogue);
    const auto fighter = party.state().slots[1];
    set_hit_points(party, fighter, 1);
    const auto minutes_before = party.state().time_minutes;
    check(session.camp_fix(), "The Fix begins again");
    settle();
    check(party.member(fighter).vitals.hit_points > 1,
          "The cleric's cure slots heal the fighter: " + session.snapshot().dialogue);
    check(party.state().time_minutes > minutes_before, "The Fix takes time");

    auto stoned = party.checkpoint();
    for (auto &member : stoned.roster)
    {
        if (member.id == fighter)
        {
            member.vitals.hit_points = 1;
            member.vitals.description = std::string(opengold::original::stoned_description);
        }
    }
    party.restore(std::move(stoned));
    const auto minutes_stoned = party.state().time_minutes;
    check(session.camp_fix(), "The Fix begins with the fighter stone");
    settle();
    check(session.snapshot().dialogue.find("The party has nothing to fix.") != std::string::npos &&
              party.state().time_minutes == minutes_stoned,
          "A stoned member's lost Hit Points leave nothing to fix: " + session.snapshot().dialogue);
}

// Gateway's camp names the Ring of Reversal (cell 4C21h) and the statuettes
// the party holds (4C27h, a bit each), and once the mission is done (4D02h)
// says so instead (camp.pas, CampMainMenu).
void the_camp_names_the_quest_items()
{
    auto town = gateway_town({"fighter"});
    if (!town)
    {
        std::cout << "Gateway's files are not here; its camp names nothing.\n";
        return;
    }
    using opengold::por::EclAddress;
    using opengold::test::TourAccess;
    auto &session = town->session;
    auto quest = session.gateway_camp_quest();
    check(!quest.mission_complete && !quest.ring_of_reversal && quest.statuettes == 0,
          "A new party holds none of the quest items");
    TourAccess::set_variable(session, EclAddress{0x4C21}, 1);
    TourAccess::set_variable(session, EclAddress{0x4C27}, 0x05);
    quest = session.gateway_camp_quest();
    check(quest.ring_of_reversal && quest.statuettes == 0x05 && !quest.mission_complete,
          "The camp names the ring and the east's and the north's statuettes");
    TourAccess::set_variable(session, EclAddress{0x4D02}, 1);
    check(session.gateway_camp_quest().mission_complete, "The camp says the mission is done");
}

// The party of gateway_party past the opening, in the inn's room at Yartar,
// with `gold`, `gems` and `jewelry` in its purse before the scripts read it.
// Set up where it stays: the session is not moved once it plays.
struct GatewayFixture
{
    std::shared_ptr<opengold::CampaignParty> party;
    opengold::por::RolfTourSession session;
};

std::unique_ptr<GatewayFixture> gateway_fixture(const std::filesystem::path &folder,
                                                std::uint32_t gold = 0, std::uint32_t gems = 0,
                                                std::uint32_t jewelry = 0)
{
    auto party = gateway_party(folder);
    auto wealth = party->state().wealth;
    opengold::coins(wealth, opengold::Coin::gold) += gold;
    opengold::coins(wealth, opengold::Coin::gems) += gems;
    opengold::coins(wealth, opengold::Coin::jewelry) += jewelry;
    party->set_wealth(wealth);
    auto fixture = std::make_unique<GatewayFixture>(
        GatewayFixture{party, opengold::load_campaign(folder, gateway_game)});
    auto &session = fixture->session;
    session.campaign_party(party);
    for (int step = 0; step < 50 && session.snapshot().phase != TourPhase::completed; ++step)
    {
        const auto &opening = session.snapshot();
        if (opening.phase == TourPhase::awaiting_continue)
        {
            (void)session.choose(opening.continue_ticket, 0);
            continue;
        }
        session.advance(1.0);
    }
    check(session.can_leave(), "The Gateway fixture's opening ends");
    return fixture;
}

// Runs the script on, past its words and piles, until it asks, fights, shops
// or ends; what it told on the way.
std::string run_script_on(opengold::por::RolfTourSession &session)
{
    std::string told;
    for (int step = 0; step < 200; ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (snapshot.phase == TourPhase::awaiting_continue && snapshot.choices.size() == 1)
        {
            told += snapshot.dialogue + "\n";
            check(session.choose(snapshot.continue_ticket, 0), "The words go on");
        }
        else if (snapshot.phase == TourPhase::treasure)
        {
            check(session.leave_treasure(snapshot.continue_ticket), "The party leaves the pile");
        }
        else
        {
            break;
        }
    }
    return told + session.snapshot().dialogue;
}

// An item of Gateway's type 70 (a jug, necklace, gem or ore) named by one word.
opengold::por::Equipment type_70_item(std::uint8_t word, std::string name)
{
    opengold::por::Equipment item;
    item.stored.type = 70;
    item.stored.name_components = {0, 0, word};
    item.stored.weight = 1;
    item.decoded_name = std::move(name);
    return item;
}

// Whether the member carries an item named `name`.
bool carries(const opengold::CampaignParty &party, opengold::MemberId id, std::string_view name)
{
    const auto items = party.member(id).character.inventory().items();
    return std::ranges::any_of(items,
                               [name](const auto &item)
                               {
                                   return item.name == name;
                               });
}

// Gateway's FIND ITEM and DESTROY ITEMS name an item by its type and its three
// name words (eclvm.pas EclFindMatchingItem, EclTakeItem). Lhyssich asks for
// meteorite ore, type 70 like a kept gem (ECL3:6 0x889F): a gem is not the
// ore, and when the ore is brought DESTROY ITEMS takes the ore alone.
void find_item_asks_for_the_name_words()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; FIND ITEM is not tried.\n";
        return;
    }
    for (const bool ore : {false, true})
    {
        auto fixture = gateway_fixture(folder);
        auto &party = *fixture->party;
        const auto first = party.state().slots[0], second = party.state().slots[1];
        party.take_item(first, type_70_item(101, "Gem"));
        if (ore)
        {
            party.take_item(second, type_70_item(251, "Meteorite Ore"));
        }
        opengold::test::TourAccess::run_from(fixture->session, 6, 0x889F);
        const auto told = run_script_on(fixture->session);
        if (!ore)
        {
            check(told.find("IF YOU BROUGHT ME THE ORE OF A METEORITE") != std::string::npos,
                  "A gem is not the meteorite ore: " + told.substr(0, 120));
            check(carries(party, first, "Gem"), "Asking takes nothing");
            continue;
        }
        check(told.find("YOU DID IT AFTER ALL") != std::string::npos,
              "The ore is found: " + told.substr(0, 120));
        check(!carries(party, second, "Meteorite Ore") && carries(party, first, "Gem"),
              "DESTROY ITEMS takes the ore and leaves the gem");
    }
}

// Gateway's plain items are named by its own words, as its charhlp.pas
// PrintItemString names every item: Yartar's weapon shop list (ITEM2 5) has
// the staff sling, Gateway's type 101, which Pool of Radiance never named.
// TREASURE puts each item at the head of the list (eclvm.pas EclTreasure), so
// a shop shows its list last item first: Tuern's weapon shop (ECL4:10 0x8820,
// ITEM4 5) shows the battle axe first and the staff sling last. Lars Noneck
// asks twice the value (price level 32, cell 7F6Dh), and an item worth
// nothing, the sling, is worth 1 gp first (shop.pas).
void shops_name_order_and_price_their_items()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its shops are not visited.\n";
        return;
    }
    auto fixture = gateway_fixture(folder, 10000);
    auto &session = fixture->session;
    std::string shown;
    bool staff_sling = false;
    for (const auto &item : opengold::test::TourAccess::item_list(session, 1, 5))
    {
        shown += item.label() + "; ";
        check(!item.label().starts_with("Item type"),
              "A plain item is named by Gateway's words: " + shown);
        staff_sling = staff_sling || item.label() == "Staff Sling";
    }
    check(staff_sling, "Yartar's weapon list sells the staff sling: " + shown);
    opengold::test::TourAccess::run_from(session, 10, 0x8820);
    (void)run_script_on(session);
    check(session.snapshot().phase == TourPhase::shopping && !session.shop_stock().empty(),
          "Lars Noneck's shop opens: " + session.snapshot().diagnostic);
    const auto &stock = session.shop_stock();
    check(stock.front().label() == "Battle Axe" && stock.back().label() == "Staff Sling",
          "The shop shows its list last item first: " + stock.front().label() + " ... " +
              stock.back().label());
    check(session.script_variable(opengold::por::EclAddress{0x7F6D}) == 32,
          "Lars Noneck's price level is 32");
    bool sling = false;
    for (std::size_t at = 0; at < stock.size(); ++at)
    {
        const std::uint32_t value = std::max<std::uint32_t>(stock[at].stored.value, 1);
        check(session.shop_price(at) == value * 2,
              "Level 32 asks twice the value: " + stock[at].label() + " " +
                  std::to_string(session.shop_price(at)));
        if (stock[at].label() == "Sling")
        {
            sling = true;
            check(session.shop_price(at) == 2, "A sling worth nothing asks 2 gp");
        }
    }
    check(sling, "The shop sells a sling");
}

// Gateway's monsters never leave their boulders or the manticore's tail
// spines after a fight (postcbt.pas DetermineLootExp skips types 87 to 89 and
// 98).
void boulders_are_not_loot()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its loot is not checked.\n";
        return;
    }
    const auto session = opengold::load_campaign(folder, gateway_game);
    const std::vector<std::uint8_t> thrown{87, 88, 89, 98};
    const auto loot = opengold::test::TourAccess::loot_of_creatures_carrying(session, thrown);
    check(!loot.empty(), "Some of Gateway's monsters carry boulders or spines");
    for (const auto &left : loot)
    {
        for (const auto &item : left.items)
        {
            check(std::ranges::find(thrown, item.stored.type) == thrown.end(),
                  "A fight leaves no boulder or spines: " + item.label());
        }
    }
}

// Gateway's shops and temples appraise the party's gems and jewelry
// (money.pas AppraiseMenu): each is valued when it is appraised, then sold
// for a fifth of its value in platinum or kept by the buyer as an item named
// by the word "Gem" or "Jewelry", worth its value.
void shops_appraise_gems_and_jewelry()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; appraisal is not tried.\n";
        return;
    }
    auto fixture = gateway_fixture(folder, 10000, 2, 1);
    auto &session = fixture->session;
    auto &party = *fixture->party;
    opengold::test::TourAccess::run_from(session, 10, 0x8820);
    (void)run_script_on(session);
    check(session.snapshot().phase == TourPhase::shopping, "Lars Noneck's shop opens");
    check(session.appraises() && session.appraise_at_shop(session.snapshot().continue_ticket),
          "The shop appraises");
    const auto choose = [&session](const std::string &label)
    {
        const auto &snapshot = session.snapshot();
        const auto at = std::ranges::find(snapshot.choices, label);
        check(at != snapshot.choices.end(), "The menu offers " + label + ": " + snapshot.dialogue);
        check(session.choose(snapshot.continue_ticket,
                             static_cast<std::size_t>(at - snapshot.choices.begin())),
              "The party chooses " + label);
    };
    check(session.snapshot().dialogue.find("2 gems") != std::string::npos &&
              session.snapshot().dialogue.find("1 piece of jewelry") != std::string::npos,
          "The menu counts the gems and jewelry: " + session.snapshot().dialogue);
    choose("Appraise a gem");
    const std::string valued = session.snapshot().dialogue;
    const std::string_view lead = "The gem is valued at ";
    const auto at = valued.find(lead);
    check(at != std::string::npos, "The gem is valued: " + valued);
    const auto value = static_cast<unsigned>(std::stoul(valued.substr(at + lead.size())));
    check(value == 10 || value == 50 || value == 100 || value == 500 || value == 1000 ||
              value == 5000,
          "A gem is worth one of the table's values: " + std::to_string(value));
    const auto gold = opengold::coins(party.state().wealth, opengold::Coin::gold);
    choose("Sell for " + std::to_string(value) + " gp");
    check(opengold::coins(party.state().wealth, opengold::Coin::gold) == gold + value &&
              opengold::coins(party.state().wealth, opengold::Coin::gems) == 1,
          "The sale credits the displayed gold value");
    choose("Appraise a piece of jewelry");
    check(session.snapshot().dialogue.find("The jewelry is valued at ") != std::string::npos,
          "The jewelry is valued: " + session.snapshot().dialogue);
    choose("Keep");
    check(carries(party, party.selected(), "Jewelry") &&
              opengold::coins(party.state().wealth, opengold::Coin::jewelry) == 0,
          "The buyer keeps the jewelry as an item");
    choose("Back");
    check(session.snapshot().phase == TourPhase::shopping && !session.shop_stock().empty(),
          "Back returns to the shop");
}

// Gateway's temples appraise too (temple.pas, TempleMainMenu): the Temple of
// Tymora in Yartar (ECL2:1 0x8D21) offers Appraise beside its spells, and
// Back returns to the temple's menu.
void temples_appraise_gems()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; a temple's appraisal is not tried.\n";
        return;
    }
    auto fixture = gateway_fixture(folder, 0, 1);
    auto &session = fixture->session;
    auto &party = *fixture->party;
    opengold::test::TourAccess::run_from(session, 1, 0x8D21);
    (void)run_script_on(session);
    const auto choose = [&session](const std::string &label)
    {
        const auto &snapshot = session.snapshot();
        const auto at = std::ranges::find(snapshot.choices, label);
        check(at != snapshot.choices.end(), "The menu offers " + label + ": " + snapshot.dialogue);
        check(session.choose(snapshot.continue_ticket,
                             static_cast<std::size_t>(at - snapshot.choices.begin())),
              "The party chooses " + label);
    };
    choose("Appraise gems and jewelry");
    choose("Appraise a gem");
    const auto gold = opengold::coins(party.state().wealth, opengold::Coin::gold);
    const auto choices = session.snapshot().choices;
    check(!choices.empty() && choices.front().starts_with("Sell for "),
          "The gem may be sold: " + session.snapshot().dialogue);
    choose(choices.front());
    check(opengold::coins(party.state().wealth, opengold::Coin::gems) == 0 &&
              opengold::coins(party.state().wealth, opengold::Coin::gold) > gold,
          "The temple buys the gem");
    check(session.snapshot().dialogue.find("no gems or jewelry") != std::string::npos,
          "None are left: " + session.snapshot().dialogue);
    choose("Back");
    choose("Leave");
}

// Gateway's ending: script 28 of disk 6, which Ascore's last fight leads to,
// tells of the statuettes set in the altar and Vaalgamon's fall, then
// PROGRAM 8 (its WinGame) shows the closing words from the player's GAME.OVR,
// six screens ending "You have won.", as a win until the player goes on.
void the_ending_wins_the_game()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its ending is not played.\n";
        return;
    }
    auto session = opengold::load_campaign(folder, gateway_game);
    const auto &story = opengold::test::TourAccess::closing_story(session);
    check(story.size() == 6 && story.front().starts_with("The Ring of Reversal is placed atop") &&
              story[2].find("The massed forces that surround you") != std::string::npos &&
              story.back().ends_with("when the party marches by!"),
          "GAME.OVR holds the six screens of the closing words, their (More) left out");
    session.campaign_party(gateway_party(folder));
    // The opening plays to the inn's room first.
    for (int step = 0; step < 50 && session.snapshot().phase != TourPhase::completed; ++step)
    {
        const auto &opening = session.snapshot();
        if (opening.phase == TourPhase::awaiting_continue)
        {
            (void)session.choose(opening.continue_ticket, 0);
            continue;
        }
        session.advance(1.0);
    }
    opengold::test::TourAccess::enter_script(session, 28, 28,
                                             {8, 8, opengold::por::MapDirection::north});
    bool won = false;
    for (int step = 0; step < 400 && !won; ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
            continue;
        }
        if (snapshot.phase != TourPhase::awaiting_continue)
        {
            break;
        }
        won = snapshot.game_won;
        if (!won)
        {
            check(session.choose(snapshot.continue_ticket, 0), "The ending's words go on");
        }
    }
    const auto &snapshot = session.snapshot();
    check(won && snapshot.dialogue.starts_with(story.front()) &&
              snapshot.dialogue.ends_with("You have won."),
          "The ending shows the closing words and the win: " + snapshot.dialogue.substr(0, 80) +
              snapshot.diagnostic);
    check(session.choose(snapshot.continue_ticket, 0) && !session.snapshot().game_won,
          "The win is shown until the player goes on");
}

// The item words are in GAME.EXE: 255 slots of 21 bytes, as in the earlier
// games' START.EXE.
void the_item_words_are_in_the_game_program()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its item words are not read.\n";
        return;
    }
    std::ifstream program(folder / "GAME.EXE", std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(program), {}};
    const auto words = opengold::por::decode_item_words(
        opengold::por::unpack_sound_executable(bytes), gateway_game);
    check(words && words->size() == 256 && (*words)[1] == "Battle Axe" && (*words)[2] == "Hand Axe",
          "GAME.EXE names the item words");
}

// Gateway's monsters fight with the effects their records name, read by its
// own effect table (effhndlr.pas): the wild boar fights on while down (99),
// the Ascorian mummy is proof against paralysis and poison (111) and burned
// by holy water (117), the efreeti takes 1 less fire a die (113); and byte
// 331's bit 8 flags a ranger's foes: the giants, ettin, scrag and stone
// golem, not the ghoul (EffRangerDamageBonus). The game's options know its
// ghoul and stone golem by name.
void the_records_carry_their_effects()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its monsters' effects are not read.\n";
        return;
    }
    namespace original = opengold::original;
    const auto content = opengold::load_original_content(folder, gateway_game);
    const auto creature_at = [&content](int disk, int record) -> const original::Combatant &
    {
        return content.bestiary.at("MON" + std::to_string(disk) +
                                   "CHA.DAX:" + std::to_string(record));
    };
    const auto has = [](const original::Combatant &c, int code)
    {
        return std::ranges::any_of(c.effects,
                                   [code](const original::Effect &e)
                                   {
                                       return e.code == code;
                                   });
    };
    check(has(creature_at(6, 24), 99), "The wild boar fights on while down");
    check(has(creature_at(6, 91), 111) && has(creature_at(6, 91), 117),
          "The Ascorian mummy is proof against paralysis and poison, and holy water burns it");
    check(
        has(creature_at(4, 44), original::canonical_effect(219, GoldBoxGame::unlimited_adventures)),
        "The efreeti takes 1 less fire a die");
    const auto ranger_foe = [&creature_at](int disk, int record)
    {
        return (creature_at(disk, record).traits & original::trait::ranger_foe) != 0;
    };
    check(ranger_foe(4, 49) && ranger_foe(6, 51) && ranger_foe(6, 57) && ranger_foe(4, 69) &&
              ranger_foe(5, 85),
          "The fire and hill giants, ettin, scrag and stone golem are a ranger's foes");
    check(!ranger_foe(3, 14), "The ghoul is not");
    // Byte 331's other bits: 1 evil to Dispel Evil, 4 a dwarf's foe. The orc
    // carries neither, so a dwarf strikes it as any other (effhndlr.pas).
    check((creature_at(3, 12).traits & original::trait::dispel_evil) &&
              !(creature_at(2, 11).traits & original::trait::dispel_evil),
          "Dispel Evil takes the skeletal fighter by its flag, not the orc");
    check((creature_at(4, 49).kin & original::kin::dwarf_foe) &&
              !(creature_at(2, 11).kin & original::kin::dwarf_foe),
          "The fire giant is a dwarf's foe by its flag; the orc is not");
    check((creature_at(3, 14).traits & original::trait::gateway_ghoul) &&
              (creature_at(5, 85).traits & original::trait::gateway_stone_golem) &&
              !(creature_at(4, 71).traits & original::trait::gateway_stone_golem),
          "The options know the ghoul and the stone golem, not the margoyle");
}

// Gateway's fights on the overland are on grass from its GAME.EXE's terrains
// (its BuildWildernessArena): on rough ground (class 10h) a river, here with
// a ford, then trees and scattered features, every die rolling its least.
void overland_fights_are_on_grass()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its battlefield is not grown.\n";
        return;
    }
    std::ifstream program(folder / "GAME.EXE", std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(program), {}};
    const auto wilderness =
        opengold::por::gateway_wilderness(opengold::por::unpack_sound_executable(bytes));
    check(wilderness && wilderness->combat_tiles.size() == 66 &&
              wilderness->terrain_classes.size() == 32,
          "GAME.EXE holds 65 terrains and 32 grounds");
    const auto least = [](int count, int)
    {
        return count;
    };
    const auto field =
        opengold::por::gateway_wilderness_battlefield(wilderness->combat_tiles, 0x10, least);
    const auto &board = field.geometry;
    check(board.width == 50 && board.height == 25, "The field is 50 squares by 25");
    const auto tile = [&](int row, int column)
    {
        return field.tiles.at(static_cast<std::size_t>(row * board.width + column));
    };
    const auto terrain = [&](int row, int column)
    {
        return board.terrain.at(static_cast<std::size_t>(row * board.width + column));
    };
    using opengold::rules::Terrain;
    // The river starts at column 26 (34 less 5, back to a column 2 short of
    // a multiple of 7) and drifts a column a row.
    check(tile(0, 26) == 28 && terrain(0, 26) == Terrain::open, "The river can be waded");
    check(tile(0, 27) == 32 && tile(1, 27) == 28, "A ford crosses it, and it drifts east");
    // Its cbtacts.pas CombatMoveCreature charges each terrain's movement cost.
    const auto cost = [&](int row, int column)
    {
        return board.move_cost.at(static_cast<std::size_t>(row * board.width + column));
    };
    check(cost(0, 26) == 4 && cost(0, 27) == 1,
          "Wading the river costs 4 steps a square, the ford 1");
    check(tile(1, 0) == 10 && terrain(1, 0) == Terrain::obstacle, "A small tree stands in the way");
    check(tile(0, 0) == 16 && terrain(0, 0) == Terrain::open, "Features lie on the grass");
}

std::size_t colours(const opengold::Image &image)
{
    std::set<std::uint32_t> seen;
    for (std::size_t p = 0; p + 3 < image.rgba.size(); p += 4)
    {
        seen.insert(image.rgba[p] << 16 | image.rgba[p + 1] << 8 | image.rgba[p + 2]);
    }
    return seen.size();
}

// A new game runs script 1 of disk 2: over picture 5 the party's night of
// celebration in Yartar's tavern, each screen waiting for Enter (CALL 880Ah),
// then the morning's loss, in the inn's room at (1,10) facing north with the
// walls of Yartar's three large sets (LOAD PIECES 36, 31, 15).
void the_opening_reaches_yartar()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its opening is not played.\n";
        return;
    }
    auto session = opengold::load_campaign(folder, gateway_game);
    const auto settle = [&session]
    {
        for (int step = 0; step < 50 && session.snapshot().phase == TourPhase::running; ++step)
        {
            session.advance(1.0);
        }
    };
    const auto diagnostics = [&session]
    {
        return session.snapshot().diagnostic +
               (session.script_diagnostics().empty() ? "" : session.script_diagnostics().front());
    };
    const auto press_enter = [&session, &settle]
    {
        const auto &snapshot = session.snapshot();
        check(snapshot.phase == TourPhase::awaiting_continue && snapshot.choices.size() == 1,
              "The screen waits for Enter");
        check(session.choose(snapshot.continue_ticket, 0), "Enter goes on");
        settle();
    };
    settle();
    check(session.snapshot().area_id == 1, "Yartar's first map is loaded: " + diagnostics());
    check(session.snapshot().dialogue.find("IT IS A NIGHT OF CELEBRATION!") != std::string::npos,
          "The celebration begins: " + diagnostics());
    check(session.picture().has_value() && session.picture()->width == 88 &&
              colours(*session.picture()) > 16,
          "Picture 5 shows the tavern in the VGA mode's colors");
    press_enter();
    check(session.snapshot().dialogue.find("TELLS EVERYONE IN THE TAVERN") != std::string::npos &&
              session.snapshot().dialogue.find("CELEBRATION") == std::string::npos,
          "Enter clears the text before the next: " + diagnostics());
    press_enter();
    check(session.snapshot().dialogue.find("YOU AWAKEN TO DESPAIR") != std::string::npos &&
              !session.picture().has_value(),
          "The morning shows the inn's room: " + diagnostics());
    press_enter();
    const auto &snapshot = session.snapshot();
    check(snapshot.phase == TourPhase::completed &&
              snapshot.dialogue.find("JOURNAL ENTRY #5") != std::string::npos,
          "The opening ends: " + diagnostics());
    check(snapshot.pose.x == 1 && snapshot.pose.y == 10 &&
              snapshot.pose.facing == opengold::por::MapDirection::north,
          "The party stands at (1,10) facing north");
    check(session.script_diagnostics().empty(), "The opening needs nothing unsupported");
    const auto view = session.observe_view();
    check(colours(view) > 8, "The 3D view shows the room's walls");
    check(session.explore(ExplorationCommand::turn_left), "The party turns");
    check(session.observe_view().rgba != view.rgba, "Turning shows another view");
}

// The overland: script 21 of disk 6 loads the map its cell 4C24h names
// (Yartar's is 22) and, with its in-dungeon cell clear, the symbol sets 18, 52
// and 53 alone, which draw the map from above with the party's arrow; a new
// script starts in a dungeon again, with its walls.
void the_overland_is_drawn_from_above()
{
    using opengold::por::EclAddress;
    using opengold::por::MapDirection;
    using opengold::test::TourAccess;
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its overland is not drawn.\n";
        return;
    }
    auto session = opengold::load_campaign(folder, gateway_game);
    const auto play = [&session]
    {
        for (int step = 0; step < 200; ++step)
        {
            const auto &snapshot = session.snapshot();
            if (snapshot.phase == TourPhase::running)
            {
                session.advance(1.0);
            }
            else if (snapshot.phase == TourPhase::awaiting_continue)
            {
                check(session.choose(snapshot.continue_ticket, 0), "The screen goes on");
            }
            else
            {
                return;
            }
        }
    };
    const auto cell = [&session](std::uint16_t address)
    {
        return TourAccess::machine(session).variable(EclAddress{address});
    };
    constexpr std::uint16_t in_dungeon = 0x4BE6, overland_map = 0x4C24;
    play();
    TourAccess::set_variable(session, EclAddress{overland_map}, 22);
    TourAccess::enter(session, 22, {8, 8, MapDirection::north});
    play();
    check(session.snapshot().area_id == 22 && session.script_diagnostics().empty(),
          "The overland's script loads Yartar's overland map");
    check(cell(in_dungeon) == 0, "On the overland the party is out of a dungeon");
    const auto view = session.observe_view();
    check(view.width == 88 && view.height == 88 && colours(view) > 4,
          "The overland is drawn from above in the view's 88 pixels");
    check(session.explore(ExplorationCommand::turn_left) &&
              session.observe_view().rgba != view.rgba,
          "The party's arrow turns with it");
    TourAccess::enter(session, 1, {1, 10, MapDirection::north});
    play();
    check(session.snapshot().area_id == 1 && cell(in_dungeon) == 1,
          "Back in Yartar the party is in a dungeon again");
    check(colours(session.observe_view()) > 8, "Yartar's walls show again");
}

// A new game of Gateway with the party, its opening played to the inn's room.
opengold::por::RolfTourSession opened(const std::filesystem::path &folder,
                                      std::shared_ptr<opengold::CampaignParty> party)
{
    auto session = opengold::load_campaign(folder, gateway_game);
    session.campaign_party(std::move(party));
    for (int step = 0; step < 200 && !session.can_leave(); ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (snapshot.phase == TourPhase::awaiting_continue)
        {
            check(session.choose(snapshot.continue_ticket, 0), "The opening goes on");
        }
    }
    check(session.can_leave(), "The opening ends: " + session.snapshot().diagnostic);
    return session;
}

// The party walks into `map` on a square with no event, its entry played.
void enter_quietly(opengold::por::RolfTourSession &session, unsigned map)
{
    using opengold::test::TourAccess;
    const auto &geo = TourAccess::district_map(session, map);
    for (unsigned y = 0; y < geo.height; ++y)
    {
        for (unsigned x = 0; x < geo.width; ++x)
        {
            if (geo.at(x, y).event_number() != 0)
            {
                continue;
            }
            TourAccess::enter(session, map, {x, y, opengold::por::MapDirection::north});
            for (int step = 0; step < 100 && !session.can_leave(); ++step)
            {
                if (session.snapshot().phase == TourPhase::running)
                {
                    session.advance(1.0);
                }
                else
                {
                    check(session.choose(session.snapshot().continue_ticket, 0),
                          "The map's entry goes on");
                }
            }
            check(session.can_leave() && session.snapshot().area_id == map,
                  "The party stands on map " + std::to_string(map));
            return;
        }
    }
    throw std::runtime_error("No quiet square on map " + std::to_string(map));
}

// Plays the script on, Enter on every screen and every pile left, until it
// waits for something else (a fight, the end of the game) or ends. Returns
// all it told.
std::string play_on(opengold::por::RolfTourSession &session)
{
    std::string told;
    for (int step = 0; step < 400 && !session.can_leave(); ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (snapshot.phase == TourPhase::awaiting_continue)
        {
            told += snapshot.dialogue + "\n";
            check(session.choose(snapshot.continue_ticket, 0), "The script goes on");
        }
        else if (snapshot.phase == TourPhase::treasure)
        {
            check(session.leave_treasure(snapshot.continue_ticket), "The pile is left");
        }
        else
        {
            break;
        }
    }
    return told + session.snapshot().dialogue;
}

// A step takes a minute, ten in search mode (explore.pas, MovePartyForward3D),
// and ECL CLOCK passes its amount of its unit (GameTime.AdvanceTime): the
// small boat to the Kraken island 12 hours (ECL4:12 0x896C), the drift from
// the Kraken headquarters to Neverwinter two days (ECL4:13 0x8766).
void steps_and_clocks_take_the_original_time()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its clock is not run.\n";
        return;
    }
    const auto party = gateway_party(folder);
    auto session = opened(folder, party);
    const auto minutes = [&party]
    {
        return party->state().time_minutes;
    };
    // Out of the inn's room in Yartar, the way it is open, and back.
    for (const bool searching : {false, true})
    {
        session.set_searching(searching);
        bool stepped = false;
        for (int turn = 0; turn < 4 && !stepped; ++turn)
        {
            const auto before = minutes();
            const auto from = session.snapshot().pose;
            stepped = session.explore(ExplorationCommand::forward) &&
                      (session.snapshot().pose.x != from.x || session.snapshot().pose.y != from.y);
            if (stepped)
            {
                check(minutes() - before == (searching ? 10U : 1U),
                      searching
                          ? "A step searching takes ten minutes"
                          : "A step takes a minute, not " + std::to_string(minutes() - before));
            }
            else
            {
                (void)play_on(session);
                check(session.explore(ExplorationCommand::turn_right), "The party turns");
            }
        }
        check(stepped, "The party steps on");
        (void)play_on(session);
        check(session.explore(ExplorationCommand::turn_around), "The party turns about");
    }
    session.set_searching(false);
    const std::vector<std::tuple<unsigned, std::uint32_t, std::uint64_t>> clocks{
        {12, 0x896C, 12 * 60}, {13, 0x8766, 2 * 24 * 60}};
    for (const auto &[script, address, passed] : clocks)
    {
        const auto boat_party = gateway_party(folder);
        auto boat = opened(folder, boat_party);
        const auto before = boat_party->state().time_minutes;
        opengold::test::TourAccess::run_from(boat, script, address);
        const auto elapsed = boat_party->state().time_minutes - before;
        check(boat.snapshot().phase == TourPhase::awaiting_continue && elapsed == passed,
              "ECL CLOCK passes " + std::to_string(passed) + " minutes, not " +
                  std::to_string(elapsed));
    }
}

// SPELL only finds who has a spell memorized (eclvm.pas, EclSpell): at
// Ascore's locked door the Knock a magic-user holds opens it and stays
// memorized (ECL6:20 0x8549); with nobody holding it the script says so.
void spell_finds_knock_without_casting_it()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; Ascore's door is not tried.\n";
        return;
    }
    const auto content = opengold::load_original_content(folder, gateway_game);
    const std::shared_ptr<const opengold::rules::CharacterRules> creation =
        opengold::original::character_rules(opengold::original::default_aging, gateway_game);
    auto party = std::make_shared<opengold::CampaignParty>(
        opengold::original::rules_module(content), creation);
    opengold::CharacterCreator creator(creation, 77);
    creator.select(opengold::rules::CreationField::race, "human");
    creator.select(opengold::rules::CreationField::character_class, "magic_user");
    creator.name("Opener");
    opengold::test::walk_original_creation(creator);
    const auto mage = party->add_pc(creator.create_character());
    opengold::test::modify_to_the_highest(*party, mage);
    // Trained to the third level, it learns Knock.
    party->award_experience(5'000, "test:knock", mage);
    party->set_wealth({0, 0, 0, 0, 10'000, 0, 0});
    party->train_at_hall_level(mage, 0xFFU, {"magic_user:knock"});
    check(party->member(mage).character.sheet().original->class_levels[5] == 3,
          "The mage reaches the third level");
    check(party->rest(opengold::RestKind::long_rest).has_value(), "The mage rests");
    party->choose_spells(mage, {{}, std::vector<std::string>{"magic_user:knock"}});
    const auto knocks = [&party, mage]
    {
        return std::ranges::count(party->memorized_spells(mage), "magic_user:knock");
    };
    check(knocks() == 1, "Knock is memorized");
    // The party faces south at the door (event 8), picks KNOCK, and the
    // script asks who holds the spell.
    const auto try_knock = [&folder](std::shared_ptr<opengold::CampaignParty> knockers)
    {
        using opengold::test::TourAccess;
        auto session = opened(folder, std::move(knockers));
        constexpr unsigned ascore_tower = 20;
        constexpr unsigned locked_door_event = 8;
        const auto &tower = TourAccess::district_map(session, ascore_tower);
        std::optional<opengold::por::PartyPose> door;
        for (unsigned y = 0; y < tower.height && !door; ++y)
        {
            for (unsigned x = 0; x < tower.width && !door; ++x)
            {
                if ((tower.at(x, y).event_raw & 0x7F) == locked_door_event)
                {
                    door = opengold::por::PartyPose{x, y, opengold::por::MapDirection::south};
                }
            }
        }
        check(door.has_value(), "Ascore's tower has its locked door");
        TourAccess::enter(session, ascore_tower, *door);
        (void)play_on(session);
        constexpr std::uint32_t door_event = 0x8161;
        TourAccess::run_from(session, ascore_tower, door_event);
        for (int step = 0; step < 50 && session.snapshot().phase == TourPhase::running; ++step)
        {
            session.advance(1.0);
        }
        const auto &menu = session.snapshot();
        const auto knock = std::ranges::find(menu.choices, "KNOCK");
        check(menu.phase == TourPhase::awaiting_continue && knock != menu.choices.end(),
              "The door offers BASH, PICK and KNOCK: " + menu.dialogue + menu.diagnostic);
        check(session.choose(menu.continue_ticket,
                             static_cast<std::size_t>(knock - menu.choices.begin())),
              "The party tries Knock");
        return play_on(session);
    };
    const auto told = try_knock(party);
    check(told.find("NO ONE IN YOUR PARTY") == std::string::npos,
          "The mage could cast Knock: " + told);
    check(knocks() == 1, "Asking does not spend the spell");
    check(
        try_knock(gateway_party(folder)).find("NO ONE IN YOUR PARTY IS PREPARED TO CAST KNOCK.") !=
            std::string::npos,
        "With no one holding Knock the script says so");
}

// Dropping the statuettes into Sundabar's fountain (ECL5:19 0x8EF3) is the
// game's end, PROGRAM 3, as a party's defeat is (its partyDefeated): the
// script does not go on to the fountain's attack.
void giving_the_statuettes_ends_the_game()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; the fountain is not visited.\n";
        return;
    }
    auto session = opened(folder, gateway_party(folder));
    opengold::test::TourAccess::run_from(session, 19, 0x8EF3);
    const auto told = play_on(session);
    check(session.snapshot().phase == TourPhase::defeated &&
              told.find("JOURNAL ENTRY #60") != std::string::npos &&
              told.find("TERRIBLE MISTAKE") == std::string::npos,
          "The game ends after the journal's entry: " + told + session.snapshot().diagnostic);
}

// The fight the script staged, played to a victory by the test: every enemy
// dead, but those `escaping` got away and `giving_up` surrendered.
opengold::rules::Snapshot staged_result(const std::filesystem::path &folder,
                                        const opengold::por::RolfTourSession &session,
                                        std::shared_ptr<opengold::CampaignParty> party,
                                        std::size_t escaping, std::size_t giving_up)
{
    opengold::CombatDemo combat(
        opengold::original::rules_module(opengold::load_original_content(folder, gateway_game)));
    combat.campaign_party(std::move(party));
    combat.encounter(*session.pending_encounter(), 7);
    auto result = combat.combat().snapshot();
    result.outcome = opengold::rules::Outcome::victory;
    for (auto &unit : result.combatants)
    {
        if (unit.side != opengold::rules::Side::opposition)
        {
            continue;
        }
        unit.conscious = false;
        if (escaping > 0)
        {
            --escaping;
            unit.fled = true;
            unit.status = "fled";
            continue;
        }
        unit.hit_points = 0;
        if (giving_up > 0)
        {
            --giving_up;
            unit.surrendered = true;
            unit.status = "surrendered";
            continue;
        }
        unit.dead = true;
        unit.status = "dead";
    }
    return result;
}

// Cell 4D03h counts the monsters that got away or surrendered in the fight
// (cbtacts.pas AttemptFlee, combatai.pas CheckMorale, effhndlr.pas
// EffSurrender): one of the Star Mounts' two dragons that fled or gave up is
// found on the cliff and falls to the rocks (ECL5:18 0x9304); two slain
// leave no such tale.
void the_star_mounts_dragon_that_got_away_falls()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; the dragons are not fought.\n";
        return;
    }
    constexpr std::uint32_t dragons = 0x92F4;
    for (const auto &[escaping, giving_up] :
         {std::pair<std::size_t, std::size_t>{0, 0}, {1, 0}, {0, 1}})
    {
        const auto party = gateway_party(folder);
        auto session = opened(folder, party);
        enter_quietly(session, 18);
        opengold::test::TourAccess::run_from(session, 18, dragons);
        (void)play_on(session);
        check(session.snapshot().phase == TourPhase::combat && session.pending_encounter(),
              "The dragons attack: " + session.snapshot().diagnostic);
        check(session.resolve_combat(staged_result(folder, session, party, escaping, giving_up)),
              "The fight's end is taken");
        if (session.snapshot().phase == TourPhase::treasure)
        {
            check(session.leave_treasure(session.snapshot().continue_ticket),
                  "Finishing Loot resumes the dragon's script");
        }
        check(opengold::test::TourAccess::machine(session).variable(
                  opengold::por::EclAddress{0x4D03}) == escaping + giving_up,
              "4D03h counts the dragon that got away or gave up");
        const bool fell = play_on(session).find("THE WOUNDED DRAGON") != std::string::npos;
        check(fell == (escaping + giving_up > 0),
              fell ? "The dragon that got away falls" : "Two slain dragons leave no tale");
    }
}

// The squid tank's fight (ECL2:2 0x914F) is under water, its cell 4CF7h set:
// no missiles and no Fireballs in it (original_combat_tests). The fight's end
// leaves the water (combat.pas).
void the_squid_tank_fight_is_under_water()
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; the squid tank is not fought.\n";
        return;
    }
    const auto party = gateway_party(folder);
    auto session = opened(folder, party);
    enter_quietly(session, 2);
    opengold::test::TourAccess::run_from(session, 2, 0x914F);
    (void)play_on(session);
    check(session.snapshot().phase == TourPhase::combat && session.pending_encounter() &&
              session.pending_encounter()->underwater,
          "The squid tank's fight is under water: " + session.snapshot().diagnostic);
    check(session.resolve_combat(staged_result(folder, session, party, 0, 0)),
          "The fight's end is taken");
    check(opengold::test::TourAccess::machine(session).variable(
              opengold::por::EclAddress{0x4CF7}) == 0,
          "The fight's end leaves the water");
}

// What a played event showed: its words, and the fight it set up, if any.
struct PlayedEvent
{
    std::string words;
    std::optional<opengold::CampaignEncounter> fight;
};

// Plays the event on until the party is idle again, a fight waits for its
// battle or a pile is shown (when `stop_at_pile`): the words go on, each menu
// takes `answer` (or its last choice) and a fight's opening picture gives way.
PlayedEvent play_event(opengold::por::RolfTourSession &session, std::size_t answer = 0,
                       bool stop_at_pile = false)
{
    PlayedEvent played;
    for (int step = 0; step < 600 && !session.can_leave(); ++step)
    {
        const auto &snapshot = session.snapshot();
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
            continue;
        }
        if (snapshot.phase == TourPhase::awaiting_continue)
        {
            played.words += snapshot.dialogue + "\n";
            const auto choice = snapshot.choices.empty()
                                    ? std::size_t{0}
                                    : std::min(answer, snapshot.choices.size() - 1);
            check(session.choose(snapshot.continue_ticket, choice), "The event goes on");
            continue;
        }
        if (snapshot.phase == TourPhase::treasure && !stop_at_pile)
        {
            check(session.leave_treasure(snapshot.continue_ticket), "The party leaves the pile");
            continue;
        }
        if (snapshot.phase == TourPhase::combat && session.monster_picture())
        {
            (void)session.start_encounter();
            continue;
        }
        if (snapshot.phase == TourPhase::combat && session.pending_encounter())
        {
            played.fight = session.pending_encounter();
        }
        break;
    }
    return played;
}

// The six fighters past the opening, standing on a square of `script`'s
// first map that has no event, the script's entry played.
std::optional<opengold::por::RolfTourSession> gateway_party_in(unsigned script)
{
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        return std::nullopt;
    }
    auto session = opengold::load_campaign(folder, gateway_game);
    session.campaign_party(gateway_party(folder));
    (void)play_event(session);
    for (const auto &[map, loads] : opengold::test::TourAccess::area_scripts(session))
    {
        if (loads != script)
        {
            continue;
        }
        const auto &geo = opengold::test::TourAccess::district_map(session, map);
        for (unsigned y = 0; y < geo.height; ++y)
        {
            for (unsigned x = 0; x < geo.width; ++x)
            {
                if (geo.at(x, y).event_number() != 0)
                {
                    continue;
                }
                opengold::test::TourAccess::enter_script(
                    session, script, map, {x, y, opengold::por::MapDirection::north});
                (void)play_event(session);
                check(session.can_leave(), "The party stands quietly in script " +
                                               std::to_string(script) +
                                               "'s map: " + session.snapshot().dialogue);
                return session;
            }
        }
    }
    throw std::runtime_error("No quiet square in script " + std::to_string(script) + "'s map");
}

// The map script `script` loads first.
unsigned map_of_script(const opengold::por::RolfTourSession &session, unsigned script)
{
    for (const auto &[map, loads] : opengold::test::TourAccess::area_scripts(session))
    {
        if (loads == script)
        {
            return map;
        }
    }
    throw std::runtime_error("No map of script " + std::to_string(script));
}

// Purple Rocks' rest (ECL4:12 84FBh) shows "SCRAG ATTACK!" and loads two or
// three scrags; the original never fought them. The user had the scrags
// fight (2026-12-02): the rest's attack is a fight with them.
void purple_rocks_rest_fights_the_scrags()
{
    auto session = gateway_party_in(12);
    if (!session)
    {
        std::cout << "Gateway's files are not here; Purple Rocks' rest is not played.\n";
        return;
    }
    opengold::test::TourAccess::run_from(*session, 12, 0x84FB);
    const auto played = play_event(*session);
    const auto &fight = played.fight;
    check(played.words.find("SCRAG ATTACK!") != std::string::npos && fight &&
              fight->enemies.size() >= 2 && fight->enemies.size() <= 3 &&
              std::ranges::all_of(fight->enemies,
                                  [](const opengold::rules::Participant &enemy)
                                  {
                                      return enemy.name.find("SCRAG") != std::string::npos;
                                  }),
          "The rest's scrag attack is a fight with two or three scrags: " + played.words +
              session->snapshot().diagnostic);
}

// Loudwater (ECL3:15) counts Vaalgamon's main force as 27 less the guards
// (4C3Eh) and patrols (4C3Fh) beaten, and his manticores as 5 less the
// patrols. With all six patrols beaten, 25 guards, both went below 0 and
// wrapped round, and his fight held some 55 manticores. The user had each
// count stop at 0 (2026-12-02); while the counts are above 0 they stay.
void loudwater_counts_stop_at_zero()
{
    using opengold::por::EclAddress;
    auto session = gateway_party_in(15);
    if (!session)
    {
        std::cout << "Gateway's files are not here; Loudwater's roadblock is not played.\n";
        return;
    }
    constexpr EclAddress guards_beaten{0x4C3E}, patrols_beaten{0x4C3F}, roadblock_seen{0x4C27},
        roadblock_fought{0x4C37};
    constexpr std::uint32_t roadblock = 0x96A3, vaalgamons_fight = 0x97A0;
    const auto beaten = [&](std::uint16_t guards, std::uint16_t patrols)
    {
        opengold::test::TourAccess::set_variable(*session, guards_beaten, guards);
        opengold::test::TourAccess::set_variable(*session, patrols_beaten, patrols);
    };

    // All six patrols beaten: the main force is gone, Vaalgamon rides away
    // and no one is left to fight; Rishpal surrenders (and is turned away).
    beaten(25, 6);
    opengold::test::TourAccess::set_variable(*session, roadblock_seen, 1);
    opengold::test::TourAccess::set_variable(*session, roadblock_fought, 0);
    opengold::test::TourAccess::run_from(*session, 15, roadblock);
    const auto fled = play_event(*session, 1);
    check(!fled.fight && fled.words.find("VAALGAMON EYES THE PARTY") != std::string::npos &&
              fled.words.find("RISHPAL") != std::string::npos,
          "With every patrol beaten Vaalgamon rides off and no one is left to fight: " +
              fled.words + session->snapshot().diagnostic);

    // His own fight, so counted, holds no one.
    opengold::test::TourAccess::run_from(*session, 15, vaalgamons_fight);
    const auto empty = play_event(*session, 1);
    check(!empty.fight && empty.words.find("NOWHERE TO BE SEEN") != std::string::npos,
          "Vaalgamon's fight with every patrol beaten holds no manticores: " + empty.words +
              session->snapshot().diagnostic);

    // Two patrols of 4 beaten: 14 guards and 3 manticores are left.
    beaten(8, 2);
    opengold::test::TourAccess::run_from(*session, 15, vaalgamons_fight);
    const auto fought = play_event(*session, 1);
    check(fought.fight && fought.fight->enemies.size() == 17,
          "Vaalgamon's fight holds the 14 guards and 3 manticores left: " +
              std::to_string(fought.fight ? fought.fight->enemies.size() : 0));
}

// Ascore's trapped chest (ECL6:20 86AEh) compares a roll of 0 to 100 with
// the disarming member's Open Locks (7CA6h). The original sprang the trap
// when the roll was at or under the skill; the user had it turned round
// (2026-12-02): it springs when the roll is at or above the skill, so a
// member without the skill always springs it and one of 100 almost never.
void ascore_chest_trap_spares_the_better_thief()
{
    if (gateway_folder().empty())
    {
        std::cout << "Gateway's files are not here; Ascore's chest is not opened.\n";
        return;
    }
    // Whether the chest is disarmed: it then gives its pile (TREASURE ITEM6
    // list 31, then COMBAT), where the trap's blow leads to none.
    const auto disarmed = [](std::uint16_t skill, std::uint32_t seed)
    {
        auto session = gateway_party_in(20);
        opengold::test::TourAccess::set_variable(*session, opengold::por::EclAddress{0x7CA6},
                                                 skill);
        opengold::test::TourAccess::seed_dice(*session, seed);
        opengold::test::TourAccess::run_from(*session, 20, 0x86AE);
        (void)play_event(*session, 0, true);
        return session->snapshot().phase == TourPhase::treasure;
    };
    int springs_unskilled = 0, opens_skilled = 0;
    constexpr int tries = 6;
    for (std::uint32_t seed = 1; seed <= tries; ++seed)
    {
        springs_unskilled += disarmed(0, seed) ? 0 : 1;
        opens_skilled += disarmed(100, seed) ? 1 : 0;
    }
    check(springs_unskilled == tries, "A member without Open Locks always springs the trap: " +
                                          std::to_string(springs_unskilled));
    check(opens_skilled >= tries - 1,
          "A member of Open Locks 100 almost always disarms it: " + std::to_string(opens_skilled));
}

// The items the user changed (2026-12-02): the Garden Society man's gift in
// Neverwinter (ECL3:6 92E7h) and the tribute in Luskan's fortress (ECL4:8
// 9669h), 20 arrows +1 each that no-ammunition took away, are a Long Bow +1
// and a Light Crossbow +1; Ascore's Zhentarim magic-user's AC 4 Bracers
// (ITEM6 list 33), a bonus of 4 (AC 6) in the original, give AC 4.
void the_changed_items_are_given()
{
    const auto gift = [](unsigned script, std::uint32_t treasure)
    {
        auto session = gateway_party_in(script);
        if (!session)
        {
            return std::vector<opengold::por::Equipment>{};
        }
        opengold::test::TourAccess::run_from(*session, script, treasure);
        (void)play_event(*session, 0, true);
        check(session->snapshot().phase == TourPhase::treasure,
              "The gift is shown in a pile: " + session->snapshot().diagnostic);
        return session->treasure_pile();
    };
    const auto garden = gift(6, 0x92E6);
    if (garden.empty() && gateway_folder().empty())
    {
        std::cout << "Gateway's files are not here; its changed items are not given.\n";
        return;
    }
    check(garden.size() == 1 && garden.front().stored.type == 43 &&
              garden.front().stored.magic_bonus == 1 && garden.front().stored.stack_size == 0 &&
              garden.front().decoded_name == "+1 Long Bow",
          "The Garden Society man gives a Long Bow +1: " +
              (garden.empty() ? std::string{} : garden.front().decoded_name));
    const auto tribute = gift(8, 0x9668);
    check(tribute.size() == 1 && tribute.front().stored.type == 46 &&
              tribute.front().stored.magic_bonus == 1 &&
              tribute.front().decoded_name == "+1 Light Crossbow",
          "Luskan's fortress gives a Light Crossbow +1: " +
              (tribute.empty() ? std::string{} : tribute.front().decoded_name));

    auto ascore = gateway_party_in(20);
    const auto &list =
        opengold::test::TourAccess::item_list(*ascore, map_of_script(*ascore, 20), 33);
    check(list.size() == 2 && list[1].stored.type == 77 && list[1].stored.magic_bonus == 6 &&
              list[1].decoded_name == "AC 4 Bracers",
          "Ascore's magic-user's AC 4 Bracers have a bonus of 6, AC 4");

    // His TREASURE has no COMBAT after it (ECL6:20 0x970E): its items wait in
    // the list for the next fight, which another TREASURE adds to (eclvm.pas
    // EclTreasure), as the pit's does before its COMBAT (0x9B87).
    opengold::test::TourAccess::run_from(*ascore, 20, 0x970E);
    opengold::test::TourAccess::run_from(*ascore, 20, 0x9B87);
    (void)play_event(*ascore, 0, true);
    const auto pile = ascore->treasure_pile();
    check(std::ranges::any_of(pile,
                              [](const opengold::por::Equipment &item)
                              {
                                  return item.decoded_name == "AC 4 Bracers";
                              }),
          "The pit's treasure still holds the magic-user's bracers");
}

// Leaving a shop, Gateway's script turns the party round ((facing + 2)
// DIVIDE 4, the remainder from 7F3Fh), steps it out and turns it back
// (ECL2:3 82EEh); OpenGoldBox moves it no further. The party bought nothing
// in Nesme's Palisade Weaponry and stands a square back, facing the door.
void leaving_a_shop_steps_out_once()
{
    using opengold::por::MapDirection;
    using opengold::por::PartyPose;
    using opengold::test::TourAccess;
    const auto folder = gateway_folder();
    if (folder.empty())
    {
        std::cout << "Gateway's files are not here; its shops are not left.\n";
        return;
    }
    auto session = opengold::load_campaign(folder, gateway_game);
    session.campaign_party(gateway_party(folder));
    const auto play = [&session]
    {
        for (int step = 0; step < 200; ++step)
        {
            const auto &snapshot = session.snapshot();
            if (snapshot.phase == TourPhase::running)
            {
                session.advance(1.0);
            }
            else if (snapshot.phase == TourPhase::awaiting_continue)
            {
                check(session.choose(snapshot.continue_ticket, 0), "The screen goes on");
            }
            else
            {
                return;
            }
        }
    };
    play();
    constexpr PartyPose at_the_door{3, 11, MapDirection::north};
    TourAccess::enter(session, 3, at_the_door);
    play();
    TourAccess::place(session, at_the_door);
    // The shopkeeper's question; its first answer is yes.
    TourAccess::run_from(session, 3, 0x88F7);
    play();
    check(session.snapshot().phase == TourPhase::shopping,
          "Palisade Weaponry opens: " + session.snapshot().dialogue);
    check(session.leave_shop(session.snapshot().continue_ticket), "The party leaves the shop");
    play();
    const auto pose = session.snapshot().pose;
    check(pose == PartyPose{3, 12, MapDirection::north},
          "The party stands a square back, facing the door: " + std::to_string(pose.x) + "," +
              std::to_string(pose.y) + " facing " + std::to_string(static_cast<int>(pose.facing)));
}

} // namespace

int main()
{
    try
    {
        the_engine_prompts_are_menus();
        coins_change_up_into_larger_ones();
        map_refreshes_update_the_movement_barrier();
        the_item_words_are_in_the_game_program();
        find_item_asks_for_the_name_words();
        shops_name_order_and_price_their_items();
        boulders_are_not_loot();
        shops_appraise_gems_and_jewelry();
        temples_appraise_gems();
        the_records_carry_their_effects();
        the_opening_reaches_yartar();
        overland_fights_are_on_grass();
        the_overland_is_drawn_from_above();
        leaving_a_shop_steps_out_once();
        the_ending_wins_the_game();
        steps_and_clocks_take_the_original_time();
        spell_finds_knock_without_casting_it();
        giving_the_statuettes_ends_the_game();
        the_star_mounts_dragon_that_got_away_falls();
        the_squid_tank_fight_is_under_water();
        the_record_holds_skills_levels_and_status();
        krevish_is_found_and_leaves_when_down();
        krevish_takes_a_share_of_the_coins();
        the_camp_fixes_the_party();
        the_camp_names_the_quest_items();
        purple_rocks_rest_fights_the_scrags();
        loudwater_counts_stop_at_zero();
        ascore_chest_trap_spares_the_better_thief();
        the_changed_items_are_given();
        std::cout << "Gateway passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
