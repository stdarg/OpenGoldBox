#ifndef OPENGOLD_TESTS_SCRIPT_CATALOG_COMMANDS_H
#define OPENGOLD_TESTS_SCRIPT_CATALOG_COMMANDS_H

// What each script command does in each game, against the originals' handlers
// (eclvm.pas, procedure Ecl<Command>, and EclMenu's operand readers): a short
// constructed script runs in the installed campaign, and the cells, the party
// and the screen it leaves are compared. Every command the engine's tables
// give a game (ecl_opcode) must have a case here, or the test names it.
//
// ecl_tests covers the machine's operand forms in more depth on Pool of
// Radiance's machine, and script_effect_efficacy_tests DAMAGE's saves and dice.

#include "opengold/authored_items.h"
#include "script_catalog_stage.h"
#include "script_catalog_static.h"

#include <cctype>
#include <functional>
#include <initializer_list>
#include <iostream>

namespace opengold::test
{
using Bytes = std::vector<std::uint8_t>;

inline std::uint8_t low_byte(unsigned value)
{
    return static_cast<std::uint8_t>(value & 0xFF);
}

// An operand's encoding: its tag, then its value.
inline Bytes number(unsigned value)
{
    return value < 256 ? Bytes{0, low_byte(value)}
                       : Bytes{2, low_byte(value), low_byte(value >> 8)};
}

inline Bytes at(unsigned address)
{
    return {1, low_byte(address), low_byte(address >> 8)};
}

// Text is packed four six-bit characters to three bytes.
inline Bytes words(std::string_view text)
{
    std::vector<unsigned> codes;
    for (const char letter : text)
    {
        codes.push_back(static_cast<unsigned>(static_cast<unsigned char>(letter)) & 0x3F);
    }
    codes.resize((codes.size() + 3) / 4 * 4);
    Bytes bytes{0x80, low_byte(static_cast<unsigned>(codes.size() / 4 * 3))};
    for (std::size_t n = 0; n < codes.size(); n += 4)
    {
        const unsigned packed =
            codes[n] << 18U | codes[n + 1] << 12U | codes[n + 2] << 6U | codes[n + 3];
        bytes.insert(bytes.end(),
                     {low_byte(packed >> 16U), low_byte(packed >> 8U), low_byte(packed)});
    }
    return bytes;
}

// The names of the game's commands, by number.
inline std::vector<std::string> command_names(GoldBoxGame game)
{
    std::vector<std::string> names;
    try
    {
        while (true)
        {
            names.emplace_back(
                por::ecl_opcode(low_byte(static_cast<unsigned>(names.size())), game).name);
        }
    }
    catch (const por::EclError &)
    {
        return names; // Past the last command.
    }
}

inline std::string upper_case(std::string text)
{
    std::ranges::transform(text, text.begin(),
                           [](unsigned char letter)
                           {
                               return static_cast<char>(std::toupper(letter));
                           });
    return text;
}

// A script under construction.
class Script
{
  public:
    explicit Script(GoldBoxGame game) : game_(game), memory_(por::ecl_memory(game))
    {
        const auto body = memory_.origin + entry_table;
        bytes_.resize(memory_.record_header_size);
        for (int entry = 0; entry < 5; ++entry)
        {
            bytes_.insert(bytes_.end(), {1, 1, low_byte(body), low_byte(body >> 8)});
        }
    }

    Script &op(std::string_view name, std::initializer_list<Bytes> operands = {})
    {
        bytes_.push_back(opcode(name));
        for (const auto &operand : operands)
        {
            bytes_.insert(bytes_.end(), operand.begin(), operand.end());
        }
        return *this;
    }

    // As op, for operands in a vector.
    Script &op_list(std::string_view name, const std::vector<Bytes> &operands)
    {
        bytes_.push_back(opcode(name));
        for (const auto &operand : operands)
        {
            bytes_.insert(bytes_.end(), operand.begin(), operand.end());
        }
        return *this;
    }

    // The command with literal operands.
    Script &op_values(std::uint8_t command, const std::vector<unsigned> &values)
    {
        bytes_.push_back(command);
        for (const auto value : values)
        {
            const auto operand = number(value);
            bytes_.insert(bytes_.end(), operand.begin(), operand.end());
        }
        return *this;
    }

    [[nodiscard]] unsigned here() const noexcept
    {
        return static_cast<unsigned>(memory_.origin + bytes_.size() - memory_.record_header_size);
    }

    [[nodiscard]] std::uint8_t opcode(std::string_view name) const
    {
        const auto names = command_names(game_);
        const auto found = std::ranges::find(names, name);
        check(found != names.end(), "The game has the command " + std::string(name));
        return static_cast<std::uint8_t>(found - names.begin());
    }

    // The program, with room for the text and tables scripts keep past their end.
    [[nodiscard]] std::shared_ptr<const por::EclProgram> program() const
    {
        auto bytes = bytes_;
        bytes.resize(bytes.size() + 8);
        return std::make_shared<const por::EclProgram>(
            por::EclProgram::decode(bytes, "TEST:1", game_));
    }

  private:
    static constexpr unsigned entry_table = 20;
    GoldBoxGame game_;
    por::EclMemory memory_;
    Bytes bytes_;
};

// A command of the game's own scripts, by its operands' values.
struct Use
{
    unsigned script{};
    std::vector<unsigned> values;
};

// Plays a constructed script and keeps what it showed and asked.
class Bench final : public Player
{
  public:
    Bench(Stage &stage, const Checkpoint &opened) : Player(stage), opened_(opened)
    {
        constexpr std::uint8_t new_ecl = 0x20;
        for (const auto &[script, program] : TourAccess::programs(opened.session))
        {
            for (const auto &instruction : por::walk_reachable(*program).instructions)
            {
                if (instruction.opcode == new_ecl && instruction.operands[0].tag == 0 &&
                    instruction.operands[0].value != script)
                {
                    destinations_.insert(instruction.operands[0].value);
                }
            }
        }
    }

    [[nodiscard]] GoldBoxGame game() const noexcept
    {
        return stage_.game;
    }

    [[nodiscard]] Script script() const
    {
        return Script(game());
    }

    // One of ten cells every map's script may use as it likes.
    [[nodiscard]] unsigned cell(unsigned n) const
    {
        constexpr std::uint16_t first = 0x6E79;
        return named(por::EclAddress{static_cast<std::uint16_t>(first + n)});
    }

    // The game's own cell for a Pool of Radiance one.
    [[nodiscard]] unsigned named(por::EclAddress pool_cell) const
    {
        return por::game_address(pool_cell, game()).location;
    }

    // Starts afresh from the campaign's opening.
    void reset()
    {
        stage_.restore(opened_);
        answers.clear();
        menus.clear();
        shown.clear();
        fights.clear();
        treasures.clear();
        treasure_coins.clear();
        frames.clear();
        phases.clear();
        fought_alone = false;
    }

    // Runs the script to its end on the state as it is.
    void run_on(const Script &script, std::uint32_t dice = 1)
    {
        const auto why = attempt(script, dice);
        check(why.empty(), "the script ends: " + why);
    }

    // As run_on, but gives back why the script did not end; empty when it did.
    [[nodiscard]] std::string attempt(const Script &script, std::uint32_t dice = 1)
    {
        constexpr unsigned most_answers = 100, most_advances = 1000;
        TourAccess::seed_dice(*stage_.session, dice);
        answers_ = 0;
        next_answer_ = 0;
        std::string why;
        try
        {
            TourAccess::run_program(*stage_.session, script.program());
            show();
            const auto end = play(most_answers, most_advances);
            why = end == RunEnd::refused ? refusal() : end == RunEnd::cut_short ? "cut short" : "";
        }
        catch (const std::exception &error)
        {
            why = error.what();
        }
        show();
        return why;
    }

    // The game's own uses of a command that name everything in it themselves
    // and that `wanted` accepts, each with its script: one that others go to,
    // which leaves the developers' menus out.
    [[nodiscard]] std::vector<Use> uses(std::uint8_t opcode,
                                        const std::function<bool(const Use &)> &wanted) const
    {
        std::vector<Use> found;
        for (const auto &[script, program] : TourAccess::programs(opened_.session))
        {
            if (!destinations_.contains(script))
            {
                continue;
            }
            for (const auto &instruction : por::walk_reachable(*program).instructions)
            {
                const auto literal = [](const por::EclOperand &operand)
                {
                    return operand.tag == 0 || operand.tag == 2;
                };
                Use use{script, {}};
                if (instruction.opcode != opcode ||
                    !std::ranges::all_of(instruction.operands, literal))
                {
                    continue;
                }
                std::ranges::transform(instruction.operands, std::back_inserter(use.values),
                                       &por::EclOperand::value);
                if (wanted(use))
                {
                    found.push_back(std::move(use));
                }
            }
        }
        return found;
    }

    // Starts afresh on the map of `script`, whose archives the commands read.
    void reset_in(unsigned script)
    {
        reset();
        const auto map = TourAccess::home_maps(opened_.session, script).front();
        set_up_arrival(stage_, script, map);
        TourAccess::stand_in_script(session(), script, map, mid_map);
    }

    void run(const Script &script, std::uint32_t dice = 1)
    {
        reset();
        run_on(script, dice);
    }

    [[nodiscard]] unsigned value(unsigned address) const
    {
        return TourAccess::machine(*stage_.session)
            .variable(por::EclAddress{static_cast<std::uint16_t>(address)});
    }

    [[nodiscard]] unsigned result(unsigned n) const
    {
        return value(cell(n));
    }

    [[nodiscard]] por::RolfTourSession &session()
    {
        return *stage_.session;
    }

    // The campaign as its opening left it.
    [[nodiscard]] const por::RolfTourSession &opened() const noexcept
    {
        return opened_.session;
    }

    [[nodiscard]] CampaignParty &party()
    {
        return *stage_.party;
    }

    [[nodiscard]] const PartyMember &member(std::size_t slot) const
    {
        return stage_.party->member(stage_.party->state().slots.at(slot));
    }

    // A Buck Rogers member's record, where its game keeps everything.
    [[nodiscard]] original::GroundRecord record(std::size_t slot) const
    {
        const auto found = original::buck_rogers_record_of(
            stage_.party->game_record(stage_.party->state().slots.at(slot)));
        check(found.has_value(), "The member has its game's record");
        return *found;
    }

    [[nodiscard]] int hit_points(std::size_t slot) const
    {
        return is_buck_rogers(game()) ? record(slot).creature.hit_points
                                      : member(slot).vitals.hit_points;
    }

    void set_hit_points(std::size_t slot, int points)
    {
        const auto id = stage_.party->state().slots.at(slot);
        if (is_buck_rogers(game()))
        {
            auto changed = record(slot);
            changed.creature.hit_points = static_cast<std::uint8_t>(points);
            stage_.party->keep_game_record(id, original::encode_ground_record(changed));
            return;
        }
        auto state = stage_.party->checkpoint();
        std::ranges::find(state.roster, id, &PartyMember::id)->vitals.hit_points = points;
        stage_.party->restore(state);
    }

    [[nodiscard]] unsigned experience(std::size_t slot) const
    {
        return is_buck_rogers(game()) ? static_cast<unsigned>(record(slot).creature.experience)
                                      : static_cast<unsigned>(member(slot).experience);
    }

    // What each menu is answered with, in turn; the first choice after them.
    std::vector<std::size_t> answers;
    // How many choices each menu had, the dialogue shown, and the fights'
    // enemies and the treasures' items by number.
    std::vector<std::size_t> menus, fights, treasures;
    std::vector<unsigned> treasure_coins;
    std::string shown;
    // The distance sprite's frame at each menu, the phases the session waited
    // in, and whether one member fought alone.
    std::vector<int> frames;
    std::set<por::TourPhase> phases;
    bool fought_alone{};

    [[nodiscard]] bool showed(std::string_view text) const
    {
        return shown.find(text) != std::string::npos;
    }

  private:
    const Checkpoint &opened_;
    std::set<unsigned> destinations_; // The scripts other scripts go to.
    std::size_t next_answer_{};

    void show()
    {
        shown += stage_.session->snapshot().dialogue + "\n";
    }

    std::size_t choose(std::size_t options) override
    {
        show();
        menus.push_back(options);
        frames.push_back(stage_.session->snapshot().sprite_frame);
        return next_answer_ < answers.size() ? answers[next_answer_++] : 0;
    }

    void fight_begins(const CampaignEncounter &encounter) override
    {
        fights.push_back(encounter.enemies.size());
        fought_alone = encounter.champion != MemberId{};
    }

    void waits(por::TourPhase phase) override
    {
        phases.insert(phase);
    }

    void treasure_lies(const std::vector<por::Equipment> &pile, unsigned money) override
    {
        treasures.push_back(pile.size());
        treasure_coins.push_back(money);
    }
};

using CommandCase = std::function<void(Bench &)>;

inline void expect(unsigned got, unsigned wanted, const std::string &what)
{
    check(got == wanted,
          what + " gives " + std::to_string(wanted) + ", not " + std::to_string(got));
}

// ---- Numbers, comparisons and jumps ----

// COMMAND a, b, result.
inline CommandCase arithmetic(std::string name, unsigned a, unsigned b, unsigned wanted)
{
    return [=](Bench &bench)
    {
        bench.run(bench.script().op(name, {number(a), number(b), at(bench.cell(0))}).op("EXIT"));
        expect(bench.result(0), wanted, name);
    };
}

// The command runs its IF's next one for these orders of COMPARE's operands
// (EclIf skips a command unless its flag is set).
inline CommandCase condition(std::string name, bool less, bool equal, bool greater)
{
    return [=](Bench &bench)
    {
        for (const auto &[first, second, runs] :
             {std::tuple{3U, 5U, less}, std::tuple{4U, 4U, equal}, std::tuple{5U, 3U, greater}})
        {
            const auto result = at(bench.cell(0));
            bench.run(bench.script()
                          .op("SAVE", {number(1), result})
                          .op("COMPARE", {number(first), number(second)})
                          .op(name)
                          .op("SAVE", {number(2), result})
                          .op("EXIT"));
            expect(bench.result(0), runs ? 2 : 1,
                   name + " after " + std::to_string(first) + ", " + std::to_string(second));
        }
    };
}

// The flags AND and OR leave are COMPARE 0 with the result's.
inline CommandCase bits(std::string name, unsigned wanted)
{
    return [=](Bench &bench)
    {
        const auto result = at(bench.cell(0)), flag = at(bench.cell(1));
        bench.run(bench.script()
                      .op("SAVE", {number(0), flag})
                      .op(name, {number(6), number(3), result})
                      .op("IF <>")
                      .op("SAVE", {number(1), flag})
                      .op("EXIT"));
        expect(bench.result(0), wanted, name);
        expect(bench.result(1), 1, name + "'s flag for a result other than 0");
    };
}

inline void exit_ends(Bench &bench)
{
    const auto result = at(bench.cell(0));
    bench.run(bench.script()
                  .op("SAVE", {number(1), result})
                  .op("EXIT")
                  .op("SAVE", {number(2), result})
                  .op("EXIT"));
    expect(bench.result(0), 1, "EXIT");
}

// The commands that end a script as EXIT does, after clearing the text.
inline CommandCase ends(std::string name)
{
    return [=](Bench &bench)
    {
        const auto result = at(bench.cell(0));
        bench.run(bench.script()
                      .op("SAVE", {number(1), result})
                      .op(name)
                      .op("SAVE", {number(2), result})
                      .op("EXIT"));
        expect(bench.result(0), 1, name);
    };
}

inline void jumps(Bench &bench)
{
    auto script = bench.script();
    const auto result = at(bench.cell(0));
    script.op("SAVE", {number(1), result});
    // Past itself (4 bytes), the SAVE (6) it skips.
    script.op("GOTO", {at(script.here() + 10)});
    script.op("SAVE", {number(2), result}).op("EXIT");
    bench.run(script);
    expect(bench.result(0), 1, "GOTO");
}

inline void calls(Bench &bench)
{
    auto script = bench.script();
    const auto result = at(bench.cell(0)), after = at(bench.cell(1));
    // GOSUB (4 bytes), SAVE (6) and EXIT (1), then the routine.
    script.op("GOSUB", {at(script.here() + 11)});
    script.op("SAVE", {number(9), after}).op("EXIT");
    script.op("SAVE", {number(7), result}).op("RETURN").op("EXIT");
    bench.run(script);
    expect(bench.result(0), 7, "GOSUB");
    expect(bench.result(1), 9, "RETURN");
}

// ON GOTO's and ON GOSUB's choices count from 0; past the last, the script
// goes on (EclOnGoto).
inline CommandCase chooses(std::string name)
{
    return [=](Bench &bench)
    {
        for (const unsigned choice : {0U, 1U, 2U})
        {
            auto script = bench.script();
            const auto result = at(bench.cell(0));
            // ON (13 bytes), SAVE (6), EXIT (1); each routine SAVE and EXIT.
            constexpr unsigned after_on = 11, first = after_on + 7, routine = 7;
            const auto here = script.here();
            script.op(name,
                      {number(choice), number(2), at(here + first), at(here + first + routine)});
            script.op("SAVE", {number(9), result}).op("EXIT");
            script.op("SAVE", {number(5), result}).op("EXIT");
            script.op("SAVE", {number(6), result}).op("EXIT");
            bench.run(script);
            expect(bench.result(0),
                   choice == 0   ? 5
                   : choice == 1 ? 6
                                 : 9,
                   name + " " + std::to_string(choice));
        }
    };
}

// RANDOM n rolls 0 to n (EclRandom: Random(n + 1)).
inline void rolls(Bench &bench)
{
    bench.reset();
    const auto script = bench.script().op("RANDOM", {number(3), at(bench.cell(0))}).op("EXIT");
    std::set<unsigned> rolled;
    for (std::uint32_t dice = 1; dice <= 60; ++dice)
    {
        bench.run_on(script, dice);
        rolled.insert(bench.result(0));
    }
    check(rolled == std::set<unsigned>{0, 1, 2, 3}, "RANDOM 3 rolls 0 to 3");
}

inline void saves(Bench &bench)
{
    bench.run(bench.script()
                  .op("SAVE", {number(7), at(bench.cell(0))})
                  .op("SAVE", {at(bench.cell(0)), at(bench.cell(1))})
                  .op("EXIT"));
    expect(bench.result(1), 7, "SAVE");
}

// COMPARE AND knows only equal and not: both pairs, or not both.
inline void compares_two_pairs(Bench &bench)
{
    for (const unsigned last : {9U, 8U})
    {
        const auto equal = at(bench.cell(0)), less = at(bench.cell(1));
        bench.run(bench.script()
                      .op("SAVE", {number(0), equal})
                      .op("SAVE", {number(0), less})
                      .op("COMPARE AND", {number(1), number(1), number(9), number(last)})
                      .op("IF =")
                      .op("SAVE", {number(1), equal})
                      .op("IF <=")
                      .op("SAVE", {number(1), less})
                      .op("EXIT"));
        expect(bench.result(0), last == 9 ? 1 : 0, "COMPARE AND, equal");
        expect(bench.result(1), 0, "COMPARE AND, the ordering flags");
    }
}

inline void tables(Bench &bench)
{
    bench.run(bench.script()
                  .op("SAVE TABLE", {number(42), at(bench.cell(0)), number(3)})
                  .op("GETTABLE", {at(bench.cell(1)), number(2), at(bench.cell(5))})
                  .op("EXIT"));
    expect(bench.result(3), 42, "SAVE TABLE");
    expect(bench.result(5), 42, "GETTABLE");
}

// LOOP START's counter goes up to its limit, the limit included.
inline void loops(Bench &bench)
{
    const auto count = at(bench.cell(0));
    bench.run(bench.script()
                  .op("SAVE", {number(0), count})
                  .op("LOOP START", {number(0), number(7)})
                  .op("ADD", {number(1), count, count})
                  .op("LOOP NEXT")
                  .op("EXIT"));
    expect(bench.result(0), 8, "LOOP START 0, 7");
}

// Commands that take nothing and change nothing.
inline CommandCase passes(std::string name)
{
    return [=](Bench &bench)
    {
        bench.run(bench.script().op(name).op("SAVE", {number(5), at(bench.cell(0))}).op("EXIT"));
        expect(bench.result(0), 5, "The command after " + name);
    };
}

// ---- Text and menus ----

// Waits for an answer, at which the bench reads the screen.
inline Script &pause(Script &script, const Bench &bench)
{
    return script.op("HORIZONTAL MENU", {at(bench.cell(9)), number(2), words("ONE"), words("TWO")});
}

inline void prints(Bench &bench)
{
    auto script = bench.script();
    script.op("PRINTCLEAR", {words("FIRST")})
        .op("PRINT", {words("SECOND")})
        .op("PRINT", {number(57)})
        .op("PRINT RETURN");
    pause(script, bench);
    bench.run(script.op("PRINTCLEAR", {words("THIRD")}).op("EXIT"));
    check(bench.showed("FIRST"), "PRINTCLEAR shows its text");
    check(bench.showed("SECOND") && bench.showed("57"), "PRINT adds text and numbers");
    const auto last = bench.session().snapshot().dialogue;
    check(last.find("THIRD") != std::string::npos && last.find("FIRST") == std::string::npos,
          "PRINTCLEAR clears what stood");
}

inline CommandCase menu(std::string name, bool vertical)
{
    return [=](Bench &bench)
    {
        bench.reset();
        bench.answers = {1};
        auto script = bench.script();
        const auto result = at(bench.cell(0));
        if (vertical)
        {
            script.op(name, {result, words("WHERE"), number(3), words("ONE"), words("TWO"),
                             words("SIX")});
        }
        else
        {
            script.op(name, {result, number(3), words("ONE"), words("TWO"), words("SIX")});
        }
        bench.run_on(script.op("EXIT"));
        check(bench.menus == std::vector<std::size_t>{3}, name + " offers its three choices");
        expect(bench.result(0), 1, name + "'s second choice");
    };
}

// YES NO compares equal for yes.
inline void asks_yes_or_no(Bench &bench)
{
    for (const std::size_t answer : {std::size_t{0}, std::size_t{1}})
    {
        bench.reset();
        bench.answers = {answer};
        const auto result = at(bench.cell(0));
        bench.run_on(bench.script()
                         .op("SAVE", {number(0), result})
                         .op("YES NO")
                         .op("IF =")
                         .op("SAVE", {number(1), result})
                         .op("EXIT"));
        check(bench.menus == std::vector<std::size_t>{2}, "YES NO has two answers");
        expect(bench.result(0), answer == 0 ? 1 : 0, "YES NO");
    }
}

// PARLAY stores its operand for the attitude chosen: haughty, sly, nice, meek
// or abusive.
inline void parlays(Bench &bench)
{
    bench.reset();
    bench.answers = {3};
    bench.run_on(bench.script()
                     .op("PARLAY", {number(11), number(12), number(13), number(14), number(15),
                                    at(bench.cell(0))})
                     .op("EXIT"));
    check(bench.menus == std::vector<std::size_t>{5}, "PARLAY has five attitudes");
    expect(bench.result(0), 14, "PARLAY's fourth attitude");
}

inline void takes_input(Bench &bench)
{
    bench.run(bench.script()
                  .op("INPUT NUMBER", {number(3), at(bench.cell(0))})
                  .op("INPUT STRING", {number(4), at(bench.cell(1))})
                  .op("EXIT"));
    expect(bench.result(0), 1, "INPUT NUMBER"); // Player answers 1 and A.
    expect(bench.result(1), 'A', "INPUT STRING");
}

inline void records_an_entry(Bench &bench)
{
    const bool logbook = is_buck_rogers(bench.game());
    auto script = bench.script();
    if (logbook)
    {
        script.op("LOGBOOK ENTRY", {words("HIS WORDS"), number(46)});
    }
    else
    {
        script.op("JOURNAL ENTRY", {number(46)});
    }
    bench.run(script.op("EXIT"));
    check(bench.showed("46") && (!logbook || bench.showed("HIS WORDS")),
          "The entry's number is shown");
}

// ---- The party ----

// LOAD CHARACTER counts from 0 and its high bit is a flag; past the party the
// member stays (EclLoadCharacter).
inline void loads_a_character(Bench &bench)
{
    bench.reset();
    bench.set_hit_points(2, 1); // Tells members 2 and 5 apart.
    bench.set_hit_points(5, 2);
    const auto hit_points = at(bench.named(por::ecl_character_hit_points));
    bench.run_on(bench.script()
                     .op("LOAD CHARACTER", {number(2)})
                     .op("SAVE", {hit_points, at(bench.cell(0))})
                     .op("LOAD CHARACTER", {number(0x85)})
                     .op("SAVE", {hit_points, at(bench.cell(1))})
                     .op("EXIT"));
    expect(bench.result(0), 1, "LOAD CHARACTER 2");
    expect(bench.result(1), 2, "LOAD CHARACTER 85h");
}

inline void asks_who(Bench &bench)
{
    bench.reset();
    bench.set_hit_points(3, 1);
    bench.answers = {3};
    bench.run_on(
        bench.script()
            .op("WHO", {words("WHO GOES")})
            .op("SAVE", {at(bench.named(por::ecl_character_hit_points)), at(bench.cell(0))})
            .op("EXIT"));
    check(bench.menus.size() == 1 && bench.menus.front() >= 6, "WHO offers the members");
    expect(bench.result(0), 1, "The member WHO chose");
}

// Everyone who can act gains the award; the 256-colour games count it in
// hundreds. From Champions back it is shared among a member's classes; the
// bench's party has one class each.
inline void awards_experience(Bench &bench)
{
    const unsigned unit = vga_engine(bench.game()) ? 100 : 1;
    for (const bool everyone : {true, false})
    {
        bench.reset();
        const auto first = bench.experience(0), second = bench.experience(1);
        bench.run_on(bench.script()
                         .op("LOAD CHARACTER", {number(1)})
                         .op("AWARD EXPERIENCE", {number(everyone ? 1 : 0), number(300)})
                         .op("EXIT"));
        expect(bench.experience(1) - second, 300 * unit, "AWARD EXPERIENCE for the chosen member");
        expect(bench.experience(0) - first, everyone ? 300 * unit : 0,
               "AWARD EXPERIENCE for the others");
    }
}

// DUMP removes the chosen member (CharGen.RemoveCreature).
inline void dumps_a_member(Bench &bench)
{
    bench.reset();
    const auto leaves = bench.party().state().slots.at(1),
               stays = bench.party().state().slots.at(0);
    bench.run_on(bench.script().op("LOAD CHARACTER", {number(1)}).op("DUMP").op("EXIT"));
    const auto &slots = bench.party().state().slots;
    check(std::ranges::find(slots, leaves) == slots.end() &&
              std::ranges::find(slots, stays) != slots.end(),
          "DUMP sends the chosen member away and no other");
}

// PARTY SURPRISE: whether a ranger travels along, and 0.
inline void tells_of_a_ranger(Bench &bench)
{
    bench.run(bench.script()
                  .op("SAVE", {number(9), at(bench.cell(1))})
                  .op("PARTY SURPRISE", {at(bench.cell(0)), at(bench.cell(1))})
                  .op("EXIT"));
    expect(bench.result(0), bench.game() == GoldBoxGame::pool_of_radiance ? 0 : 1,
           "PARTY SURPRISE's ranger");
    expect(bench.result(1), 0, "PARTY SURPRISE's second cell");
}

// SURPRISE a, b, c, d: a d6 to d + 2 - a surprises the party (1), another to
// b + 2 - c the monsters (2), and both together 3. The original writes 2 over
// that 3 (EclSurprise), a bug mended here.
inline void surprises(Bench &bench)
{
    constexpr unsigned never = 9, always = 9;

    struct Chances
    {
        unsigned party_guard{}, monster_chance{}, monster_guard{}, party_chance{}, wanted{};
    };

    static constexpr std::array cases{
        Chances{never, 0, never, 0, 0}, Chances{0, 0, never, always, 1},
        Chances{never, always, 0, 0, 2}, Chances{0, always, 0, always, 3}};
    for (const auto &chances : cases)
    {
        const auto a = at(bench.cell(0)), b = at(bench.cell(1));
        bench.run(
            bench.script()
                .op("SAVE", {number(chances.party_guard), a})
                .op("SAVE", {number(chances.monster_chance), b})
                .op("SURPRISE", {a, b, number(chances.monster_guard), number(chances.party_chance)})
                .op("EXIT"));
        expect(bench.value(bench.named(por::ecl_encounter_surprise)), chances.wanted, "SURPRISE");
    }
}

// The strength adds up a tenth of each member's hit points, armour, to-hit and
// spell levels: more hit points never make it less, and it is not 0.
inline void weighs_the_party(Bench &bench)
{
    const auto script = bench.script().op("PARTY STRENGTH", {at(bench.cell(0))}).op("EXIT");
    bench.run(script);
    const auto whole = bench.result(0);
    bench.reset();
    for (std::size_t slot = 0; slot < 6; ++slot)
    {
        bench.set_hit_points(slot, 1);
    }
    bench.run_on(script);
    check(whole > 0 && bench.result(0) < whole, "PARTY STRENGTH falls with the hit points");
}

// CHECK PARTY 0, effect: nobody has it, so all four cells are 0. The 256-colour
// games' reads its operands and does nothing, and so does Champions' for a
// field it has no case for (EclCheckParty).
inline void checks_the_party(Bench &bench)
{
    constexpr unsigned some_effect = 19, champions_unknown_field = 0x7D1B, untouched = 7;
    const auto answer = [&bench](const Bytes &field)
    {
        auto script = bench.script();
        for (unsigned n = 0; n < 4; ++n)
        {
            script.op("SAVE", {number(untouched), at(bench.cell(n))});
        }
        bench.run(script
                      .op("CHECK PARTY", {field, number(some_effect), at(bench.cell(0)),
                                          at(bench.cell(1)), at(bench.cell(2)), at(bench.cell(3))})
                      .op("EXIT"));
        return bench.result(3);
    };
    expect(answer(number(0)), vga_engine(bench.game()) ? untouched : 0, "CHECK PARTY's answer");
    if (bench.game() == GoldBoxGame::champions_of_krynn)
    {
        expect(answer(at(champions_unknown_field)), untouched, "CHECK PARTY of an unknown field");
    }
}

// ROB everyone of 50% of the coins, and of no items.
inline void robs(Bench &bench)
{
    const auto coins = [&bench]
    {
        std::uint64_t all = 0;
        for (const auto count : bench.party().state().wealth)
        {
            all += count;
        }
        return all;
    };
    bench.reset();
    const auto before = coins();
    bench.run_on(bench.script().op("ROB", {number(1), number(50), number(0)}).op("EXIT"));
    // Each member's count is rounded down by itself.
    check(before > 0 && coins() <= before / 2 && coins() + 60 >= before / 2, "ROB takes half");
}

// DAMAGE E0h, 1, 1, 0: 1d1 to everyone, without a save.
inline void hurts(Bench &bench)
{
    bench.reset();
    std::vector<int> before;
    for (std::size_t slot = 0; slot < 6; ++slot)
    {
        before.push_back(bench.hit_points(slot));
    }
    bench.run_on(bench.script()
                     .op("DAMAGE", {number(0xE0), number(1), number(1), number(0), number(0)})
                     .op("EXIT"));
    for (std::size_t slot = 0; slot < 6; ++slot)
    {
        check(bench.hit_points(slot) == before[slot] - 1, "DAMAGE E0h hurts each member by 1");
    }
}

// ECL CLOCK 2, 3: two hours. Pool of Radiance has one operand, its steps.
inline void moves_the_clock(Bench &bench)
{
    bench.reset();
    const auto hour = bench.named(por::ecl_clock_hour);
    const bool pool = bench.game() == GoldBoxGame::pool_of_radiance;
    const auto time = bench.party().state().time_minutes;
    auto script = bench.script();
    if (pool)
    {
        script.op("ECL CLOCK", {number(2)});
    }
    else
    {
        script.op("ECL CLOCK", {number(2), number(3)});
    }
    const auto before = bench.value(hour);
    bench.run_on(script.op("EXIT"));
    check(bench.party().state().time_minutes > time, "ECL CLOCK passes time");
    if (!pool)
    {
        expect(bench.value(hour), (before + 2) % 24, "ECL CLOCK 2, 3");
    }
}

// ---- Scripts, maps, pictures and sounds ----

constexpr std::uint8_t new_ecl_command = 0x20, load_files_command = 0x21,
                       load_pieces_command = 0x37;

// The new script takes over, and finds the old one's number in its cell.
inline void goes_to_another_script(Bench &bench)
{
    const auto uses =
        bench.uses(new_ecl_command,
                   [&bench](const Use &use)
                   {
                       return use.values[0] != use.script &&
                              TourAccess::programs(bench.session()).contains(use.values[0]);
                   });
    check(!uses.empty(), "A script goes to another");
    const auto &use = uses.front();
    bench.reset_in(use.script);
    const auto after = at(bench.cell(0));
    // The new script's own state is not set up, so it may well be refused.
    static_cast<void>(bench.attempt(bench.script()
                                        .op("SAVE", {number(1), after})
                                        .op("NEW ECL", {number(use.values[0])})
                                        .op("SAVE", {number(2), after})
                                        .op("EXIT")));
    const auto entered = [&use](const auto &place)
    {
        return place.first == use.values[0];
    };
    check(std::ranges::any_of(bench.executed(), entered), "NEW ECL runs the script it names");
}

// Runs one of the game's own uses of a command on its script's map.
inline void run_own_use(Bench &bench, std::uint8_t opcode, const Use &use)
{
    bench.reset_in(use.script);
    auto script = bench.script();
    script.op_values(opcode, use.values);
    bench.run_on(script.op("EXIT"));
}

// The map in the first operand is the party's; Death Knights and the Buck
// Rogers games give 37h, which loads walls, the same name.
inline void loads_files(Bench &bench)
{
    const auto &districts = TourAccess::resources(bench.session()).districts;
    const auto uses = bench.uses(load_files_command,
                                 [&](const Use &use)
                                 {
                                     return districts.contains(use.values[0]);
                                 });
    check(!uses.empty(), "A script loads a map");
    run_own_use(bench, load_files_command, uses.front());
    expect(bench.session().snapshot().area_id, uses.front().values[0], "LOAD FILES");
}

// A command that only loads what the view draws: that it runs is all a script
// can tell of it.
inline CommandCase loads_art(std::string name)
{
    return [=](Bench &bench)
    {
        const auto opcode = bench.script().opcode(name);
        const auto uses = bench.uses(opcode,
                                     [](const Use &)
                                     {
                                         return true;
                                     });
        check(!uses.empty(), "A script uses " + name);
        run_own_use(bench, opcode, uses.front());
    };
}

inline void shows_a_picture(Bench &bench)
{
    constexpr unsigned no_picture = 254;
    const auto opcode = bench.script().opcode("PICTURE");
    const auto uses = bench.uses(opcode,
                                 [](const Use &use)
                                 {
                                     return use.values[0] < no_picture;
                                 });
    check(!uses.empty(), "A script shows a picture");
    bench.reset_in(uses.front().script);
    const auto before = bench.session().snapshot().picture_revision;
    bench.run_on(bench.script().op("PICTURE", {number(uses.front().values[0])}).op("EXIT"));
    check(bench.session().snapshot().picture_revision > before, "PICTURE changes the picture");
}

// Faces the party down two open squares, where a sprite can stand at any distance.
inline void face_open_ground(Bench &bench)
{
    const auto map = bench.session().map();
    for (unsigned square = 0; square < map.width * map.height; ++square)
    {
        for (unsigned side = 0; side < 4; ++side)
        {
            const por::PartyPose pose{square % map.width, square / map.width,
                                      static_cast<por::MapDirection>(side)};
            if (por::open_squares_ahead(map, pose) == 2)
            {
                TourAccess::place(bench.session(), pose);
                return;
            }
        }
    }
    throw CheckFailure("The map has no open ground");
}

// Whether a script asks for a sprite its game's disks lack: it plays where
// none is shown.
inline bool lacks_sprites(GoldBoxGame game, unsigned script)
{
    return std::ranges::any_of(missing_records,
                               [&](const MissingRecord &missing)
                               {
                                   return missing.game == game && missing.script == script &&
                                          missing.kind == 's';
                               });
}

// SETUP MONSTER shows the sprite two squares off, APPROACH brings it one
// nearer, and SPRITE OFF hides it. Gateway's disks have no sprites.
inline void brings_a_monster_nearer(Bench &bench)
{
    const auto opcode = bench.script().opcode("SETUP MONSTER");
    constexpr unsigned no_sprite = 255;
    const bool sprites = bench.game() != GoldBoxGame::gateway_to_the_savage_frontier;
    const auto uses = bench.uses(opcode,
                                 [&](const Use &use)
                                 {
                                     return !lacks_sprites(bench.game(), use.script) &&
                                            (use.values[0] != no_sprite || !sprites);
                                 });
    check(!uses.empty(), "A script sets a monster up");
    auto use = uses.front();
    use.values[1] = 2;
    bench.reset_in(use.script);
    face_open_ground(bench);
    auto script = bench.script();
    script.op_values(opcode, use.values);
    pause(script, bench).op("APPROACH");
    pause(script, bench);
    const bool hides = por::ecl_opcode(0x31, bench.game()).name == "SPRITE OFF";
    if (hides)
    {
        script.op("SPRITE OFF");
        pause(script, bench);
    }
    bench.run_on(script.op("EXIT"));
    std::vector<int> wanted = sprites ? std::vector<int>{2, 1} : std::vector<int>{-1, -1};
    if (hides)
    {
        wanted.push_back(-1);
    }
    std::string frames;
    for (const auto frame : bench.frames)
    {
        frames += " " + std::to_string(frame);
    }
    check(bench.frames == wanted, "The sprite's distances were" + frames);
}

// CALL's forward step moves the party one square; an address that is no
// routine of the engine's does nothing (EclCall).
inline void calls_the_engine(Bench &bench)
{
    const auto step = por::ecl_engine_routines(bench.game()).move_forward;
    constexpr unsigned column = 5, row = 6, no_routine = 0x1234;
    bench.run(bench.script()
                  .op("SAVE", {number(column), at(bench.named(por::ecl_party_x))})
                  .op("SAVE", {number(row), at(bench.named(por::ecl_party_y))})
                  .op("SAVE", {number(1), at(bench.named(por::ecl_party_facing))})
                  .op("CALL", {at(no_routine)})
                  .op("CALL", {at(step)})
                  .op("SAVE", {at(bench.named(por::ecl_party_x)), at(bench.cell(0))})
                  .op("SAVE", {at(bench.named(por::ecl_party_y)), at(bench.cell(1))})
                  .op("EXIT"));
    expect(bench.result(0), column + 1, "CALL's step east");
    expect(bench.result(1), row, "CALL's step east, the row");
}

inline void clears_the_box(Bench &bench)
{
    bench.run(bench.script().op("PRINTCLEAR", {words("OLD WORDS")}).op("CLEAR BOX").op("EXIT"));
    const auto last = bench.session().snapshot().dialogue;
    check(last.find("OLD WORDS") == std::string::npos, "CLEAR BOX takes the text away");
}

// Sound 2 is an effect, not the footstep, in both engines that have the
// command; the 256-colour games' numbers from 80h start music.
inline void plays_sounds(Bench &bench)
{
    bench.reset();
    const auto effects = bench.session().snapshot().script_sounds;
    bench.run_on(bench.script().op("PLAY SOUND", {number(2)}).op("EXIT"));
    expect(bench.session().snapshot().script_sounds, effects + 1, "PLAY SOUND 2");
    if (vga_engine(bench.game()))
    {
        bench.run_on(bench.script().op("PLAY SOUND", {number(0x83)}).op("EXIT"));
        check(bench.session().snapshot().music == 3U, "PLAY SOUND 83h starts the music's piece 3");
    }
}

// ---- Fights, treasure and shops ----

inline Use own_monsters(const Bench &bench)
{
    const auto &everyone = TourAccess::resources(bench.opened()).districts;
    const auto uses = bench.uses(
        bench.script().opcode("LOAD MONSTER"),
        [&](const Use &use)
        {
            constexpr unsigned few = 4;
            const auto maps = TourAccess::home_maps(bench.opened(), use.script);
            return use.values[1] >= 2 && use.values[1] <= few && everyone.contains(maps.front());
        });
    check(!uses.empty(), "A script loads monsters");
    return uses.front();
}

// COMBAT fights the monsters LOAD MONSTER names, and leaves 0 in its cell for
// a victory and 81h for a flight (postcbt.pas, DetermineCombatResults).
inline void fights(Bench &bench)
{
    const auto use = own_monsters(bench);
    constexpr std::size_t win = 0, flee = 2;
    for (const auto outcome : {win, flee})
    {
        bench.reset_in(use.script);
        bench.answers = {outcome};
        const auto result = at(bench.cell(0));
        bench.run_on(bench.script()
                         .op("LOAD MONSTER",
                             {number(use.values[0]), number(use.values[1]), number(use.values[2])})
                         .op("COMBAT")
                         .op("SAVE", {at(bench.named(por::ecl_combat_result)), result})
                         .op("EXIT"));
        check(bench.fights == std::vector<std::size_t>{use.values[1]},
              "COMBAT is against the monsters loaded");
        expect(bench.result(0), outcome == win ? 0 : 0x81, "COMBAT's result");
    }
}

inline void clears_monsters(Bench &bench)
{
    const auto use = own_monsters(bench);
    bench.reset_in(use.script);
    bench.run_on(bench.script()
                     .op("LOAD MONSTER",
                         {number(use.values[0]), number(use.values[1]), number(use.values[2])})
                     .op("CLEAR MONSTERS")
                     .op("COMBAT")
                     .op("EXIT"));
    check(bench.fights.empty(), "CLEAR MONSTERS leaves no one to fight");
}

inline void fights_alone(Bench &bench)
{
    const auto use = own_monsters(bench);
    bench.reset_in(use.script);
    bench.run_on(bench.script()
                     .op("LOAD MONSTER",
                         {number(use.values[0]), number(use.values[1]), number(use.values[2])})
                     .op("LOAD CHARACTER", {number(1)})
                     .op("SOLO COMBAT")
                     .op("EXIT"));
    check(bench.fights.size() == 1 && bench.fought_alone, "SOLO COMBAT's member fights alone");
}

// TREASURE's money is the party's after a COMBAT without monsters. The
// operands are copper, silver, electrum, gold, platinum, gems and jewelry; the
// 256-colour games' begin with platinum. The Buck Rogers games' is credits.
inline void gives_treasure(Bench &bench)
{
    constexpr std::size_t platinum = 4;
    constexpr unsigned amount = 21;
    const auto total = [&bench](std::size_t coin)
    {
        const auto &state = bench.party().state();
        return static_cast<unsigned>(state.wealth.at(coin));
    };
    bench.reset();
    const auto rates = bench.party().coin_rates();
    const auto before = total(rates.price_coin);
    const auto none = number(0), some = number(amount);
    auto script = bench.script();
    if (is_buck_rogers(bench.game()))
    {
        script.op("TREASURE", {some, none});
        bench.run_on(script.op("EXIT"));
        expect(bench.session().pooled_buck_rogers_credits(), amount, "TREASURE's credits");
        return;
    }
    if (por::ecl_opcode(0x27, bench.game()).variable_list)
    {
        script.op("TREASURE", {some, none, none, none});
    }
    else
    {
        script.op("TREASURE", {none, none, none, none, some, none, none, number(255)});
    }
    bench.run_on(script.op("COMBAT").op("EXIT"));
    const auto converted = whole_coins(amount * rates.worth[platinum],
                                       rates.worth[rates.price_coin], CoinRounding::up);
    check(bench.treasure_coins.size() == 1, "TREASURE offers a coin entry in Loot");
    expect(bench.treasure_coins.front(), static_cast<unsigned>(converted),
           "TREASURE's converted coin entry");
    expect(total(rates.price_coin), before, "Leaving the coins keeps the party purse unchanged");
}

inline CommandCase opens(std::string name, por::TourPhase phase, std::vector<Bytes> operands)
{
    return [=](Bench &bench)
    {
        auto script = bench.script();
        script.op_list(name, operands);
        bench.run(script.op("SAVE", {number(4), at(bench.cell(0))}).op("EXIT"));
        check(bench.phases.contains(phase), name + " opens its screen");
        expect(bench.result(0), 4, "The script after " + name);
    };
}

// Fight, chosen where the monsters fight back (a response of 0), gives 1, and
// flight from monsters no faster than the party 2 (EclEncounterMenu).
inline void meets_monsters(Bench &bench)
{
    const auto &districts = TourAccess::resources(bench.session()).districts;
    const auto opcode = bench.script().opcode("SETUP MONSTER");
    const auto uses = bench.uses(
        opcode,
        [&](const Use &use)
        {
            constexpr unsigned no_sprite = 200;
            return use.values[0] < no_sprite && !lacks_sprites(bench.game(), use.script) &&
                   districts.contains(TourAccess::home_maps(bench.opened(), use.script).front());
        });
    if (uses.empty())
    {
        // Gateway has the command and no sprites to use it with.
        check(bench.game() == GoldBoxGame::gateway_to_the_savage_frontier,
              "A script sets a monster up");
        return;
    }
    const auto &use = uses.front();
    constexpr std::size_t fight = 0, flee = 2;
    for (const auto choice : {fight, flee})
    {
        bench.reset_in(use.script);
        bench.answers = {choice};
        const auto none = number(0);
        bench.run_on(bench.script()
                         .op("ENCOUNTER MENU",
                             {number(use.values[0]), none, number(use.values[2]), at(bench.cell(0)),
                              none, none, none, none, none, words("THEY COME"), words("THEY COME"),
                              words("THEY COME"), none, none})
                         .op("EXIT"));
        check(bench.menus == std::vector<std::size_t>{4}, "ENCOUNTER MENU has four choices");
        expect(bench.result(0), choice == fight ? 1 : 2, "ENCOUNTER MENU");
    }
}

// PROGRAM 0 is the training hall, whose script names the class it trains; the
// Buck Rogers games' is the team's menu. Its last choice leaves it.
// script_effect_efficacy_tests has the games' other programs.
inline void runs_a_program(Bench &bench)
{
    auto script = bench.script();
    if (!is_buck_rogers(bench.game()))
    {
        script.op("SAVE", {words("FIGHTERS "), at(bench.named(por::ecl_training_hall_name))});
    }
    bench.run(
        script.op("PROGRAM", {number(0)}).op("SAVE", {number(4), at(bench.cell(0))}).op("EXIT"));
    check(!bench.phases.empty(), "PROGRAM 0 opens the hall");
    expect(bench.result(0), 4, "The script after PROGRAM 0");
}

// ---- Items, spells, effects and companions ----

// An item some creature of the game carries, for a member to carry.
inline por::Equipment some_item(const Bench &bench)
{
    for (const auto &[key, creature] : TourAccess::resources(bench.opened()).creatures->all())
    {
        for (const auto &item : creature.equipment)
        {
            if (item.stored.type != 0 && item.stored.name_components[2] != 0 &&
                !original_item::is_ammunition(bench.game(), item.stored))
            {
                return item;
            }
        }
    }
    throw CheckFailure("The game's creatures carry nothing");
}

// Runs the command with one item in the party, and the same one with the item
// absent, and gives back whether the item was found (=) and is still there.
struct Search
{
    bool found{}, kept{};
};

inline Search search(Bench &bench, std::string_view command, bool carried)
{
    bench.reset();
    const auto item = some_item(bench);
    const auto holder = bench.party().state().slots.at(1);
    if (carried)
    {
        bench.party().take_item(holder, item);
    }
    const auto count = bench.party().member(holder).item_sources.size();
    const auto result = at(bench.cell(0));
    auto script = bench.script();
    script.op("SAVE", {number(0), result});
    std::vector<Bytes> operands{number(item.stored.type)};
    if (por::ecl_opcode(script.opcode(command), bench.game()).operands == 4)
    {
        // The name's words, the last first (eclvm.pas, EclFindMatchingItem).
        const auto &name_words = item.stored.name_components;
        for (auto word = name_words.rbegin(); word != name_words.rend(); ++word)
        {
            operands.push_back(number(*word));
        }
    }
    script.op_list(command, operands);
    bench.run_on(script.op("IF =").op("SAVE", {number(1), result}).op("EXIT"));
    return {bench.result(0) == 1,
            carried && bench.party().member(holder).item_sources.size() == count};
}

inline CommandCase finds_item(std::string name)
{
    return [=](Bench &bench)
    {
        const auto with = search(bench, name, true), without = search(bench, name, false);
        check(with.found && with.kept, name + " finds the item and leaves it");
        check(!without.found, name + " finds no item no one has");
    };
}

inline CommandCase takes_item(std::string name)
{
    return [=](Bench &bench)
    {
        check(!search(bench, name, true).kept, name + " takes the item");
    };
}

// The Buck Rogers games keep items in the members' own records.
inline void finds_team_item(Bench &bench)
{
    bench.reset();
    const auto carried = bench.record(1).items;
    check(!carried.empty(), "The second member has gear");
    constexpr unsigned no_type = 126;
    const auto result = at(bench.cell(0));
    for (const unsigned type : {static_cast<unsigned>(carried.front().type), no_type})
    {
        bench.run(bench.script()
                      .op("SAVE", {number(0), result})
                      .op("FIND ITEM", {number(type)})
                      .op("IF =")
                      .op("SAVE", {number(1), result})
                      .op("EXIT"));
        expect(bench.result(0), type == no_type ? 0 : 1, "FIND ITEM");
    }
}

inline void destroys_team_items(Bench &bench)
{
    bench.reset();
    const auto type = bench.record(1).items.front().type;
    bench.run_on(bench.script()
                     .op("DESTROY ITEMS", {number(1), number(static_cast<unsigned>(type))})
                     .op("EXIT"));
    for (std::size_t slot = 0; slot < 6; ++slot)
    {
        const auto items = bench.record(slot).items;
        check(std::ranges::find(items, type, &buck_rogers::Item::type) == items.end(),
              "DESTROY ITEMS takes the type from everyone");
    }
}

inline void swaps_item_lists(Bench &bench)
{
    bench.reset();
    const auto items = bench.record(1).items.size();
    bench.run_on(bench.script().op("SWAP ITEM LISTS", {number(0)}).op("EXIT"));
    check(bench.record(1).items.empty() && bench.record(1).alternate_items.size() == items,
          "SWAP ITEM LISTS 0 puts everything away");
    bench.run_on(bench.script().op("SWAP ITEM LISTS", {number(1)}).op("EXIT"));
    check(bench.record(1).items.size() == items && bench.record(1).alternate_items.empty(),
          "SWAP ITEM LISTS 1 gives it back");
}

// FIND SPECIAL asks whether the chosen member has the effect (EclFindSpecial).
inline void finds_an_effect(Bench &bench)
{
    // Pools of Darkness's camp scene asks for blindness (ECL1:48 0x93CC).
    constexpr std::uint8_t effect = 25;
    const auto result = at(bench.cell(0));
    for (const bool has_it : {true, false})
    {
        bench.reset();
        por::EffectRecord record;
        record.code = effect;
        record.raw[0] = effect;
        if (has_it)
        {
            bench.party().keep_record_effects(bench.party().state().slots.at(1), {{record}});
        }
        bench.run_on(bench.script()
                         .op("SAVE", {number(0), result})
                         .op("LOAD CHARACTER", {number(1)})
                         .op("FIND SPECIAL", {number(effect)})
                         .op("IF =")
                         .op("SAVE", {number(1), result})
                         .op("EXIT"));
        expect(bench.result(0), has_it ? 1 : 0, "FIND SPECIAL");
    }
}

// SPELL for a spell no one has memorized: 255. script_effect_efficacy_tests
// and campaign_tests have the spells that are.
inline void asks_for_a_spell(Bench &bench)
{
    constexpr unsigned knock = 31;
    bench.run(bench.script()
                  .op("SPELL", {number(knock), at(bench.cell(0)), at(bench.cell(1))})
                  .op("EXIT"));
    expect(bench.result(0), 255, "SPELL");
}

// PROTECTION's glyphs: a letter each from 79h, or two a letter from 40h, R's
// from 65h.
inline void reads_runes(Bench &bench)
{
    auto script = bench.script();
    static constexpr std::array<unsigned, 7> glyphs{0x40, 0x41, 0x65, 0x66, 0x7A, 0x7B, 0};
    for (unsigned n = 0; n < glyphs.size(); ++n)
    {
        script.op("SAVE", {number(glyphs.at(n)), at(bench.cell(n))});
    }
    bench.run(script.op("PROTECTION", {at(bench.cell(0))}).op("EXIT"));
    check(bench.showed("ARBC"), "PROTECTION reads the runes");
}

// ADD NPC brings the creature in behind the party, and FIND NPC gives its
// place by its name, or 255.
inline void takes_a_companion(Bench &bench)
{
    const auto &districts = TourAccess::resources(bench.opened()).districts;
    const auto uses = bench.uses(bench.script().opcode("ADD NPC"),
                                 [&](const Use &use)
                                 {
                                     return districts.contains(
                                         TourAccess::home_maps(bench.opened(), use.script).front());
                                 });
    check(!uses.empty(), "A script brings a companion");
    const auto &use = uses.front();
    bench.reset_in(use.script);
    const auto before = bench.party().state().roster.size();
    bench.run_on(
        bench.script().op("ADD NPC", {number(use.values[0]), number(use.values[1])}).op("EXIT"));
    check(bench.party().state().roster.size() == before + 1, "ADD NPC adds one member");
    const auto &joined = bench.party().state().roster.back();
    check(!joined.npc_source.empty(), "ADD NPC's member is no player's character");
}

inline void finds_a_companion(Bench &bench)
{
    takes_a_companion(bench);
    const auto &state = bench.party().state();
    const auto &joined = state.roster.back();
    const auto place = std::ranges::find(state.slots, joined.id) - state.slots.begin();
    bench.run_on(
        bench.script()
            .op("FIND NPC", {words(upper_case(joined.character.sheet().name)), at(bench.cell(0))})
            .op("FIND NPC", {words("NOBODY"), at(bench.cell(1))})
            .op("EXIT"));
    expect(bench.result(0), static_cast<unsigned>(place), "FIND NPC");
    expect(bench.result(1), 255, "FIND NPC for nobody");
}

// ---- The Buck Rogers games' own ----

inline void sets_the_speaker(Bench &bench)
{
    constexpr unsigned speaker = 0x4BB4;
    bench.run(bench.script()
                  .op("SAVE", {number(9), at(speaker)})
                  .op("SET SPEAKER", {number(1), number(2)})
                  .op("EXIT"));
    expect(bench.value(speaker), 0, "SET SPEAKER's cell");
}

// The skill some member is best at, by its number.
inline unsigned best_skill(const Bench &bench)
{
    unsigned best = 1;
    int value = 0;
    for (std::size_t slot = 0; slot < 6; ++slot)
    {
        const auto record = bench.record(slot);
        for (unsigned number = 1; number <= original::skill_count; ++number)
        {
            const auto held =
                original::skill_value(record.creature, original::skill_numbered(number));
            if (held > value)
            {
                best = number;
                value = held;
            }
        }
    }
    return best;
}

// The check writes who rolled best and the grade; a check made harder is never
// passed more often over the same rolls.
inline CommandCase checks_a_skill(std::string name, bool tells)
{
    return [=](Bench &bench)
    {
        constexpr unsigned easiest = 0, hardest = 4, rolls = 25, best_grade = 4;
        const auto skill = best_skill(bench);
        unsigned easy = 0, hard = 0;
        for (const auto difficulty : {easiest, hardest})
        {
            for (std::uint32_t dice = 1; dice <= rolls; ++dice)
            {
                const auto who = at(bench.cell(0)), grade = at(bench.cell(1));
                bench.run(bench.script()
                              .op("SAVE", {number(1), who})
                              .op("SAVE", {number(difficulty), grade})
                              .op(name, {number(skill), who, grade})
                              .op("EXIT"),
                          dice);
                check(bench.result(0) < 6 && bench.result(1) <= best_grade,
                      name + " writes the member and the grade");
                const bool passed = bench.result(1) >= 2;
                (difficulty == easiest ? easy : hard) += passed ? 1 : 0;
                check(!tells || bench.showed(passed ? "SUCCEEDS" : "FAILS"),
                      name + " tells of the grade it writes");
            }
        }
        check(easy > hard, name + " succeeds more often when it is easier");
    };
}

// Each member who fails is hurt 1d1 + 4.
inline void hurts_by_skill(Bench &bench)
{
    constexpr int plenty = 30, harm = 5;
    constexpr unsigned skill = 1, hardest = 4;
    int hurt = 0;
    for (std::uint32_t dice = 1; dice <= 10; ++dice)
    {
        bench.reset();
        for (std::size_t slot = 0; slot < 6; ++slot)
        {
            bench.set_hit_points(slot, plenty);
        }
        bench.run_on(bench.script()
                         .op("SKILL CHECK WITH DAMAGE", {number(skill), number(1), number(hardest),
                                                         number(1), number(1), number(4)})
                         .op("EXIT"),
                     dice);
        for (std::size_t slot = 0; slot < 6; ++slot)
        {
            const auto left = bench.hit_points(slot);
            check(left == plenty || left == plenty - harm, "SKILL CHECK WITH DAMAGE deals 5");
            hurt += left != plenty ? 1 : 0;
        }
    }
    check(hurt > 0, "Someone fails the hardest check");
}

// 2 where the area kind is 0 (eclmenu.pas, MaxMonsterDist).
inline void looks_ahead(Bench &bench)
{
    constexpr unsigned area_kind = 0x4BE6;
    bench.run(bench.script()
                  .op("SAVE", {number(0), at(area_kind)})
                  .op("DISTANCE AHEAD", {at(bench.cell(0)), number(0)})
                  .op("EXIT"));
    expect(bench.result(0), 2, "DISTANCE AHEAD");
}

inline void sets_the_picture_mode(Bench &bench)
{
    constexpr unsigned mode_cell = 0x4BA6, solar_map = 2, view = 0, no_picture = 255;
    for (const auto mode : {solar_map, view})
    {
        bench.run(bench.script()
                      .op("PICTURE MODE", {number(mode), number(no_picture)})
                      .op("SAVE", {at(mode_cell), at(bench.cell(0))})
                      .op("EXIT"));
        expect(bench.result(0), mode, "PICTURE MODE's cell");
        check(bench.session().snapshot().solar_map == (mode == solar_map),
              "PICTURE MODE 2 shows the solar map");
    }
}

// ---- The cases ----

// A case for each command by its name in ecl_opcode's tables.
inline std::map<std::string, CommandCase> command_cases()
{
    using por::TourPhase;
    const auto never_run = [](Bench &)
    {
        // The table marks these as no command: no script reaches one, or the
        // static check would name it.
    };
    return {
        {"EXIT", exit_ends},
        {"GOTO", jumps},
        {"GOSUB", calls},
        {"RETURN", calls},
        {"COMPARE", condition("IF =", false, true, false)},
        {"ADD", arithmetic("ADD", 5, 7, 12)},
        {"SUBTRACT", arithmetic("SUBTRACT", 3, 10, 7)},
        {"DIVIDE", arithmetic("DIVIDE", 17, 5, 3)},
        {"MULTIPLY", arithmetic("MULTIPLY", 6, 7, 42)},
        {"RANDOM", rolls},
        {"SAVE", saves},
        {"LOAD CHARACTER", loads_a_character},
        {"LOAD MONSTER", fights},
        {"SETUP MONSTER", brings_a_monster_nearer},
        {"APPROACH", brings_a_monster_nearer},
        {"SPRITE OFF", brings_a_monster_nearer},
        {"PICTURE", shows_a_picture},
        {"INPUT NUMBER", takes_input},
        {"INPUT STRING", takes_input},
        {"PRINT", prints},
        {"PRINTCLEAR", prints},
        {"PRINT RETURN", prints},
        {"COMPARE AND", compares_two_pairs},
        {"VERTICAL MENU", menu("VERTICAL MENU", true)},
        {"HORIZONTAL MENU", menu("HORIZONTAL MENU", false)},
        {"ACTION MENU", menu("ACTION MENU", false)},
        {"IF =", condition("IF =", false, true, false)},
        {"IF <>", condition("IF <>", true, false, true)},
        {"IF <", condition("IF <", true, false, false)},
        {"IF >", condition("IF >", false, false, true)},
        {"IF <=", condition("IF <=", true, true, false)},
        {"IF >=", condition("IF >=", false, true, true)},
        {"CLEAR MONSTERS", clears_monsters},
        {"PARTY STRENGTH", weighs_the_party},
        {"CHECK PARTY", checks_the_party},
        {"UNDEFINED 1F", never_run},
        {"EMPTY 3B", never_run},
        {"EMPTY 3C", never_run},
        {"NEW ECL", goes_to_another_script},
        {"LOAD FILES", loads_files},
        {"LOAD PIECES", loads_art("LOAD PIECES")},
        {"LOAD WALL SETS", loads_art("LOAD WALL SETS")},
        {"PARTY SURPRISE", tells_of_a_ranger},
        {"SURPRISE", surprises},
        {"COMBAT", fights},
        {"ON GOTO", chooses("ON GOTO")},
        {"ON GOSUB", chooses("ON GOSUB")},
        {"TREASURE", gives_treasure},
        {"ROB", robs},
        {"ENCOUNTER MENU", meets_monsters},
        {"GETTABLE", tables},
        {"SAVE TABLE", tables},
        {"PARLAY", parlays},
        {"CALL", calls_the_engine},
        {"DAMAGE", hurts},
        {"AND", bits("AND", 2)},
        {"OR", bits("OR", 7)},
        {"FIND ITEM", finds_item("FIND ITEM")},
        {"FIND NAMED ITEM", finds_item("FIND NAMED ITEM")},
        {"TAKE NAMED ITEM", takes_item("TAKE NAMED ITEM")},
        {"DESTROY ITEMS", takes_item("DESTROY ITEMS")},
        {"ECL CLOCK", moves_the_clock},
        {"ADD NPC", takes_a_companion},
        {"FIND NPC", finds_a_companion},
        {"PROGRAM", runs_a_program},
        {"WHO", asks_who},
        {"DELAY", passes("DELAY")},
        {"SPELL", asks_for_a_spell},
        {"PROTECTION", reads_runes},
        {"CLEAR BOX", clears_the_box},
        {"DUMP", dumps_a_member},
        {"FIND SPECIAL", finds_an_effect},
        {"AWARD EXPERIENCE", awards_experience},
        {"WAIT KEY", passes("WAIT KEY")},
        {"JOURNAL ENTRY", records_an_entry},
        {"LOGBOOK ENTRY", records_an_entry},
        {"YES NO", asks_yes_or_no},
        {"CLEAR AND EXIT", ends("CLEAR AND EXIT")},
        {"CLEAR AND STOP", ends("CLEAR AND STOP")},
        {"UNUSED 29", passes("UNUSED 29")},
        {"SKIP", passes("SKIP")},
        {"CONTINUE PROMPT", passes("CONTINUE PROMPT")},
        {"PLAY SOUND", plays_sounds},
        {"STORE", opens("STORE", TourPhase::shopping, {number(1)})},
        {"SET SPEAKER", sets_the_speaker},
        {"SHIP COMBAT", opens("SHIP COMBAT", TourPhase::ship_combat,
                              {number(1), number(0), number(50), number(50)})},
        {"SKILL CHECK", checks_a_skill("SKILL CHECK", false)},
        {"SKILL CHECK WITH TEXT", checks_a_skill("SKILL CHECK WITH TEXT", true)},
        {"SKILL CHECK WITH DAMAGE", hurts_by_skill},
        {"DISTANCE AHEAD", looks_ahead},
        {"LOOP START", loops},
        {"LOOP NEXT", loops},
        {"SWAP ITEM LISTS", swaps_item_lists},
        {"SOLO COMBAT", fights_alone},
        {"SHOP", opens("SHOP", TourPhase::awaiting_continue, {number(1)})},
        {"PICTURE MODE", sets_the_picture_mode},
    };
}

// The commands of a game's table that none of its scripts reaches and that the
// engine does not play as its original would. The case is that none does.
inline bool plays_differently_unused(GoldBoxGame game, std::string_view command)
{
    if (command == "FIND SPECIAL")
    {
        return game != GoldBoxGame::curse_of_the_azure_bonds &&
               game != GoldBoxGame::pools_of_darkness && game != GoldBoxGame::dark_queen_of_krynn;
    }
    return is_buck_rogers(game) && (command == "CHECK PARTY" || command == "ROB");
}

inline void is_reached_by_no_script(const Bench &bench, std::string_view command)
{
    const auto opcode = bench.script().opcode(command);
    for (const auto &[script, program] : TourAccess::programs(bench.opened()))
    {
        const auto walk = por::walk_reachable(*program);
        check(std::ranges::find(walk.instructions, opcode, &por::EclInstruction::opcode) ==
                  walk.instructions.end(),
              "Script " + std::to_string(script) + " reaches it");
    }
}

// Runs the case of every command the game's table has; the faults are named on
// the error stream.
inline unsigned check_commands(Stage &stage)
{
    const auto cases = command_cases();
    const auto opened = stage.checkpoint();
    unsigned faults = 0;
    const auto numbered = command_names(stage.game);
    const std::set<std::string> names(numbered.begin(), numbered.end());
    for (const auto &name : names)
    {
        auto found = cases.find(name);
        CommandCase run = found == cases.end() ? CommandCase{} : found->second;
        if (is_buck_rogers(stage.game) && name == "FIND ITEM")
        {
            run = finds_team_item;
        }
        else if (is_buck_rogers(stage.game) && name == "DESTROY ITEMS")
        {
            run = destroys_team_items;
        }
        try
        {
            check(run != nullptr, "has no case");
            Bench bench(stage, opened);
            if (plays_differently_unused(stage.game, name))
            {
                is_reached_by_no_script(bench, name);
                continue;
            }
            run(bench);
        }
        catch (const std::exception &error)
        {
            std::cerr << game_title(stage.game) << ", " << name << ": " << error.what() << "\n";
            ++faults;
        }
    }
    std::cout << game_title(stage.game) << ": " << names.size() << " commands checked, " << faults
              << " faults\n";
    return faults;
}

} // namespace opengold::test

#endif
