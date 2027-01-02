// Scripted NPC recruitment as the DOS games have it (#909, #910, #914): each
// game's AddCreatureToParty adds a script's NPC while the party has fewer
// than eight members, whatever they are, and otherwise adds no one, and the
// script goes on; AddCharToParty appends the newcomer to the party's order
// and makes it the current character. Each game's own ADD NPC runs from its
// scripts on three parties of six fighters: one with a free NPC position, one
// with both NPC positions taken and a free PC position, and one of eight. A
// game whose files are not here is skipped (installed_games.h).
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/campaign_session.h"
#include "opengold/character_creator.h"
#include "opengold/ecl.h"
#include "opengold/ecl_address.h"
#include "opengold/rolf_tour.h"
#include "opengold/original.h"
#include "opengold/original_content.h"
#include "installed_games.h"
#include "original_creation_support.h"
#include "repository_data.h"
#include "test_support.h"
#include "tour_access.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
using opengold::GoldBoxGame;
using opengold::MemberId;
using opengold::PartySlot;
using opengold::por::TourPhase;
using opengold::test::check;
using opengold::test::TourAccess;

// A game's ADD NPC: the script and the instruction's address, and the map
// the party walks into first, whose creature file it reads: the map that
// loads the script, the one named, or none (Pool of Radiance's town).
struct ShippedAddNpc
{
    GoldBoxGame game;
    unsigned script{};
    std::uint32_t address{};
    std::optional<unsigned> map{};
    bool on_a_map{true};
};

struct Campaign
{
    std::filesystem::path folder;
    std::shared_ptr<opengold::CampaignParty> party;
    opengold::por::RolfTourSession session;
};

// Plays on while the session runs, pressing Enter on each screen, taking a
// menu's first choice, leaving treasure and winning each fight, until it
// waits for the party to move.
void play_on(Campaign &campaign, const std::string &what)
{
    auto &session = campaign.session;
    for (int step = 0; step < 400; ++step)
    {
        const auto &snapshot = session.snapshot();
        check(snapshot.phase != TourPhase::faulted, what + " runs: " + snapshot.diagnostic);
        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (snapshot.phase == TourPhase::awaiting_continue)
        {
            check(session.choose(snapshot.continue_ticket, 0), what + " goes on");
        }
        else if (snapshot.phase == TourPhase::treasure)
        {
            check(session.leave_treasure(snapshot.continue_ticket), what + " leaves treasure");
        }
        else if (snapshot.phase == TourPhase::combat && session.monster_picture())
        {
            (void)session.start_encounter();
        }
        else if (snapshot.phase == TourPhase::combat && session.pending_encounter())
        {
            opengold::rules::Snapshot won;
            won.identity = campaign.party->identity();
            won.outcome = opengold::rules::Outcome::victory;
            for (const auto id : campaign.party->state().slots)
            {
                if (id)
                {
                    opengold::rules::CombatantView member;
                    member.id = id;
                    member.side = opengold::rules::Side::party;
                    member.hit_points = campaign.party->member(id).vitals.hit_points;
                    member.persistent = campaign.party->member(id).vitals;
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
            check(session.resolve_combat(won), what + " wins its fight");
        }
        else
        {
            return;
        }
    }
    throw std::runtime_error(what + " does not end: " + session.snapshot().dialogue);
}

// Six human fighters made by the game's creation, through its opening.
std::optional<Campaign> start(GoldBoxGame game)
{
    const auto folder = opengold::test::installed_game_folder(game);
    if (folder.empty())
    {
        return std::nullopt;
    }
    const std::shared_ptr<const opengold::rules::CharacterRules> creation =
        opengold::original::character_rules(opengold::original::default_aging, game);
    auto party = std::make_shared<opengold::CampaignParty>(
        opengold::original::rules_module(opengold::load_original_content(folder, game)), creation);
    const bool krynn = game == GoldBoxGame::champions_of_krynn ||
                       game == GoldBoxGame::death_knights_of_krynn ||
                       game == GoldBoxGame::dark_queen_of_krynn;
    for (unsigned n = 0; n < 6; ++n)
    {
        (void)opengold::test::add_original_character(*party, creation,
                                                     {910 + n, krynn ? "krynn_human" : "human",
                                                      "fighter",
                                                      "Fighter " + std::to_string(n + 1)});
    }
    opengold::CampaignData data;
    data.encounters = &repository_encounters();
    Campaign campaign{folder, party, opengold::load_campaign(folder, game, data)};
    campaign.session.campaign_party(party);
    play_on(campaign, std::string(opengold::game_title(game)) + "'s opening");
    check(campaign.session.can_leave(), "The opening ends");
    return campaign;
}

// The map that loads `script`.
unsigned map_loading(const Campaign &campaign, unsigned script)
{
    for (const auto &[map, loads] : TourAccess::area_scripts(campaign.session))
    {
        if (loads == script)
        {
            return map;
        }
    }
    std::string maps;
    for (const auto &[map, loads] : TourAccess::area_scripts(campaign.session))
    {
        maps += " " + std::to_string(map) + ":" + std::to_string(loads);
    }
    throw std::runtime_error("No map loads script " + std::to_string(script) + maps);
}

// The party walks into `map` under `script` on a square with no event.
void enter_quietly(Campaign &campaign, unsigned script, unsigned map)
{
    const auto &geo = TourAccess::district_map(campaign.session, map);
    for (unsigned y = 0; y < geo.height; ++y)
    {
        for (unsigned x = 0; x < geo.width; ++x)
        {
            if (geo.at(x, y).event_number() == 0)
            {
                TourAccess::enter_script(campaign.session, script, map,
                                         {x, y, opengold::por::MapDirection::north});
                play_on(campaign, "The walk into map " + std::to_string(map));
                check(campaign.session.can_leave() && campaign.session.snapshot().area_id == map,
                      "The party stands on map " + std::to_string(map));
                return;
            }
        }
    }
    throw std::runtime_error("Map " + std::to_string(map) + " has no square without an event");
}

// A double of `model` joins as an NPC, as a script adds one.
void add_npc_double(opengold::CampaignParty &party, MemberId model, std::string source)
{
    (void)party.recruit(std::move(source), party.member(model).character, 50);
}

enum class Team
{
    free_npc_position,
    free_pc_position,
    eight
};

// The members in the party's order.
std::vector<MemberId> in_order(const opengold::CampaignParty &party)
{
    std::vector<MemberId> members;
    std::ranges::copy_if(party.state().slots, std::back_inserter(members),
                         [](MemberId id)
                         {
                             return id != MemberId{};
                         });
    return members;
}

// The NPC the script added: in the roster, not one of the test's doubles.
MemberId scripted_npc(const opengold::CampaignParty &party)
{
    for (const auto &member : party.state().roster)
    {
        if (!member.npc_source.empty() && !member.npc_source.starts_with("check:"))
        {
            return member.id;
        }
    }
    return {};
}

void shipped_add_npc_on(const ShippedAddNpc &shipped, Team team)
{
    auto campaign = start(shipped.game);
    if (!campaign)
    {
        std::cout << opengold::game_title(shipped.game) << "'s files are not here.\n";
        return;
    }
    const auto what = std::string(opengold::game_title(shipped.game)) + "'s ADD NPC (script " +
                      std::to_string(shipped.script) + ", team " +
                      std::to_string(static_cast<int>(team)) + ")";
    if (shipped.on_a_map)
    {
        enter_quietly(*campaign, shipped.script,
                      shipped.map ? *shipped.map : map_loading(*campaign, shipped.script));
    }
    auto &party = *campaign->party;
    const auto model = party.state().slots[0];
    add_npc_double(party, model, "check:first-npc");
    if (team != Team::free_npc_position)
    {
        add_npc_double(party, model, "check:second-npc");
    }
    if (team == Team::free_pc_position)
    {
        party.remove(party.state().slots[2]);
    }
    const auto selected = TourAccess::selected_character(campaign->session);
    const auto before = party.state().slots;
    const auto order_before = in_order(party);
    const auto roster = party.state().roster.size();
    TourAccess::run_from(campaign->session, shipped.script, shipped.address);
    play_on(*campaign, what);
    const auto &slots = party.state().slots;
    const auto joined = scripted_npc(party);
    if (team == Team::eight)
    {
        check(slots == before && party.state().roster.size() == roster && !joined,
              what + " adds no one to a party of eight");
        check(TourAccess::selected_character(campaign->session) == selected,
              what + " keeps the selected member");
        return;
    }
    auto order = order_before;
    order.push_back(joined);
    check(joined && in_order(party) == order, what + " adds its NPC last in the party's order");
    const PartySlot newcomer{
        static_cast<unsigned>(std::ranges::find(slots, joined) - slots.begin())};
    check(TourAccess::selected_character(campaign->session) == newcomer &&
              party.state().selected_slot == newcomer,
          what + " makes its NPC the current character");
    const auto assets = opengold::campaign_asset_identity(campaign->folder);
    const auto saved = opengold::encode_campaign(party, nullptr, assets, shipped.game);
    const auto restored = opengold::decode_campaign(saved, *party.character_rules(),
                                                    party.rule_module(), assets, nullptr);
    check(restored.party.slots == slots, what + ": the save keeps each member in its position");
}
} // namespace

// The party has room for a player character while fewer than six of them
// and fewer than eight members are in it, wherever they stand, as each Add
// Character menu counts them (#915): five player characters and an NPC in a
// PC position leave room for a sixth, which then refuses a seventh.
void room_counts_members_not_positions()
{
    auto campaign = start(GoldBoxGame::curse_of_the_azure_bonds);
    if (!campaign)
    {
        std::cout << "Curse's files are not here.\n";
        return;
    }
    auto &party = *campaign->party;
    const auto &slots = party.state().slots;
    const auto model = slots[0];
    add_npc_double(party, model, "check:first-npc");
    add_npc_double(party, model, "check:second-npc");
    party.remove(slots[5]);
    party.remove(slots[4]);
    add_npc_double(party, model, "check:third-npc");
    check(!slots[4] && party.member(slots[5]).npc_source == "check:first-npc",
          "The members after the free position move up for the third NPC");
    const auto fifth = party.add_pc(party.member(model).character);
    check(slots[4] == fifth, "A fifth player character joins");
    party.remove(slots[7]);
    check(party.has_room_for_player_character() && party.has_room_for_npc(),
          "Five player characters and an NPC in a PC position leave room for a sixth");
    const auto sixth = party.add_pc(party.member(model).character);
    check(slots[7] == sixth, "The sixth player character joins in the free position");
    check(!party.has_room_for_player_character() && !party.has_room_for_npc(),
          "A party of eight has room for no one");
    party.remove(slots[6]);
    check(!party.has_room_for_player_character() && party.has_room_for_npc(),
          "Six player characters leave room for an NPC and refuse a seventh");
}

// A script's member number is a place in the party's list, as every game's
// LOAD CHARACTER walks the list from its head (#930). Curse's secret-door
// search (ECL2:4 86E7h) loads members 0 to the party's size less one and
// rolls for an elf or half-elf among them. Four fighters and an elf companion
// in the first NPC position make five members, positions 5 and 6 empty: the
// elf is member 4, so the search reaches him and, on some roll, finds the
// door, and his record names him member 4.
void scripts_count_members_in_list_order()
{
    constexpr auto curse = GoldBoxGame::curse_of_the_azure_bonds;
    auto campaign = start(curse);
    if (!campaign)
    {
        std::cout << "Curse's files are not here.\n";
        return;
    }
    constexpr unsigned secret_door_script = 4;
    enter_quietly(*campaign, secret_door_script, map_loading(*campaign, secret_door_script));
    auto &party = *campaign->party;
    const auto &slots = party.state().slots;
    party.remove(slots[5]);
    party.remove(slots[4]);
    opengold::CharacterCreator creator(
        opengold::original::character_rules(opengold::original::default_aging, curse), 930);
    creator.select(opengold::rules::CreationField::race, "elf");
    creator.select(opengold::rules::CreationField::character_class, "fighter");
    creator.name("Elf");
    opengold::test::walk_original_creation(creator);
    const auto elf = party.recruit("check:elf", creator.create_character(), 50);
    check(slots[6] == elf && !slots[4] && !slots[5], "The elf stands after two empty positions");
    auto &session = campaign->session;
    bool found = false;
    for (std::uint32_t seed = 1; seed <= 60 && !found; ++seed)
    {
        TourAccess::seed_dice(session, seed);
        TourAccess::run_from(session, secret_door_script, 0x86E7);
        while (session.snapshot().phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        found = session.snapshot().dialogue.find("SECRET DOOR") != std::string::npos;
        play_on(*campaign, "Curse's secret-door search");
    }
    check(found, "The search reaches the elf, member 4, and finds the door on some roll");
    const auto place = opengold::por::game_address(opengold::por::EclAddress{0x6DB1}, curse);
    TourAccess::select_character(campaign->session, PartySlot{6});
    const auto record = TourAccess::character_reply(campaign->session, PartySlot{6});
    const auto number =
        std::ranges::find(record.writes, place, &opengold::por::EclMemoryWrite::address);
    check(number != record.writes.end() && number->value == 4,
          "The elf's record names him member 4");
}

namespace
{
// What New Phlan's hall showed at one of its prompts, and how many members
// the party had as it waited for the answer.
struct HallPrompt
{
    std::string passage;
    std::size_t members{};
};

bool says(const HallPrompt &prompt, std::string_view words)
{
    return prompt.passage.find(words) != std::string::npos;
}

// The candidate an offer names: "THERE IS A FINE <candidate> WHO WILL JOIN".
std::string candidate_named(const std::string &offer)
{
    constexpr std::string_view before = "THERE IS A FINE", after = "WHO WILL JOIN";
    const auto from = offer.find(before);
    const auto to = offer.find(after);
    check(from != std::string::npos && to != std::string::npos && from < to,
          "The hall's offer names its candidate: " + offer);
    auto name = offer.substr(from + before.size(), to - from - before.size());

    std::erase_if(name,
                  [](char letter)
                  {
                      return letter == ' ' || letter == '\n';
                  });

    return name;
}

// Plays the hall's hiring (Pool of Radiance, ECL3:11) from the arena master's
// question, whether the party seeks a partner (9CBAh), until its script
// ends. `answer` gets the passage of each Yes or No and returns the choice.
// Returns every prompt in order.
std::vector<HallPrompt> seek_partners(Campaign &campaign,
                                      const std::function<std::size_t(const std::string &)> &answer)
{
    constexpr unsigned hall_script = 11;
    constexpr std::uint32_t partner_question = 0x9CBA;
    auto &session = campaign.session;
    TourAccess::run_from(session, hall_script, partner_question);
    std::vector<HallPrompt> prompts;

    for (int step = 0; step < 400; ++step)
    {
        const auto &snapshot = session.snapshot();
        check(snapshot.phase != TourPhase::faulted,
              "The hall's hiring runs: " + snapshot.diagnostic);

        if (snapshot.phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (snapshot.phase == TourPhase::awaiting_continue)
        {
            prompts.push_back({snapshot.dialogue, in_order(*campaign.party).size()});
            const auto choice = snapshot.choices.size() > 1 ? answer(snapshot.dialogue) : 0;
            check(session.choose(snapshot.continue_ticket, choice), "The hall takes the answer");
        }
        else
        {
            return prompts;
        }
    }

    throw std::runtime_error("The hall's hiring does not end: " + session.snapshot().dialogue);
}

// New Phlan's hall offers partners only while one could join (#1458). The
// original's script offers a candidate whatever the party's size, tells a
// party of eight that it is too large only once the player accepts (A0CDh),
// and after each hire asks whether to consider someone else (9F23h). Six
// fighters hire two different candidates in one visit: at seven members they
// are still asked and offered another; the hire that makes eight ends the
// visit with no further question. The party of eight then asks for a partner
// and is told at once that it is too large, with no candidate named.
void the_hall_offers_no_partner_to_a_full_party()
{
    constexpr std::size_t yes = 0, no = 1;

    // A visit's candidates are rolled, and it may name one twice or run out:
    // visits are tried until one hires two.
    for (std::uint32_t seed = 1; seed <= 40; ++seed)
    {
        auto campaign = start(GoldBoxGame::pool_of_radiance);

        if (!campaign)
        {
            std::cout << "Pool of Radiance's files are not here.\n";
            return;
        }

        auto &party = *campaign->party;
        TourAccess::seed_dice(campaign->session, seed);
        std::set<std::string> hired;

        const auto prompts =
            seek_partners(*campaign,
                          [&](const std::string &passage)
                          {
                              if (passage.find("IS THIS ACCEPTABLE") == std::string::npos)
                              {
                                  return yes;
                              }

                              // The same candidate again adds no one.
                              return hired.insert(candidate_named(passage)).second ? yes : no;
                          });

        if (in_order(party).size() < 8)
        {
            continue;
        }

        const auto hirelings = std::ranges::count_if(
            party.state().slots,
            [&](MemberId id)
            {
                return id && party.member(id).npc_source.starts_with("por:MON3CHA:");
            });

        check(hirelings == 2 && campaign->session.can_leave(),
              "Two of the hall's candidates join six fighters, and the visit ends");

        const auto asked_at_seven = std::ranges::find_if(
            prompts,
            [](const HallPrompt &prompt)
            {
                return prompt.members == 7 && says(prompt, "CONSIDER SOMEONE ELSE");
            });

        check(asked_at_seven != prompts.end() &&
                  std::any_of(asked_at_seven, prompts.end(),
                              [](const HallPrompt &prompt)
                              {
                                  return prompt.members == 7 && says(prompt, "IS THIS ACCEPTABLE");
                              }),
              "A party of seven is asked whether to consider someone else, and offered one");
        const auto at_eight = std::ranges::find(prompts, std::size_t{8}, &HallPrompt::members);
        check(at_eight == prompts.end(),
              "The hire that makes eight ends the hiring, but the hall then shows: " +
                  (at_eight == prompts.end() ? std::string{} : at_eight->passage));

        const auto members = party.state().slots;

        // The hall names no candidate after eight askings (9CEFh), so ten
        // askings take both of its ways on from the question.
        for (int asking = 0; asking < 10; ++asking)
        {
            const auto seeking = seek_partners(*campaign,
                                               [&](const std::string &)
                                               {
                                                   return yes;
                                               });

            check(seeking.size() == 2 && says(seeking[0], "SEEK A PARTNER") &&
                      says(seeking[1], "YOUR PARTY IS TOO LARGE"),
                  "A party of eight that seeks a partner is told it is too large, and offered "
                  "no one, but the hall shows: " +
                      (seeking.empty() ? std::string{} : seeking.back().passage));
            check(party.state().slots == members && campaign->session.can_leave(),
                  "The party of eight leaves the hall as it came");
        }

        const auto declining = seek_partners(*campaign,
                                             [&](const std::string &)
                                             {
                                                 return no;
                                             });

        check(declining.size() == 1 && says(declining[0], "SEEK A PARTNER") &&
                  party.state().slots == members,
              "A party of eight that seeks no partner is asked nothing more");
        return;
    }

    check(false, "Some visit to the hall hires two different candidates");
}
} // namespace

// A synthetic DAX script whose five entries go to its body, `body`.
std::shared_ptr<const opengold::por::EclProgram> synthetic_script(GoldBoxGame game,
                                                                  std::vector<std::uint8_t> body)
{
    std::vector<std::uint8_t> bytes{0, 0}; // a DAX record's two-byte prefix
    const auto start = opengold::por::ecl_memory(game).origin + 5 * 4;
    for (unsigned entry = 0; entry < 5; ++entry)
    {
        bytes.insert(bytes.end(), {1, 1, static_cast<std::uint8_t>(start & 0xFF),
                                   static_cast<std::uint8_t>(start >> 8)});
    }
    bytes.insert(bytes.end(), body.begin(), body.end());
    return std::make_shared<const opengold::por::EclProgram>(
        opengold::por::EclProgram::decode(bytes, "A number past the party", game));
}

std::uint8_t low(unsigned word)
{
    return static_cast<std::uint8_t>(word & 0xFF);
}

std::uint8_t high(unsigned word)
{
    return static_cast<std::uint8_t>(word >> 8);
}

// LOAD CHARACTER with a number past the party names no one: the current
// character stays current and its record stays the script's (#932). Curse,
// Gateway, Secret and Champions note the failed search (characterNotFound):
// their record's status reads 0, once in Curse and Gateway, whose read clears
// the note, and until a member is loaded in Secret and Champions (SpecialReadZ1
// 100h); Pool of Radiance keeps no note (eclvm.pas, EclLoadCharacter). The
// note outlives the event (#933). On a party of six, one event runs LOAD
// CHARACTER 1; LOAD CHARACTER 7; SAVE the status twice; EXIT. Another fails
// the same way and ends; the next one only saves the status twice.
void a_number_past_the_party_keeps_the_current_character()
{
    using namespace opengold::por;
    for (const auto game : {GoldBoxGame::pool_of_radiance, GoldBoxGame::curse_of_the_azure_bonds,
                            GoldBoxGame::secret_of_the_silver_blades})
    {
        const auto campaign = start(game);
        if (!campaign)
        {
            std::cout << opengold::game_title(game) << "'s files are not here.\n";
            continue;
        }
        // The game's loop variables keep what the script reads.
        const unsigned kept = game == GoldBoxGame::pool_of_radiance ? 0x6E7A : 0x7F79;
        const auto status = game_address(ecl_character_status, game).location;
        const auto save_status = [&](unsigned into) -> std::vector<std::uint8_t>
        {
            return {9, 1, low(status), high(status), 1, low(into), high(into)};
        };
        std::vector<std::uint8_t> body{10, 0, 1, 10, 0, 7};
        for (const unsigned into : {kept, kept + 2U})
        {
            const auto save = save_status(into);
            body.insert(body.end(), save.begin(), save.end());
        }
        body.push_back(0);
        const auto failing_event = ecl_memory(game).origin + 5 * 4 + body.size();
        body.insert(body.end(), {10, 0, 1, 10, 0, 7, 0});
        const auto next_event = ecl_memory(game).origin + 5 * 4 + body.size();
        for (const unsigned into : {kept + 4U, kept + 6U})
        {
            const auto save = save_status(into);
            body.insert(body.end(), save.begin(), save.end());
        }
        body.push_back(0);
        const auto program = synthetic_script(game, body);
        auto resources = std::make_shared<PhlanResources>();
        resources->opening_script = 4;
        resources->programs.emplace(4, program);
        resources->script_banks.emplace(4, 1);
        resources->bank = 1;
        resources->map = GeoMap{};
        resources->creatures = campaign->session.resources()->creatures;
        resources->item_definitions = campaign->session.resources()->item_definitions;
        RolfTourSession session(*resources->map, program, {}, program->entries()[4], {}, resources);
        session.campaign_party(campaign->party);
        session.advance(1);
        const auto what = std::string(opengold::game_title(game)) + "'s LOAD CHARACTER 7";
        check(session.snapshot().phase == TourPhase::completed,
              what + " runs: " + session.snapshot().diagnostic);
        check(TourAccess::selected_character(session) == PartySlot{1},
              what + " keeps the second member current");
        const auto read = [&](unsigned cell)
        {
            return TourAccess::machine(session).variable(
                EclAddress{static_cast<std::uint16_t>(cell)});
        };
        const auto record = game_address(ecl_character_record, game);
        check(read(record.location + 8U) == '2',
              what + " leaves the second member's record to the script");
        const bool once = game == GoldBoxGame::curse_of_the_azure_bonds;
        const bool until_load = game == GoldBoxGame::secret_of_the_silver_blades;
        const std::uint16_t first = once || until_load ? 0 : 1;
        const std::uint16_t second = until_load ? 0 : 1;
        check(read(kept) == first && read(kept + 2U) == second,
              what + ": the status reads " + std::to_string(read(kept)) + " then " +
                  std::to_string(read(kept + 2U)) + ", as the original reads a failed search");
        for (const auto event : {failing_event, next_event})
        {
            TourAccess::run_from(session, 4, static_cast<std::uint32_t>(event));
            check(session.snapshot().phase == TourPhase::completed,
                  what + ": the next events run: " + session.snapshot().diagnostic);
        }
        check(read(kept + 4U) == first && read(kept + 6U) == second,
              what + ": the next event's status reads " + std::to_string(read(kept + 4U)) +
                  " then " + std::to_string(read(kept + 6U)) +
                  ", as the failed search outlives the event");
    }
}

int main()
{
    try
    {
        for (const auto &shipped : {
                 ShippedAddNpc{GoldBoxGame::pool_of_radiance, 0, 0xA046, {}, false},
                 ShippedAddNpc{GoldBoxGame::curse_of_the_azure_bonds, 49, 0x8BCE},
                 ShippedAddNpc{GoldBoxGame::secret_of_the_silver_blades, 50, 0x886C, 48},
                 ShippedAddNpc{GoldBoxGame::pools_of_darkness, 17, 0x86A0, 17},
                 ShippedAddNpc{GoldBoxGame::champions_of_krynn, 50, 0x8A06},
                 ShippedAddNpc{GoldBoxGame::death_knights_of_krynn, 48, 0x8454},
                 ShippedAddNpc{GoldBoxGame::gateway_to_the_savage_frontier, 1, 0x9A23},
                 ShippedAddNpc{GoldBoxGame::treasures_of_the_savage_frontier, 26, 0x9C96},
             })
        {
            for (const auto team : {Team::free_npc_position, Team::free_pc_position, Team::eight})
            {
                shipped_add_npc_on(shipped, team);
            }
        }
        room_counts_members_not_positions();
        scripts_count_members_in_list_order();
        the_hall_offers_no_partner_to_a_full_party();
        a_number_past_the_party_keeps_the_current_character();
        std::cout << "Scripted NPCs join as the original games add them.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
