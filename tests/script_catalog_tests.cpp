// The catalog of every ECL script: each block of each installed game decodes,
// runs, and does today what it did when its row below was written.
//
// What is checked, and against what:
// - The decoding, jumps and data of every script, and that each map, picture,
//   creature, item list and script a literal operand names is in the game's
//   own archives: against the installed files.
// - That every instruction a script can reach runs without a refusal: by
//   playing the campaign from its opening and from each script's entries and
//   map events, and then each stretch of a script no play reached by itself.
// - What each script does: a digest of the cells, experience, fights,
//   treasure and travel its stretches leave behind. A DIGEST PINS TODAY'S
//   BEHAVIOR: it shows that something changed, and is no proof that the engine
//   plays the script as the original does. When a change to the engine is
//   meant to change a script, `--print GAME` prints the new rows.
// - The effect of the commands themselves: against the originals' routines
//   (eclvm.pas and eclmenu.pas, and Dark Queen's eclcmds.c), by constructed
//   scripts in every game (script_catalog_commands.h).
// - Unlimited Adventures, whose designs hold event records: each kind of event
//   and trigger of the kit's own loop (script_catalog_kit.h).
//
// Installed files of another edition than the rows' are played but not
// compared.
//
// No script text or bytes are here: rows hold numbers and hashes only.

#include "script_catalog_commands.h"
#include "script_catalog_digests.h"
#include "script_catalog_kit.h"
#include "script_catalog_stage.h"
#include "script_catalog_static.h"

#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>

namespace
{
using namespace opengold;
using por::EclInstruction;
using test::check;
using test::Checkpoint;
using test::mid_map;
using test::RunEnd;
using test::set_up_arrival;
using test::Stage;
using test::TourAccess;

using Program = std::shared_ptr<const por::EclProgram>;
using Programs = std::map<unsigned, Program>;

std::string hexadecimal(std::uint64_t value)
{
    std::ostringstream text;
    text << std::hex << std::uppercase << value << "h";
    return text.str();
}

// ---- What is known to refuse ----

// An event the engine turns away, or that never ends, for a reason in the
// script or in how this test reaches it. A row no run needs fails the test.
struct KnownRefusal
{
    GoldBoxGame game{};
    unsigned script{};
    std::string_view message; // How the engine's refusal starts.
    std::string_view why;
};

constexpr std::array<KnownRefusal, 5> known_refusals{{
    {GoldBoxGame::pool_of_radiance, 11, "Training hall without a known class word",
     "The hall's door sets the word; the stretch begins inside."},
    {GoldBoxGame::curse_of_the_azure_bonds, 82, "NPC needs an explicit supported conversion",
     "No script goes to 82, a prologue told by START.EXE's demonstration."},
    {GoldBoxGame::gateway_to_the_savage_frontier, 99, "The way to another area",
     "A developers' menu no other script goes to; its script 0 is on no disk."},
    {GoldBoxGame::matrix_cubed, 1, "The way to another area",
     "A developers' menu no other script goes to; its script 52 is on no disk."},
    {GoldBoxGame::dark_queen_of_krynn, 4, "NPC needs an explicit supported conversion",
     "ADD NPC 140 (A64Ch) names no creature of MONCHA.GLB; mon_load would read none either."},
}};

class Refusals
{
  public:
    explicit Refusals(GoldBoxGame game) : game_(game)
    {
    }

    void add(unsigned script, const std::string &message, const std::string &where)
    {
        for (std::size_t row = 0; row < known_refusals.size(); ++row)
        {
            const auto &known = known_refusals[row];
            if (known.game == game_ && known.script == script && message.starts_with(known.message))
            {
                used_.insert(row);
                return;
            }
        }
        auto &[count, first] = unknown_["script " + std::to_string(script) + ": " + message];
        if (count++ == 0)
        {
            first = where;
        }
    }

    [[nodiscard]] unsigned report() const
    {
        unsigned faults = 0;
        for (const auto &[message, seen] : unknown_)
        {
            std::cerr << "Refused, " << message << " (" << seen.first << " times, first "
                      << seen.second << ")\n";
            ++faults;
        }
        return faults;
    }

    // The rows of `scripts` no run needed, once every stretch of them has run.
    [[nodiscard]] unsigned report_unneeded(const std::set<unsigned> &scripts) const
    {
        unsigned faults = 0;
        for (std::size_t row = 0; row < known_refusals.size(); ++row)
        {
            if (known_refusals[row].game == game_ && scripts.contains(known_refusals[row].script) &&
                !used_.contains(row))
            {
                std::cerr << "No run needs the known refusal of script "
                          << known_refusals[row].script << ", " << known_refusals[row].message
                          << "\n";
                ++faults;
            }
        }
        return faults;
    }

  private:
    GoldBoxGame game_;
    std::set<std::size_t> used_;
    std::map<std::string, std::pair<unsigned, std::string>> unknown_;
};

// ---- Exploring from the opening ----

struct Arrival
{
    std::shared_ptr<const Checkpoint> at;
    unsigned script{};
    std::string how;
    bool played{true}; // As a player could; false after a stretch run by itself.
};

// Whether the party stands on a map of its script. A script begun by itself
// may go on to another whose map only the way there loads.
bool at_home(const Stage &stage)
{
    const auto maps = TourAccess::home_maps(*stage.session, stage.script());
    return stage.game == GoldBoxGame::dark_queen_of_krynn ||
           std::ranges::find(maps, stage.map()) != maps.end();
}

bool lacks_command(std::string_view message)
{
    return message.starts_with("Host capability unavailable") ||
           message.starts_with("Unsupported CHECK PARTY");
}

// Whether a refusal is to be answered for though the script was begun in the
// middle, without the cells the way there sets: the engine lacks the command
// or the form of it, or the command names all it needs itself.
bool refused_whatever_the_state(const Stage &stage, const std::string &message)
{
    if (lacks_command(message))
    {
        return true;
    }
    const auto machine = TourAccess::machine(*stage.session);
    const auto &pending = machine.pending_request();
    const auto literal = [](const por::EclOperand &operand)
    {
        return operand.tag % 2 == 0;
    };
    // A dialogue grows without end where a loop waits for a cell to change,
    // and a spell is spent by a write some commands before the refusal.
    return message.find("dialogue exceeds limit") == std::string::npos &&
           !message.starts_with("Unsupported prepared spell write") && at_home(stage) && pending &&
           pending->instruction && !pending->instruction->operands.empty() &&
           std::ranges::all_of(pending->instruction->operands, literal);
}

// Plays an event with each of its answers, going back to try the others. An
// answer already given often enough at its menu is not branched on again.
class Explorer final : public test::Player
{
  public:
    using Player::Player;

    // Plays the event the session has begun. Each end that ran a new
    // instruction or left for another script is worth going on from.
    std::vector<Arrival> explore(const std::string &where, bool played, Refusals &refusals)
    {
        constexpr unsigned most_answers = 60, most_advances = 1000;
        const auto script = stage_.script();
        std::vector<Arrival> arrivals;
        found_new_ = false;
        answers_ = 0;
        next_answer_.reset();
        while (true)
        {
            const auto end = play(most_answers, most_advances);
            if (end == RunEnd::refused && (played || refused_whatever_the_state(stage_, refusal())))
            {
                refusals.add(script, refusal(), where);
            }
            else if (end == RunEnd::stopped && stage_.session->can_leave() &&
                     (found_new_ || stage_.script() != script) && (played || at_home(stage_)))
            {
                arrivals.push_back({std::make_shared<const Checkpoint>(stage_.checkpoint()),
                                    stage_.script(), where, played});
            }
            if (branches_.empty())
            {
                return arrivals;
            }
            const auto &branch = branches_.back();
            stage_.restore(branch.at);
            answers_ = branch.answers;
            next_answer_ = branch.answer;
            found_new_ = branch.found_new;
            branches_.pop_back();
        }
    }

    // Plays the opening, giving at each menu the answer given least so far.
    void play_opening()
    {
        constexpr unsigned most_answers = 200, most_advances = 5000;
        branching_ = false;
        const auto end = play(most_answers, most_advances);
        check(end == RunEnd::stopped && stage_.session->can_leave(),
              "The campaign's opening plays: " + refusal());
        branching_ = true;
    }

  private:
    struct Branch
    {
        Checkpoint at;
        unsigned answers{};
        std::size_t answer{};
        bool found_new{};
    };

    std::vector<Branch> branches_;
    std::optional<std::size_t> next_answer_;
    std::map<std::tuple<unsigned, std::uint32_t, std::size_t>, unsigned> given_;
    bool branching_{true};

    std::size_t choose(std::size_t options) override
    {
        if (next_answer_)
        {
            return *std::exchange(next_answer_, std::nullopt);
        }

        const auto menu = TourAccess::machine(*stage_.session).address();
        const auto given = [&](std::size_t answer) -> unsigned &
        {
            return given_[{stage_.script(), menu, answer}];
        };
        constexpr unsigned often_enough = 2;
        std::vector<std::size_t> fresh;
        std::size_t rarest = 0;
        for (std::size_t answer = 0; answer < options; ++answer)
        {
            if (given(answer) < often_enough)
            {
                fresh.push_back(answer);
            }
            // Later choices tend to be the ways out of a menu.
            if (given(answer) <= given(rarest))
            {
                rarest = answer;
            }
        }
        if (fresh.empty() || !branching_)
        {
            ++given(rarest);
            return rarest;
        }
        for (const auto answer : fresh)
        {
            ++given(answer);
        }
        for (auto answer = fresh.begin() + 1; answer != fresh.end(); ++answer)
        {
            branches_.push_back({stage_.checkpoint(), answers_, *answer, found_new_});
        }
        return fresh.front();
    }
};

// Where a straight run of commands may begin: after an IF, and where a jump,
// call or choice leads.
std::set<std::uint32_t> stretch_starts(const por::EclProgram &program, const por::EclWalk &walk)
{
    constexpr std::uint8_t jump = 0x01, call = 0x02, on_jump = 0x25, on_call = 0x26,
                           first_if = 0x16, last_if = 0x1B;
    std::set<std::uint32_t> starts(program.entries().begin(), program.entries().end());
    for (const auto &instruction : walk.instructions)
    {
        const auto op = instruction.opcode;
        if (op >= first_if && op <= last_if)
        {
            starts.insert(instruction.next);
        }
        const std::size_t first_target = op == on_jump || op == on_call ? 2 : 0;
        if (op == jump || op == call || first_target != 0)
        {
            for (std::size_t n = first_target; n < instruction.operands.size(); ++n)
            {
                starts.insert(instruction.operands[n].value);
            }
        }
    }
    return starts;
}

por::ExplorationCommand compass_step(por::MapDirection facing)
{
    static constexpr std::array steps{por::ExplorationCommand::north, por::ExplorationCommand::east,
                                      por::ExplorationCommand::south,
                                      por::ExplorationCommand::west};
    return steps.at(static_cast<std::size_t>(facing));
}

class CampaignExploration
{
  public:
    CampaignExploration(Stage &stage, Refusals &refusals)
        : stage_(stage), refusals_(refusals), explorer_(stage)
    {
        explorer_.play_opening();
        if (is_buck_rogers(stage_.game))
        {
            test::set_up_team_scenes(stage_);
        }
        opened_ = std::make_shared<const Checkpoint>(stage_.checkpoint());
        programs_ = TourAccess::programs(*stage_.session);
    }

    void run()
    {
        waiting_.push_back({opened_, stage_.script(), "a new game", true});
        explore_waiting();
        while (follow_new_ways())
        {
        }
        for (const auto &[script, program] : programs_)
        {
            if (!first_arrivals_.contains(script))
            {
                enter_by_itself(script);
            }
        }
    }

    [[nodiscard]] const auto &executed() const noexcept
    {
        return explorer_.executed();
    }

  private:
    Stage &stage_;
    Refusals &refusals_;
    Explorer explorer_;
    std::shared_ptr<const Checkpoint> opened_;
    Programs programs_;
    std::vector<Arrival> waiting_;
    std::map<unsigned, Arrival> first_arrivals_;
    std::map<unsigned, unsigned> explored_;

    void begin_and_explore(const Checkpoint &from, unsigned script, const std::string &where,
                           bool played, const std::function<bool()> &begin)
    {
        stage_.restore(from);
        try
        {
            if (!begin())
            {
                return;
            }
        }
        catch (const std::exception &error)
        {
            if (played)
            {
                refusals_.add(script, error.what(), where);
            }
            return;
        }
        auto arrivals = explorer_.explore(where, played, refusals_);
        std::ranges::move(arrivals, std::back_inserter(waiting_));
    }

    void explore_waiting()
    {
        while (!waiting_.empty())
        {
            const auto batch = std::exchange(waiting_, {});
            for (const auto &arrival : batch)
            {
                explore_from(arrival);
            }
        }
    }

    // A camp, a step from one square of each event number, and a Look on every
    // square when the script is first reached or on those same ones later.
    void explore_from(const Arrival &arrival)
    {
        constexpr unsigned states_a_script = 6;
        const auto visit = explored_[arrival.script]++;
        first_arrivals_.emplace(arrival.script, arrival);
        if (visit >= states_a_script)
        {
            return;
        }
        const auto from = "script " + std::to_string(arrival.script) + " reached by " + arrival.how;
        begin_and_explore(*arrival.at, arrival.script, from + ", camp", arrival.played,
                          [this]
                          {
                              return stage_.session->camp(RestKind::long_rest);
                          });
        stage_.restore(*arrival.at);
        const auto map = stage_.session->map();
        std::set<unsigned> events;
        unsigned turn = visit;
        for (unsigned y = 0; y < map.height; ++y)
        {
            for (unsigned x = 0; x < map.width; ++x)
            {
                const bool new_event = events.insert(map.at(x, y).event_raw).second;
                const auto facing = static_cast<por::MapDirection>(turn++ % 4);
                for (const bool stepping : {false, true})
                {
                    if (!new_event && (stepping || visit != 0))
                    {
                        continue;
                    }
                    const auto where = from + ", " + std::to_string(x) + "," + std::to_string(y) +
                                       (stepping ? " stepping" : " looking");
                    const auto begin = [&]
                    {
                        auto &session = *stage_.session;
                        TourAccess::place(session, {x, y, facing});
                        // A map seen from above is walked by compass.
                        return stepping ? session.explore(por::ExplorationCommand::forward) ||
                                              session.explore(compass_step(facing))
                                        : session.explore(por::ExplorationCommand::look);
                    };
                    begin_and_explore(*arrival.at, arrival.script, where.substr(0, 120),
                                      arrival.played, begin);
                }
            }
        }
    }

    // Runs, in a script already reached, each stretch that goes to one not
    // reached yet. True when that reached any.
    bool follow_new_ways()
    {
        constexpr std::uint8_t new_script = 0x20;
        const auto reached_before = first_arrivals_.size();
        for (const auto &[script, program] : programs_)
        {
            const auto arrival = first_arrivals_.find(script);
            if (arrival == first_arrivals_.end())
            {
                continue;
            }
            const auto walk = por::walk_reachable(*program);
            const auto starts = stretch_starts(*program, walk);
            for (const auto &instruction : walk.instructions)
            {
                if (instruction.opcode != new_script ||
                    !programs_.contains(instruction.operands[0].value) ||
                    first_arrivals_.contains(instruction.operands[0].value))
                {
                    continue;
                }
                follow(arrival->second, *std::prev(starts.upper_bound(instruction.address)));
                follow(arrival->second, instruction.address);
            }
        }
        return first_arrivals_.size() > reached_before;
    }

    void follow(const Arrival &arrival, std::uint32_t address)
    {
        const auto where =
            "script " + std::to_string(arrival.script) + " led on from " + hexadecimal(address);
        begin_and_explore(*arrival.at, arrival.script, where, false,
                          [&]
                          {
                              set_up_arrival(stage_, arrival.script, stage_.map());
                              TourAccess::run_from(*stage_.session, arrival.script, address);
                              return true;
                          });
        explore_waiting();
    }

    void enter_by_itself(unsigned script)
    {
        for (const auto map : TourAccess::home_maps(opened_->session, script))
        {
            const auto where =
                "script " + std::to_string(script) + " entered on map " + std::to_string(map);
            const auto enter = [&]
            {
                set_up_arrival(stage_, script, map);
                TourAccess::enter_script(*stage_.session, script, map, mid_map);
                return true;
            };
            begin_and_explore(*opened_, script, where, false, enter);
        }
        explore_waiting();
    }
};

// ---- Each stretch by itself ----

// Plays one stretch by the first answers and wins, and keeps what it did.
class StretchPlayer final : public test::Player
{
  public:
    explicit StretchPlayer(Stage &stage) : Player(stage)
    {
        // A stretch without the cells the way to it sets often goes round.
        endless_ = 6;
    }

    RunEnd run(unsigned script, std::uint32_t address)
    {
        constexpr unsigned most_answers = 6, most_advances = 20;
        answers_ = 0;
        did_ = {};
        did_.add(address);
        try
        {
            TourAccess::run_from(*stage_.session, script, address);
        }
        catch (const std::exception &error)
        {
            thrown_ = error.what();
            return RunEnd::refused;
        }
        thrown_.clear();
        note_executed();
        return play(most_answers, most_advances);
    }

    [[nodiscard]] const std::string &why() const noexcept
    {
        return thrown_.empty() ? refusal() : thrown_;
    }

    [[nodiscard]] test::Hash did() const noexcept
    {
        return did_;
    }

    [[nodiscard]] unsigned fights() const noexcept
    {
        return fights_;
    }

  private:
    test::Hash did_;
    std::string thrown_;
    unsigned fights_{};

    std::size_t choose(std::size_t) override
    {
        return 0;
    }

    void fight_begins(const CampaignEncounter &encounter) override
    {
        ++fights_;
        for (const auto *side : {&encounter.enemies, &encounter.allies})
        {
            did_.add(side->size());
            for (const auto &creature : *side)
            {
                did_.add(creature.definition);
            }
        }
    }

    void treasure_lies(const std::vector<por::Equipment> &pile, unsigned money) override
    {
        if (money)
        {
            did_.add(money);
        }
        did_.add(pile.size());
        for (const auto &item : pile)
        {
            did_.add(item.stored.type);
        }
    }
};

// The cells a script's own commands name.
std::set<std::uint16_t> named_cells(const por::EclProgram &program, const por::EclWalk &walk)
{
    std::set<std::uint16_t> cells;
    const auto [origin, limit, header] = program.memory();
    for (const auto &instruction : walk.instructions)
    {
        for (const auto &operand : instruction.operands)
        {
            constexpr std::uint8_t text_tags = 0x80;
            const bool names_cell = operand.tag % 2 == 1 && operand.tag < text_tags;
            const bool in_script = operand.value >= origin && operand.value < limit;
            if (names_cell && !in_script)
            {
                cells.insert(operand.value);
            }
        }
    }
    return cells;
}

std::map<std::uint16_t, std::uint16_t> read_cells(const Stage &stage,
                                                  const std::set<std::uint16_t> &cells)
{
    const auto machine = TourAccess::machine(*stage.session);
    std::map<std::uint16_t, std::uint16_t> values;
    for (const auto cell : cells)
    {
        try
        {
            values.emplace(cell, machine.variable(por::EclAddress{cell}));
        }
        catch (const por::EclError &)
        {
            // An engine routine's address, which holds no value.
        }
    }
    return values;
}

// What the stretch changed: cells, the party and where it stands.
void add_changes(test::Hash &did, const Stage &stage, const PartyState &party_before,
                 const std::map<std::uint16_t, std::uint16_t> &cells_before,
                 const std::set<std::uint16_t> &cells)
{
    for (const auto &[cell, value] : read_cells(stage, cells))
    {
        const auto before = cells_before.find(cell);
        if (before == cells_before.end() || before->second != value)
        {
            did.add(cell);
            did.add(value);
        }
    }
    const auto party = stage.party->checkpoint();
    did.add(party.roster.size());
    for (const auto &member : party.roster)
    {
        const auto before = std::ranges::find(party_before.roster, member.id, &PartyMember::id);
        did.add(member.experience - (before == party_before.roster.end() ? 0 : before->experience));
        did.add(static_cast<std::uint64_t>(member.vitals.hit_points));
    }
    for (const auto coins : party.wealth)
    {
        did.add(coins);
    }
    const auto &now = stage.session->snapshot();
    did.add(now.script_id);
    did.add(now.area_id);
    did.add(static_cast<std::uint64_t>(now.phase));
}

using Digest = test::ScriptDigest;

// Runs every stretch of a script from the opening's state, then any command
// neither these nor the exploration ran.
Digest digest_script(Stage &stage, const Checkpoint &opened, unsigned script,
                     const por::EclProgram &program,
                     std::set<std::pair<unsigned, std::uint32_t>> &executed,
                     const std::function<void(std::uint32_t, bool, const StretchPlayer &)> &refused)
{
    const auto walk = por::walk_reachable(program);
    const auto cells = named_cells(program, walk);
    const auto map = TourAccess::home_maps(opened.session, script).front();
    stage.restore(opened);
    set_up_arrival(stage, script, map);
    TourAccess::stand_in_script(*stage.session, script, map, mid_map);
    const auto ready = stage.checkpoint();
    const auto cells_ready = read_cells(stage, cells);

    test::Hash all;
    Digest digest{stage.game, script};
    StretchPlayer player(stage);
    const auto run = [&](std::uint32_t address, bool whole_stretch)
    {
        constexpr std::uint32_t dice = 5489;
        stage.restore(ready);
        TourAccess::seed_dice(*stage.session, dice);
        const auto end = player.run(script, address);
        ++digest.stretches;
        auto did = player.did();
        did.add(static_cast<std::uint64_t>(end));
        if (end == RunEnd::refused)
        {
            ++digest.refused;
            refused(address, whole_stretch, player);
        }
        else
        {
            add_changes(did, stage, ready.party, cells_ready, cells);
        }
        all.add(did.value());
    };
    for (const auto start : stretch_starts(program, walk))
    {
        const auto reachable = [start](const EclInstruction &instruction)
        {
            return instruction.address == start;
        };
        if (std::ranges::any_of(walk.instructions, reachable))
        {
            run(start, true);
        }
    }
    digest.fights = player.fights();
    digest.hash = all.value();

    // The rest only has to run: which commands are left depends on the
    // exploration, which the digest is not to.
    const auto counted = digest;
    executed.insert(player.executed().begin(), player.executed().end());
    std::vector<std::uint32_t> addresses;
    for (const auto &instruction : walk.instructions)
    {
        addresses.push_back(instruction.address);
    }
    std::ranges::sort(addresses);
    for (const auto address : addresses)
    {
        if (!executed.contains({script, address}))
        {
            run(address, false);
            executed.emplace(script, address);
            executed.insert(player.executed().begin(), player.executed().end());
        }
    }
    return counted;
}

std::uint32_t record_hash(const por::EclProgram &program)
{
    test::Hash hash;
    for (const auto byte : program.raw())
    {
        hash.add(byte);
    }
    return static_cast<std::uint32_t>(hash.value());
}

void print_row(const Digest &row)
{
    std::cout << "    {GoldBoxGame{" << static_cast<int>(row.game) << "}, " << row.script << ", 0x"
              << std::hex << std::uppercase << row.record << std::dec << ", " << row.stretches
              << ", " << row.refused << ", " << row.fights << ", 0x" << std::hex << row.hash
              << std::dec << std::nouppercase << "},\n";
}

// Whether the script did what its row says; false, and told, when it did not.
bool matches_its_row(const Digest &now)
{
    const auto script =
        std::string(game_title(now.game)) + ", script " + std::to_string(now.script);
    const auto row = std::ranges::find_if(test::script_digests,
                                          [&now](const Digest &candidate)
                                          {
                                              return candidate.game == now.game &&
                                                     candidate.script == now.script;
                                          });
    if (row == test::script_digests.end())
    {
        std::cerr << script << " has no digest\n";
        return false;
    }
    if (row->record != now.record)
    {
        std::cout << script << " is of another edition than its digest\n";
        return true;
    }
    if (*row != now)
    {
        std::cerr << script << " no longer does what its digest says: " << now.stretches
                  << " stretches, " << now.refused << " refused, " << now.fights << " fights, for "
                  << row->stretches << ", " << row->refused << ", " << row->fights
                  << "; if that is meant, print the new row\n";
        return false;
    }
    return true;
}

// Plays the campaign's opening, so that scripts can be run from its idle party.
void open_campaign(Stage &stage)
{
    Explorer(stage).play_opening();
    if (is_buck_rogers(stage.game))
    {
        test::set_up_team_scenes(stage);
    }
}

// What the scripts name, and what each command does.
unsigned check_scripts_and_commands(GoldBoxGame game, const std::filesystem::path &folder)
{
    auto stage = test::new_stage(folder, game);
    open_campaign(stage);
    test::StaticChecks checks(game, folder, TourAccess::programs(*stage.session));
    auto faults = checks.run();
    faults += test::check_commands(stage);
    std::cout << game_title(game) << ": " << checks.references() << " references checked\n";
    return faults;
}

// Which part of a game's scripts to play: each part of the longest game is a
// test of its own.
struct Parts
{
    bool campaign{true}; // From the opening on.
    // The scripts whose every stretch runs, for the digests, and what was left:
    // those with this remainder when divided by two. Both without any.
    std::vector<unsigned> stretches{0, 1};
    bool print{};
};

unsigned play_scripts(GoldBoxGame game, const std::filesystem::path &folder, const Parts &parts)
{
    auto stage = test::new_stage(folder, game);
    Refusals refusals(game);
    std::set<std::pair<unsigned, std::uint32_t>> executed;
    if (parts.campaign)
    {
        CampaignExploration exploration(stage, refusals);
        exploration.run();
        executed = exploration.executed();
        std::cout << game_title(game) << ": " << executed.size()
                  << " commands played from the opening and the entries\n";
    }
    if (parts.stretches.empty())
    {
        return refusals.report();
    }
    stage = test::new_stage(folder, game);
    open_campaign(stage);
    const auto opened = stage.checkpoint();
    const auto programs = TourAccess::programs(*stage.session);
    unsigned faults = 0, stretches = 0, refused = 0;
    std::set<unsigned> scripts;
    for (const auto &[script, program] : programs)
    {
        if (std::ranges::find(parts.stretches, script % 2) == parts.stretches.end())
        {
            continue;
        }

        scripts.insert(script);
        const auto note_refusal = [&, number = script](std::uint32_t address, bool whole_stretch,
                                                       const StretchPlayer &player)
        {
            const auto &why = player.why();
            if (whole_stretch ? refused_whatever_the_state(stage, why) : lacks_command(why))
            {
                refusals.add(number, why, "the stretch at " + hexadecimal(address));
            }
        };
        auto digest = digest_script(stage, opened, script, *program, executed, note_refusal);
        digest.record = record_hash(*program);
        stretches += digest.stretches;
        refused += digest.refused;
        if (parts.print)
        {
            print_row(digest);
        }
        else if (!matches_its_row(digest))
        {
            ++faults;
        }
    }
    std::cout << game_title(game) << ": every command of " << scripts.size() << " scripts tried, "
              << refused << " of " << stretches
              << " stretches refused for want of the cells the way there sets\n";
    return faults + refusals.report() + refusals.report_unneeded(scripts);
}

std::optional<GoldBoxGame> game_numbered(std::string_view number)
{
    for (const auto game : gold_box_games)
    {
        if (game != GoldBoxGame::unlimited_adventures &&
            number == std::to_string(static_cast<int>(game)))
        {
            return game;
        }
    }
    return std::nullopt;
}

int run_game(GoldBoxGame game, const Parts &parts)
{
    const auto folder = test::installed_game_folder(game);
    if (folder.empty())
    {
        std::cout << "Skipped: " << game_title(game) << " is not installed\n";
        return 0;
    }
    return play_scripts(game, folder, parts) == 0 ? 0 : 1;
}

int run_every_game()
{
    unsigned faults = 0, installed = 0;
    for (const auto game : gold_box_games)
    {
        const auto folder = test::installed_game_folder(game);
        if (folder.empty())
        {
            continue;
        }
        ++installed;
        if (game == GoldBoxGame::unlimited_adventures)
        {
            test::check_the_kits_events(folder);
            std::cout << game_title(game) << ": every kind of event and trigger plays\n";
        }
        else
        {
            faults += check_scripts_and_commands(game, folder);
        }
    }
    if (installed == 0)
    {
        std::cout << "Skipped: no game with scripts is installed\n";
    }
    return faults == 0 ? 0 : 1;
}

// The parts by their names on the command line; a game's number alone is all.
std::optional<Parts> parts_named(std::string_view name)
{
    if (name.empty())
    {
        return Parts{};
    }

    if (name == "--campaign")
    {
        return Parts{.stretches = {}};
    }

    if (name == "--even" || name == "--odd")
    {
        return Parts{.campaign = false, .stretches = {name == "--odd" ? 1U : 0U}};
    }

    if (name == "--print")
    {
        return Parts{.campaign = false, .print = true};
    }

    return std::nullopt;
}

} // namespace

// Without arguments: what every script names, every command, and the kit's
// events. With a game's number: that game's scripts played, or with a name
// before it one part: from the opening on, the stretches of the scripts of
// even or odd numbers, or the digests' new rows.
int main(int argc, char **argv)
{
    try
    {
        const std::vector<std::string_view> arguments(argv + 1, argv + argc);
        if (arguments.empty())
        {
            return run_every_game();
        }

        const auto game = game_numbered(arguments.back());
        const auto parts =
            parts_named(arguments.size() > 1 ? arguments.front() : std::string_view{});
        if (!game || !parts || arguments.size() > 2)
        {
            std::cerr << "Usage: opengold_script_catalog_tests "
                         "[[--campaign|--even|--odd|--print] GAME]\n";
            return 1;
        }

        return run_game(*game, *parts);
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
