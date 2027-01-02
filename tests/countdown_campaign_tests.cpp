// Buck Rogers: Countdown to Doomsday, plan step B3.1 (docs/PROJECT-REFERENCE.md): the
// engine plays the game. A team made by Countdown's creation rules starts the
// campaign, which runs the game's own scripts through the script host, shows
// its 3D views and pictures, plays its ground fights through the combat
// session and saves and loads. With --walk, every map is visited and every
// script entry run (opengold_countdown_walk). The checks read the game's own
// files and pass with nothing to check when its folder is not found
// (installed_games.h).
#include "opengold/buck_rogers_battlefield.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_combat.h"
#include "opengold/buck_rogers_records.h"
#include "opengold/buck_rogers_rules.h"
#include "opengold/buck_rogers_solar_map.h"
#include "opengold/buck_rogers_ship_fight.h"
#include "opengold/campaign_save.h"
#include "opengold/campaign_session.h"
#include "opengold/character.h"
#include "opengold/combat_demo.h"
#include "opengold/formats.h"
#include "opengold/music_render.h"
#include "opengold/original.h"
#include "opengold/original_content.h"
#include "installed_games.h"
#include "tour_access.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <span>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace
{
using opengold::GoldBoxGame;
using opengold::test::check;
namespace og = opengold::original;
namespace br = opengold::buck_rogers;
using og::Profession;
using og::Race;
using og::Skill;
using opengold::por::TourPhase;

constexpr auto countdown = GoldBoxGame::countdown_to_doomsday;

std::vector<std::uint8_t> file_bytes(const std::filesystem::path &path)
{
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

std::vector<std::uint8_t> record_of(const std::filesystem::path &path, unsigned id)
{
    const auto archive = opengold::decode_dax_archive(file_bytes(path));
    for (const auto &record : archive.records)
    {
        if (record.id == id)
        {
            return record.bytes;
        }
    }
    return {};
}

// A member of the team as Countdown's creation makes it (chargen.pas
// CreateCharacterMenu): rolled, trained free to level 2, its creation points
// spent on its career's skills in their order and its general points on the
// general skills the team's travels ask for, with its two free items readied.
// `first` are the skills its career points go to before the rest.
og::GroundRecord new_member(const std::filesystem::path &folder, Race race, Profession career,
                            std::string name, opengold::RandomState &random,
                            std::span<const Skill> first = {})
{
    const auto templates = br::decode_item_templates(record_of(folder / "ITEM0.DAX", 1));
    const auto types = br::decode_item_types(file_bytes(folder / "ITEMS"));
    check(templates && types, "Countdown's item templates and types read");
    auto creature =
        og::new_buck_rogers_character(race, og::Gender::male, career, countdown, random);
    creature.name = std::move(name);
    auto spending = og::SkillSpending::at_creation(creature, countdown);
    for (const auto skill : first)
    {
        while (spending.career_points() > 0 && spending.add(skill) == og::SkillRefusal::none)
        {
        }
    }
    for (const auto skill : og::career_skills(career))
    {
        while (spending.career_points() > 0 && spending.add(skill) == og::SkillRefusal::none)
        {
        }
    }
    for (const auto skill : {Skill::notice, Skill::first_aid, Skill::climb, Skill::acrobatics,
                             Skill::fast_talk, Skill::library_search, Skill::etiquette})
    {
        while (spending.general_points() > 0 && spending.add(skill) == og::SkillRefusal::none)
        {
        }
    }
    spending.apply_to(creature);
    return {std::move(creature), og::buck_rogers_starting_items(*templates), *types};
}

struct Campaign
{
    std::shared_ptr<const opengold::rules::CharacterRules> creation;
    std::shared_ptr<opengold::CampaignParty> party;
    opengold::por::RolfTourSession session;
};

// The team of six the walk plays: one of each career and a second Warrior.
// A ship's crew spends first on the skills ship combat asks: the Rocketjock
// on Pilot Rocket and Sensor Operation, the Engineer on Repair Mechanical
// and then Repair Nuclear Engine, which needs it.
Campaign start_campaign(const std::filesystem::path &folder, bool ship_crew = false)
{
    std::shared_ptr<const opengold::rules::CharacterRules> creation =
        og::character_rules(og::default_aging, countdown);
    auto party = std::make_shared<opengold::CampaignParty>(
        og::rules_module(opengold::load_original_content(folder, countdown)), creation);
    opengold::RandomState random{2026};
    const std::vector<std::tuple<Race, Profession, std::string>> team{
        {Race::terran, Profession::rocket_jock, "Jock"},
        {Race::desert_runner, Profession::warrior, "Runner"},
        {Race::martian, Profession::rogue, "Shade"},
        {Race::tinker, Profession::engineer, "Gears"},
        {Race::venusian, Profession::medic, "Doc"},
        {Race::mercurian, Profession::warrior, "Merc"}};
    static constexpr std::array pilot_skills{Skill::pilot_rocket, Skill::sensor_operation};
    static constexpr std::array engine_skills{Skill::repair_mechanical,
                                              Skill::repair_nuclear_engine};
    for (const auto &[race, career, name] : team)
    {
        std::span<const Skill> first;
        if (ship_crew && career == Profession::rocket_jock)
        {
            first = pilot_skills;
        }
        else if (ship_crew && career == Profession::engineer)
        {
            first = engine_skills;
        }
        const auto record = new_member(folder, race, career, name, random, first);
        party->add_pc(opengold::Character(*creation, og::buck_rogers_draft(record),
                                          opengold::por::CharacterAppearance{}));
    }
    auto session = opengold::load_campaign(folder, countdown);
    session.campaign_party(party);
    return {std::move(creation), std::move(party), std::move(session)};
}

void the_team_is_its_records(const std::filesystem::path &folder)
{
    auto campaign = start_campaign(folder);
    const auto &party = *campaign.party;
    check(party.state().roster.size() == 6, "Six members join the team");
    for (const auto &member : party.state().roster)
    {
        const auto record = og::buck_rogers_record_of(party.game_record(member.id));
        check(record && record->creature.level == 2 && record->items.size() == 2,
              "A member keeps its level-2 record and its two free items");
        check(member.character.sheet().level == 2 &&
                  member.vitals.hit_points == record->creature.hit_points,
              "The sheet shows the record's level and Hit Points");
    }
    const auto participants = party.participants();
    check(participants.size() == 6 &&
              og::decode_ground_record(participants.front().character_profile).has_value(),
          "A member fights as its record");
}

void the_campaign_opens(const std::filesystem::path &folder)
{
    auto campaign = start_campaign(folder);
    auto &session = campaign.session;
    for (unsigned screen = 0; screen < 200; ++screen)
    {
        session.advance(1);
        const auto &snapshot = session.snapshot();
        check(snapshot.phase != opengold::por::TourPhase::faulted,
              "Countdown's opening runs: " + snapshot.diagnostic);
        if (snapshot.phase == opengold::por::TourPhase::completed)
        {
            break;
        }
        if (snapshot.phase == opengold::por::TourPhase::awaiting_continue)
        {
            check(session.choose(snapshot.continue_ticket, 0), "Continue the opening");
        }
    }
    const auto &snapshot = session.snapshot();
    check(snapshot.phase == opengold::por::TourPhase::completed && snapshot.area_id == 16 &&
              snapshot.pose.x == 5 && snapshot.pose.y == 6,
          "The opening's march leaves the team in Chicagorg's spaceport (script 16, map 16) at "
          "(5,6): script " +
              std::to_string(snapshot.script_id) + " map " + std::to_string(snapshot.area_id) +
              " at " + std::to_string(snapshot.pose.x) + "," + std::to_string(snapshot.pose.y));
    check(session.script_diagnostics().empty(), "The opening needs no unsupported script command");
    const auto view = session.observe_view();
    check(view.width > 0 && view.height > 0, "The 3D view draws Countdown's walls");
    const auto assets = opengold::campaign_asset_identity(folder);
    const auto saved = opengold::encode_campaign(*campaign.party, &session, assets, countdown);
    check(opengold::saved_campaign_rules(saved).game == countdown, "The save names Countdown");
    const auto restored = opengold::decode_campaign(
        saved, *campaign.creation, campaign.party->rule_module(), assets, &session);
    auto restored_party = std::make_shared<opengold::CampaignParty>(
        og::rules_module(opengold::load_original_content(folder, countdown)), campaign.creation);
    restored_party->restore(restored.party);
    check(restored.town && restored.town->snapshot().script_id == 16 &&
              opengold::encode_campaign(*restored_party, &*restored.town, assets, countdown) ==
                  saved,
          "The campaign's save loads and saves again byte for byte");
    for (const auto &member : restored_party->state().roster)
    {
        check(restored_party->game_record(member.id) == campaign.party->game_record(member.id),
              "Each member's record comes back whole");
    }
}

// Every arena the game can lay (combatst.pas LoadCombatTileSet): each map's
// every square under every area kind the scripts give, and the wildernesses'
// every ground on many dice, asks only for tiles its set's file holds, but
// LOTEK's indoor walls, whose last tile (53rd) the file lacks
// (docs/PROJECT-REFERENCE.md, Bugs).
void arenas_use_the_tiles_the_files_hold(const std::filesystem::path &folder)
{
    auto campaign = start_campaign(folder);
    const auto &session = campaign.session;
    const auto tiles = [&](unsigned kind)
    {
        return static_cast<unsigned>(opengold::test::TourAccess::buck_rogers_tiles(
            session, opengold::por::buck_rogers_tile_set(kind).file));
    };
    // The kinds the scripts write to cell 4BE6h, indoors.
    static constexpr std::array<unsigned, 12> kinds{0x84, 0x10, 0x40, 0x50, 0x88, 0x08,
                                                    0x82, 0x22, 0x01, 0x11, 0x00, 0x70};
    std::set<unsigned> lacking;
    for (const auto &[map, script] : opengold::test::TourAccess::area_scripts(session))
    {
        const auto geo = opengold::test::TourAccess::district_map(session, map);
        for (const auto kind : kinds)
        {
            for (unsigned y = 0; y < 16; ++y)
            {
                for (unsigned x = 0; x < 16; ++x)
                {
                    if (opengold::por::buck_rogers_battlefield(geo, x, y, kind, script, 0, 1,
                                                               tiles(kind))
                            .missing_tiles > 0)
                    {
                        lacking.insert(kind);
                    }
                }
            }
        }
    }
    check(lacking == std::set<unsigned>{0x82, 0x88},
          "Indoor arenas ask for a tile their file lacks only in LOTEK's areas");
    const opengold::por::GeoMap open{};
    for (const auto kind : {opengold::por::mars_wilderness, opengold::por::venus_wilderness})
    {
        for (unsigned ground = 0; ground <= 11; ++ground)
        {
            for (std::uint32_t seed = 1; seed <= 40; ++seed)
            {
                const auto arena = opengold::por::buck_rogers_battlefield(
                    open, 8, 8, kind, 64, ground, seed, tiles(kind));
                check(arena.missing_tiles == 0,
                      "A wilderness arena asks only for tiles MARSCOM and VENUSCOM hold: kind " +
                          std::to_string(kind) + " ground " + std::to_string(ground));
            }
        }
    }
}

// Countdown's music: MUSIC.DAX record 2, its bank, played over the
// introduction from its first song, at the later games' tempo (the song's
// tempo over 84 a tick); no script plays music (music.pas, musdrv.pas).
void the_title_music_plays(const std::filesystem::path &folder)
{
    const auto piece = opengold::title_music_piece(countdown);
    check(piece == 2u, "Countdown's title plays MUSIC.DAX record 2");
    const auto bank = opengold::load_music_bank(folder, countdown, *piece);
    check(!bank.songs.empty() && bank.songs.front().tick_divisor == bank.songs.front().tempo / 84,
          "The bank's songs keep the later games' tempo");
    const auto samples = opengold::render_music(bank, 0, 22050);
    check(samples.size() > 22050 * 10 && std::ranges::any_of(samples,
                                                             [](std::int16_t sample)
                                                             {
                                                                 return sample != 0;
                                                             }),
          "The first song plays for more than ten seconds: " + std::to_string(samples.size()));
}

// Runs the session to its next menu or input, answering continue prompts.
void run_to_menu(opengold::por::RolfTourSession &session)
{
    for (int step = 0; step < 200; ++step)
    {
        const auto &s = session.snapshot();
        check(s.phase != opengold::por::TourPhase::faulted, "The outpost runs: " + s.diagnostic);
        if (s.phase == opengold::por::TourPhase::running)
        {
            session.advance(1);
            continue;
        }
        if (s.phase == opengold::por::TourPhase::awaiting_continue && s.choices.size() == 1 &&
            s.choices.front().starts_with("PRESS ENTER"))
        {
            check(session.choose(s.continue_ticket, 0), "Go on");
            continue;
        }
        return;
    }
}

// Takes the menu's choice holding `label`, then runs to the next menu.
void answer(opengold::por::RolfTourSession &session, std::string_view label)
{
    run_to_menu(session);
    const auto &s = session.snapshot();
    const auto found = std::ranges::find_if(s.choices,
                                            [&](const std::string &choice)
                                            {
                                                return choice.find(label) != std::string::npos;
                                            });
    std::string offered;
    for (const auto &choice : s.choices)
    {
        offered += choice + "|";
    }
    check(s.phase == opengold::por::TourPhase::awaiting_continue && found != s.choices.end(),
          "The outpost offers " + std::string(label) + ": " + s.dialogue + " [" + offered + "]");
    check(session.choose(s.continue_ticket, static_cast<std::size_t>(found - s.choices.begin())),
          "Choose " + std::string(label));
    run_to_menu(session);
}

// A new game, its opening played to Chicagorg's spaceport.
Campaign opened_game(const std::filesystem::path &folder)
{
    auto campaign = start_campaign(folder);
    for (int step = 0;
         step < 100 && campaign.session.snapshot().phase != opengold::por::TourPhase::completed;
         ++step)
    {
        run_to_menu(campaign.session);
        const auto &s = campaign.session.snapshot();
        if (s.phase == opengold::por::TourPhase::awaiting_continue)
        {
            check(campaign.session.choose(s.continue_ticket, 0), "Continue the opening");
        }
    }
    return campaign;
}

// The menu's choices, as one text to compare and print.
std::string choices_of(const opengold::por::TourSnapshot &s)
{
    std::string offered;
    for (const auto &choice : s.choices)
    {
        offered += choice + "|";
    }
    return offered;
}

// Resolve any unavoidable ship fight through actual legal orders. The solar
// survey tries to withdraw rather than board and open a ground encounter.
void fly_ship_fight(opengold::por::RolfTourSession &session)
{
    auto &fight = opengold::por::ship_fight(session, {});
    using Action = opengold::original::ShipAction;
    for (int step = 0; step < 5000 && !fight.over(); ++step)
    {
        if (fight.awaits_dodge())
        {
            fight.answer_dodge(true);
        }
        else if (fight.awaits_round())
        {
            fight.play_round();
        }
        else
        {
            const auto orders = fight.legal_orders();
            auto chosen = opengold::original::ShipOrder{.action = Action::quit};
            for (const auto action :
                 {Action::withdraw, Action::command, Action::fire, Action::load, Action::aid})
            {
                const auto found = std::ranges::find_if(orders,
                                                        [action](const auto &order)
                                                        {
                                                            return order.action == action;
                                                        });
                if (found != orders.end())
                {
                    chosen = *found;
                    break;
                }
            }
            fight.submit(chosen);
        }
    }
    check(fight.over() && session.finish_ship_combat(session.snapshot().continue_ticket),
          "The flight's ship fight ends through actual orders");
}

// Plays until flight or a body's menu resumes, fleeing ordinary encounters.
void fly_on(opengold::por::RolfTourSession &session)
{
    using opengold::por::TourPhase;
    for (int stop = 0; stop < 40; ++stop)
    {
        run_to_menu(session);
        const auto &s = session.snapshot();
        if (s.phase == TourPhase::ship_combat)
        {
            fly_ship_fight(session);
            continue;
        }
        if (s.phase == TourPhase::awaiting_continue && choices_of(s) == "HAIL|ATTACK|FLEE|")
        {
            check(session.choose(s.continue_ticket, 2), "Flee the ship met en route");
            continue;
        }
        return;
    }
    check(false, "The flight goes on");
}

// The step commands, north and on clockwise, with the rocket's heading for each.
constexpr std::array<std::pair<opengold::por::ExplorationCommand, og::RocketHeading>, 8> flights{{
    {opengold::por::ExplorationCommand::north, og::RocketHeading::north},
    {opengold::por::ExplorationCommand::northeast, og::RocketHeading::northeast},
    {opengold::por::ExplorationCommand::east, og::RocketHeading::east},
    {opengold::por::ExplorationCommand::southeast, og::RocketHeading::southeast},
    {opengold::por::ExplorationCommand::south, og::RocketHeading::south},
    {opengold::por::ExplorationCommand::southwest, og::RocketHeading::southwest},
    {opengold::por::ExplorationCommand::west, og::RocketHeading::west},
    {opengold::por::ExplorationCommand::northwest, og::RocketHeading::northwest},
}};

// Flies the rocket on the solar map, a cell a step, toward the cell where
// `body` stands now, as a player steers for it, until the body's menu
// offers its places; a body flown past on the way is left by its Exit.
// Returns the steps flown.
unsigned fly_to(opengold::por::RolfTourSession &session, std::size_t body)
{
    using opengold::por::TourPhase;
    for (unsigned steps = 0; steps < 80; ++steps)
    {
        const auto &s = session.snapshot();
        if (s.phase == TourPhase::awaiting_continue && session.orbited_body())
        {
            if (session.orbited_body() == body)
            {
                return steps;
            }
            check(!s.choices.empty() && s.choices.back() == "EXIT",
                  "A body flown past offers Exit: " + choices_of(s));
            check(session.choose(s.continue_ticket, s.choices.size() - 1), "Fly on past");
            fly_on(session);
            continue;
        }
        check(s.solar_map && s.phase == TourPhase::completed,
              "The rocket can fly: " + s.dialogue + " [" + choices_of(s) + "]");
        const auto state = session.solar_map_state();
        const auto target = og::place_bodies(state.phase)[body].cell;
        const auto distance = [&](og::OrbitCell cell)
        {
            const auto apart = [](unsigned a, unsigned b)
            {
                return a > b ? a - b : b - a;
            };
            return std::max(apart(cell.x, target.x), apart(cell.y, target.y));
        };
        auto best = flights.front();
        auto nearest = ~0U;
        for (const auto &flight : flights)
        {
            const auto reached = og::step_rocket(state, flight.second).rocket;
            if (reached != state.rocket && distance(reached) < nearest)
            {
                nearest = distance(reached);
                best = flight;
            }
        }
        check(session.explore(best.first), "The rocket flies a step");
        fly_on(session);
    }
    check(false, "The rocket reaches body " + std::to_string(body));
    return 0;
}

// Takes the team into the solar map's script (34), as the port's launch
// does, and leaves Earth's menu: the rocket is free to fly.
void launch(opengold::por::RolfTourSession &session)
{
    opengold::test::TourAccess::enter_script(session, 34, 0,
                                             {8, 8, opengold::por::MapDirection::north});
    fly_on(session);
    const auto &s = session.snapshot();
    check(s.solar_map && session.orbited_body() == 2 && choices_of(s) == "SALVATION|TYCHO|EXIT|",
          "The rocket starts in Earth's orbit, its menu offering Salvation and Tycho: " +
              s.dialogue + " " + choices_of(s));
    check(session.choose(s.continue_ticket, 2), "Exit Earth's orbit");
    fly_on(session);
}

// Each body's place that is an outpost of script 99, the outpost's number,
// and its picture, as script 34's arrival menus land there (ECL2:34 84AAh
// to 88B2h, 88BEh to 8BC8h): HIELO, NEW ELYSIUM, TYCHO, PAVONIS, then each
// asteroid's own.
struct Outpost
{
    std::size_t body{}, choice{};
    std::uint16_t picture{};
};

constexpr std::array<Outpost, og::solar_bodies> outposts{{{0, 0, 0x59},
                                                          {1, 0, 0x58},
                                                          {2, 1, 0x5A},
                                                          {3, 0, 0x57},
                                                          {4, 0, 0x4A},
                                                          {5, 0, 0x4A},
                                                          {6, 0, 0x4A},
                                                          {7, 0, 0x4A},
                                                          {8, 0, 0x4A},
                                                          {9, 0, 0x4A},
                                                          {10, 0, 0x4A},
                                                          {11, 0, 0x4A},
                                                          {12, 0, 0x4A}}};

// Flies from Earth to outpost `number` and takes its place in the body's
// menu: the team docks at the spaceport, script 99 with the outpost's number
// in cell 4C31h and its picture in 4C2Fh.
void dock_at_outpost(opengold::por::RolfTourSession &session, unsigned number)
{
    const auto &outpost = outposts.at(number);
    launch(session);
    (void)fly_to(session, outpost.body);
    const auto &s = session.snapshot();
    check(session.choose(s.continue_ticket, outpost.choice), "Take the outpost's place");
    run_to_menu(session);
    const auto machine = opengold::test::TourAccess::machine(session);
    check(session.snapshot().script_id == 99 &&
              machine.variable(opengold::por::EclAddress{0x4C31}) == number &&
              machine.variable(opengold::por::EclAddress{0x4C2F}) == outpost.picture,
          "The team docks at outpost " + std::to_string(number) + ": script " +
              std::to_string(session.snapshot().script_id));
}

// Docks at outpost `number` and launches again from its port, as a team that
// has been there: the rocket is back in its body's orbit, the menu left, and
// the outpost is the one the outposts' script runs next (cells 4C31h and
// 4C2Fh).
void dock_and_launch(opengold::por::RolfTourSession &session, unsigned number)
{
    dock_at_outpost(session, number);
    answer(session, "PORT");
    answer(session, "LAUNCH");
    fly_on(session);
    const auto &s = session.snapshot();
    check(s.solar_map && session.orbited_body() == outposts.at(number).body && !s.choices.empty(),
          "The launch is back in the body's orbit: " + choices_of(s));
    check(session.choose(s.continue_ticket, s.choices.size() - 1), "Exit the orbit");
    fly_on(session);
}

// The solar map (docs/PROJECT-REFERENCE.md, "The solar map"): a new game's
// rocket starts in Earth's orbit at phase 0 and its menu is script 34's; a
// step east spends the script's fuel, takes three days and heals; the bodies'
// menus are the script's own, Ceres's lands at its outpost; and the map
// saves and loads with the game.
void the_solar_map_flies(const std::filesystem::path &folder)
{
    auto campaign = opened_game(folder);
    auto &session = campaign.session;
    auto &party = *campaign.party;
    launch(session);
    check(session.solar_map_state() == og::new_voyage(), "A new voyage starts at phase 0");
    const auto view = session.observe_view();
    check(view.width == 176 && view.height == 176, "The map draws 22 cells of 8 pixels a side");
    const auto member = party.state().slots[0];
    auto record = *og::buck_rogers_record_of(party.game_record(member));
    record.creature.hit_points = static_cast<std::uint16_t>(record.creature.hit_points - 5);
    party.keep_game_record(member, og::encode_ground_record(record));
    const auto wounded = record.creature.hit_points;
    namespace Ship = opengold::por;
    const auto ship = session.team_ship();
    const auto fuel = ship.system(Ship::ShipSystemKind::fuel);
    check(ship.name == "Maelstrom Rider" && fuel.whole == 450 && fuel.now > 0 && fuel.now <= 450 &&
              ship.system(Ship::ShipSystemKind::hull).whole == 600,
          "The Maelstrom Rider holds 450 fuel and a hull of 600: " + ship.name + " " +
              std::to_string(fuel.now));
    const auto time = party.state().time_minutes;
    check(session.explore(opengold::por::ExplorationCommand::east), "The rocket flies east");
    fly_on(session);
    const auto flown = session.solar_map_state();
    check(flown.rocket == og::OrbitCell{10, 8} && flown.heading == og::RocketHeading::east &&
              flown.days == 3 && flown.phase == 0,
          "A step east turns the rocket and moves it a cell");
    const auto spent = fuel.now - session.team_ship().system(Ship::ShipSystemKind::fuel).now;
    check(spent == 10 || spent == 20,
          "The script spends 10 fuel a step, 10 more when Astrogation fails: " +
              std::to_string(spent));
    check(party.state().time_minutes == time + 3 * 24 * 60, "A step takes three days");
    const auto healed = og::buck_rogers_record_of(party.game_record(member))->creature.hit_points;
    check(healed == wounded + 3, "Three days heal three Hit Points: " + std::to_string(wounded) +
                                     " to " + std::to_string(healed));
    // The days change only the Hit Points: the record keeps its items,
    // credits and experience (the clock once put back the record as made).
    auto rested = *og::buck_rogers_record_of(party.game_record(member));
    rested.creature.hit_points = record.creature.hit_points;
    check(og::encode_ground_record(rested) == og::encode_ground_record(record),
          "The days keep the rest of the record");
    check(!session.explore(opengold::por::ExplorationCommand::look), "The solar map has no Look");
    const auto assets = opengold::campaign_asset_identity(folder);
    const auto saved = opengold::encode_campaign(party, &session, assets, countdown);
    const auto restored =
        opengold::decode_campaign(saved, *campaign.creation, party.rule_module(), assets, &session);
    check(restored.town && restored.town->solar_map_state() == session.solar_map_state() &&
              restored.town->snapshot().solar_map,
          "The solar map saves and loads with the game");
    (void)fly_to(session, 4);
    const auto &ceres = session.snapshot();
    check(choices_of(ceres) == "CERES|ASTEROID BASE|EXIT|" &&
              ceres.dialogue.find("ORBITING") != std::string::npos,
          "At Ceres the script offers its places: " + ceres.dialogue + " [" + choices_of(ceres) +
              "]");
    check(session.choose(ceres.continue_ticket, 0), "Land at Ceres");
    run_to_menu(session);
    check(session.snapshot().script_id == 99 &&
              opengold::test::TourAccess::machine(session).variable(
                  opengold::por::EclAddress{0x4C31}) == 4,
          "Ceres's place is outpost 4 of script 99");
    check(!session.snapshot().solar_map, "The outpost's picture takes the solar map's place");
    // Salvation's script keeps the solar map's area kind but shows its own
    // picture (PICTURE MODE 3), as the original's last change of screen says.
    auto salvation = opened_game(folder);
    opengold::test::TourAccess::enter_script(salvation.session, 34, 0,
                                             {8, 8, opengold::por::MapDirection::north});
    fly_on(salvation.session);
    check(salvation.session.choose(salvation.session.snapshot().continue_ticket, 0),
          "Dock at Salvation");
    run_to_menu(salvation.session);
    check(salvation.session.snapshot().script_id == 17 && !salvation.session.snapshot().solar_map,
          "At Salvation the station's picture shows, not the solar map");
}

// The thirteen bodies, each flown to from Earth in a new game, and the
// places script 34 offers there (ECL2:34 8499h to 88B2h): the four planets'
// outposts, then each asteroid by its own name, which is how the screen's
// names of the bodies are known. Places a story opens later (Thule's prison,
// Juno's rendezvous) are not offered yet.
void each_body_offers_its_places(const std::filesystem::path &folder)
{
    static constexpr std::array<std::string_view, og::solar_bodies> places{
        "HIELO|MARIPOSA THREE|EXIT|",
        "NEW ELYSIUM|VENUS LOWLANDS|EXIT|",
        "SALVATION|TYCHO|EXIT|",
        "PAVONIS|MARS HIGH DESERT|EXIT|",
        "CERES|ASTEROID BASE|EXIT|",
        "VESTA|EXIT|",
        "FORTUNA|EXIT|",
        "PALLAS|EXIT|",
        "PSYCHE|EXIT|",
        "JUNO|EXIT|",
        "HYGEIA|COMM CENTER|EXIT|",
        "AURORA|EXIT|",
        "THULE|EXIT|"};
    for (std::size_t body = 0; body < places.size(); ++body)
    {
        if (body == 2)
        {
            continue; // Earth's, where the rocket starts (launch).
        }
        auto campaign = opened_game(folder);
        launch(campaign.session);
        (void)fly_to(campaign.session, body);
        const auto &s = campaign.session.snapshot();
        check(choices_of(s) == places[body], "Body " + std::to_string(body) + " offers " +
                                                 std::string(places[body]) + ": " + choices_of(s));
    }
}

void write_solar_map_fixture(const std::filesystem::path &folder, std::string_view path)
{
    auto campaign = opened_game(folder);
    launch(campaign.session);
    check(campaign.session.can_leave(), "The team is free to fly");
    opengold::write_campaign_file(
        std::filesystem::path(path),
        opengold::encode_campaign(*campaign.party, &campaign.session,
                                  opengold::campaign_asset_identity(folder), countdown));
}

// Readies the Warrior Runner to train to level 4, which owes a
// specialization: trained to 3 through the rules, its points left unspent,
// with level 4's experience (the test's, as if earned).
opengold::MemberId ready_runner_for_level_four(opengold::CampaignParty &party)
{
    const auto runner = party.state().slots.at(1);
    auto record = *og::buck_rogers_record_of(party.game_record(runner));
    check(record.creature.name == "Runner" && record.creature.level == 2, "Runner is level 2");
    opengold::RandomState random{4};
    record.creature.experience = 500000;
    og::train_buck_rogers_character(record.creature, countdown, random);
    record.creature.experience =
        *og::career_experience_for_level(Profession::warrior, 4, countdown);
    party.keep_game_record(runner, og::encode_ground_record(record));
    return runner;
}

// The team at Salvation's HQ, its team menu asking who will train.
void open_salvation_training(opengold::por::RolfTourSession &session)
{
    opengold::test::TourAccess::enter_script(session, 34, 0,
                                             {8, 8, opengold::por::MapDirection::north});
    fly_on(session);
    check(session.choose(session.snapshot().continue_ticket, 0), "Dock at Salvation");
    answer(session, "HQ");
    for (int page = 0;
         page < 8 && choices_of(session.snapshot()).find("Train Runner") == std::string::npos;
         ++page)
    {
        check(session.choose(session.snapshot().continue_ticket, 0), "Go on at HQ");
        run_to_menu(session);
    }
    check(choices_of(session.snapshot()).find("Train Runner") != std::string::npos,
          "HQ's team menu offers Runner's training: " + choices_of(session.snapshot()));
}

// Training at Salvation's HQ (chargen.pas TrainingMenu): Train waits for the
// Warrior's specialization and the skill points with the record unchanged;
// they are kept at once when finished, and the team menu shows again.
void training_waits_for_its_choices(const std::filesystem::path &folder)
{
    auto campaign = opened_game(folder);
    auto &session = campaign.session;
    auto &party = *campaign.party;
    const auto runner = ready_runner_for_level_four(party);
    const auto before = *og::buck_rogers_record_of(party.game_record(runner));

    const auto levels_due = std::ranges::count_if(party.state().roster,
                                                  [&party](const auto &member)
                                                  {
                                                      return party.level_due(member);
                                                  });

    check(levels_due == 1 && party.level_due(party.member(runner)),
          "Only Runner has the experience for a level");
    open_salvation_training(session);
    const auto &menu = session.snapshot();
    const auto train = std::ranges::find(menu.choices, "Train Runner");
    check(session.choose(menu.continue_ticket,
                         static_cast<std::size_t>(train - menu.choices.begin())),
          "Train Runner");
    check(session.snapshot().phase == opengold::por::TourPhase::training &&
              session.buck_rogers_training() && session.buck_rogers_training()->member == runner,
          "Training waits for Runner's choices");
    const auto &choices = session.buck_rogers_training()->choices;
    check(choices.character().level == 4 && choices.specializations_owed() == 1 &&
              choices.spending().career_points() == 40 &&
              og::encode_ground_record(*og::buck_rogers_record_of(party.game_record(runner))) ==
                  og::encode_ground_record(before),
          "The level is the trainee's, its record unchanged until the choices are kept");
    check(!session.choose(menu.continue_ticket, 0), "The team menu waits for the training");
    check(opengold::test::throws<std::logic_error>(
              [&]
              {
                  session.finish_buck_rogers_training();
              }),
          "The specialization owed must be chosen");
    check(!session.specialize_in_training(200), "Only a weapon the menu offers");
    const auto gun = og::readied_weapon(before.items, before.types);
    check(gun.has_value(), "Runner has a readied gun");
    const auto weapon = before.items[*gun].type;
    check(session.specialize_in_training(weapon), "Runner specializes in its gun");
    const auto skill = og::career_skills(Profession::warrior).front();
    const int level = og::level_of(before.creature.skills, skill);
    for (int point = 0; point < 15; ++point)
    {
        check(session.raise_training_skill(skill) == og::SkillRefusal::none, "A career point");
    }
    check(session.raise_training_skill(skill) == og::SkillRefusal::at_level_maximum,
          "At most 15 in a skill");
    session.finish_buck_rogers_training();
    const auto kept = *og::buck_rogers_record_of(party.game_record(runner));
    check(kept.creature.level == 4 && og::level_of(kept.creature.skills, skill) == level + 15 &&
              og::specialization_level(kept.creature, weapon) ==
                  og::specialization_level(before.creature, weapon) + 1 &&
              kept.creature.hit_point_maximum > before.creature.hit_point_maximum,
          "The record keeps the level, the specialization and the skill points");
    check(!party.level_due(party.member(runner)), "Runner has no other level to gain");
    const auto &after = session.snapshot();
    check(!session.buck_rogers_training() &&
              after.phase == opengold::por::TourPhase::awaiting_continue &&
              after.dialogue.find("Runner trains to level 4.") != std::string::npos &&
              choices_of(after).find("Train Runner") == std::string::npos,
          "The team menu shows again: " + after.dialogue + " [" + choices_of(after) + "]");
}

// The save the training pages' screen check loads (buck_rogers_training_tests.gd):
// a new team on the solar map in Earth's orbit, Runner ready to train to 4.
void write_training_fixture(const std::filesystem::path &folder, std::string_view path)
{
    auto campaign = opened_game(folder);
    (void)ready_runner_for_level_four(*campaign.party);
    launch(campaign.session);
    check(campaign.session.can_leave(), "The team is free to fly");
    opengold::write_campaign_file(
        std::filesystem::path(path),
        opengold::encode_campaign(*campaign.party, &campaign.session,
                                  opengold::campaign_asset_identity(folder), countdown));
}

// The hospital of an outpost of script 99 as its script runs it
// (docs/PROJECT-REFERENCE.md, "The outposts"): the wounded member is healed to
// full Hit Points for 160 times the multiplier of 16, from the bank's
// account when it holds the fee, else from the patient's credits, else not
// at all; the shipped script compared one byte of the fee and never refused
// (Bugs). The bank's account and the wound are the test's.
struct HospitalVisit
{
    bool healed{};
    unsigned bank{};
};

HospitalVisit visit_hospital(const std::filesystem::path &folder, std::uint16_t bank)
{
    auto campaign = opened_game(folder);
    auto &session = campaign.session;
    auto &party = *campaign.party;
    // The bank's account (4CE2h), four bytes.
    opengold::test::TourAccess::set_variable(session, opengold::por::EclAddress{0x4CE2}, bank);
    opengold::test::TourAccess::set_variable(session, opengold::por::EclAddress{0x4CE4}, 0);
    // The rocket flies to Mercury and docks at its Hielo station, outpost 0;
    // the flight's days have healed the team, and then one is hurt.
    dock_at_outpost(session, 0);
    const auto member = party.state().slots[0];
    auto record = *og::buck_rogers_record_of(party.game_record(member));
    record.creature.hit_points = static_cast<std::uint16_t>(record.creature.hit_points - 3);
    party.keep_game_record(member, og::encode_ground_record(record));
    answer(session, "HOSPITAL");
    const auto healed = [&]
    {
        const auto now = og::buck_rogers_record_of(party.game_record(member));
        return now->creature.hit_points == now->creature.hit_point_maximum;
    };
    // The hospital asks whom to heal; it may ask what to do first.
    for (int pick = 0; pick < 4 && !healed(); ++pick)
    {
        run_to_menu(session);
        const auto &s = session.snapshot();
        const auto name = std::ranges::find_if(s.choices,
                                               [](const std::string &choice)
                                               {
                                                   return choice == "Jock" ||
                                                          choice.find("HEAL") != std::string::npos;
                                               });
        if (name == s.choices.end())
        {
            break;
        }
        check(session.choose(s.continue_ticket, static_cast<std::size_t>(name - s.choices.begin())),
              "Choose the patient");
    }
    return {healed(), opengold::test::TourAccess::machine(session).variable(
                          opengold::por::EclAddress{0x4CE2})};
}

void the_hospital_heals_for_its_fee(const std::filesystem::path &folder)
{
    const auto paid = visit_hospital(folder, 10000);
    check(paid.healed && paid.bank == 10000 - 2560,
          "The hospital heals for 2,560 credits from the bank's account: " +
              std::to_string(paid.bank));
    // Neither the bank's 100 credits nor the patient's 1,000 pay the fee.
    const auto refused = visit_hospital(folder, 100);
    check(!refused.healed && refused.bank == 100,
          "The hospital refuses a patient no one can pay for: " + std::to_string(refused.bank));
}

// Runs the session on, reading each page, until its script stops.
void run_to_rest(opengold::por::RolfTourSession &session, const std::string &what)
{
    for (unsigned screen = 0; screen < 200; ++screen)
    {
        session.advance(1);
        const auto &snapshot = session.snapshot();
        check(snapshot.phase != TourPhase::faulted, what + " runs: " + snapshot.diagnostic);
        if (snapshot.phase == TourPhase::completed)
        {
            return;
        }
        if (snapshot.phase == TourPhase::awaiting_continue)
        {
            check(session.choose(snapshot.continue_ticket, 0), what + " goes on");
        }
    }
    throw std::runtime_error(what + " does not stop");
}

// A double of the team's `model` joins as an NPC, as a script adds one.
void add_npc_double(opengold::CampaignParty &party, opengold::MemberId model, std::string source)
{
    auto record = og::buck_rogers_record_of(party.game_record(model)).value();
    record.creature.npc = 0x80 | 50;
    const auto id =
        party.recruit(std::move(source),
                      opengold::Character(*party.character_rules(), og::buck_rogers_draft(record),
                                          opengold::por::CharacterAppearance{}),
                      50);
    party.keep_game_record(id, og::encode_ground_record(record));
}

// The Baby Lowlander's ADD NPC (ECL5:81 8C25h), as the DOS game adds anyone
// to a team of fewer than eight, whatever its members are (saveload.pas
// AddCreatureToParty; #898): it joins last in the team's order, as
// AddCharToParty appends it, and is the selected member (#914), with both
// NPC positions taken too, and the save keeps it there. A team of eight takes
// no one, and the script goes on (its SAVE sets 4CB1h) with the team and its
// selected member as they were.
void the_baby_lowlander_joins_any_team_below_eight(const std::filesystem::path &folder)
{
    enum class Team
    {
        one_npc,
        two_npcs_and_five_pcs,
        eight
    };
    for (const auto team : {Team::one_npc, Team::two_npcs_and_five_pcs, Team::eight})
    {
        auto campaign = start_campaign(folder);
        auto &party = *campaign.party;
        auto &session = campaign.session;
        run_to_rest(session, "Countdown's opening");
        // The Lowlander village, where the team's walk meets the baby.
        opengold::test::TourAccess::enter(session, 81, {13, 3, opengold::por::MapDirection::north});
        run_to_rest(session, "The walk into the Lowlander village");
        const auto model = party.state().slots[0];
        add_npc_double(party, model, "check:first-npc");
        if (team != Team::one_npc)
        {
            add_npc_double(party, model, "check:second-npc");
        }
        if (team == Team::two_npcs_and_five_pcs)
        {
            party.remove(party.state().slots[2]);
        }
        opengold::test::TourAccess::select_character(session, opengold::PartySlot{1});
        const auto before = party.state().slots;
        const auto roster = party.state().roster.size();
        opengold::test::TourAccess::run_from(session, 81, 0x8C25);
        run_to_rest(session, "The Baby Lowlander's ADD NPC");
        check(session.script_variable(opengold::por::EclAddress{0x4CB1}) == 1,
              "The script goes on past ADD NPC to its SAVE");
        const auto &slots = party.state().slots;
        const auto baby = std::ranges::find_if(party.state().roster,
                                               [](const auto &member)
                                               {
                                                   return member.npc_source == "buck-rogers:61";
                                               });
        if (team == Team::eight)
        {
            check(slots == before && party.state().roster.size() == roster &&
                      baby == party.state().roster.end(),
                  "A team of eight takes no Baby Lowlander");
            check(opengold::test::TourAccess::selected_character(session).index == 1,
                  "The refused ADD NPC keeps the selected member");
            continue;
        }
        check(baby != party.state().roster.end() && slots[7] == baby->id,
              "The Baby Lowlander joins last in the team's order");
        check(opengold::test::TourAccess::selected_character(session).index == 7 &&
                  party.state().selected_slot.index == 7,
              "The Baby Lowlander is the selected member");
        const auto assets = opengold::campaign_asset_identity(folder);
        const auto saved = opengold::encode_campaign(party, &session, assets, countdown);
        const auto restored = opengold::decode_campaign(saved, *campaign.creation,
                                                        party.rule_module(), assets, &session);
        auto restored_party = std::make_shared<opengold::CampaignParty>(
            og::rules_module(opengold::load_original_content(folder, countdown)),
            campaign.creation);
        restored_party->restore(restored.party);
        check(restored_party->state().slots == slots, "The save keeps each member in its position");
        if (team != Team::two_npcs_and_five_pcs)
        {
            continue;
        }
        // A player character joins in a free position while fewer than six
        // are in the team (chargen.pas AddCharacterMenu), an NPC's too.
        opengold::RandomState random{898};
        const auto new_pc = [&]
        {
            return opengold::Character(
                *campaign.creation,
                og::buck_rogers_draft(
                    new_member(folder, Race::terran, Profession::warrior, "Late", random)),
                opengold::por::CharacterAppearance{});
        };
        party.remove(slots[6]);
        const auto sixth = party.add_pc(new_pc());
        check(slots[6] == sixth, "The team's sixth player character joins a free NPC position");
        party.remove(slots[7]);
        bool refused = false;
        try
        {
            (void)party.add_pc(new_pc());
        }
        catch (const std::runtime_error &)
        {
            refused = true;
        }
        check(refused && !slots[7], "No seventh player character joins the team");
    }
}

// What the walk met: each failure with where it happened, each hand-off to a
// screen the engine does not have yet with where it was reached, and counts.
struct WalkLog
{
    std::map<std::string, std::vector<std::string>> needs, handoffs;
    std::map<std::string, unsigned> counts;
};

// The script of the fight on a boarded ship's decks (ECL3:52), which the
// ship fights' scripts load after a boarding.
constexpr unsigned boarding_script = 52;
const std::string decks_fights = "fights on a boarded ship's decks (script 52)";
const std::string boardings_counted = "ship fights won by boarding";

// The orders a simple player gives in a ship fight, wanting the enemy's
// decks: the pilot boards when it may and closes while it can; anyone takes
// the helm when it is offered; the rest aim at the engines, which stop a
// ship, or fire, load an empty mount, jury-rig or tend the wounded.
og::ShipOrder walk_ship_order(const og::ShipCombat &fight)
{
    using Action = og::ShipAction;
    const auto orders = fight.legal_orders();
    const auto offered = [&orders](const og::ShipOrder &order)
    {
        return std::ranges::find(orders, order) != orders.end();
    };
    for (const og::ShipOrder order :
         {og::ShipOrder{.action = Action::board}, og::ShipOrder{.action = Action::command},
          og::ShipOrder{.action = Action::close},
          og::ShipOrder{.action = Action::target, .system = og::ShipSystem::engines},
          og::ShipOrder{.action = Action::fire}, og::ShipOrder{.action = Action::aid}})
    {
        if (offered(order))
        {
            return order;
        }
    }
    for (const auto &order : orders)
    {
        if (order.action == Action::load || order.action == Action::jury_rig)
        {
            return order;
        }
    }
    return {.action = Action::quit};
}

// The ship fight SHIP COMBAT waits on, played through the session as the
// ship-combat screen plays it, by walk_ship_order; the team tries to dodge
// every ram. Then its end goes to the session.
bool play_ship_fight(opengold::por::RolfTourSession &session, WalkLog &log,
                     const std::string &where)
{
    auto &fight = opengold::por::ship_fight(session, {});
    for (int step = 0; step < 5000 && !fight.over(); ++step)
    {
        if (fight.awaits_dodge())
        {
            fight.answer_dodge(true);
        }
        else if (fight.awaits_round())
        {
            fight.play_round();
        }
        else
        {
            fight.submit(walk_ship_order(fight));
        }
    }
    if (!fight.over())
    {
        log.needs["A ship fight did not end"].push_back(where);
        return false;
    }
    const auto end = fight.end();
    ++log.counts[end.boarded        ? boardings_counted
                 : end.outcome == 0 ? std::string("ship fights won")
                                    : std::string("ship fights lost or broken off")];
    return session.finish_ship_combat(session.snapshot().continue_ticket);
}

// A ground fight, every side played by the game's own computer: the members
// as Quick plays them (choose_quick_command), the enemies as the game's
// monsters choose (choose_demo_command).
bool fight(Campaign &campaign, const std::filesystem::path &folder, WalkLog &log,
           const std::string &where)
{
    // Which tile set the arena is drawn with, in zero gravity or not, and
    // whether it asks for a tile the set's file lacks (docs/PROJECT-REFERENCE.md).
    {
        const auto &session = campaign.session;
        const auto machine = opengold::test::TourAccess::machine(session);
        const unsigned kind = machine.variable(opengold::por::EclAddress{0x4BE6}) & 0xFF;
        const unsigned ground = machine.variable(opengold::por::EclAddress{0x4BB7}) & 0xFF;
        const auto set = opengold::por::buck_rogers_tile_set(kind);
        const auto tiles = opengold::test::TourAccess::buck_rogers_tiles(session, set.file);
        const auto pose = session.snapshot().pose;
        const bool zero_g = (kind & 0x10) != 0;
        ++log.counts[std::string("fights on ") + std::string(set.file) +
                     (zero_g ? " in zero gravity" : "")];
        check(session.pending_encounter()->zero_gravity == zero_g,
              "A fight is in zero gravity where its area's kind says");
        for (std::uint32_t seed = 1; seed <= 20; ++seed)
        {
            const auto arena = opengold::por::buck_rogers_battlefield(
                session.map(), pose.x, pose.y, kind, session.snapshot().script_id, ground, seed,
                static_cast<unsigned>(tiles));
            if (arena.missing_tiles > 0)
            {
                ++log.counts[std::string("arenas asking for a tile ") + std::string(set.file) +
                             " lacks (kind " + std::to_string(kind) + ")"];
            }
        }
    }
    opengold::CombatDemo combat(
        og::rules_module(opengold::load_original_content(folder, countdown)));
    combat.campaign_party(campaign.party);
    combat.encounter(*campaign.session.pending_encounter(), 7);
    for (int command = 0;
         command < 4000 && combat.combat().snapshot().outcome == opengold::rules::Outcome::ongoing;
         ++command)
    {
        const auto &session = combat.combat();
        const auto state = session.snapshot();
        const auto actor =
            std::ranges::find(state.combatants, state.actor, &opengold::rules::CombatantView::id);
        const bool member = actor != state.combatants.end() &&
                            actor->side == opengold::rules::Side::party &&
                            !opengold::is_ally(state.actor);
        const auto chosen =
            member ? opengold::choose_quick_command(session, true, opengold::Searching::everyone)
                   : opengold::choose_demo_command(session, opengold::Searching::everyone,
                                                   opengold::default_difficulty);
        if (!combat.submit(chosen))
        {
            log.needs["A fight stopped at " + chosen.verb].push_back(where);
            return false;
        }
    }
    const auto result = combat.combat().snapshot();
    ++log.counts["fights ended " + std::to_string(static_cast<int>(result.outcome))];
    return campaign.session.resolve_combat(result);
}

// Plays what the session asks until the event ends: the first choice of a
// menu, then the last once it comes back twice; 1 or A typed; treasure left;
// shops left; fights played; ship fights played (play_ship_fight).
void play(Campaign &campaign, const std::filesystem::path &folder, WalkLog &log,
          const std::string &where)
{
    auto &session = campaign.session;
    std::map<std::string, unsigned> shown;
    bool solar_map_noted = false;
    std::size_t diagnosed = session.script_diagnostics().size();
    const auto attribute = [&]
    {
        const auto &found = session.script_diagnostics();
        for (; diagnosed < found.size(); ++diagnosed)
        {
            log.needs[found[diagnosed]].push_back(where);
        }
    };
    for (int step = 0; step < 800; ++step)
    {
        const auto &s = session.snapshot();
        if (s.solar_map && !solar_map_noted)
        {
            solar_map_noted = true;
            ++log.counts["events reaching the solar map"];
        }

        switch (s.phase)
        {
        case TourPhase::running:
            session.advance(1.0);
            continue;
        case TourPhase::awaiting_continue:
            // OPENGOLD_WALK_TRACE prints what each menu says, to see a loop by.
            if (std::getenv("OPENGOLD_WALK_TRACE"))
            {
                std::cout << where << ": " << s.dialogue.substr(0, 120) << " [";
                for (const auto &choice : s.choices)
                {
                    std::cout << choice << "|";
                }
                std::cout << "]\n";
            }
        {
            // A menu that comes back (an outpost's) is answered with each
            // choice in turn; once each has been taken twice the walk has
            // seen what it offers and goes on elsewhere.
            std::string menu;
            for (const auto &choice : s.choices)
            {
                menu += choice + "|";
            }
            const auto times = ++shown[menu];
            if (s.choices.empty())
            {
                log.needs["A menu without choices"].push_back(where);
                return;
            }
            if (s.choices.size() > 1 && times > 2 * s.choices.size() + 2)
            {
                ++log.counts["menus explored to the end"];
                attribute();
                return;
            }
            const auto pick = (times - 1) % s.choices.size();
            if (!session.choose(s.continue_ticket, pick))
            {
                log.needs["A choice was refused: " + s.choices[pick]].push_back(where);
                return;
            }
            continue;
        }
        case TourPhase::awaiting_input:
            if (!session.input(s.continue_ticket, s.number_input ? "1" : "A"))
            {
                log.needs["An answer was refused"].push_back(where);
                return;
            }
            continue;
        case TourPhase::treasure:
            (void)session.leave_treasure(s.continue_ticket);
            continue;
        case TourPhase::shopping:
            (void)session.leave_shop(s.continue_ticket);
            continue;
        case TourPhase::ship_combat:
            ++log.counts["ship fights with enemy type " +
                         std::to_string(s.ship_combat->enemy_type)];
            if (!play_ship_fight(session, log, where))
            {
                log.needs["A ship fight's end was refused"].push_back(where);
                attribute();
                return;
            }
            continue;
        case TourPhase::combat:
            if (s.script_id == boarding_script && !session.monster_picture())
            {
                ++log.counts[decks_fights];
            }
            if (session.monster_picture())
            {
                (void)session.start_encounter();
                continue;
            }
            if (!session.pending_encounter() || !fight(campaign, folder, log, where))
            {
                log.needs["A fight ended without a result: " + s.diagnostic].push_back(where);
                attribute();
                return;
            }
            continue;
        case TourPhase::faulted:
            log.needs[s.diagnostic].push_back(where);
            attribute();
            return;
        default:
            ++log.counts["events ended in phase " + std::to_string(static_cast<int>(s.phase))];
            attribute();
            return;
        }
    }
    log.needs["An event ran too long"].push_back(where);
    attribute();
}

// A new game, its opening played.
Campaign opened(const std::filesystem::path &folder, WalkLog &log)
{
    auto campaign = start_campaign(folder);
    play(campaign, folder, log, "opening");
    return campaign;
}

// ECL CLOCK passes its amount of the unit its second operand names
// (eclvm.pas EclClock, GameTime.AdvanceTime): a search's 5 tens of minutes
// (ECL4:66 9FEFh), before LOOK FURTHER?
void the_clock_passes_its_unit(const std::filesystem::path &folder)
{
    WalkLog log;
    auto campaign = opened(folder, log);
    const auto before = campaign.party->state().time_minutes;
    opengold::test::TourAccess::run_from(campaign.session, 66, 0x9FEF);
    const auto passed = campaign.party->state().time_minutes - before;
    check(passed == 50, "ECL CLOCK passes 50 minutes, not " + std::to_string(passed));
}

// The ship fights no walk of the maps reaches without flying the solar map,
// each by the instruction where its setup begins (the type of ship into
// 4C61h, the pilot and the to-hit): the hail a RAM cruiser does not believe
// (ECL2:34 8A54h), a Hubble, and the escape from the Mariposa (ECL6:95
// 8B63h), an Adder.
struct ShipFightSetup
{
    unsigned script{};
    std::uint32_t address{};
};

constexpr ShipFightSetup hail_ship_fight{34, 0x8A54}, escape_ship_fight{95, 0x8B63};

// A ship fight run from its setup, from a new game's opening, on the
// script's dice `seed`: the session waits in its ship-fight phase.
Campaign at_ship_fight(const std::filesystem::path &folder, const ShipFightSetup &setup,
                       std::uint32_t seed)
{
    WalkLog log;
    auto campaign = opened(folder, log);
    opengold::test::TourAccess::seed_dice(campaign.session, seed);
    opengold::test::TourAccess::run_from(campaign.session, setup.script, setup.address);
    auto &session = campaign.session;
    for (int step = 0; step < 50 && session.snapshot().phase != TourPhase::ship_combat; ++step)
    {
        if (session.snapshot().phase == TourPhase::awaiting_continue)
        {
            (void)session.continue_dialogue(session.snapshot().continue_ticket);
            continue;
        }
        session.advance(1.0);
    }
    return campaign;
}

void poison_two_crew(opengold::CampaignParty &party)
{
    // One dose for two poisoned crew members. Leave the first four
    // positions at their stations so the pilot can still withdraw.
    for (std::size_t i = 0; i < 6; ++i)
    {
        const auto id = party.state().slots[i];
        auto record = og::buck_rogers_record_of(party.game_record(id)).value();
        for (const auto skill :
             {og::Skill::treat_poisoning, og::Skill::first_aid, og::Skill::treat_light_wounds,
              og::Skill::treat_serious_wounds, og::Skill::treat_critical_wounds})
        {
            record.creature.skills[static_cast<unsigned>(skill) - 1] = 0;
        }
        std::erase_if(record.items,
                      [](const br::Item &item)
                      {
                          return item.type == og::antidote_type;
                      });
        if (i == 0)
        {
            br::Item dose;
            dose.type = og::antidote_type;
            dose.quantity = 1;
            record.items.push_back(dose);
        }
        if (i >= 4)
        {
            og::poison_kills(record.creature);
        }
        party.keep_game_record(id, og::encode_ground_record(record));
    }
}

// SHIP COMBAT opens the ship fight through the session (docs/PROJECT-REFERENCE.md,
// "Ship combat"): the enemy of the call's type named as the first of its
// type, the team's ship from 4D00h and the team as the crew. Its end goes to
// the script: a lost or broken-off fight leaves outcome 1 in 4BBAh and
// post-combat mode 0; a boarding outcome 0 and mode 1, and script 95 loads
// script 52, whose fight on the enemy's decks follows; the repairs follow
// that fight, as it sets mode 2.
void ship_fights_play_through_the_session(const std::filesystem::path &folder)
{
    const opengold::por::EclAddress outcome{0x4BBA}, post_combat_mode{0x4D7C};
    const auto cell =
        [](const opengold::por::RolfTourSession &session, opengold::por::EclAddress address)
    {
        return opengold::test::TourAccess::machine(session).variable(address);
    };
    {
        auto campaign = at_ship_fight(folder, escape_ship_fight, 1);
        auto &session = campaign.session;
        check(session.snapshot().phase == TourPhase::ship_combat &&
                  session.snapshot().ship_combat &&
                  *session.snapshot().ship_combat == opengold::por::ShipCombatCall{2, 1, 80, 16},
              "The escape's SHIP COMBAT waits for the Adder type, pilot 80, to-hit 16");
        check(!session.finish_ship_combat(session.snapshot().continue_ticket),
              "A ship fight not yet played has no end to give");
        poison_two_crew(*campaign.party);
        auto &fight = opengold::por::ship_fight(session, {});
        check(fight.ship(og::ShipSide::enemy).name == "Adder" &&
                  fight.ship(og::ShipSide::party).name == "Maelstrom Rider" && fight.range() == 8 &&
                  fight.crew().size() == 6,
              "The fight opens at range 8 against the first Adder, the team aboard the Maelstrom "
              "Rider");
        // The helm taken, the pilot withdraws until the enemy is lost.
        for (int step = 0; step < 200 && !fight.over(); ++step)
        {
            const auto orders = fight.legal_orders();
            if (fight.awaits_dodge())
            {
                fight.answer_dodge(true);
                continue;
            }
            if (fight.awaits_round())
            {
                fight.play_round();
                continue;
            }
            for (const auto action :
                 {og::ShipAction::command, og::ShipAction::withdraw, og::ShipAction::quit})
            {
                if (std::ranges::find(orders, og::ShipOrder{.action = action}) != orders.end())
                {
                    fight.submit({.action = action});
                    break;
                }
            }
        }
        check(fight.over() && fight.end().outcome == 1 && !fight.end().boarded,
              "Withdrawing loses the enemy from the scanners");
        const auto pilot = fight.pilot();
        const auto fight_ticket = session.snapshot().continue_ticket;
        check(session.finish_ship_combat(fight_ticket) &&
                  session.snapshot().phase == TourPhase::ship_combat,
              "The first dose offer holds the native ship script");
        const auto *after = opengold::por::ship_fight_aftermath(session);
        check(after && after->medical_care && after->medical_care->offer()->patient == 4 &&
                  !after->repairs,
              "Repairs wait while the first ship patient is offered a dose");
        const auto first = session.snapshot().continue_ticket;
        check(!session.finish_ship_combat(fight_ticket, true) &&
                  session.finish_ship_combat(first) &&
                  session.snapshot().continue_ticket == first &&
                  session.finish_ship_combat(first, false),
              "Polling preserves the offer and a stale answer cannot use the dose");
        after = opengold::por::ship_fight_aftermath(session);
        const auto second = session.snapshot().continue_ticket;
        check(
            after && after->medical_care && after->medical_care->offer()->patient == 5 &&
                !session.finish_ship_combat(first, true) &&
                session.finish_ship_combat(second, true),
            "The declined dose reaches the next patient exactly once before the fight's end goes to the script");
        const auto patient_status = [&](std::size_t i)
        {
            return og::status_of(og::buck_rogers_record_of(
                                     campaign.party->game_record(campaign.party->state().slots[i]))
                                     ->creature);
        };
        check(patient_status(4) == og::BuckRogersStatus::comatose &&
                  patient_status(5) == og::BuckRogersStatus::unconscious,
              "The ship campaign commits the declined and accepted patients' health");
        check(opengold::por::ship_fight_aftermath(session) &&
                  !opengold::por::ship_fight_aftermath(session)->team_destroyed &&
                  opengold::por::ship_fight_aftermath(session)->repairs,
              "The repairs follow a fight that did not board");
        check(cell(session, outcome) == 1 && cell(session, post_combat_mode) == 0,
              "Outcome 1 and post-combat mode 0 are in the script's memory");
        check(cell(session, opengold::por::EclAddress{0x4D92}) == 1,
              "The next Adder-type ship takes the next name");
        check(pilot && og::buck_rogers_record_of(
                           campaign.party->game_record(campaign.party->state().slots[*pilot]))
                               ->creature.pilot != 0,
              "The member who took the helm stays the team's pilot");
    }
    bool boarded = false;
    for (std::uint32_t seed = 1; seed <= 20 && !boarded; ++seed)
    {
        auto campaign = at_ship_fight(folder, escape_ship_fight, seed);
        auto &session = campaign.session;
        WalkLog log;
        if (!play_ship_fight(session, log, "escape") || !log.counts.contains(boardings_counted))
        {
            continue;
        }
        boarded = true;
        for (int step = 0; step < 50 && session.snapshot().phase != TourPhase::combat; ++step)
        {
            if (session.snapshot().phase == TourPhase::awaiting_continue)
            {
                (void)session.continue_dialogue(session.snapshot().continue_ticket);
                continue;
            }
            session.advance(1.0);
        }
        check(session.snapshot().script_id == boarding_script &&
                  session.snapshot().phase == TourPhase::combat,
              "After the boarding, script 52's fight on the enemy's decks follows");
        check(cell(session, opengold::por::EclAddress{0x4C61}) == 2,
              "Script 52 fights on the decks of the ship type the fight named (4C61h)");
    }
    check(boarded, "The walk's orders board the Adder on one of twenty sets of dice");
}

// A new game whose team boarded the Hubble whose hail went wrong and won the
// fight through its airlock: the way onto map 52, the boarded ship's decks,
// as a player reaches it. Tries the script's dice from 1 until the walk's
// orders board and the team stands aboard, at most twenty; none when the
// team falls every time.
std::optional<Campaign> boarded(const std::filesystem::path &folder, WalkLog &log,
                                const std::string &where)
{
    for (std::uint32_t seed = 1; seed <= 20; ++seed)
    {
        auto campaign = at_ship_fight(folder, hail_ship_fight, seed);
        const auto boardings = log.counts[boardings_counted];
        if (!play_ship_fight(campaign.session, log, where) ||
            log.counts[boardings_counted] == boardings)
        {
            continue;
        }
        play(campaign, folder, log, where);
        if (campaign.session.can_leave())
        {
            return campaign;
        }
    }
    return std::nullopt;
}

// The ship-combat screen's check fights with the walk's team, from its
// campaign save (tests/ship_combat_view_tests.gd).
void write_ship_fixture(const std::filesystem::path &folder)
{
    const auto campaign = start_campaign(folder, true);
    for (const auto id : campaign.party->state().slots)
    {
        if (!id)
        {
            continue;
        }
        const auto record = og::buck_rogers_record_of(campaign.party->game_record(id));
        if (og::career_from_record(record->creature.career) == Profession::engineer)
        {
            check(og::skill_value(record->creature, Skill::repair_nuclear_engine) > 0,
                  "The ship crew's Engineer can boost the engines");
        }
        if (og::career_from_record(record->creature.career) == Profession::rocket_jock)
        {
            check(og::skill_value(record->creature, Skill::sensor_operation) > 0,
                  "The ship crew's Rocketjock can work the sensors");
        }
    }
    const auto directory = std::filesystem::path(OPENGOLD_BINARY_DIR) / "countdown-ship-fixtures";
    std::filesystem::create_directories(directory);
    opengold::write_campaign_file(
        directory / "countdown-team.save",
        opengold::encode_campaign(*campaign.party, nullptr,
                                  opengold::campaign_asset_identity(folder), countdown));
    poison_two_crew(*campaign.party);
    opengold::write_campaign_file(
        directory / "countdown-poisoned-team.save",
        opengold::encode_campaign(*campaign.party, nullptr,
                                  opengold::campaign_asset_identity(folder), countdown));
}

// The fight the Buck Rogers combat screen's check plays (tests/
// buck_combat_view_tests.gd): a new Rocketjock carrying one of the game's
// own chaff grenades, not yet readied, on its turn, and a RAM warrior. Its
// items are named by the game's item words.
void write_buck_view_fixture(const std::filesystem::path &folder)
{
    using opengold::rules::Side;
    const auto stock = opengold::load_buck_rogers_stock(folder, countdown);
    const auto chaff = std::ranges::find_if(stock.templates,
                                            [](const br::Item &item)
                                            {
                                                return og::cloud_of(og::projectile_kind(item)) ==
                                                       og::CloudMatter::chaff;
                                            });
    check(chaff != stock.templates.end(), "Countdown has a chaff grenade");
    auto grenade = *chaff;
    grenade.quantity = 1;
    grenade.flags = static_cast<std::uint8_t>(grenade.flags & ~br::Item::readied);
    check(og::item_name(grenade, stock.item_words) != "?", "The chaff grenade has its name");
    opengold::RandomState random{2026};
    auto thrower = new_member(folder, Race::terran, Profession::rocket_jock, "BUCK", random);
    thrower.creature.base_combat = 60;
    thrower.items = {grenade};
    const auto session = opengold::load_campaign(folder, countdown);
    const auto &warrior = session.resources()->buck_rogers_creatures.at(30);
    const auto participant = [](opengold::rules::EntityId id, Side side, opengold::rules::Cell cell,
                                const og::GroundRecord &record)
    {
        opengold::rules::Participant p;
        p.id = id;
        p.name = record.creature.name;
        p.definition = p.name;
        p.side = side;
        p.cell = cell;
        p.character_profile = og::encode_ground_record(record);
        return p;
    };
    opengold::rules::Encounter encounter;
    encounter.battlefield.width = 12;
    encounter.battlefield.height = 8;
    encounter.battlefield.terrain = std::vector(96, opengold::rules::Terrain::open);
    encounter.participants = {
        participant(1, Side::party, {1, 4}, thrower),
        participant(2, Side::opposition, {4, 4}, {warrior.creature, warrior.items, stock.types})};
    const auto module = og::rules_module(opengold::load_original_content(folder, countdown));
    auto fight = module->create(std::move(encounter), 78);
    for (int turns = 0; turns < 20 && fight->snapshot().actor != 1; ++turns)
    {
        const auto legal = fight->legal_commands();
        const auto end = std::ranges::find(legal, "end", &opengold::rules::Command::verb);
        check(end != legal.end() && fight->submit(*end), "The warrior's turn is ended");
    }
    const auto legal = fight->legal_commands();
    const auto ready = std::ranges::find(legal, "ready", &opengold::rules::Command::verb);
    check(fight->snapshot().actor == 1 && ready != legal.end() &&
              ready->label == og::item_name(grenade, stock.item_words),
          "The thrower may ready the named grenade");
    const auto directory = std::filesystem::path(OPENGOLD_BINARY_DIR) / "buck-combat-fixtures";
    std::filesystem::create_directories(directory);
    std::ofstream out(directory / "chaff.save", std::ios::binary);
    out << fight->save();
    check(bool(out), "The Buck Rogers combat view fixture is written");
    std::ofstream name(directory / "chaff-name.txt", std::ios::binary);
    name << og::item_name(grenade, stock.item_words);

    // Out of doors, a Medic with one of the game's jetpacks readied and the
    // skill to fly it, on its turn.
    const auto jetpack =
        std::ranges::find_if(stock.templates,
                             [&](const br::Item &item)
                             {
                                 return item.type < stock.types.size() &&
                                        stock.types[item.type].slot == og::gear_slot::jetpack;
                             });
    check(jetpack != stock.templates.end(), "Countdown has a jetpack");
    auto flyer = new_member(folder, Race::terran, Profession::medic, "BUCK", random);
    og::level_of(flyer.creature.skills, Skill::use_jetpack) = 100;
    auto pack = *jetpack;
    pack.flags = static_cast<std::uint8_t>(pack.flags | br::Item::readied);
    flyer.items = {pack};
    opengold::rules::Encounter outdoors;
    outdoors.battlefield.width = 12;
    outdoors.battlefield.height = 8;
    outdoors.battlefield.terrain = std::vector(96, opengold::rules::Terrain::open);
    outdoors.outdoors = true;
    outdoors.participants = {
        participant(1, Side::party, {2, 2}, flyer),
        participant(2, Side::opposition, {10, 6}, {warrior.creature, warrior.items, stock.types})};
    auto flight = module->create(std::move(outdoors), 5);
    for (int turns = 0; turns < 20 && flight->snapshot().actor != 1; ++turns)
    {
        const auto offered = flight->legal_commands();
        const auto end = std::ranges::find(offered, "end", &opengold::rules::Command::verb);
        check(end != offered.end() && flight->submit(*end), "The warrior's turn is ended");
    }
    const auto offered = flight->legal_commands();
    check(std::ranges::find(offered, "jetpack", &opengold::rules::Command::verb) != offered.end(),
          "The Medic may take off");
    std::ofstream flying(directory / "jetpack.save", std::ios::binary);
    flying << flight->save();
    check(bool(flying), "The jetpack fixture is written");
}

// Every map: entered as its script's entry has it, then every square looked
// at, its event played; an event that takes the team away is played from a
// new game. Then every script without a map of its own, entered. Prints what
// the scripts need that the engine lacks and where the solar map and ship
// fights hand off to their screens.
bool walk(const std::filesystem::path &folder)
{
    constexpr unsigned outposts_map = 99;
    WalkLog log;
    auto campaign = opened(folder, log);
    const auto maps = opengold::test::TourAccess::area_scripts(campaign.session);
    std::set<unsigned> mapped;
    for (const auto &[map, script] : maps)
    {
        mapped.insert(script);
        // OPENGOLD_WALK_MAP walks that map alone (a planning aid).
        if (const char *only = std::getenv("OPENGOLD_WALK_MAP");
            only && std::to_string(map) != only)
        {
            continue;
        }
        const auto enter = [&]
        {
            const auto where = "map " + std::to_string(map) + " entry";
            try
            {
                // The boarded ship's decks are reached as a player reaches
                // them: by boarding the enemy in a ship fight.
                if (script == boarding_script)
                {
                    auto aboard = boarded(folder, log, where);
                    if (!aboard)
                    {
                        // A team fresh from creation may lose the fight
                        // through the airlock; that is the game, not a lack.
                        ++log.counts["boardings whose airlock fight the walk's team lost"];
                        return false;
                    }
                    campaign = std::move(*aboard);
                    return campaign.session.snapshot().area_id == map &&
                           campaign.session.can_leave();
                }
                campaign = opened(folder, log);
                // Map 99, the Mariposa's top, takes the outposts' script
                // (99) of its number, which runs the outpost the team last
                // docked at (Mercury's Hielo here) and leaves the team at its
                // menus, not on the map; script 95 plays the map, entered
                // below.
                if (map == outposts_map)
                {
                    dock_and_launch(campaign.session, 0);
                }
                opengold::test::TourAccess::enter(campaign.session, map,
                                                  {8, 8, opengold::por::MapDirection::north});
                play(campaign, folder, log, where);
            }
            catch (const std::exception &error)
            {
                log.needs[error.what()].push_back(where);
                return false;
            }
            return campaign.session.snapshot().area_id == map && campaign.session.can_leave();
        };
        if (!enter())
        {
            log.handoffs["a map its entry does not stand the team on"].push_back(
                "map " + std::to_string(map));
            continue;
        }
        ++log.counts["maps walked"];
        for (unsigned y = 0; y < 16; ++y)
        {
            for (unsigned x = 0; x < 16; ++x)
            {
                const auto where = "map " + std::to_string(map) + " " + std::to_string(x) + "," +
                                   std::to_string(y);
                auto &session = campaign.session;
                if ((session.snapshot().area_id != map || !session.can_leave()) && !enter())
                {
                    ++log.counts["maps not reentered"];
                    x = y = 16;
                    break;
                }
                try
                {
                    opengold::test::TourAccess::place(campaign.session,
                                                      {x, y, opengold::por::MapDirection::north});
                    if (campaign.session.explore(opengold::por::ExplorationCommand::look))
                    {
                        ++log.counts["squares looked at"];
                        play(campaign, folder, log, where);
                    }
                }
                catch (const std::exception &error)
                {
                    log.needs[error.what()].push_back(where);
                }
            }
        }
    }
    // Each new game loads the campaign again, so the scripts are listed first.
    std::vector<unsigned> scripts;
    for (const auto &[script, program] : opengold::test::TourAccess::programs(campaign.session))
    {
        scripts.push_back(script);
    }
    for (const auto script : scripts)
    {
        if (mapped.contains(script) || script == 18)
        {
            continue;
        }
        // The outposts' script (99) runs the outpost the solar map's script
        // landed at: the walk flies the rocket from Earth to each body and
        // takes its outpost from the body's menu.
        constexpr unsigned outposts_script = 99;
        const unsigned visits =
            script == outposts_script ? static_cast<unsigned>(outposts.size()) : 1U;
        for (unsigned visit = 0; visit < visits; ++visit)
        {
            const auto where = "script " + std::to_string(script) +
                               (visits > 1 ? " outpost " + std::to_string(visit) : std::string{});
            campaign = opened(folder, log);
            try
            {
                if (script == outposts_script)
                {
                    const auto flown = campaign.party->state().time_minutes;
                    dock_at_outpost(campaign.session, visit);
                    log.counts["solar map steps flown"] +=
                        static_cast<unsigned>((campaign.party->state().time_minutes - flown) /
                                              (og::rocket_step_days * 24 * 60));
                    ++log.counts["outposts docked at from the solar map"];
                }
                else
                {
                    opengold::test::TourAccess::enter_script(
                        campaign.session, script, 0, {8, 8, opengold::por::MapDirection::north});
                }
                play(campaign, folder, log, where);
                ++log.counts["scripts without a map entered"];
                // On the wildernesses of Venus and Mars the team steps about
                // the big picture, as its random fights come on it.
                using Command = opengold::por::ExplorationCommand;
                static constexpr std::array steps{Command::east,      Command::south,
                                                  Command::west,      Command::north,
                                                  Command::southeast, Command::northwest};
                for (unsigned step = 0; step < 60 && campaign.session.can_leave(); ++step)
                {
                    if (!campaign.session.explore(steps[(step / 5) % steps.size()]))
                    {
                        break;
                    }
                    ++log.counts["wilderness steps"];
                    play(campaign, folder, log, where + " step " + std::to_string(step));
                }
            }
            catch (const std::exception &error)
            {
                log.needs[error.what()].push_back(where);
            }
        }
    }
    // The ship fights no walk of the maps reaches, each played on new dice
    // until the team boards the enemy, or ten times.
    for (const auto &setup : {hail_ship_fight, escape_ship_fight})
    {
        for (std::uint32_t seed = 1; seed <= 10; ++seed)
        {
            const auto where = "script " + std::to_string(setup.script) + "'s ship fight, dice " +
                               std::to_string(seed);
            const auto boardings = log.counts[boardings_counted];
            campaign = opened(folder, log);
            try
            {
                opengold::test::TourAccess::seed_dice(campaign.session, seed);
                opengold::test::TourAccess::run_from(campaign.session, setup.script, setup.address);
                play(campaign, folder, log, where);
            }
            catch (const std::exception &error)
            {
                log.needs[error.what()].push_back(where);
            }
            if (log.counts[boardings_counted] > boardings)
            {
                break;
            }
        }
    }
    for (const auto &[what, count] : log.counts)
    {
        std::cout << what << ": " << count << "\n";
    }
    for (const auto &[what, places] : log.handoffs)
    {
        std::cout << "Hand-off to " << what << ": " << places.size() << " times, first at "
                  << places.front() << "\n";
    }
    for (const auto &[what, places] : log.needs)
    {
        std::cout << "NEEDS " << what << " (" << places.size() << "): " << places.front();
        for (std::size_t n = 1; n < places.size() && n < 6; ++n)
        {
            std::cout << "; " << places[n];
        }
        std::cout << "\n";
    }
    return log.needs.empty();
}
} // namespace

int main(int argc, char **argv)
{
    const auto folder = opengold::test::installed_game_folder(countdown);
    if (folder.empty())
    {
        std::cout << "Countdown to Doomsday's files are not here.\n";
        return 0;
    }
    try
    {
        if (argc > 1 && std::string_view(argv[1]) == "--walk")
        {
            return walk(folder) ? 0 : 1;
        }
        // --solar-map-fixture=PATH writes the save the solar map's screen
        // check loads (solar_map_tests.gd): a new team on the solar map, out
        // of Earth's orbit, free to fly.
        if (constexpr std::string_view flag = "--solar-map-fixture=";
            argc > 1 && std::string_view(argv[1]).starts_with(flag))
        {
            write_solar_map_fixture(folder, std::string_view(argv[1]).substr(flag.size()));
            std::cout << "Countdown's solar map fixture written.\n";
            return 0;
        }
        if (constexpr std::string_view flag = "--training-fixture=";
            argc > 1 && std::string_view(argv[1]).starts_with(flag))
        {
            write_training_fixture(folder, std::string_view(argv[1]).substr(flag.size()));
            std::cout << "Countdown's training fixture written.\n";
            return 0;
        }
        the_team_is_its_records(folder);
        the_campaign_opens(folder);
        the_clock_passes_its_unit(folder);
        arenas_use_the_tiles_the_files_hold(folder);
        the_solar_map_flies(folder);
        each_body_offers_its_places(folder);
        the_hospital_heals_for_its_fee(folder);
        the_baby_lowlander_joins_any_team_below_eight(folder);
        training_waits_for_its_choices(folder);
        the_title_music_plays(folder);
        ship_fights_play_through_the_session(folder);
        write_ship_fixture(folder);
        write_buck_view_fixture(folder);
        std::cout << "Countdown to Doomsday's campaign passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
