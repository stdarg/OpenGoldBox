// Curse of the Azure Bonds' script commands as its original scripts use them
// (docs/PROJECT-REFERENCE.md): each event is played from the player's own
// files where they are here (installed_games.h), else from a script made for
// the check.
#include "opengold/campaign_party.h"
#include "opengold/campaign_save.h"
#include "opengold/campaign_session.h"
#include "opengold/character_creator.h"
#include "opengold/combat_demo.h"
#include "opengold/ecl.h"
#include "opengold/ecl_address.h"
#include "opengold/original.h"
#include "opengold/original_rules.h"
#include "opengold/original_content.h"
#include "installed_games.h"
#include "original_creation_support.h"
#include "test_support.h"
#include "tour_access.h"

#include <algorithm>
#include <chrono>
#include <optional>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace
{
using namespace opengold;
using por::EclAddress;
using por::TourPhase;
using test::check;
using test::TourAccess;

constexpr auto curse = GoldBoxGame::curse_of_the_azure_bonds;

// A party made under Curse's original rules from the player's files.
struct CurseParty
{
    original::Content content;
    std::shared_ptr<const rules::CharacterRules> creation;
    std::shared_ptr<CampaignParty> party;
};

CurseParty new_party(const std::filesystem::path &folder)
{
    CurseParty made;
    made.content = load_original_content(folder, curse);
    made.creation = original::character_rules(original::default_aging, curse);
    made.party =
        std::make_shared<CampaignParty>(original::rules_module(made.content), made.creation);
    return made;
}

MemberId add_member(CurseParty &made, std::string_view race, std::string_view profession,
                    const std::string &name, std::uint32_t seed, std::string_view alignment = {})
{
    CharacterCreator creator(made.creation, seed);
    creator.select(rules::CreationField::race, std::string(race));
    creator.select(rules::CreationField::character_class, std::string(profession));
    if (!alignment.empty())
    {
        creator.select(rules::CreationField::alignment, std::string(alignment));
    }
    creator.name(name);
    test::walk_original_creation(creator);
    const auto id = made.party->add_pc(creator.create_character());
    test::modify_to_the_highest(*made.party, id);
    return id;
}

// Runs the script until it waits for the player or ends.
void settle(por::RolfTourSession &session)
{
    for (int step = 0; step < 200 && session.snapshot().phase == TourPhase::running; ++step)
    {
        session.advance(1.0);
    }
}

std::string diagnostics(const por::RolfTourSession &session)
{
    return session.snapshot().diagnostic +
           (session.script_diagnostics().empty() ? "" : session.script_diagnostics().front());
}

// A new game of Curse with the party, its opening played to its end.
por::RolfTourSession opened(const std::filesystem::path &folder, const CurseParty &made)
{
    auto session = load_campaign(folder, curse);
    session.campaign_party(made.party);
    for (int n = 0; n < 200 && !session.can_leave(); ++n)
    {
        const auto phase = session.snapshot().phase;
        if (phase == TourPhase::running)
        {
            session.advance(1.0);
        }
        else if (phase == TourPhase::awaiting_continue)
        {
            check(session.choose(session.snapshot().continue_ticket, 0), "Play the opening");
        }
        else if (phase == TourPhase::treasure)
        {
            check(session.leave_treasure(session.snapshot().continue_ticket),
                  "Leave the opening's treasure");
        }
    }
    check(session.can_leave(), "The opening ends: " + diagnostics(session));
    return session;
}

// The party walks into `map` on a square with no event, its entry played.
void enter_quietly(por::RolfTourSession &session, unsigned map)
{
    const auto &geo = TourAccess::district_map(session, map);
    for (unsigned y = 0; y < geo.height; ++y)
    {
        for (unsigned x = 0; x < geo.width; ++x)
        {
            if (geo.at(x, y).event_number() == 0)
            {
                TourAccess::enter(session, map, {x, y, por::MapDirection::north});
                for (int n = 0; n < 100 && !session.can_leave(); ++n)
                {
                    if (session.snapshot().phase == TourPhase::running)
                    {
                        session.advance(1.0);
                    }
                    else
                    {
                        check(session.choose(session.snapshot().continue_ticket, 0),
                              "Play the map's entry");
                    }
                }
                check(session.can_leave() && session.snapshot().area_id == map,
                      "The party stands on map " + std::to_string(map) + ": " +
                          diagnostics(session));
                return;
            }
        }
    }
    throw std::runtime_error("No quiet square on map " + std::to_string(map));
}

// Plays the event to its end: the first answer, or No where it is offered,
// and any treasure left. Returns how many piles of items were left.
unsigned finish_event(por::RolfTourSession &session)
{
    unsigned piles = 0;
    for (int n = 0; n < 50 && !session.can_leave(); ++n)
    {
        settle(session);
        if (session.snapshot().phase == TourPhase::treasure)
        {
            check(session.treasure_entry_count() != 0, "Loot holds coins or items");
            piles += std::ranges::any_of(session.treasure_pile(),
                                         [&](const auto &item)
                                         {
                                             return !por::valuable_kind(session.game(), item);
                                         });
            check(session.leave_treasure(session.snapshot().continue_ticket), "Leave the treasure");
        }
        else if (session.snapshot().phase == TourPhase::awaiting_continue)
        {
            // A member asked for is the last, whom the tests keep standing.
            const auto &choices = session.snapshot().choices;
            const auto no = std::ranges::find(choices, "NO");
            const auto answer = session.snapshot().choosing_member ? choices.size() - 1
                                : no == choices.end()
                                    ? 0
                                    : static_cast<std::size_t>(no - choices.begin());
            check(session.choose(session.snapshot().continue_ticket, answer), "Answer the event");
        }
    }
    check(session.can_leave(), "The event ends: " + diagnostics(session));
    return piles;
}

// The choice whose label holds `label`, chosen.
void answer(por::RolfTourSession &session, std::string_view label)
{
    settle(session);
    const auto &choices = session.snapshot().choices;
    const auto found = std::ranges::find_if(choices,
                                            [&](const std::string &choice)
                                            {
                                                return choice.find(label) != std::string::npos;
                                            });
    check(session.snapshot().phase == TourPhase::awaiting_continue && found != choices.end(),
          "The script offers " + std::string(label) + ": " + session.snapshot().dialogue +
              diagnostics(session));
    check(session.choose(session.snapshot().continue_ticket,
                         static_cast<std::size_t>(found - choices.begin())),
          "Choose " + std::string(label));
    settle(session);
}

// FIND SPECIAL 20 (ECL5:50 0x83BE): a member under Resist Fire walks to a
// cask unhurt and opens it; one without takes the heat's 1d10 and may be
// driven back. The six casks open, and those that hold items give them.
void the_salamander_casks_open(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    const auto cleric = add_member(made, "human", "cleric", "Warded", 51);
    const auto fighter = add_member(made, "human", "fighter", "Bare", 52);
    auto session = opened(folder, made);
    enter_quietly(session, 50);
    check(made.party->rest(RestKind::long_rest).has_value(), "The cleric prepares her spells");
    made.party->choose_spells(cleric, {{}, std::vector<std::string>{"cleric:resist_fire"}});
    made.party->use_camp_action(cleric, cleric, "cast:cleric:resist_fire");
    constexpr std::uint32_t casks_offered = 0x8336;
    const auto cleric_hp = made.party->member(cleric).vitals.hit_points;
    // The casks opened (4C63h), and the piles found: three casks hold
    // items, the others nothing (the script's table at 97D1h).
    constexpr EclAddress casks_opened{0x4C63};
    unsigned piles = 0;
    for (std::uint32_t seed = 1;
         seed < 60 && TourAccess::machine(session).variable(casks_opened) < 6; ++seed)
    {
        TourAccess::seed_dice(session, seed);
        TourAccess::run_from(session, 50, casks_offered);
        answer(session, "YES");
        answer(session, "Warded");
        check(made.party->member(cleric).vitals.hit_points == cleric_hp,
              "The heat does not hurt the member under Resist Fire: " + diagnostics(session));
        // Each cask's items lie in a pile; then "try for another?" or "try
        // again?" is answered No.
        piles += finish_event(session);
    }
    check(TourAccess::machine(session).variable(casks_opened) == 6 && piles == 3,
          "All six casks open, and three give their items");

    // Without the spell the heat burns the member who goes.
    const auto fighter_hp = made.party->member(fighter).vitals.hit_points;
    TourAccess::run_from(session, 50, casks_offered);
    answer(session, "YES");
    answer(session, "Bare");
    check(made.party->member(fighter).vitals.hit_points < fighter_hp,
          "The heat burns a member without Resist Fire: " + session.snapshot().dialogue);
}

// How many of the member's memorized spells are this one.
std::size_t memorized(const CampaignParty &party, MemberId id, std::string_view spell)
{
    return static_cast<std::size_t>(std::ranges::count(party.memorized_spells(id), spell));
}

// SPELL 22, Find Traps, at the Shrine of Bane's altar (ECL4:33 0x8E2A): the
// member who has it memorized finds the trap door's trap and the script's
// clearing of 7C20h plus its place spends it; the disarm rolls against the
// remove-traps byte, 7CA7h, of the member who tries.
void find_traps_at_the_shrine_altar(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    const auto thief = add_member(made, "human", "thief", "Nimble", 61);
    const auto cleric = add_member(made, "human", "cleric", "Seeker", 62);
    auto session = opened(folder, made);
    enter_quietly(session, 32);
    check(made.party->rest(RestKind::long_rest).has_value(), "The cleric prepares her spells");
    made.party->choose_spells(cleric, {{}, std::vector<std::string>{"cleric:find_traps"}});
    check(memorized(*made.party, cleric, "cleric:find_traps") == 1, "Find Traps is memorized");
    constexpr std::uint32_t altar_menu = 0x8DCB;
    TourAccess::run_from(session, 33, altar_menu);
    answer(session, "DETECT TRAP");
    check(session.snapshot().dialogue.find("SEEKER DETECTS A TRAP!") != std::string::npos,
          "The cleric's Find Traps finds the trap: " + session.snapshot().dialogue +
              diagnostics(session));
    check(memorized(*made.party, cleric, "cleric:find_traps") == 0,
          "The script's write into her spells spends the spell");
    answer(session, "DISARM TRAP");
    answer(session, "Nimble");
    const auto remove_traps =
        original::skill_chance(made.party->member(thief).character.sheet().original->thief_skills,
                               original::ThiefSkill::find_remove_traps);
    check(remove_traps > 0 && TourAccess::machine(session).variable(EclAddress{0x7F79}) ==
                                  static_cast<std::uint16_t>(remove_traps),
          "The disarm reads the thief's remove-traps chance from 7CA7h");
    (void)finish_event(session);

    // With nobody holding the spell the script says so.
    TourAccess::run_from(session, 33, altar_menu);
    answer(session, "DETECT TRAP");
    check(session.snapshot().dialogue.find("NO DETECT TRAP SPELL IN PARTY.") != std::string::npos,
          "Nobody else holds Find Traps: " + session.snapshot().dialogue);
}

// The dead elf's pouch in the Cave of the Beholder (ECL4:34 0x879F): the
// script clears 7C00h plus the spell's place, in the record's name, where the
// Shrine clears 7C20h plus it. The original left the spell memorized and the
// name cut short; the spell is spent here, and the name kept.
void find_traps_at_the_dead_elfs_pouch(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    const auto cleric = add_member(made, "human", "cleric", "Seeker", 62);
    auto session = opened(folder, made);
    enter_quietly(session, 33);
    check(made.party->rest(RestKind::long_rest).has_value(), "The cleric prepares her spells");
    made.party->choose_spells(cleric, {{}, std::vector<std::string>{"cleric:find_traps"}});
    constexpr std::uint32_t pouch_menu = 0x86D7;
    TourAccess::run_from(session, 34, pouch_menu);
    answer(session, "CAST FIND TRAP");
    check(session.snapshot().dialogue.find("SEEKER DISCOVERS A TRAP!") != std::string::npos,
          "The cleric's Find Traps finds the pouch's trap: " + session.snapshot().dialogue +
              diagnostics(session));
    check(memorized(*made.party, cleric, "cleric:find_traps") == 0,
          "The script's clearing spends the spell");
    check(made.party->member(cleric).character.sheet().name == "Seeker",
          "The cleric keeps her name");
}

// Dagger Falls' bar (ECL1:80 0x8A48): the patrons the party will not leave
// for come on as sprite 18, which SPRIT1 lacks. In the towns' menus the
// script leaves the 3D view (its SAVE 0 into 4BE6h at 0x85DF), where the
// original loads no sprite, and the fight begins.
void the_dagger_falls_bar_fights(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    (void)add_member(made, "human", "fighter", "Brawler", 71);
    auto session = opened(folder, made);
    // Arrived at Dagger Falls (place 3, which a journey there leaves in
    // 4C9Ch), the party goes into the town and its bar.
    constexpr std::uint16_t dagger_falls = 3;
    TourAccess::set_variable(session, EclAddress{0x4C9C}, dagger_falls);
    constexpr unsigned overland_script = 80;
    TourAccess::enter_script(session, overland_script, 0, {0, 0, por::MapDirection::north});
    answer(session, "ENTER CITY");
    answer(session, "BAR");
    answer(session, "RELAX");
    check(session.snapshot().dialogue.find("DO YOU GO?") != std::string::npos,
          "The patrons grow surly: " + session.snapshot().dialogue + diagnostics(session));
    answer(session, "NO");
    check(session.snapshot().phase == TourPhase::combat && session.snapshot().sprite_frame == -1,
          "The bar's fight begins with no sprite shown: " + session.snapshot().dialogue +
              diagnostics(session));
}

// A journey from Tilverton through the wilderness (ECL1:80 0x8EA7): ECL
// CLOCK's second operand is the clock's unit, 4 its days.
void journeys_take_days(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    (void)add_member(made, "human", "fighter", "Traveller", 81);
    auto session = opened(folder, made);
    constexpr unsigned overland_script = 80;
    TourAccess::enter_script(session, overland_script, 0, {0, 0, por::MapDirection::north});
    answer(session, "JOURNEY ON");
    const auto before = made.party->state().time_minutes;
    answer(session, "SHADOWDALE");
    answer(session, "WILDERNESS");
    // The journey's days, from the script's table (4C06h).
    const auto days = TourAccess::machine(session).variable(EclAddress{0x4C06});
    constexpr std::uint64_t minutes_a_day = 24 * 60;
    check(days > 0 && made.party->state().time_minutes - before == days * minutes_a_day,
          "The journey takes its " + std::to_string(days) + " days: " +
              std::to_string(made.party->state().time_minutes - before) + " minutes passed");
}

// A step takes the original's minute, ten in Search mode (explore.pas,
// MovePartyForward3D), until the game's settings say otherwise.
void steps_take_their_set_time(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    (void)add_member(made, "human", "fighter", "Walker", 91);
    auto session = opened(folder, made);
    enter_quietly(session, 32);
    const auto milliseconds = [&made]
    {
        const auto &state = made.party->state();
        return state.time_minutes * 60000 + state.subminute_milliseconds;
    };

    struct Step
    {
        std::optional<por::StepTimes> set;
        bool searching;
        std::uint64_t takes_ms;
    };

    using std::chrono::minutes;
    using std::chrono::seconds;
    const por::StepTimes chosen{seconds{6}, minutes{20}};
    for (const auto &[set, searching, takes_ms] :
         {Step{{}, false, 60000}, Step{{}, true, 600000}, Step{chosen, false, 6000},
          Step{chosen, true, 1200000}})
    {
        if (set)
        {
            session.step_times(*set);
        }
        session.set_searching(searching);
        bool stepped = false;
        for (int turn = 0; turn < 4 && !stepped; ++turn)
        {
            const auto before = milliseconds();
            const auto from = session.snapshot().pose;
            stepped = session.explore(por::ExplorationCommand::forward) &&
                      (session.snapshot().pose.x != from.x || session.snapshot().pose.y != from.y);
            if (stepped)
            {
                check(milliseconds() - before == takes_ms,
                      "A step takes " + std::to_string(takes_ms) + " ms, not " +
                          std::to_string(milliseconds() - before));
            }
            else
            {
                settle(session);
                check(session.explore(por::ExplorationCommand::turn_right),
                      "The party turns: " + session.snapshot().dialogue + diagnostics(session));
            }
        }
        check(stepped, "The party steps on");
        settle(session);
        check(session.can_leave() && session.explore(por::ExplorationCommand::turn_around),
              "The party turns about: " + diagnostics(session));
    }
}

// Whole-party DAMAGE is rolled once (EclDamage): the Fire Knives' hideout
// deals 8d8 to everyone, with no saving throw (ECL2:4 0x8D16), the same to
// each member.
void whole_party_damage_is_one_roll(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    std::vector<MemberId> members;
    for (std::uint32_t n = 0; n < 4; ++n)
    {
        members.push_back(
            add_member(made, "human", "fighter", "Sturdy " + std::to_string(n), 91 + n));
    }
    auto session = opened(folder, made);
    enter_quietly(session, 4);
    std::vector<int> before;
    for (const auto id : members)
    {
        before.push_back(made.party->member(id).vitals.hit_points);
    }
    constexpr std::uint32_t whole_party_harm = 0x8D16;
    TourAccess::run_from(session, 4, whole_party_harm);
    settle(session);
    std::set<int> lost;
    for (std::size_t n = 0; n < members.size(); ++n)
    {
        const auto &vitals = made.party->member(members[n]).vitals;
        check(vitals.hit_points > 0, "Every member stands after the blast");
        lost.insert(before[n] - vitals.hit_points);
    }
    check(lost.size() == 1 && *lost.begin() >= 8,
          "Every member takes the one roll: " + session.snapshot().dialogue);
}

// The gods' disfavor before Moander's dragons (ECL5:53 0x8EFF): the script
// saves -6 to the party's to-hit cell and 5 to the monsters' (7F71h, 7F70h)
// before its COMBAT, and the fight adds them to the attack rolls
// (fxengine.pas, AttackRoll).
void the_gods_disfavor_reaches_the_fight(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    (void)add_member(made, "human", "fighter", "Doomed", 81);
    auto session = opened(folder, made);
    enter_quietly(session, 53);
    constexpr std::uint32_t disfavored = 0x8EFF;
    TourAccess::run_from(session, 53, disfavored);
    settle(session);
    if (session.monster_picture())
    {
        (void)session.start_encounter();
    }
    const auto &encounter = session.pending_encounter();
    check(session.snapshot().phase == TourPhase::combat && encounter.has_value(),
          "The dragons' fight waits: " + session.snapshot().dialogue + diagnostics(session));
    check(encounter->party_to_hit == -6 && !encounter->enemies.empty() &&
              std::ranges::all_of(encounter->enemies,
                                  [](const auto &enemy)
                                  {
                                      return enemy.original_strength.to_hit == 5;
                                  }),
          "The party fights at -6 to hit and the dragons at +5: party " +
              std::to_string(encounter->party_to_hit));
}

// A Ring of Wizardry taken off forgets the magic-user spells memorized past
// the slots it leaves, as the original does (viewchar.pas, ToggleItemEffect:
// the game's option, on by default); readied again, it gives none back. With
// the option off they stay memorized. The ring here is the casks' gauntlets
// given the ring's special byte, 81h.
void a_ring_of_wizardry_taken_off_forgets_its_spells(const std::filesystem::path &folder)
{
    for (const bool forgets : {true, false})
    {
        auto made = new_party(folder);
        const auto mage = add_member(made, "human", "magic_user", "Ringed", 93);
        made.party->forget_spells_past_worn_slots(forgets);
        auto session = opened(folder, made);
        auto ring = TourAccess::item_list(session, 50, 48).at(2);
        constexpr std::uint8_t wizardry = 0x81;
        ring.stored.raw[62] = wizardry;
        ring.stored.effect_codes[2] = wizardry;
        made.party->take_item(mage, ring);
        const auto worn = made.party->member(mage).character.inventory().items().back().id;
        made.party->equip(mage, worn);
        check(made.party->rest(RestKind::long_rest).has_value(), "The ringed mage rests");
        // Every copy of the first spell the rest offers, as it offers them.
        const auto offered = made.party->spell_choice_options(mage);
        check(!offered.preparation.empty(), "The ringed mage's rest offers spells");
        const auto first = offered.preparation.front().id;
        std::vector<std::string> chosen;
        for (const auto &option : offered.preparation)
        {
            if (option.id.substr(0, option.id.find('#')) == first.substr(0, first.find('#')))
            {
                chosen.push_back(option.id);
            }
        }
        made.party->choose_spells(mage, {{}, chosen});
        const auto ringed = made.party->memorized_spells(mage).size();
        made.party->unequip(mage, worn);
        const auto bare = made.party->memorized_spells(mage).size();
        made.party->equip(mage, worn);
        const auto again = made.party->memorized_spells(mage).size();
        check(ringed >= 2 && (forgets ? bare == ringed / 2 : bare == ringed) && again == bare,
              (forgets ? std::string("Off comes the ring, and half its spells are forgotten: ")
                       : std::string("With the option off the ring's spells stay: ")) +
                  std::to_string(ringed) + ", " + std::to_string(bare) + ", " +
                  std::to_string(again));
    }
}

// The fight the script started, won: every foe falls, the party stands as
// the fight's first moment left it.
void win_fight(por::RolfTourSession &session, const CurseParty &made)
{
    if (session.monster_picture())
    {
        (void)session.start_encounter();
    }
    check(session.snapshot().phase == TourPhase::combat && session.pending_encounter().has_value(),
          "A fight waits: " + session.snapshot().dialogue + diagnostics(session));
    // The fight's own session ends before its result is given.
    const auto result_of = [&]
    {
        CombatDemo fight(original::rules_module(made.content));
        fight.campaign_party(made.party);
        fight.encounter(*session.pending_encounter(), 7);
        return fight.combat().snapshot();
    };
    auto result = result_of();
    result.outcome = rules::Outcome::victory;
    for (auto &unit : result.combatants)
    {
        if (unit.side == rules::Side::opposition)
        {
            unit.dead = true;
            unit.conscious = false;
            unit.hit_points = 0;
            unit.status = "dead";
        }
    }
    check(session.resolve_combat(result), "The fight ends");
    settle(session);
}

bool has_member_named(const CampaignParty &party, std::string_view name)
{
    return std::ranges::any_of(party.state().slots,
                               [&](MemberId id)
                               {
                                   return id && party.member(id).character.sheet().name == name;
                               });
}

// Tirsheya (ECL6:66 0x8A04): the rakshasa joins (ADD NPC 67) and the script
// writes his name into his record; after the fight it finds him by that
// name and sends him away (DUMP, 0x8A8A).
void tirsheya_leaves_after_the_fight(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    for (std::uint32_t n = 0; n < 2; ++n)
    {
        (void)add_member(made, "human", "fighter", "Guard " + std::to_string(n), 101 + n);
    }
    auto session = opened(folder, made);
    enter_quietly(session, 66);
    constexpr std::uint32_t tirsheya_joins = 0x8A04;
    TourAccess::run_from(session, 66, tirsheya_joins);
    settle(session);
    check(has_member_named(*made.party, "TIRSHEYA"),
          "The rakshasa fights beside the party as Tirsheya: " + session.snapshot().dialogue +
              diagnostics(session));
    win_fight(session, made);
    (void)finish_event(session);
    check(!has_member_named(*made.party, "TIRSHEYA") &&
              std::ranges::count_if(made.party->state().slots,
                                    [](MemberId id)
                                    {
                                        return id != MemberId{};
                                    }) == 2,
          "Tirsheya leaves the party after the fight");
}

// The margoyles' rocks (ECL6:66 0x915A) are told as rocks.
void the_margoyles_throw_rocks(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    (void)add_member(made, "human", "fighter", "Target", 111);
    auto session = opened(folder, made);
    enter_quietly(session, 66);
    constexpr std::uint32_t rocks_thrown = 0x915A;
    TourAccess::run_from(session, 66, rocks_thrown);
    settle(session);
    const auto &told = session.snapshot().dialogue;
    check(told.find("A rock") != std::string::npos && told.find("rrow") == std::string::npos,
          "The margoyles' rocks are rocks: " + told + diagnostics(session));
}

// The sewer gang's surrender (ECL2:3 0x88DB, ROB 1, 75, 125): three
// quarters of the money, and each member's items, 125 in 100 for a light
// one, 75 for one heavier than 24 coins (50 less), each by its own weight.
// The original kept the lowered chance for every item after a heavy one;
// here a light item after the long sword still always goes.
void the_sewer_gang_robs_the_party(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    const auto robbed = add_member(made, "human", "fighter", "Robbed", 121);
    auto session = opened(folder, made);
    enter_quietly(session, 3);
    // The Salamander Cavern's casks hold a long sword (75 coins) and a mace
    // (30), both heavy, and scrolls and gauntlets (10), light.
    const auto &light = TourAccess::item_list(session, 50, 48);
    const auto &heavy = TourAccess::item_list(session, 50, 50);
    const auto weighs = [](const por::Equipment &item, bool heavy_item)
    {
        return heavy_item == (item.stored.weight > 24);
    };
    for (std::size_t n = 0; n < 3; ++n)
    {
        for (const auto &item : {heavy.at(n == 0 ? 2 : 0), light.at(n)})
        {
            made.party->take_item(robbed, item);
        }
    }
    check(weighs(heavy[2], true) && weighs(heavy[0], true) &&
              std::ranges::all_of(light,
                                  [&](const por::Equipment &item)
                                  {
                                      return weighs(item, false);
                                  }),
          "The items weigh as the test expects");
    const auto carried = [&](bool heavy_item)
    {
        const auto &m = made.party->member(robbed);
        return std::ranges::count_if(m.character.inventory().items(),
                                     [&](const InventoryItem &item)
                                     {
                                         return weighs(m.item_sources.at(item.id), heavy_item);
                                     });
    };
    const auto before = made.party->checkpoint();
    bool heavy_taken = false, heavy_kept = false;
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        auto state = before;
        state.random_state = RandomState{seed};
        made.party->restore(state);
        constexpr std::uint32_t surrender = 0x88DB;
        TourAccess::run_from(session, 3, surrender);
        (void)finish_event(session);
        check(carried(false) == 0, "Every light item is taken");
        heavy_taken = heavy_taken || carried(true) < 3;
        heavy_kept = heavy_kept || carried(true) > 0;
    }
    check(heavy_taken && heavy_kept, "A heavy item is taken three times in four");
}

void worn_constitution_survives_loading(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    const auto id = add_member(made, "human", "fighter", "Wearer", 131);
    auto session = opened(folder, made);
    auto item = TourAccess::item_list(session, 50, 48).at(2);
    item.stored.raw[62] = item.stored.effect_codes[2] = 0x86;
    made.party->take_item(id, item);
    const auto key = made.party->member(id).character.inventory().items().back().id;
    const auto maximum = [&]()
    {
        return made.party->member(id).character.sheet().hit_points;
    };
    const int base = maximum();
    made.party->equip(id, key);
    const int worn = maximum();
    const int current = made.party->member(id).vitals.hit_points;
    check(worn > base, "The girdle raises a fighter's maximum");
    const auto saved = encode_campaign(*made.party, nullptr, "girdle", curse);
    auto loaded =
        decode_campaign(saved, *made.creation, made.party->rule_module(), "girdle", nullptr);
    made.party->restore(loaded.party);
    check(maximum() == worn && made.party->member(id).vitals.hit_points == current,
          "Loading rebuilds the maximum without healing twice");
    made.party->unequip(id, key);
    check(maximum() == base, "Removing the girdle restores the original maximum");
}

// The member's record as Curse's scripts read it (SpecialReadZ1).
// The tower's note on explosive runes (ECL5:51 0x8C90): a magic-user reads
// it safely at five times its magic-user level in 100, by its class (+73h)
// and level (+C9h); anyone else sets off the runes.
void the_rune_paper_reads_class_and_level(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    const auto mage = add_member(made, "human", "magic_user", "Reader", 131);
    (void)add_member(made, "human", "fighter", "Bystander", 132);
    const auto level = made.party->member(mage).character.sheet().original->class_levels[5];
    const auto exercise = [&](int expected, bool mage_class)
    {
        auto session = opened(folder, made);
        // The tower's script runs from the caverns below it, where no fight
        // waits at the arrival.
        enter_quietly(session, 50);
        const auto unharmed = made.party->checkpoint();
        bool exploded = false, read_safely = false;
        for (std::uint32_t seed = 1; seed <= 30; ++seed)
        {
            TourAccess::seed_dice(session, seed);
            constexpr std::uint32_t who_reads = 0x8C52;
            TourAccess::run_from(session, 51, who_reads);
            answer(session, "Reader");
            const bool explodes = session.snapshot().dialogue.find("EXPLODES") != std::string::npos;
            // ECL5:51 dispatches on raw class 73h before multiplying C9h.
            // A changed fighter still follows the fighter branch.
            check(TourAccess::machine(session).variable(EclAddress{0x7CC9}) == expected,
                  "The selected record exposes active magic-user levels");
            if (explodes && mage_class)
            {
                check(TourAccess::machine(session).variable(EclAddress{0x7F79}) == 5 * expected,
                      "The safe chance is five times the magic-user level");
            }
            exploded = exploded || explodes;
            read_safely = read_safely || !explodes;
            (void)finish_event(session);
            made.party->restore(unharmed);
        }
        check(exploded && read_safely == mage_class,
              "Only active magic-user levels give a safe reading");
    };
    exercise(level, true);
    made.party->keep_class_change(mage, original::class_change(original::ClassSlot::fighter));
    exercise(0, false);
    made.party->add_coins(Coin::gold, 100000);
    for (int step = 1; step <= level; ++step)
    {
        made.party->award_experience(2'000'000, "test:reader-" + std::to_string(step), mage);
        made.party->train_at_hall_level(mage, 127U, {});
    }
    exercise(level, false);
}

// The Red Plume Commander's judgement (ECL3:16 0x8B4F): a paladin pleases him
// (+15 to 4C05h), a thief displeases him (-15), as the class byte +73h of
// the selected member says, the one the original's current character is.
void the_commander_judges_the_class(const std::filesystem::path &folder)
{
    const auto judged = [&](std::string_view profession, std::string_view alignment)
    {
        auto made = new_party(folder);
        (void)add_member(made, "human", profession, "Judged", 141, alignment);
        auto session = opened(folder, made);
        enter_quietly(session, 16);
        constexpr EclAddress favour{0x4C05};
        constexpr std::uint32_t class_judged = 0x8B4F;
        TourAccess::run_from(session, 16, class_judged);
        settle(session);
        // The script's arithmetic wraps below 0.
        return static_cast<int>(
            static_cast<std::int16_t>(TourAccess::machine(session).variable(favour)));
    };
    const int fighter = judged("fighter", "lawful_good");
    check(judged("paladin", "lawful_good") == fighter + 15, "A paladin pleases the Commander");
    check(judged("thief", "neutral") == judged("fighter", "neutral") - 15,
          "A thief displeases the Commander");
    // The alignment byte +D8h (0x8B87, 0x8B97): Lawful Good +10, Chaotic Evil -10.
    const int neutral = judged("fighter", "neutral");
    check(fighter == neutral + 10 && judged("fighter", "chaotic_evil") == neutral - 10 &&
              judged("fighter", "lawful_evil") == neutral,
          "The Commander favours the Lawful Good and distrusts the Chaotic Evil");
}

// Status (+100h): 80h for a member who cannot act. The Salamander Cavern's
// casks (ECL5:50 0x8394) send back one who is unconscious.
void an_unconscious_member_is_not_healthy_enough(const std::filesystem::path &folder)
{
    auto made = new_party(folder);
    // The one standing is the selected member, whose record the session
    // holds between events.
    (void)add_member(made, "human", "fighter", "Standing", 152);
    const auto fallen = add_member(made, "human", "fighter", "Fallen", 151);
    auto session = opened(folder, made);
    enter_quietly(session, 50);
    rules::HazardAttack blow{0, 0, 0, made.party->member(fallen).vitals.hit_points, {}};
    blow.automatic = true;
    (void)made.party->hazard_attack(fallen, blow);
    check(made.party->member(fallen).vitals.hit_points == 0 &&
              !made.party->member(fallen).vitals.dead,
          "The member lies unconscious");
    constexpr std::uint32_t casks_offered = 0x8336;
    TourAccess::run_from(session, 50, casks_offered);
    answer(session, "YES");
    answer(session, "Fallen");
    check(session.snapshot().dialogue.find("NOT HEALTHY ENOUGH") != std::string::npos,
          "An unconscious member is not healthy enough: " + session.snapshot().dialogue);
}

// Zhentil Keep's pickpocket (ECL4:32 0x8A42): CHECK PARTY's 7CA5h is the
// best Pick Pockets in the party, which a thief has and a fighter not.
void the_pickpocket_sees_a_loose_purse(const std::filesystem::path &folder)
{
    const auto sees = [&](std::string_view profession)
    {
        auto made = new_party(folder);
        (void)add_member(made, "human", profession, "Passer", 161);
        auto session = opened(folder, made);
        enter_quietly(session, 32);
        constexpr std::uint32_t purses_checked = 0x8A42;
        TourAccess::run_from(session, 32, purses_checked);
        settle(session);
        return session.snapshot().dialogue.find("A PICKPOCKET IN YOUR PARTY") != std::string::npos;
    };
    check(sees("thief") && !sees("fighter"), "A thief's Pick Pockets sees the loose purse");
}

} // namespace

int main()
{
    try
    {
        const auto folder = test::installed_game_folder(curse);
        if (folder.empty())
        {
            std::cout << "Curse's files are not here; its scripts' events are not played.\n";
        }
        else
        {
            the_salamander_casks_open(folder);
            find_traps_at_the_shrine_altar(folder);
            find_traps_at_the_dead_elfs_pouch(folder);
            the_dagger_falls_bar_fights(folder);
            journeys_take_days(folder);
            steps_take_their_set_time(folder);
            whole_party_damage_is_one_roll(folder);
            the_gods_disfavor_reaches_the_fight(folder);
            a_ring_of_wizardry_taken_off_forgets_its_spells(folder);
            tirsheya_leaves_after_the_fight(folder);
            the_margoyles_throw_rocks(folder);
            the_sewer_gang_robs_the_party(folder);
            the_rune_paper_reads_class_and_level(folder);
            worn_constitution_survives_loading(folder);
            the_commander_judges_the_class(folder);
            an_unconscious_member_is_not_healthy_enough(folder);
            the_pickpocket_sees_a_loose_purse(folder);
        }
        std::cout << "Curse script checks passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
