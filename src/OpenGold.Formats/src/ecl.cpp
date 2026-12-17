#include "opengold/ecl.h"
#include <algorithm>
#include <deque>
#include <span>
#include <map>
#include <set>
#include <utility>

namespace opengold::por
{
namespace
{

// PoR PC 1.3: sources and per-opcode host responsibilities in docs/PROJECT-REFERENCE.md.
constexpr std::array<EclOpcode, 62> pool_of_radiance_opcodes{
    {{"EXIT", 0, false, true},
     {"GOTO", 1, false, true},
     {"GOSUB", 1, false, true},
     {"COMPARE", 2, false, true},
     {"ADD", 3, false, true},
     {"SUBTRACT", 3, false, true},
     {"DIVIDE", 3, false, true},
     {"MULTIPLY", 3, false, true},
     {"RANDOM", 2, false, true},
     {"SAVE", 2, false, true},
     {"LOAD CHARACTER", 1, false, true, true},
     {"LOAD MONSTER", 3, false, true, true},
     {"SETUP MONSTER", 3, false, true, true},
     {"APPROACH", 0, false, true, true},
     {"PICTURE", 1, false, true, true},
     {"INPUT NUMBER", 2, false, true},
     {"INPUT STRING", 2, false, true},
     {"PRINT", 1, false, true},
     {"PRINTCLEAR", 1, false, true},
     {"RETURN", 0, false, true},
     {"COMPARE AND", 4, false, true},
     {"VERTICAL MENU", 3, true, true},
     {"IF =", 0, false, true},
     {"IF <>", 0, false, true},
     {"IF <", 0, false, true},
     {"IF >", 0, false, true},
     {"IF <=", 0, false, true},
     {"IF >=", 0, false, true},
     {"CLEAR MONSTERS", 0, false, true, true},
     {"PARTY STRENGTH", 1, false, true, true},
     {"CHECK PARTY", 6, false, true, true},
     {"UNDEFINED 1F", 2},
     {"NEW ECL", 1, false, true, true},
     {"LOAD FILES", 3, false, true, true},
     {"PARTY SURPRISE", 2, false, true, true},
     {"SURPRISE", 4, false, true, true},
     {"COMBAT", 0, false, true, true},
     {"ON GOTO", 2, true, true},
     {"ON GOSUB", 2, true, true},
     {"TREASURE", 8, false, true, true},
     {"ROB", 3, false, true, true},
     {"ENCOUNTER MENU", 14, false, true, true},
     {"GETTABLE", 3, false, true},
     {"HORIZONTAL MENU", 2, true, true},
     {"PARLAY", 6, false, true},
     {"CALL", 1, false, true, true},
     {"DAMAGE", 5, false, true, true},
     {"AND", 3, false, true},
     {"OR", 3, false, true},
     {"SPRITE OFF", 0, false, true, true},
     {"FIND ITEM", 1, false, true, true},
     {"PRINT RETURN", 0, false, true},
     {"ECL CLOCK", 1, false, true, true},
     {"SAVE TABLE", 3, false, true},
     {"ADD NPC", 2, false, true, true},
     {"LOAD PIECES", 3, false, true, true},
     {"PROGRAM", 1, false, true, true},
     {"WHO", 1, false, true, true},
     {"DELAY", 0, false, true, true},
     {"SPELL", 3, false, true, true},
     {"PROTECTION", 1, false, true, true},
     {"CLEAR BOX", 0, false, true}}};

// Curse of the Azure Bonds keeps Pool of Radiance's commands, gives ECL CLOCK a
// second operand and adds three (docs/PROJECT-REFERENCE.md).
std::vector<EclOpcode> curse_opcodes()
{
    std::vector<EclOpcode> opcodes(pool_of_radiance_opcodes.begin(),
                                   pool_of_radiance_opcodes.end());
    opcodes.at(0x34).operands = 2;
    opcodes.push_back({"DUMP", 0, false, true, true});
    opcodes.push_back({"FIND SPECIAL", 1, false, true, true});
    opcodes.push_back({"DESTROY ITEMS", 1, false, true, true});
    return opcodes;
}

// Secret of the Silver Blades adds AWARD EXPERIENCE (docs/PROJECT-REFERENCE.md).
std::vector<EclOpcode> secret_opcodes()
{
    auto opcodes = curse_opcodes();
    opcodes.push_back({"AWARD EXPERIENCE", 2, false, true, true});
    return opcodes;
}

std::vector<EclOpcode> death_knights_opcodes()
{
    auto opcodes = secret_opcodes();
    opcodes.at(0x0C).operands = 4;
    opcodes.at(0x1D) = {"WAIT KEY", 0, false, true};
    opcodes.at(0x1F) = {"JOURNAL ENTRY", 1, false, true};
    opcodes.at(0x22) = {"YES NO", 0, false, true};
    opcodes.at(0x23) = {"CLEAR AND EXIT", 0, false, true};
    // Steel, gems and jewelry, followed by the item-template list.
    opcodes.at(0x27) = {"TREASURE", 4, true, true, true};
    opcodes.at(0x29) = {"UNUSED 29", 0, false, true};
    // As in the earlier engine, sound commands are native host calls.
    opcodes.at(0x2C) = {"PLAY SOUND", 1, false, true, true};
    opcodes.at(0x31) = {"ACTION MENU", 2, true, true};
    opcodes.at(0x37) = {"LOAD FILES", 3, false, true, true};
    opcodes.at(0x3C) = {"STORE", 1, false, true, true};
    return opcodes;
}

// Pools of Darkness keeps Secret's numbering but replaces nine commands and
// changes the operands of four (docs/PROJECT-REFERENCE.md). The machine runs WAIT
// KEY, JOURNAL ENTRY, YES NO, CLEAR AND EXIT, ACTION MENU and the unused 29h;
// the host the rest of the new ones.
std::vector<EclOpcode> darkness_opcodes()
{
    auto opcodes = secret_opcodes();
    opcodes.at(0x0C).operands = 4; // SETUP MONSTER gains the fight's directions.
    opcodes.at(0x1D) = {"WAIT KEY", 0, false, true};
    opcodes.at(0x1F) = {"JOURNAL ENTRY", 1, false, true};
    opcodes.at(0x21).operands = 2; // LOAD FILES: a map and one wall set.
    opcodes.at(0x22) = {"YES NO", 0, false, true};
    opcodes.at(0x23) = {"CLEAR AND EXIT", 0, false, true};
    opcodes.at(0x27).operands = 4; // TREASURE: three kinds of wealth, then a list of items.
    opcodes.at(0x27).variable_list = true;
    opcodes.at(0x29) = {"UNUSED 29", 0, false, true};
    opcodes.at(0x2C) = {"PLAY SOUND", 1, false, true, true};
    opcodes.at(0x31) = {"ACTION MENU", 2, true, true};
    opcodes.at(0x37) = {"FIND NPC", 2, false, true, true};
    opcodes.at(0x3C) = {"STORE", 1, false, true, true};
    return opcodes;
}

// Treasures of the Savage Frontier adds three commands to Pools of Darkness',
// which the host answers (docs/PROJECT-REFERENCE.md).
std::vector<EclOpcode> treasures_opcodes()
{
    auto opcodes = darkness_opcodes();
    opcodes.push_back({"LOAD WALL SETS", 4, false, true, true});
    opcodes.push_back({"FIND NAMED ITEM", 4, false, true, true});
    opcodes.push_back({"TAKE NAMED ITEM", 4, false, true, true});
    return opcodes;
}

// Gateway to the Savage Frontier keeps Secret's commands, but FIND ITEM and
// DESTROY ITEMS name an item by its type and three name words (docs/PROJECT-REFERENCE.md).
std::vector<EclOpcode> gateway_opcodes()
{
    auto opcodes = secret_opcodes();
    opcodes.at(0x32).operands = 4;
    opcodes.at(0x40).operands = 4;
    return opcodes;
}

// The Buck Rogers games keep Secret's numbering to 41h, replace twelve
// commands, change the operands of two and add 42h to 4Ch (eclvm.pas
// DispatchEclCommand; docs/PROJECT-REFERENCE.md, "Scripts"). Matrix Cubed's table
// is the same. 3Bh and 3Ch do nothing and stay where they are, so a script that
// reached either would never end: neither runs.
std::vector<EclOpcode> buck_rogers_opcodes()
{
    auto opcodes = secret_opcodes();
    opcodes.at(0x0C).operands = 4; // SETUP MONSTER gains the fight's directions.
    opcodes.at(0x1D) = {"SET SPEAKER", 2, false, true, true};
    opcodes.at(0x1F) = {"SHIP COMBAT", 4, false, true, true};
    // Skill, member (and where its place goes), difficulty (and where the result goes).
    opcodes.at(0x22) = {"SKILL CHECK", 3, false, true, true};
    opcodes.at(0x23) = {"SKILL CHECK WITH TEXT", 3, false, true, true};
    opcodes.at(0x27) = {"TREASURE", 2, true, true, true}; // Credits, then item templates.
    opcodes.at(0x29) = {"CONTINUE PROMPT", 0, false, true, true};
    opcodes.at(0x2C) = {"YES NO", 0, false, true};
    opcodes.at(0x31) = {"ACTION MENU", 2, true, true};
    opcodes.at(0x37) = {"LOAD FILES", 3, false, true, true};
    opcodes.at(0x3B) = {"EMPTY 3B", 0};
    opcodes.at(0x3C) = {"EMPTY 3C", 0};
    opcodes.at(0x3F) = {"LOGBOOK ENTRY", 2, false, true, true};
    opcodes.at(0x40).operands = 2; // DESTROY ITEMS: the whole party or one, and the type.
    opcodes.push_back({"CLEAR AND STOP", 0, false, true});
    opcodes.push_back({"PLAY SOUND", 1, false, true, true});
    opcodes.push_back({"SKIP", 0, false, true});
    opcodes.push_back({"DISTANCE AHEAD", 2, false, true, true});
    opcodes.push_back({"LOOP START", 2, false, true});
    opcodes.push_back({"LOOP NEXT", 0, false, true});
    opcodes.push_back({"SWAP ITEM LISTS", 1, false, true, true});
    opcodes.push_back({"SKILL CHECK WITH DAMAGE", 6, false, true, true});
    opcodes.push_back({"SOLO COMBAT", 0, false, true, true});
    opcodes.push_back({"SHOP", 1, false, true, true});
    opcodes.push_back({"PICTURE MODE", 2, false, true, true});
    return opcodes;
}

// The original engine routines each game's CALL names (ecl.h EclEngineRoutines).
constexpr EclEngineRoutines pool_of_radiance_routines{0x2C90, 0xC018, 0xC01E, 0x8001,
                                                      0x8000, 0xBA03, 0};
// Curse matches the address less 7FFFh against its routines' numbers
// (AE11h, 4019h, 401Fh, 2, 1, 3201h, E804h); these are the addresses.
constexpr EclEngineRoutines curse_routines{0x2E10, 0xC018, 0xC01E, 0x8001, 0x8000, 0xB200, 0x6803};
// As Curse, matched less 7FFFh (ADCCh, 4019h, 401Fh, 3204h, E804h);
// Secret has no duels.
constexpr EclEngineRoutines secret_routines{0x2DCB, 0xC018, 0xC01E, 0, 0, 0xB203, 0x6803};
// Its EclCall uses Curse's redraw and Secret's sound routine;
// it has neither of Curse's duel calls.
constexpr EclEngineRoutines champions_routines{0x2E10, 0xC018, 0xC01E, 0, 0, 0xB203, 0x6803};
// As Curse, matched less 7FFFh (AE11h, 401Bh, 401Fh, 2, 1, 3201h,
// E804h, 880Ah, 880Dh, 8810h); 401Bh rereads the party's cell. Its
// new routines are in docs/PROJECT-REFERENCE.md.
constexpr EclEngineRoutines gateway_routines{0x2E10, 0xC01A, 0xC01E, 0x8001, 0x8000,
                                             0xB200, 0x6803, 0x0809, 0x080C, 0x080F};
// The 256-color engine's CALL names three routines by number: 1
// redraws the view, 2 steps forward, 3 shows the portrait's next
// frame (its EclCall).
constexpr EclEngineRoutines vga_routines{1, 0, 2, 0, 0, 0, 3};

// Where each game's scripts run (ecl.h EclMemory).
constexpr EclMemory pool_of_radiance_memory{EclProgram::origin, EclProgram::limit};
constexpr EclMemory curse_memory{0x8000, 0x9E00};
constexpr EclMemory dark_queen_memory{0x8000, 0xAEE3, 0};
constexpr EclMemory treasures_memory{0x8000, 0xB6B1};
// Zone 3 runs from 8000h to A400h, that address included (types.pas TZone3).
constexpr EclMemory buck_rogers_memory{0x8000, 0xA401};

// A game's script engine: the commands its scripts use, the engine routines
// their CALLs name and the memory its script bank occupies. Each row names
// the game whose table it shares; a game keeps one engine fact and changes
// another (Death Knights runs Secret's commands and routines in Curse's
// memory), so the rows share by field.
struct ScriptEngine
{
    std::span<const EclOpcode> opcodes; // Empty for a game whose scripts are not decoded yet.
    EclEngineRoutines routines;
    EclMemory memory;
};

static_assert(static_cast<std::size_t>(GoldBoxGame::matrix_cubed) + 1 == gold_box_games.size(),
              "the script-engine table is indexed by GoldBoxGame");

// Throws EclError for a game whose scripts are not decoded yet.
const ScriptEngine &script_engine(GoldBoxGame game)
{
    static const std::vector<EclOpcode> curse = curse_opcodes();
    static const std::vector<EclOpcode> secret = secret_opcodes();
    static const std::vector<EclOpcode> darkness = darkness_opcodes();
    static const std::vector<EclOpcode> treasures = treasures_opcodes();
    static const std::vector<EclOpcode> gateway = gateway_opcodes();
    static const std::vector<EclOpcode> death_knights = death_knights_opcodes();
    static const std::vector<EclOpcode> buck_rogers = buck_rogers_opcodes();
    static const auto engines = []
    {
        std::array<ScriptEngine, gold_box_games.size()> table{};
        const auto row = [&table](GoldBoxGame of) -> ScriptEngine &
        {
            return table[static_cast<std::size_t>(of)];
        };
        row(GoldBoxGame::pool_of_radiance) = {pool_of_radiance_opcodes, pool_of_radiance_routines,
                                              pool_of_radiance_memory};
        row(GoldBoxGame::curse_of_the_azure_bonds) = {curse, curse_routines, curse_memory};
        row(GoldBoxGame::secret_of_the_silver_blades) = {secret, secret_routines, curse_memory};
        row(GoldBoxGame::gateway_to_the_savage_frontier) = {gateway, gateway_routines,
                                                            curse_memory};
        row(GoldBoxGame::pools_of_darkness) = {darkness, vga_routines, curse_memory};
        row(GoldBoxGame::treasures_of_the_savage_frontier) = {treasures, vga_routines,
                                                              treasures_memory};
        // Unlimited Adventures' scripts are not decoded yet: its row stays empty.
        row(GoldBoxGame::champions_of_krynn) = {secret, champions_routines, curse_memory};
        row(GoldBoxGame::death_knights_of_krynn) = {death_knights, secret_routines, curse_memory};
        row(GoldBoxGame::dark_queen_of_krynn) = {darkness, vga_routines, dark_queen_memory};
        // Secret's numbers, matched less 7FFFh (EclCall); no duels. Matrix
        // Cubed's engine is Countdown's.
        row(GoldBoxGame::countdown_to_doomsday) = {buck_rogers, secret_routines,
                                                   buck_rogers_memory};
        row(GoldBoxGame::matrix_cubed) = {buck_rogers, secret_routines, buck_rogers_memory};
        return table;
    }();
    const auto at = static_cast<std::size_t>(game);
    if (at >= engines.size() || engines[at].opcodes.empty())
    {
        throw EclError("The scripts of " + std::string(game_title(game)) + " are not decoded yet");
    }
    return engines[at];
}

std::span<const EclOpcode> game_opcodes(GoldBoxGame game)
{
    return script_engine(game).opcodes;
}

// Whether a script goes on to the command after this one: EXIT, GOTO, RETURN
// and NEW ECL leave, and so does Pools of Darkness' and Treasures' CLEAR AND
// EXIT, which data may follow. The Buck Rogers games' CLEAR AND STOP leaves,
// and their 3Bh and 3Ch never move on.
bool falls_through(std::uint8_t opcode, GoldBoxGame game)
{
    const bool clears_and_exits =
        opcode == 0x23 &&
        (game == GoldBoxGame::death_knights_of_krynn || game == GoldBoxGame::dark_queen_of_krynn ||
         game == GoldBoxGame::pools_of_darkness ||
         game == GoldBoxGame::treasures_of_the_savage_frontier);
    const bool buck_rogers_stop =
        is_buck_rogers(game) && (opcode == 0x42 || opcode == 0x3B || opcode == 0x3C);
    return opcode != 0 && opcode != 1 && opcode != 19 && opcode != 32 && !clears_and_exits &&
           !buck_rogers_stop;
}

} // namespace

const EclOpcode &ecl_opcode(std::uint8_t op, GoldBoxGame game)
{
    const auto opcodes = game_opcodes(game);
    if (op >= opcodes.size())
    {
        throw EclError("Unknown opcode " + std::to_string(op));
    }
    return opcodes[op];
}

EclEngineRoutines ecl_engine_routines(GoldBoxGame game)
{
    return script_engine(game).routines;
}

EclMemory ecl_memory(GoldBoxGame game)
{
    return script_engine(game).memory;
}

std::string unpack_ecl_text(std::span<const std::uint8_t> bytes)
{
    std::string text;
    unsigned buffer = 0, bits = 0;
    for (auto byte : bytes)
    {
        buffer = (buffer << 8) | byte;
        bits += 8;
        while (bits >= 6)
        {
            bits -= 6;
            const auto code = (buffer >> bits) & 63;
            if (code)
            {
                text.push_back(static_cast<char>(code < 32 ? code + 64 : code));
            }
        }
        buffer &= (1U << bits) - 1;
    }
    return text;
}

EclInstruction EclProgram::instruction(std::uint32_t address) const
{
    return instruction(address, raw_);
}

EclInstruction EclProgram::instruction(std::uint32_t address,
                                       std::span<const std::uint8_t> image) const
{
    if (image.size() != raw_.size())
    {
        throw EclError("Invalid execution image size");
    }
    const auto bank_start = memory_.origin;
    if (address < bank_start || address >= bank_start + image.size() - memory_.record_header_size)
    {
        throw EclError("Instruction address outside program");
    }
    std::size_t cursor = address - bank_start + memory_.record_header_size;
    const auto byte = [&]()
    {
        if (cursor >= image.size())
        {
            throw EclError("Truncated instruction operand");
        }
        return image[cursor++];
    };
    EclInstruction result;
    result.address = static_cast<std::uint16_t>(address);
    result.opcode = byte();
    const auto &spec = ecl_opcode(result.opcode, game_);
    const auto operand = [&]()
    {
        EclOperand arg;
        arg.tag = byte();
        arg.value = byte();
        if (arg.tag == 1 || arg.tag == 2 || arg.tag == 3 || arg.tag == 129)
        {
            arg.value |= static_cast<std::uint16_t>(byte()) << 8;
        }
        else if (arg.tag == 128)
        {
            if (arg.value > image.size() - cursor)
            {
                throw EclError("Truncated packed text");
            }
            arg.text = unpack_ecl_text(image.subspan(cursor, arg.value));
            cursor += arg.value;
        }
        else if (is_buck_rogers(game_) && (arg.tag == 4 || arg.tag == 5))
        {
            // A four-byte literal, or the address of a four-byte cell (LoadEclVars).
            arg.value |= static_cast<std::uint16_t>(byte()) << 8;
            if (arg.tag == 4)
            {
                arg.high_word = byte();
                arg.high_word |= static_cast<std::uint16_t>(byte()) << 8;
            }
        }
        else if (arg.tag != 0)
        {
            throw EclError("Unsupported operand tag " + std::to_string(arg.tag));
        }
        return arg;
    };
    for (unsigned i = 0; i < spec.operands; ++i)
    {
        result.operands.push_back(operand());
    }
    if (spec.variable_list)
    {
        const auto &count = result.operands.back();
        if ((count.tag != 0 && count.tag != 2) || count.value > 255)
        {
            throw EclError("Dynamic or invalid operand list length");
        }
        const unsigned n = count.value;
        for (unsigned i = 0; i < n; ++i)
        {
            result.operands.push_back(operand());
        }
    }
    result.next = bank_start + static_cast<std::uint32_t>(cursor) - memory_.record_header_size;
    for (const auto &change : overrides_)
    {
        if (change.address == result.address && change.operand < result.operands.size())
        {
            result.operands[change.operand].value = change.value;
        }
    }
    return result;
}

EclProgram EclProgram::with_operand_overrides(std::vector<EclOperandOverride> overrides) const
{
    auto changed = *this;
    changed.overrides_.insert(changed.overrides_.end(), overrides.begin(), overrides.end());
    return changed;
}

EclProgram EclProgram::with_floored_subtractions(std::vector<std::uint16_t> addresses) const
{
    auto changed = *this;
    changed.floored_subtractions_.insert(changed.floored_subtractions_.end(), addresses.begin(),
                                         addresses.end());
    return changed;
}

bool EclProgram::floors_at_zero(std::uint32_t address) const noexcept
{
    return std::ranges::find(floored_subtractions_, address) != floored_subtractions_.end();
}

EclProgram EclProgram::decode(std::span<const std::uint8_t> bytes, std::string_view source,
                              GoldBoxGame game)
{
    try
    {
        const auto memory = ecl_memory(game);
        if (bytes.size() < memory.record_header_size ||
            bytes.size() - memory.record_header_size > memory.limit - memory.origin)
        {
            throw EclError("Invalid ECL record size");
        }
        EclProgram program;
        program.raw_.assign(bytes.begin(), bytes.end());
        program.source_ = source;
        program.game_ = game;
        program.memory_ = memory;
        auto cursor = memory.origin;
        for (auto &target : program.entries_)
        {
            const auto entry = program.instruction(cursor);
            if (entry.opcode != 1 || entry.operands[0].tag >= 128)
            {
                throw EclError("Invalid entry jump");
            }
            target = entry.operands[0].value;
            cursor = entry.next;
        }
        program.body_start_ = cursor;
        for (auto target : program.entries_)
        {
            if (target < cursor ||
                target >= memory.origin + bytes.size() - memory.record_header_size)
            {
                throw EclError("Entry target outside program body");
            }
        }
        return program;
    }
    catch (const EclError &e)
    {
        throw EclError(std::string(source) + ": " + e.what());
    }
}

EclWalk walk_reachable(const EclProgram &program)
{
    using Edge = std::pair<std::uint32_t, std::optional<std::uint16_t>>;
    std::deque<Edge> queue;

    for (auto entry : program.entries())
    {
        queue.emplace_back(entry, std::nullopt);
    }

    std::set<std::uint32_t> seen;
    std::map<std::uint32_t, std::uint32_t> spans;
    EclWalk walk;

    while (!queue.empty())
    {
        const auto [pc, fallthrough_from] = queue.front();
        queue.pop_front();

        if (!seen.insert(pc).second)
        {
            continue;
        }

        try
        {
            if (pc < program.body_start())
            {
                throw EclError("Target in entry table");
            }

            const auto i = program.instruction(pc);

            // The spans kept never overlap, so of those starting before this
            // instruction ends, only the last can reach into it.
            const auto after = spans.lower_bound(i.next);

            if (after != spans.begin() && pc < std::prev(after)->second)
            {
                throw EclError("Overlapping instructions");
            }

            spans[pc] = i.next;
            walk.instructions.push_back(i);

            if (i.opcode == 1 || i.opcode == 2)
            {
                queue.emplace_back(i.operands[0].value, fallthrough_from);
            }

            if (i.opcode == 37 || i.opcode == 38)
            {
                for (std::size_t n = 2; n < i.operands.size(); ++n)
                {
                    queue.emplace_back(i.operands[n].value, fallthrough_from);
                }
            }

            if (i.opcode >= 22 && i.opcode <= 27)
            {
                queue.emplace_back(program.instruction(i.next).next, fallthrough_from);
            }

            if (falls_through(i.opcode, program.game()))
            {
                queue.emplace_back(i.next,
                                   i.opcode == 37 ? std::optional(i.address) : fallthrough_from);
            }
        }
        catch (const EclError &e)
        {
            walk.errors.push_back({pc, fallthrough_from, e.what()});
        }
    }

    return walk;
}
} // namespace opengold::por
