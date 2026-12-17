#include "opengold/ecl_machine.h"
#include "opengold/gold_box_game.h"
#include "installed_games.h"
#include "test_support.h"
#include <chrono>
#include <algorithm>
#include <fstream>
#include <iostream>

using namespace opengold::por;

namespace
{
using Bytes = std::vector<std::uint8_t>;

// A script address and the value stored there are both 16-bit, so only an
// explicit EclAddress may name the cell: a bare number, or an (address, value)
// pair given in the wrong order, must not compile.
template <class Address>
concept BindsVariableAt =
    requires (EclMachine &vm, Address address) { vm.bind_variable(address, std::uint16_t{}); };

template <class Address>
concept ReadsVariableAt =
    requires (const EclMachine &vm, Address address) { vm.variable(address); };

template <class Address>
concept WritesMemoryAt = requires (Address address) { EclMemoryWrite{address, std::uint16_t{}}; };

static_assert(BindsVariableAt<EclAddress> && !BindsVariableAt<std::uint16_t> &&
              !BindsVariableAt<int>);
static_assert(ReadsVariableAt<EclAddress> && !ReadsVariableAt<std::uint16_t>);
static_assert(WritesMemoryAt<EclAddress> && !WritesMemoryAt<std::uint16_t>);

// A host argument's raw value is hidden: callers read it through the accessor
// for the kind they expect.
template <class Argument>
concept ExposesRawValue = requires (const Argument &argument) { argument.value; };

static_assert(!ExposesRawValue<EclHostArgument>);

using opengold::test::check;
using opengold::test::rejects;

Bytes record(const Bytes &body)
{
    Bytes b{0, 0};
    for (int i = 0; i < 5; ++i)
    {
        b.insert(b.end(), {1, 1, 0x14, 0x99});
    }
    b.insert(b.end(), body.begin(), body.end());
    return b;
}

std::shared_ptr<const EclProgram> program(const Bytes &body)
{
    return std::make_shared<const EclProgram>(EclProgram::decode(record(body), "TEST:7"));
}

EclMachine machine(const Bytes &body)
{
    EclMachine vm(program(body));
    vm.bind_variable(EclAddress{0x9700}, 0);
    check(vm.start(0), "Start");
    return vm;
}

// Each game's new script starts with its map's own cells cleared, as its
// EclInit clears them, and keeps every other cell: Secret's Castle Entrance
// levers (4C05h) are not its Sanctum's Brass door.
void map_cells_cleared()
{
    using opengold::GoldBoxGame;

    struct MapCells
    {
        GoldBoxGame game;
        std::vector<std::uint16_t> cleared, kept;
    };

    const std::vector<MapCells> games{
        {GoldBoxGame::pool_of_radiance, {0x4A00, 0x4A1F, 0x6E79, 0x6E82}, {0x4A20, 0x6E83}},
        {GoldBoxGame::curse_of_the_azure_bonds,
         {0x4C00, 0x4C1F, 0x7F79, 0x7F82},
         {0x4A00, 0x4C20, 0x7F83}},
        {GoldBoxGame::secret_of_the_silver_blades,
         {0x4C00, 0x4C05, 0x4C1F, 0x7F79, 0x7F82},
         {0x4A00, 0x4C20, 0x7F83}},
        {GoldBoxGame::gateway_to_the_savage_frontier,
         {0x4C00, 0x4C1F, 0x7F79, 0x7F82},
         {0x4A00, 0x4C20, 0x7F83}},
        {GoldBoxGame::pools_of_darkness, {0x97, 0xC6, 0xC8}, {0x96, 0xC9, 0x4A00}},
        {GoldBoxGame::treasures_of_the_savage_frontier, {0x97, 0xC8}, {0x96, 0xC9, 0x4A00}}};
    for (const auto &[game, cleared, kept] : games)
    {
        // Pool of Radiance's scripts load at 9900h, the later games' at 8000h.
        const std::uint8_t origin_page = game == GoldBoxGame::pool_of_radiance ? 0x99 : 0x80;
        Bytes bytes{0, 0};
        for (int i = 0; i < 5; ++i)
        {
            bytes.insert(bytes.end(), {1, 1, 0x14, origin_page});
        }
        bytes.push_back(0);
        const auto script =
            std::make_shared<const EclProgram>(EclProgram::decode(bytes, "TEST:1", game));
        EclMachine vm(script);
        for (const auto address : cleared)
        {
            vm.bind_variable(EclAddress{address}, 7);
        }
        for (const auto address : kept)
        {
            vm.bind_variable(EclAddress{address}, 7);
        }
        vm.switch_program(script);
        const std::string title(opengold::game_title(game));
        check(std::ranges::all_of(cleared,
                                  [&vm](std::uint16_t address)
                                  {
                                      return vm.variable(EclAddress{address}) == 0;
                                  }),
              title + ": a new script clears the map's cells");
        check(std::ranges::all_of(kept,
                                  [&vm](std::uint16_t address)
                                  {
                                      return vm.variable(EclAddress{address}) == 7;
                                  }),
              title + ": a new script keeps the other cells");
    }
}

// AWARD EXPERIENCE's amount is a word in every game that has the command, as
// each original's GetEclVar combines a type-2 operand's two bytes: Secret's
// giants give 30,000, not its low byte (48).
void award_experience_reads_a_word()
{
    using opengold::GoldBoxGame;

    for (const auto game :
         {GoldBoxGame::secret_of_the_silver_blades, GoldBoxGame::gateway_to_the_savage_frontier,
          GoldBoxGame::champions_of_krynn})
    {
        Bytes bytes{0, 0};
        for (int i = 0; i < 5; ++i)
        {
            bytes.insert(bytes.end(), {1, 1, 0x14, 0x80});
        }
        // AWARD EXPERIENCE, the whole party (1), 30,000 (7530h).
        bytes.insert(bytes.end(), {0x41, 0, 1, 2, 0x30, 0x75, 0});
        EclMachine vm(
            std::make_shared<const EclProgram>(EclProgram::decode(bytes, "TEST:1", game)));
        vm.enable_host(0x41);
        check(vm.start(0), "AWARD EXPERIENCE start");
        const auto r = vm.run();
        const std::string title(opengold::game_title(game));
        check(r.request && r.request->instruction->opcode == 0x41 &&
                  r.request->arguments[0].number() == 1 &&
                  r.request->arguments[1].number() == 30000,
              title + ": AWARD EXPERIENCE gives its whole 16-bit amount");
    }
}

// DIVIDE leaves its remainder where each game after Pool of Radiance keeps
// it (each original's eclvm.pas): Gateway's scripts turn the party round by
// (facing + 2) DIVIDE 4, reading the remainder from 7F3Fh.
void divide_leaves_remainder()
{
    using opengold::GoldBoxGame;

    struct RemainderCell
    {
        GoldBoxGame game;
        std::uint16_t quotient_cell, remainder_cell;
    };

    const std::vector<RemainderCell> games{
        {GoldBoxGame::curse_of_the_azure_bonds, 0x4A00, 0x7F3F},
        {GoldBoxGame::secret_of_the_silver_blades, 0x4A00, 0x7F3F},
        {GoldBoxGame::gateway_to_the_savage_frontier, 0x4A00, 0x7F3F},
        {GoldBoxGame::champions_of_krynn, 0x4A00, 0x7F3F},
        {GoldBoxGame::death_knights_of_krynn, 0x4A00, 0x7F3F},
        {GoldBoxGame::countdown_to_doomsday, 0x4A00, 0x7F3F},
        {GoldBoxGame::matrix_cubed, 0x4A00, 0x7F3F},
        {GoldBoxGame::pools_of_darkness, 0x0096, 0x0029},
        {GoldBoxGame::treasures_of_the_savage_frontier, 0x0096, 0x0029},
        {GoldBoxGame::dark_queen_of_krynn, 0x0096, 0x0029}};
    for (const auto &[game, quotient_cell, remainder_cell] : games)
    {
        // The Dark Queen's records have no header before their entry table.
        Bytes bytes = game == GoldBoxGame::dark_queen_of_krynn ? Bytes{} : Bytes{0, 0};
        for (int i = 0; i < 5; ++i)
        {
            bytes.insert(bytes.end(), {1, 1, 0x14, 0x80});
        }
        // DIVIDE 17 by 5 into the quotient cell.
        bytes.insert(bytes.end(),
                     {6, 0, 17, 0, 5, 1, static_cast<std::uint8_t>(quotient_cell & 255),
                      static_cast<std::uint8_t>(quotient_cell >> 8), 0});
        EclMachine vm(
            std::make_shared<const EclProgram>(EclProgram::decode(bytes, "TEST:1", game)));
        vm.bind_variable(EclAddress{quotient_cell}, 0);
        vm.bind_variable(EclAddress{remainder_cell}, 0);
        // A Buck Rogers remainder is a LongInt, its high word two cells on.
        vm.bind_variable(EclAddress{static_cast<std::uint16_t>(remainder_cell + 2)}, 0);
        check(vm.start(0) && vm.run().state == EclState::completed, "DIVIDE runs");
        const std::string title(opengold::game_title(game));
        check(vm.variable(EclAddress{quotient_cell}) == 3 &&
                  vm.variable(EclAddress{remainder_cell}) == 2,
              title + ": DIVIDE leaves its remainder");
    }
}

void construction()
{
    // A machine is never built without a program to copy its image from.
    rejects<EclError>(
        []
        {
            EclMachine vm(nullptr);
        });
}

void host_random_and_string_copy()
{
    EclMachine strings(program({9, 129, 0, 0x97, 129, 0x20, 0x97, 0}));
    strings.bind_string(EclAddress{0x9700}, "ORCS");
    strings.bind_string(EclAddress{0x9720}, ".....");
    check(strings.start(0) && strings.run().state == EclState::completed &&
              strings.string(EclAddress{0x9720}) == "ORCS",
          "SAVE string reference copies text into string destination");
    EclMachine vm(program({35, 1, 0, 0x97, 1, 1, 0x97, 0, 0, 0, 0, 0}));
    vm.bind_variable(EclAddress{0x9700}, 0);
    vm.bind_variable(EclAddress{0x9701}, 0);
    vm.enable_host(35);
    check(vm.start(0), "Host random start");
    const auto request = vm.run().request;
    check(request.has_value(), "Surprise host request");
    auto replay = vm;
    rejects<EclError>(
        [&]
        {
            (void)vm.host_random(request->id + 1, 6);
        });
    rejects<EclError>(
        [&]
        {
            (void)vm.host_random(request->id, 0);
        });
    for (unsigned n = 0; n < 100; ++n)
    {
        const auto die = vm.host_random(request->id, 6);
        check(die < 6 && die == replay.host_random(request->id, 6),
              "Host dice are bounded and checkpoint deterministic");
    }
    check(vm.resume_host(request->id, {}), "Complete host dice request");
    rejects<EclError>(
        [&]
        {
            (void)vm.host_random(request->id, 6);
        });
}

void decoding()
{
    check(unpack_ecl_text(Bytes{4, 32, 192}) == "ABC", "Six-bit packed text");
    rejects<EclError>(
        []
        {
            (void)EclProgram::decode({}, "empty");
        });
    rejects<EclError>(
        []
        {
            (void)EclProgram::decode(Bytes(70000), "huge");
        });
    rejects<EclError>(
        []
        {
            (void)EclProgram::decode(record(Bytes(7680)), "beyond PoR zone");
        });
    auto bad = record({0});
    bad[2] = 0;
    rejects<EclError>(
        [&]
        {
            (void)EclProgram::decode(bad, "entry");
        });
    bad = record({0});
    bad[4] = 0;
    rejects<EclError>(
        [&]
        {
            (void)EclProgram::decode(bad, "target");
        });
    for (const Bytes &body : {Bytes{17, 128, 3, 4}, Bytes{17, 1, 0}, Bytes{17, 9, 0}, Bytes{255},
                              Bytes{43, 1, 0, 0x97, 1, 0, 0x97}})
    {
        const auto p = program(body);
        rejects<EclError>(
            [&]
            {
                (void)p->instruction(0x9914);
            });
    }
    const auto p = program({52, 0, 1, 0});
    check(p->instruction(0x9914).next == 0x9917, "PoR one-operand ECL CLOCK grammar");
    rejects<EclError>(
        [&]
        {
            (void)p->instruction(0x9918);
        });
    const auto literal = program({17, 128, 3, 4, 32, 192, 0});
    check(literal->instruction(0x9914).operands[0].text == "ABC", "Inline text operand");
}

void walk_reports_overlaps()
{
    // GOTO into its own last byte, which reads as an IF.
    const auto walk = walk_reachable(EclProgram::decode(record({1, 1, 0x16, 0x99}), "overlap"));

    check(walk.instructions.size() == 1 && walk.errors.size() == 1 &&
              walk.errors.front().message == "Overlapping instructions",
          "An instruction inside another is reported");
}

void arithmetic()
{
    auto vm = machine({9, 2, 255, 255, 1, 0, 0x97, 4, 0, 1, 1, 0, 0x97, 1, 0, 0x97, 0});
    check(vm.run(0).instructions == 0, "Zero budget");
    check(vm.run(1).state == EclState::running && vm.variable(EclAddress{0x9700}) == 65535,
          "Budget yield");
    check(vm.run().state == EclState::completed && vm.variable(EclAddress{0x9700}) == 0,
          "16-bit addition wrap");
    check(vm.start(4), "Restart another entry after completion");
    check(vm.run().state == EclState::completed, "Restart completes");
    for (const auto &[op, expected] :
         std::array<std::array<unsigned, 2>, 4>{{{5, 7}, {7, 30}, {47, 2}, {48, 11}}})
    {
        auto n = machine({static_cast<std::uint8_t>(op), 0, 3, 0, 10, 1, 0, 0x97, 0});
        check(n.run().state == EclState::completed && n.variable(EclAddress{0x9700}) == expected,
              "Arithmetic/bitwise operand semantics");
    }
    auto unbound = machine({9, 0, 1, 1, 1, 0x97, 0});
    const auto fail = unbound.run();
    check(fail.state == EclState::faulted &&
              fail.diagnostic.find("TEST:7 @ 0x9914") != std::string::npos,
          "Unbound write with context");
    check(unbound.variable(EclAddress{0x9700}) == 0, "Fault does not alter other variables");
    check(!unbound.start(0), "Fault cannot silently restart");
}

void control()
{
    // CALL subroutine at 9919, return to EXIT at 9918.
    auto call = machine({2, 1, 0x19, 0x99, 0, 9, 0, 42, 1, 0, 0x97, 19});
    check(call.run().state == EclState::completed && call.variable(EclAddress{0x9700}) == 42,
          "GOSUB/RETURN");
    auto underflow = machine({19, 0});
    check(underflow.run().state == EclState::completed, "Empty RETURN falls through in PoR");
    auto recursion = machine({2, 1, 0x14, 0x99});
    check(recursion.run().state == EclState::faulted, "Stack limit");
    auto loop = machine({1, 1, 0x14, 0x99});
    check(loop.run(5).state == EclState::running && loop.trace().size() == 5, "Loop yields");
    check(loop.run(1000000).state == EclState::faulted && loop.trace().size() == 64,
          "Total invocation limit and bounded trace");
    auto overlap = machine({1, 1, 0x15, 0x99, 0});
    check(overlap.run().state == EclState::faulted, "Jump into operand");
    auto no_compare = machine({22, 9, 0, 1, 1, 0, 0x97, 0});
    check(no_compare.run().state == EclState::completed &&
              no_compare.variable(EclAddress{0x9700}) == 0,
          "Comparison flags start false");
    // False IF = skips the entire variable-length menu, without needing its destination binding.
    // The original skips only such a command's opcode (dev_tools/dos_probe/README.md), but no
    // original script puts one after an IF.
    auto skip = machine(
        {3, 0, 1, 0, 2, 22, 43, 1, 1, 0x97, 0, 1, 128, 3, 4, 32, 192, 9, 0, 9, 1, 0, 0x97, 0});
    check(skip.run().state == EclState::completed && skip.variable(EclAddress{0x9700}) == 9,
          "Variable-length conditional skip");
    for (unsigned op = 22; op <= 27; ++op)
    {
        const bool pass = op == 23 || op == 24 || op == 26;
        auto cond = machine({3, 0, 1, 0, 2, static_cast<std::uint8_t>(op), 9, 0, 7, 1, 0, 0x97, 0});
        check(cond.run().state == EclState::completed &&
                  cond.variable(EclAddress{0x9700}) == (pass ? 7 : 0),
              "Conditional relation");
    }
    // Indexed goto selects the first target with index 0, and falls through for >= count.
    for (std::uint8_t index : std::initializer_list<std::uint8_t>{0, 1, 2})
    {
        auto indexed = machine({37, 0, index, 0, 1, 1, 0x1e, 0x99, 0, 0, 9, 0, 8, 1, 0, 0x97, 0});
        check(indexed.run().state == EclState::completed &&
                  indexed.variable(EclAddress{0x9700}) == (index == 0 ? 8 : 0),
              "Indexed goto and fallthrough");
    }
    // ON GOSUB's first/last choices must both return to the fallthrough EXIT.
    for (std::uint8_t index : std::initializer_list<std::uint8_t>{0, 1, 2})
    {
        auto indexed = machine({38, 0, index, 0, 2,    1,  0x20, 0x99, 1, 0x27, 0x99, 0,    9,
                                0,  8, 1,     0, 0x97, 19, 9,    0,    9, 1,    0,    0x97, 19});
        check(indexed.run().state == EclState::completed &&
                  indexed.variable(EclAddress{0x9700}) == (index < 2 ? index + 8 : 0),
              "Indexed subroutine first/last/out of range");
    }
}

void suspension()
{
    auto vm =
        machine({43, 1, 0, 0x97, 0, 2, 128, 3, 4, 32, 192, 128, 3, 4, 32, 192, 17, 1, 0, 0x97, 0});
    auto result = vm.run();
    check(result.state == EclState::waiting && result.request->choices.size() == 2,
          "Menu suspends");
    const auto id = result.request->id;
    check(vm.refresh_bound_variable(EclAddress{0x9700}, 3) &&
              vm.variable(EclAddress{0x9700}) == 3 &&
              !vm.consume_script_write(EclAddress{0x9700}) && vm.run().request->id == id,
          "An existing setting refreshes while a menu waits without replay or script writes");
    check(!vm.refresh_bound_variable(EclAddress{0x1234}, 1) &&
              !vm.refresh_bound_variable(EclAddress{0x9914}, 1),
          "A live setting cannot insert an unbound cell or patch script code");
    check(vm.refresh_bound_variable(EclAddress{0x9700}, 0), "Restore the initial menu value");
    const std::array updates{EclMemoryWrite{EclAddress{0x9700}, 7}};
    check(!vm.refresh_host_variables(id + 1, updates) && vm.variable(EclAddress{0x9700}) == 0,
          "Stale live-data updates do not change the paused machine");
    check(vm.refresh_host_variables(id, updates) && vm.variable(EclAddress{0x9700}) == 7 &&
              !vm.consume_script_write(EclAddress{0x9700}),
          "Live host data changes without being a script write");
    const std::array invalid{EclMemoryWrite{EclAddress{0x9700}, 9},
                             EclMemoryWrite{EclAddress{0x1234}, 1}};
    check(!vm.refresh_host_variables(id, invalid) && vm.variable(EclAddress{0x9700}) == 7,
          "Invalid live-data updates are atomic");
    const std::array code{EclMemoryWrite{EclAddress{0x9914}, 0}};
    check(!vm.refresh_host_variables(id, code), "Live-data updates cannot patch the program");
    check(vm.run().instructions == 0 && vm.run().request->id == id,
          "Waiting does not reexecute menu");
    check(!vm.resume(id + 1, 0) && !vm.resume(id) && !vm.resume(id, 2),
          "Stale/invalid menu replies");
    rejects<EclError>(
        [&]
        {
            vm.bind_variable(EclAddress{0x9700}, 99);
        });
    check(vm.resume(id, 1) && vm.variable(EclAddress{0x9700}) == 1, "Choice uses zero-based value");
    check(!vm.resume(id, 0), "Duplicate response rejected");
    result = vm.run();
    check(result.state == EclState::waiting && result.request->text == "1",
          "Output sees menu result");
    check(!vm.resume(result.request->id, 0) && vm.resume(result.request->id),
          "Text reply validation");
    check(vm.run().state == EclState::completed, "Continuation completes");
    check(vm.start(0) && vm.run().request->id > id, "Request IDs never reused on restart");
    auto clear = machine({18, 128, 3, 4, 32, 192, 0});
    check(clear.run().request->clear, "PRINTCLEAR host intent");
    auto vertical = machine({21, 1, 0, 0x97, 128, 3, 4, 32, 192, 0, 1, 128, 3, 4, 32, 192, 0});
    const auto menu = vertical.run();
    check(menu.request && menu.request->vertical && menu.request->text == "ABC",
          "Vertical menu metadata");
    auto other = machine({9, 0, 13, 1, 0, 0x97, 0});
    check(other.run().state == EclState::completed && other.variable(EclAddress{0x9700}) == 13 &&
              vertical.variable(EclAddress{0x9700}) == 0,
          "Independent VM variable state");
    auto unsupported = machine({36});
    check(unsupported.run().diagnostic.find("COMBAT") != std::string::npos,
          "Game command explicitly unsupported");
    auto native = machine({45, 1, 0x1e, 0xc0});
    check(native.run().diagnostic.find("CALL") != std::string::npos, "DOS calls never executed");
}

void por_operations()
{
    auto div = machine({6, 0, 17, 0, 5, 1, 0, 0x97, 0});
    check(div.run().state == EclState::completed && div.variable(EclAddress{0x9700}) == 3,
          "PoR DIVIDE quotient without remainder binding");
    auto zero = machine({6, 0, 17, 0, 0, 1, 0, 0x97, 0});
    check(zero.run().diagnostic.find("Division by zero") != std::string::npos &&
              zero.variable(EclAddress{0x9700}) == 0,
          "Divide fault before mutation");
    for (const std::uint8_t op : std::initializer_list<std::uint8_t>{47, 48})
    {
        auto bits = machine({op, 0, 2, 0, 1, 1, 0, 0x97, 23, 9, 0, 99, 1, 0, 0x97, 0});
        check(bits.run().state == EclState::completed &&
                  bits.variable(EclAddress{0x9700}) == (op == 47 ? 0 : 99),
              "Bitwise IF <> without preceding COMPARE");
    }
    for (unsigned op = 22; op <= 27; ++op)
    {
        auto flags =
            machine({3, 0, 1,  0, 2, 20,   0, 7, 0, 7, 0, 9, 0, 9, static_cast<std::uint8_t>(op),
                     9, 0, 42, 1, 0, 0x97, 0});
        check(flags.run().state == EclState::completed &&
                  flags.variable(EclAddress{0x9700}) == (op == 22 ? 42 : 0),
              "COMPARE AND clears ordering flags");
    }
    auto parlay = machine({44, 0, 12, 0, 23, 0, 34, 0, 45, 0, 56, 1, 0, 0x97, 0});
    auto r = parlay.run();
    check(r.request && r.request->choices.size() == 5 && parlay.resume(r.request->id, 2),
          "PARLAY choice");
    check(parlay.run().state == EclState::completed && parlay.variable(EclAddress{0x9700}) == 34,
          "PARLAY stores attitude value");
    auto blank = machine({51, 9, 0, 7, 1, 0, 0x97, 61, 0});
    r = blank.run();
    check(r.request && r.request->text == "\n" && blank.resume(r.request->id),
          "PRINT RETURN emits blank line");
    r = blank.run();
    check(blank.variable(EclAddress{0x9700}) == 7 && r.request->clear &&
              blank.resume(r.request->id),
          "PRINT RETURN falls through to CLEAR BOX");
    check(blank.run().state == EclState::completed, "Clear completes");
    auto noops = machine({45, 2, 0, 0, 56, 0, 1, 59, 0, 4, 1, 0, 0x49, 1, 1, 0x49, 0});
    check(noops.run().state == EclState::completed,
          "Unknown CALL/PROGRAM and broken SPELL are PoR no-ops");
    auto unknown = machine({31, 0, 0, 0, 0, 0});
    check(unknown.run().state == EclState::faulted, "Undefined opcode remains explicit");
    auto clock = machine({52, 0, 1, 0});
    check(clock.run().state == EclState::faulted, "Broken clock is not guessed");
    for (const std::uint8_t limit : std::initializer_list<std::uint8_t>{0, 1, 12, 254, 255})
    {
        EclMachine first(program({8, 0, limit, 1, 0, 0x97, 0})),
            second(program({8, 0, limit, 1, 0, 0x97, 0}));
        first.bind_variable(EclAddress{0x9700}, 0);
        second.bind_variable(EclAddress{0x9700}, 0);
        first.seed_random(1234);
        second.seed_random(1234);
        bool saw_low = false, saw_high = false;
        for (int n = 0; n < 2048; ++n)
        {
            check(first.start(0) && second.start(0), "RNG invocation");
            check(first.run().state == EclState::completed &&
                      second.run().state == EclState::completed,
                  "RNG completes");
            const auto v = first.variable(EclAddress{0x9700});
            const auto maximum = std::min<unsigned>(limit, 254);
            check(v <= maximum && v == second.variable(EclAddress{0x9700}),
                  "Seeded RNG bounds and reproducibility");
            saw_low |= v == 0;
            saw_high |= v == maximum;
        }
        check(saw_low && saw_high, "RNG reaches both endpoints");
    }
}

void memory_and_input()
{
    Bytes body{42, 1, 0x30, 0x99, 0, 1, 1, 0, 0x97, 53, 0, 200, 1, 0x30, 0x99, 0, 1, 0};
    body.resize(28, 0);
    body.insert(body.end(), {5, 77}); // Table at 9930.
    auto p = program(body);
    EclMachine vm(p), other(p);
    vm.bind_variable(EclAddress{0x9700}, 0);
    check(vm.start(0), "Table start");
    check(vm.run().state == EclState::completed && vm.variable(EclAddress{0x9700}) == 77,
          "Embedded byte table read");
    check(vm.variable(EclAddress{0x9931}) == 200 && other.variable(EclAddress{0x9931}) == 77 &&
              p->raw().back() == 77,
          "Private writable script image");
    auto slots =
        machine({53, 2, 0x34, 0x12, 1, 0, 0x97, 0, 0, 42, 1, 0, 0x97, 0, 0, 1, 0, 0x97, 0});
    check(slots.run().state == EclState::completed && slots.variable(EclAddress{0x9700}) == 0x1234,
          "Word-sized logical table cells");
    auto overflow = machine({42, 2, 255, 255, 0, 1, 1, 0, 0x97, 0});
    check(overflow.run().diagnostic.find("overflow") != std::string::npos,
          "Table address overflow");
    // GETTABLE keeps COMPARE's flags, as the original did when the DOS probe
    // ran this script (dev_tools/dos_probe/README.md): COMPARE 1, n; GETTABLE
    // 9900[0] -> 9700; IF =; SAVE 7 -> 9700.
    for (const std::uint8_t compared : std::initializer_list<std::uint8_t>{1, 2})
    {
        auto kept = machine(
            {3, 0, 1, 0, compared, 42, 1, 0, 0x99, 0, 0, 1, 0, 0x97, 22, 9, 0, 7, 1, 0, 0x97, 0});
        check(kept.run().state == EclState::completed &&
                  kept.variable(EclAddress{0x9700}) == (compared == 1 ? 7 : 1),
              "GETTABLE keeps the comparison flags");
    }
    // Change a byte used by an already encountered command; a later invocation
    // must fetch the new operand, without changing another machine's image.
    auto patched = machine({9, 0, 7, 1, 0, 0x97, 53, 0, 42, 1, 0x16, 0x99, 0, 0, 0});
    check(patched.run().state == EclState::completed && patched.variable(EclAddress{0x9700}) == 7,
          "Initial code fetch before write");
    check(patched.start(0) && patched.run().state == EclState::completed &&
              patched.variable(EclAddress{0x9700}) == 42,
          "Modified operand fetched on restart");
    auto referenced = machine({3, 129, 0, 0x97, 2, 0, 0x97, 22, 9, 0, 8, 1, 0, 0x97, 0});
    check(referenced.run().state == EclState::completed &&
              referenced.variable(EclAddress{0x9700}) == 8,
          "Mixed numeric/string COMPARE uses encoded reference address");
    EclMachine strings(program({9,    128, 3, 4, 32, 192, 129, 0,  0x97, 3, 129,  0,
                                0x97, 128, 3, 4, 32, 192, 22,  17, 129,  0, 0x97, 0}));
    strings.bind_string(EclAddress{0x9700}, "....");
    check(strings.start(0), "String start");
    auto r = strings.run();
    check(r.request && r.request->text == "ABC" && strings.string(EclAddress{0x9700}) == "ABC",
          "String SAVE, C-string reference and mixed COMPARE");
    check(strings.resume(r.request->id) && strings.run().state == EclState::completed,
          "String continuation");
    EclMachine input(
        program({15, 0, 1, 1, 0, 0x97, 16, 0, 1, 1, 1, 0x97, 16, 0, 1, 1, 1, 0x97, 0}));
    for (std::uint16_t addr = 0x9700; addr <= 0x9729; ++addr)
    {
        input.bind_variable(EclAddress{addr}, 0);
    }
    check(input.start(0), "Input start");
    r = input.run();
    check(r.request && r.request->input_limit == 6 && !input.resume(r.request->id),
          "Number input is a separate request");
    check(!input.resume_input(r.request->id, "65536") && !input.resume_input(r.request->id, "-1") &&
              !input.resume_input(r.request->id, "") && !input.resume_input(r.request->id, "1x"),
          "Invalid number keeps continuation");
    check(input.resume_input(r.request->id, "65535") && input.variable(EclAddress{0x9700}) == 65535,
          "Input ignores encoded digit maximum");
    r = input.run();
    check(r.request->input_limit == 40 && !input.resume_input(r.request->id, std::string(41, 'X')),
          "PC string input limit");
    check(!input.resume_input(r.request->id, std::string("A\0B", 3)) &&
              input.resume_input(r.request->id, ""),
          "NUL rejected, empty input becomes space");
    r = input.run();
    check(r.request && input.string(EclAddress{0x9701}) == " ",
          "Input string stored with terminator");
    check(input.resume_input(r.request->id, "Ohlo") && input.run().state == EclState::completed &&
              input.string(EclAddress{0x9701}) == "OHLO",
          "Typed text is upper case, as the original input routine returns it");
    auto partial = machine({9, 128, 3, 4, 32, 192, 1, 0, 0x97, 0});
    check(partial.run().state == EclState::faulted && partial.variable(EclAddress{0x9700}) == 0,
          "String writes validate full destination first");
    EclMachine bytes(program({9, 2, 255, 255, 1, 0x4b, 0xc0, 0}));
    bytes.bind_variable(ecl_party_x, 0);
    check(bytes.start(0), "Byte write start");
    check(bytes.run().state == EclState::completed && bytes.variable(ecl_party_x) == 255,
          "Map data uses byte width");
}

// Each kind of host argument reads only through its own accessor.
void host_argument_kinds()
{
    const EclHostArgument number{std::uint16_t{12}};
    const EclHostArgument address{EclAddress{0x6DCB}};
    const EclHostArgument text{std::string("Fight")};
    check(number.kind() == EclArgumentKind::number && number.number() == 12 &&
              address.kind() == EclArgumentKind::address &&
              address.address() == EclAddress{0x6DCB} && text.kind() == EclArgumentKind::text &&
              text.text() == "Fight",
          "Host arguments read back as their own kind");
    rejects<EclError>(
        [&]
        {
            (void)number.address();
        });
    rejects<EclError>(
        [&]
        {
            (void)address.number();
        });
    rejects<EclError>(
        [&]
        {
            (void)text.number();
        });
    rejects<EclError>(
        [&]
        {
            (void)number.text();
        });
}

void host_services()
{
    EclMachine vm(program({29, 1, 0, 0x97, 50, 0, 7, 22, 9, 0, 99, 1, 0, 0x97, 0}));
    vm.bind_variable(EclAddress{0x9700}, 0);
    vm.enable_host(29);
    vm.enable_host(50);
    check(vm.start(0), "Host start");
    auto r = vm.run();
    check(r.request && r.request->kind == EclRequestKind::host &&
              r.request->arguments[0].kind() == EclArgumentKind::address &&
              r.request->arguments[0].address() == EclAddress{0x9700},
          "Host output address not dereferenced");
    const auto id = r.request->id;
    check(!vm.resume(id) && !vm.resume_host(id, {}),
          "Required host result cannot be acknowledged away");
    check(!vm.resume_host(id, {{{EclAddress{0x9700}, 10}, {EclAddress{0x9701}, 20}}}) &&
              vm.variable(EclAddress{0x9700}) == 0,
          "Atomic host write validation");
    check(!vm.resume_host(id, {{{EclAddress{0x9700}, 10}, {EclAddress{0x9700}, 20}}}),
          "Duplicate host destinations rejected");
    check(vm.resume_host(id, {{{EclAddress{0x9700}, 10}}}) && !vm.resume_host(id, {}),
          "Host result consumed once");
    r = vm.run();
    check(r.request && r.request->instruction->opcode == 50, "FIND ITEM host request");
    check(!vm.resume_host(r.request->id, {}), "FIND ITEM requires flags");
    EclHostReply found;
    found.conditions = EclConditions{true, false, false, false, false, false};
    check(vm.resume_host(r.request->id, found) && vm.run().state == EclState::completed &&
              vm.variable(EclAddress{0x9700}) == 99,
          "FIND ITEM controls IF");
    EclMachine transition(program({32, 0, 7, 255}));
    transition.enable_host(32);
    transition.bind_variable(EclAddress{0x4A00}, 9);
    transition.bind_variable(EclAddress{0x4A20}, 8);
    check(transition.start(0), "Transition start");
    r = transition.run();
    EclHostReply next;
    next.next_program = program({17, 0, 42, 0});
    check(!transition.resume_host(r.request->id, {}) && transition.resume_host(r.request->id, next),
          "NEW ECL requires resolved program");
    check(transition.state() == EclState::completed &&
              transition.variable(EclAddress{0x4A00}) == 0 &&
              transition.variable(EclAddress{0x4A20}) == 8,
          "New ECL exits old script, resets local flags, preserves campaign flags");
    check(transition.start(4) && transition.run().request->text == "42", "New ECL startup entry");
    map_cells_cleared();
    EclMachine query(
        program({30, 1, 0x1b, 0x6c, 0, 0, 1, 0, 0x97, 1, 1, 0x97, 1, 2, 0x97, 1, 3, 0x97, 0}));
    for (std::uint16_t a = 0x9700; a < 0x9704; ++a)
    {
        query.bind_variable(EclAddress{a}, 0);
    }
    query.enable_host(30);
    check(query.start(0), "CHECK PARTY start");
    r = query.run();
    check(r.request->arguments[0].kind() == EclArgumentKind::address &&
              r.request->arguments[0].address() == EclAddress{0x6c1b},
          "CHECK PARTY passes attribute address without selecting/dereferencing a character");
    check(!query.resume_host(r.request->id, {{{EclAddress{0x9700}, 1}}}),
          "All four CHECK PARTY results required");
    EclHostReply all_four;
    all_four.writes = {{EclAddress{0x9700}, 1},
                       {EclAddress{0x9701}, 3},
                       {EclAddress{0x9702}, 2},
                       {EclAddress{0x9703}, 0}};
    check(query.resume_host(r.request->id, all_four) && query.run().state == EclState::completed,
          "CHECK PARTY complete reply");
}

// Optional regression against the user's own DOS data. Host effects are mocked;
// the bytecode, dispatch, operands and persistent flag updates are real.
void installed_slums(const EclCatalog &catalog)
{
    const auto p = catalog.find({"ECL2.DAX", 20});
    if (!p)
    {
        return; // Other installations need their own version-specific fixture.
    }
    EclMachine vm(p);
    for (auto [first, last] : std::array<std::array<unsigned, 2>, 3>{
             {{0x4900, 0x4cff}, {0x6b00, 0x6eff}, {0x9700, 0x98ff}}})
    {
        for (unsigned a = first; a <= last; ++a)
        {
            vm.bind_variable(EclAddress(static_cast<std::uint16_t>(a)), 0);
        }
    }
    vm.bind_variable(ecl_cell_event, 1); // Slums event 1, as in marainein's published trace.
    for (std::uint8_t op : std::initializer_list<std::uint8_t>{11, 12, 13, 14, 28, 36})
    {
        vm.enable_host(op);
    }
    for (int visit = 0; visit < 2; ++visit)
    {
        check(vm.start(1), "Slums search entry");
        std::vector<unsigned> services;
        for (unsigned requests = 0;; ++requests)
        {
            check(requests < 50, "Slums bounded request count");
            const auto r = vm.run();
            if (r.state == EclState::faulted)
            {
                throw EclError(r.diagnostic);
            }
            if (r.state == EclState::completed)
            {
                break;
            }
            check(r.request.has_value(), "Slums request expected");
            const auto &request = *r.request;
            if (request.kind == EclRequestKind::text)
            {
                check(vm.resume(request.id), "Slums text acknowledgement");
            }
            else if (request.kind == EclRequestKind::menu)
            {
                check(request.choices.size() == 1 && vm.resume(request.id, 0),
                      "Slums press-return menu stores zero");
            }
            else
            {
                check(request.kind == EclRequestKind::host, "Slums host request");
                const auto opcode = request.instruction->opcode;
                services.push_back(opcode);
                if (opcode == 11)
                {
                    const auto &a = request.arguments;
                    const bool first = request.instruction->address == 0x9e5e;
                    check(a[0].number() == (first ? 13 : 4) && a[1].number() == (first ? 1 : 3) &&
                              a[2].number() == 4,
                          "Slums monster identities/counts/icons match published trace");
                }
                EclHostReply reply;
                if (opcode == 36)
                {
                    check(vm.variable(ecl_encounter_morale) == 99 &&
                              vm.variable(ecl_encounter_surprise) == 0,
                          "Slums combat inputs");
                    // Test-only combat result.
                    reply.writes = {{ecl_combat_result, 0}, {ecl_monsters_defeated, 4}};
                }
                check(vm.resume_host(request.id, reply), "Slums host completion");
            }
        }
        const std::vector<unsigned> expected =
            visit == 0 ? std::vector<unsigned>{14, 12, 13, 28, 11, 11, 36}
                       : std::vector<unsigned>{14};
        check(services == expected, "Slums event dispatch and revisit suppression");
        check(vm.variable(ecl_slums_orc_victory) == 255 && vm.variable(EclAddress{0x4ABB}) == 1,
              "Slums persistent completion flag and fight count");
    }
    std::cout << "Installed Slums event 1 and revisit passed (mock combat host).\n";
}

struct Fixture
{
    std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("opengold-ecl-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    Fixture()
    {
        check(std::filesystem::create_directory(path), "Temporary directory");
    }

    ~Fixture()
    {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }

    Fixture(const Fixture &) = delete;
    Fixture &operator=(const Fixture &) = delete;

    void write(const std::string &filename, bool invalid = false) const
    {
        auto bytes = record({0});
        // Single literal-compressed DAX record, ID 7.
        Bytes dax{9, 0,
                  7, 0,
                  0, 0,
                  0, static_cast<std::uint8_t>(bytes.size()),
                  0, static_cast<std::uint8_t>(bytes.size() + 1),
                  0};
        dax.push_back(static_cast<std::uint8_t>(bytes.size() - 1));
        dax.insert(dax.end(), bytes.begin(), bytes.end());
        if (invalid)
        {
            dax.pop_back();
        }
        std::ofstream out(path / filename, std::ios::binary);
        out.write(reinterpret_cast<const char *>(dax.data()),
                  static_cast<std::streamsize>(dax.size()));
        check(bool(out), "Write fixture");
    }
};

void catalogs()
{
    Fixture f;
    rejects<EclError>(
        [&]
        {
            (void)EclCatalog::load(f.path);
        });
    f.write("ecl1.dax");
    f.write("ECL2.DAX");
    std::shared_ptr<const EclProgram> held;
    {
        const auto c = EclCatalog::load(f.path);
        check(c.all().size() == 2, "All banks loaded");
        held = c.find({"ECL1.DAX", 7});
        check(!c.find({"ECL1.DAX", 8}), "Missing script explicit");
    }
    EclMachine vm(held);
    check(vm.start(4) && vm.run().state == EclState::completed, "Program outlives catalog");
    f.write("ECL2.DAX", true);
    rejects<EclError>(
        [&]
        {
            (void)EclCatalog::load(f.path);
        });
    check(held->source() == "ECL1.DAX:7", "Failed reload leaves existing program valid");
    if (const auto directory =
            opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
        !directory.empty())
    {
        const auto c = EclCatalog::load(directory);
        std::cout << "Installed ECL entry tables validated: " << c.all().size() << '\n';
        installed_slums(c);
    }
}
} // namespace

int main()
{
    try
    {
        construction();
        award_experience_reads_a_word();
        divide_leaves_remainder();
        host_random_and_string_copy();
        decoding();
        walk_reports_overlaps();
        arithmetic();
        control();
        suspension();
        por_operations();
        memory_and_input();
        host_argument_kinds();
        host_services();
        catalogs();
        std::cout << "ECL tests passed.\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
