#ifndef OPENGOLD_TESTS_SCRIPT_CATALOG_KIT_H
#define OPENGOLD_TESTS_SCRIPT_CATALOG_KIT_H

// Unlimited Adventures' part of the script catalog. Its designs hold event
// records, not scripts, and the kit comes without a design, so the catalog is
// the kinds of event and the triggers the kit's own loop knows (mapevent.c,
// events_run and event_test): each kind played to its end under every kind of
// answer, going on to the event the original goes on to, and each trigger met
// and not met. What the services, treasures and words of each kind do is
// ua_session_tests' (its routes and its walk of every square).

#include "installed_games.h"
#include "opengold/original_rules.h"
#include "opengold/ua_design.h"
#include "opengold/ua_session.h"
#include "script_catalog_stage.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace opengold::test
{

using KitEvent = std::array<std::uint8_t, 20>;

// ---- A design to play them in ----

// One area made from the kit's dungeon template. The party steps north onto
// the square that holds event 1; events 10 and on mark that they ran.
constexpr unsigned kit_area = 5, kit_event_x = 8, kit_event_y = 8;
constexpr unsigned chained = 10, first_branch = 11, second_branch = 12;

inline void write_design_file(const std::filesystem::path &path,
                              const std::vector<std::uint8_t> &bytes)
{
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char *>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
    check(file.good(), "The test design's file is written");
}

// A special item (kind 38): it sets quest flag `flag` to 1 (event_flag_set).
constexpr KitEvent mark(unsigned flag)
{
    KitEvent event{};
    event[0] = 38;
    event[8] = static_cast<std::uint8_t>(flag);
    return event;
}

// `events` are the area's first; none reaches the marks' numbers.
inline ua::DesignFiles kit_design(const std::filesystem::path &kit,
                                  const std::vector<KitEvent> &events)
{
    constexpr std::ptrdiff_t events_at = 3786, event_size = 20;
    constexpr std::size_t columns_at = 27, squares_at = 322, square_size = 6, square_event = 4;
    const ua::DesignFiles templates(kit, {});
    auto area = *templates.data("GEO", kit_area);
    auto at = area.begin() + events_at;
    for (const auto &event : events)
    {
        at = std::ranges::copy(event, at).out;
    }
    for (const unsigned flag : {chained, first_branch, second_branch})
    {
        std::ranges::copy(mark(flag), area.begin() + events_at +
                                          static_cast<std::ptrdiff_t>(flag - 1) * event_size);
    }
    area.at(squares_at + (kit_event_y * area.at(columns_at) + kit_event_x) * square_size +
            square_event) = 1;

    // The game record's start: this area, its first entry.
    constexpr std::size_t start_area_at = 0x30, start_entry_at = 0x31;
    auto record = *templates.data("GAME", 1);
    record.at(start_area_at) = kit_area;
    record.at(start_entry_at) = 1;

    const auto folder = std::filesystem::path(OPENGOLD_BINARY_DIR) / "opengold_script_catalog.dsn";
    std::filesystem::create_directories(folder);
    write_design_file(folder / "GEO005.DAT", area);
    write_design_file(folder / "GAME001.DAT", record);
    return {kit, folder};
}

// ---- Playing an event ----

// How a run answers: the first menu's choice (the last where there are
// fewer), then the last choice of every other; every fight's end.
struct KitAnswers
{
    std::size_t first{};
    rules::Outcome fight{rules::Outcome::victory};
};

struct KitRun
{
    ua::UaSession session;
    std::shared_ptr<CampaignParty> party;

    [[nodiscard]] bool ran(unsigned marker) const
    {
        return session.quest_flag(marker) != 0;
    }
};

inline void answer_the_kit(KitRun &run, const original::Content &content, const KitAnswers &answers,
                           const std::string &what)
{
    constexpr int most_answers = 100;
    auto choice = answers.first;
    for (int answered = 0; answered < most_answers; ++answered)
    {
        const auto &view = run.session.snapshot();
        if (view.inn_rest_offered)
        {
            run.session.decline_inn_rest();
            continue;
        }
        switch (view.phase)
        {
        case por::TourPhase::awaiting_continue:
        {
            const bool menu = !view.choices.empty();
            const auto last = menu ? view.choices.size() - 1 : 0;
            check(run.session.choose(view.continue_ticket, std::min(choice, last)),
                  what + ": the answer is taken");
            if (menu)
            {
                choice = last + most_answers;
            }
            break;
        }
        case por::TourPhase::awaiting_input:
            check(run.session.input(view.continue_ticket, "0"), what + ": the words are taken");
            break;
        case por::TourPhase::combat:
            check(run.session.resolve_combat(fight_end(
                      content, run.party, *run.session.pending_encounter(), answers.fight)),
                  what + ": the fight's end is taken");
            break;
        default:
            return;
        }
    }
    check(false, what + " never ends");
}

// A party of one human of each class on the square before the event's, facing
// it, walks onto it.
inline KitRun play_kit_events(const std::filesystem::path &kit, const std::vector<KitEvent> &events,
                              const std::string &what, const KitAnswers &answers = {},
                              bool searching = false)
{
    constexpr auto game = GoldBoxGame::unlimited_adventures;
    const auto files = kit_design(kit, events);
    // Every design here has the kit's own monsters and items.
    static const auto content = ua::load_design_content(files);
    const std::shared_ptr<const rules::CharacterRules> creation =
        original::character_rules(original::default_aging, game);
    auto party = std::make_shared<CampaignParty>(original::rules_module(content), creation);
    add_gold_box_party(*party, creation, game);
    party->select(PartySlot{0});
    KitRun run{ua::UaSession::start(files), party};
    run.session.campaign_party(party);
    run.session.place(kit_area, kit_event_x, kit_event_y + 1, por::MapDirection::north);
    run.session.set_searching(searching);
    check(run.session.explore(por::ExplorationCommand::forward), what + ": the party steps on");
    answer_the_kit(run, content, answers, what);
    check(run.session.diagnostics().empty(),
          what + ": " +
              (run.session.diagnostics().empty() ? "" : run.session.diagnostics().front()));
    return run;
}

// ---- Every kind ----

// A plain record of a kind and which marks it leads to: the event of byte 3
// (`chained`), or the branch its answer takes.
struct KitKind
{
    std::string_view name;
    KitEvent record{};
    // By the first answer, the last for every answer past them. Empty where
    // the kind leads nowhere: the party has moved, so no chain runs.
    std::vector<unsigned> leads_to;
};

inline const std::vector<KitKind> &kit_kinds()
{
    // Byte 0 the kind, byte 3 the chained event; the rest by its form. The
    // monster is MONST record 1, the companion 70h.
    constexpr std::uint8_t next = chained, one = first_branch, two = second_branch;
    static const std::vector<KitKind> kinds{
        {"COMBAT", {1, 0, 0, next, 0, 0, 0, 100, 2, 1}, {chained}},
        {"TEXT", {2, 0, 0, next}, {chained}},
        {"GIVE TREASURE", {3, 0, 0, next, 50}, {chained}},
        {"DAMAGE", {4, 0, 0, next, 0, 0, 0, 0, 1, 1, 2}, {chained}},
        {"STAIRS", {5, 0, 0, next, 0, 0, 0, 8, 3, 4}, {}},
        {"TRAINING HALL", {6, 0, 0, next, 0, 0, 0, 0, 8, 10}, {chained}},
        {"TAVERN", {7, 0, 0, next}, {chained}},
        {"SHOP", {8, 0, 0, next, 0, 10}, {chained}},
        {"TEMPLE", {9, 0, 0, next, 5}, {chained}},
        // Its menu has no words, which is the first choice (event_menu).
        {"QUESTION BUTTONS", {10, 0, 0, next, 0, 0, 0, 0, 0, 0, one, two}, {first_branch}},
        {"TRANSFER MODULE", {11, 0, 0, next, 0, 0, 0, 8, 3, 4}, {}},
        {"GUIDED TOUR", {12, 0, 0, next, 0, 0, 2, 0, 0x0A}, {}},
        {"ADD NPC", {13, 0, 0, next, 0, 0, 0, 0, 0x70, 50}, {chained}},
        {"NPC SAYS", {14, 0, 0, next}, {chained}},
        // Two buttons: the first fights (byte 11h), the second gets away (12h).
        {"ENCOUNTER",
         {15, 0, 0, 0, 0, 0, 0, 0, 0, 8 | 3, 8 | 4, 0, 0, 0, 0, 0, 0, one, two},
         {first_branch, second_branch}},
        {"UTILITIES", {16, 0, 0, next, 1, 20, 7}, {chained}},
        {"SOUNDS", {17, 0, 0, next, 1}, {chained}},
        // Who tries: always succeeds (byte 10h), never succeeds (byte 0Fh).
        {"WHO TRIES, SURE",
         {18, 0, 0, next, 0, 0, 0, 0 << 2, 0, 1, 4 | 1, 0, 0, 0, 0, two, one},
         {first_branch}},
        {"WHO TRIES, HOPELESS",
         {18, 0, 0, next, 0, 0, 0, 1 << 2, 0, 1, 4 | 1, 0, 0, 0, 0, two, one},
         {second_branch}},
        // The six members in turn, each with the no gems it costs, or none.
        {"WHO PAYS",
         {19, 0, 0, next, 0, 0, 0, 1 << 2, 0, 0, 4 | 1, 0, 0, 0, 0, two, one},
         {one, one, one, one, one, one, two}},
        // One try; "0" is not the empty word it asks for.
        {"PASSWORD",
         {20, 0, 0, next, 0, 0, 0, 0, 0, 0, 4 | 1, 0, 0, 0, 0, two, one, 0, 0, 1},
         {second_branch}},
        {"QUESTION LIST", {21, 0, 0, next, 0, 0, 0, 0, 0, 0, one, two}, {first_branch}},
        {"SMALL TOWN", {22, 0, 0, next, 0, 0, 0, 0x3F, 8, 0xE0 | 10}, {chained}},
        {"CHAIN", {23, 0, 0, next, 0, 0, 0, 0, one}, {first_branch}},
        {"VAULT", {24, 0, 0, next}, {chained}},
        {"COMBAT TREASURE", {25, 0, 0, next, 50}, {chained}},
        {"GAIN EXPERIENCE", {26, 0, 0, next, 0, 0, 0, 0, 100}, {chained}},
        {"PASS TIME", {27, 0, 0, next, 0, 0, 0, 0, 0, 1, 5}, {chained}},
        {"CAMP", {29, 0, 0, next}, {chained}},
        {"REMOVE NPC", {32, 0, 0, next, 0, 0, 0, 0, 0x70}, {chained}},
        {"PICK ONE COMBAT", {33, 0, 0, next, 0, 0, 0, 100, 2, 1, 2, 1}, {chained}},
        {"TELEPORTER", {34, 0, 0, next, 0, 0, 0, 8, 3, 4}, {}},
        {"QUEST STAGE",
         {35, 0, 0, next, 0, 0, 0, 1 << 3, 20, 0, one, two},
         {first_branch, second_branch}},
        {"YES OR NO", {36, 0, 0, next, 0, 0, 0, 0, one, two}, {first_branch, second_branch}},
        {"TAVERN TALES", {37, 0, 0, next}, {chained}},
        {"SPECIAL ITEM", {38, 0, 0, next, 0, 0, 0, 0, 20}, {chained}},
    };
    return kinds;
}

// The numbers events_run's switch plays (mapevent.c): 1 to 38 without 28, 30
// and 31, which the kit's editor offers no form for either.
inline void check_every_kind_is_listed()
{
    for (unsigned kind = 1; kind <= 38; ++kind)
    {
        const bool played = kind != 28 && kind != 30 && kind != 31;
        const bool listed = std::ranges::any_of(kit_kinds(),
                                                [&](const KitKind &row)
                                                {
                                                    return row.record[0] == kind;
                                                });
        check(played == listed, "Event kind " + std::to_string(kind) + " has a case");
    }
}

inline void check_kind(const std::filesystem::path &kit, const KitKind &kind,
                       const KitAnswers &answers)
{
    const auto what = std::string(kind.name) + ", answer " + std::to_string(answers.first);
    const auto run = play_kit_events(kit, {kind.record}, what, answers);

    // A lost fight ends the adventure; won or fled, the events go on.
    const bool fights = kind.record[0] == 1 || kind.record[0] == 33;
    const bool lost = fights && answers.fight == rules::Outcome::defeat;
    const unsigned expected =
        lost || kind.leads_to.empty()
            ? 0
            : kind.leads_to.at(std::min(answers.first, kind.leads_to.size() - 1));
    for (const unsigned marker : {chained, first_branch, second_branch})
    {
        check(run.ran(marker) == (marker == expected),
              what + (marker == expected ? " leads to event " : " does not lead to event ") +
                  std::to_string(marker));
    }

    // Bytes 8 and 9 the row and column, byte 7's bits 2 and 3 the facing.
    if (kind.record[0] == 5 || kind.record[0] == 11 || kind.record[0] == 34)
    {
        const auto &pose = run.session.snapshot().pose;
        check(pose.x == 4 && pose.y == 3 && pose.facing == por::MapDirection::south,
              what + " moves the party");
    }
}

// ---- Every trigger ----

struct KitTrigger
{
    std::string_view name;
    unsigned number{}; // Byte 1, bits 3 to 7.
    std::uint8_t value{};
    bool met{};
    std::uint8_t flag{};  // What quest flag 20 holds first.
    std::uint8_t hours{}; // How long the party waits first.
    bool searching{};
};

inline const std::vector<KitTrigger> &kit_triggers()
{
    // Values: flag 20; a percentage; facings by bit (north 1, east 2); the
    // class groups and races by the kit's numbers (event_test; create.c).
    static const std::vector<KitTrigger> triggers{
        {"always", 0, 0, true},
        {"flag set", 1, 20, true, 1},
        {"flag set", 1, 20, false},
        {"flag clear", 2, 20, true},
        {"flag clear", 2, 20, false, 1},
        {"certain chance", 5, 100, true},
        {"searching", 6, 0, true, 0, 0, true},
        {"searching", 6, 0, false},
        {"not searching", 7, 0, true},
        {"not searching", 7, 0, false, 0, 0, true},
        {"facing north", 8, 1, true},
        {"facing east", 8, 2, false},
        {"quest done", 9, 20, true, 0xFF},
        {"quest done", 9, 20, false, 0x80},
        {"quest failed", 10, 20, true, 0x80},
        {"quest failed", 10, 20, false, 0xFF},
        {"quest under way", 11, 20, true, 3},
        {"quest under way", 11, 20, false, 0x80},
        {"quest under way", 11, 20, false, 0xFF},
        {"quest under way", 11, 20, false},
        {"Find Traps", 12, 0, false},
        {"no Find Traps", 13, 0, true},
        {"effect 18h", 14, 0, false},
        {"no effect 18h", 15, 0, true},
        {"a cleric", 16, 0, true},
        {"no such class", 16, 1, false},
        {"a fighter", 16, 2, true},
        {"a paladin", 16, 3, true},
        {"a ranger", 16, 4, true},
        {"a magic-user", 16, 5, true},
        {"a thief", 16, 6, true},
        {"an elf", 17, 0, false},
        {"a human", 17, 5, true},
    };
    return triggers;
}

// Event 1 sets flag 20, 2 waits, and 3 is the mark under its trigger. Byte
// 1's bit 2 stops the chain where the event ran, bit 1 where it did not.
inline void check_trigger(const std::filesystem::path &kit, const KitTrigger &trigger)
{
    const auto what = "Trigger " + std::to_string(trigger.number) + " (" +
                      std::string(trigger.name) + "), " + (trigger.met ? "met" : "not met");
    constexpr unsigned triggered = 13, stop_when_run = 4, stop_when_not = 2;
    for (const unsigned stops : {0U, stop_when_run, stop_when_not})
    {
        const KitEvent set{16, 0, 0, 2, 1, 20, trigger.flag};
        const KitEvent wait{27, 0, 0, 3, 0, 0, 0, 0, 0, trigger.hours};
        auto event = mark(triggered);
        event[1] = static_cast<std::uint8_t>(trigger.number << 3 | stops);
        event[2] = trigger.value;
        event[3] = chained;
        const auto run = play_kit_events(kit, {set, wait, event}, what, {}, trigger.searching);
        check(run.ran(triggered) == trigger.met, what);
        const bool stopped = stops == (trigger.met ? stop_when_run : stop_when_not);
        check(run.ran(chained) != stopped, what + ": its chain, bits " + std::to_string(stops));
    }
}

// Triggers 3 and 4 share the day out: from 6 to 20 is day.
inline void check_day_and_night(const std::filesystem::path &kit)
{
    unsigned days = 0;
    for (std::uint8_t hours = 0; hours < 24; ++hours)
    {
        constexpr unsigned by_day = 13, by_night = 14;
        const KitEvent wait{27, 0, 0, 2, 0, 0, 0, 0, 0, hours};
        auto day = mark(by_day), night = mark(by_night);
        day[1] = 3 << 3;
        day[3] = 3;
        night[1] = 4 << 3;
        const auto run = play_kit_events(kit, {wait, day, night}, "Day and night");
        check(run.ran(by_day) != run.ran(by_night), "It is day or night, not both");
        const auto hour = run.party->state().time_minutes / 60 % 24;
        check(run.ran(by_day) == (hour >= 6 && hour < 20),
              "Hour " + std::to_string(hour) + " is day or night as the kit has it");
        days += run.ran(by_day) ? 1U : 0U;
    }
    check(days == 14, "Fourteen hours of the day are light");
}

inline void check_the_kits_events(const std::filesystem::path &kit)
{
    check_every_kind_is_listed();
    for (const auto &kind : kit_kinds())
    {
        constexpr std::size_t most_choices = 8;
        for (std::size_t answer = 0; answer < most_choices; ++answer)
        {
            check_kind(kit, kind, {answer, rules::Outcome::victory});
        }
        for (const auto outcome : {rules::Outcome::defeat, rules::Outcome::fled})
        {
            check_kind(kit, kind, {0, outcome});
        }
    }
    for (const auto &trigger : kit_triggers())
    {
        check_trigger(kit, trigger);
    }
    check_day_and_night(kit);
}

} // namespace opengold::test

#endif
