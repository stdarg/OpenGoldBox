#include "archive_io.h"
#include "opengold/diagnostic_log.h"
#include "opengold/path_text.h"
#include "opengold/ecl_machine.h"
#include "opengold/buck_rogers_upkeep.h"
#include "opengold/formats.h"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>

namespace opengold::por
{
EclCatalog EclCatalog::load(const std::filesystem::path &directory, GoldBoxGame game)
{
    try
    {
        const auto files = detail::numbered_archives<EclError>(directory, "ECL", "script archive");
        EclCatalog catalog;
        for (const auto &[name, path] : files)
        {
            const auto decoded =
                detail::archive_loader().dax(path,
                                             [&name](const std::filesystem::path &file)
                                             {
                                                 return detail::read_archive_bytes<EclError>(
                                                     file, "Script archive too large: " + name,
                                                     "Cannot open " + name, "Cannot read " + name);
                                             });
            const auto &dax = *decoded;
            if (!dax)
            {
                throw EclError("Invalid DAX archive " + name);
            }
            for (const auto &record : dax.records)
            {
                auto program =
                    EclProgram::decode(record.bytes, name + ":" + std::to_string(record.id), game);
                catalog.programs_.emplace(ScriptId{name, record.id},
                                          std::make_shared<const EclProgram>(std::move(program)));
            }
        }
        if (catalog.programs_.empty())
        {
            throw EclError("No ECL programs found in " + path_text(directory));
        }
        return catalog;
    }
    catch (const std::filesystem::filesystem_error &e)
    {
        throw EclError(e.what());
    }
}

std::shared_ptr<const EclProgram> EclCatalog::find(const ScriptId &id) const
{
    const auto found = programs_.find(id);
    return found == programs_.end() ? nullptr : found->second;
}

namespace
{
// The entry for `location` in a machine's sorted variable table, or none.
template <class Table>
auto bound_variable(Table &table, std::uint16_t location) noexcept -> decltype(&*table.begin())
{
    const auto found = std::lower_bound(table.begin(), table.end(), location,
                                        [](const auto &entry, std::uint16_t key)
                                        {
                                            return entry.first < key;
                                        });
    return found != table.end() && found->first == location ? &*found : nullptr;
}

// A machine runs nothing without a program, so a missing one is refused
// before any member is built from it.
std::shared_ptr<const EclProgram> required_program(std::shared_ptr<const EclProgram> program)
{
    if (!program)
    {
        throw EclError("EclMachine requires a program");
    }
    return program;
}

std::uint16_t encoded_address(const EclOperand &arg)
{
    if (arg.tag >= 128)
    {
        throw EclError("Expected encoded address");
    }
    return arg.value;
}

EclAddress indexed_address(EclAddress base, std::size_t index)
{
    if (index > 65535U - base.location)
    {
        throw EclError("Address calculation overflow");
    }
    return EclAddress(static_cast<std::uint16_t>(base.location + index));
}

// Whether the address lies in the running script's own bank, which differs by game.
bool program_address(const EclProgram &program, EclAddress address)
{
    const auto memory = program.memory();
    return address.location >= memory.origin && address.location < memory.limit;
}

bool byte_address(const EclProgram &program, EclAddress address)
{
    return program_address(program, address) ||
           (address >= ecl_party_x && address <= ecl_cell_event);
}

EclConditions relation(int c)
{
    return {c == 0, c != 0, c < 0, c > 0, c <= 0, c >= 0};
}

EclConditions equality(bool equal)
{
    return {equal, !equal, false, false, false, false};
}

// Where DIVIDE leaves its remainder (each original's eclvm.pas). Every game
// after Pool of Radiance keeps it; Gateway's scripts read it to turn the party
// round as it leaves a building. The 256-color engines keep it in their game
// cells, the others in zone 1 after the party's size. Pool of Radiance's
// DIVIDE stores only the quotient.
std::optional<EclAddress> divide_remainder_cell(GoldBoxGame game)
{
    if (game == GoldBoxGame::pool_of_radiance)
    {
        return std::nullopt;
    }

    if (vga_engine(game) || game == GoldBoxGame::dark_queen_of_krynn)
    {
        return EclAddress{0x29};
    }

    return EclAddress{0x7F3F};
}

void validate_string(EclAddress address, std::string_view value)
{
    if (value.size() > 255 || value.find('\0') != std::string_view::npos)
    {
        throw EclError("ECL string exceeds 255 characters or contains NUL");
    }
    (void)indexed_address(address, value.size());
}

// The 256-color engine's commands the machine runs itself (docs/PROJECT-REFERENCE.md).
constexpr std::uint8_t vga_wait_key = 0x1D, vga_journal_entry = 0x1F, vga_yes_no = 0x22,
                       vga_clear_and_exit = 0x23, vga_unused = 0x29, vga_action_menu = 0x31;
// Its host commands whose operands differ from the other games': TREASURE's
// coins are words, FIND NPC names a member and the cell for its place, and
// STORE (3Ch, PROTECTION elsewhere) reads its shop's number.
constexpr std::uint8_t vga_treasure = 0x27, vga_find_npc = 0x37;
// AWARD EXPERIENCE, whose amount every game that has the command reads as a
// word (Secret, Gateway, the Krynn games and Pools of Darkness: their
// EclAwardExperience; GetEclVar combines an operand of type 2's two bytes).
// Pool of Radiance and Curse have no such command.
constexpr std::uint8_t award_experience = 0x41;

// Whether a game's EclInit clears this cell, one of the map's own, as each new
// script starts. The original skips it on the first start after a saved game
// is loaded; a loaded game here restores its machine without starting one.
bool cleared_by_new_script(std::uint16_t address, GoldBoxGame game)
{
    const auto within = [address](std::uint16_t first, std::uint16_t last)
    {
        return address >= first && address <= last;
    };
    // Pool of Radiance's also lifts the area's spell ban (antimagic, 49E5h).
    if (game == GoldBoxGame::pool_of_radiance)
    {
        return within(0x4A00, 0x4A1F) || within(0x6E79, 0x6E82) || address == 0x49E5;
    }
    if (game == GoldBoxGame::dark_queen_of_krynn)
    {
        // Native EclInit clears fifty map locals and both rest counters.
        return within(0x97, 0xC8) || address == 0x2B || address == 0x2C;
    }
    // Pools of Darkness's and Treasures' cells sit at 1h to 400h: their area's
    // state (Darkness's TAreaState, the last map loaded among it).
    if (game == GoldBoxGame::pools_of_darkness ||
        game == GoldBoxGame::treasures_of_the_savage_frontier)
    {
        return within(0x97, 0xC8);
    }
    // Curse, Secret and Gateway: Pool of Radiance's cells where their zones moved.
    return within(0x4C00, 0x4C1F) || within(0x7F79, 0x7F82);
}

// Marks an instruction as executing for as long as it lives, so that a script
// error thrown from the instruction clears the mark as its end does.
class ExecutingInstruction
{
  public:
    explicit ExecutingInstruction(bool &mark) noexcept : mark_(mark)
    {
        mark_ = true;
    }

    ~ExecutingInstruction()
    {
        mark_ = false;
    }

    ExecutingInstruction(const ExecutingInstruction &) = delete;
    ExecutingInstruction &operator=(const ExecutingInstruction &) = delete;

  private:
    bool &mark_;
};

} // namespace

EclMachine::EclMachine(std::shared_ptr<const EclProgram> program)
    : program_(required_program(std::move(program))), image_(program_->raw())
{
}

void EclMachine::require_configurable() const
{
    if (state_ != EclState::idle && state_ != EclState::completed)
    {
        throw EclError("Cannot configure machine during execution");
    }
}

void EclMachine::seed_random(std::uint32_t seed)
{
    // Loading a save can reseed the next roll while a completed battle's
    // host request waits for the party to leave its loot.
    if (state_ != EclState::waiting || !pending_ || pending_->kind != EclRequestKind::host)
    {
        require_configurable();
    }
    random_.seed(seed);
}

void EclMachine::enable_host(std::uint8_t opcode)
{
    require_configurable();
    if (!ecl_opcode(opcode, program_->game()).requires_host)
    {
        throw EclError("Opcode " + std::to_string(opcode) + " is not a host operation");
    }
    host_opcodes_.insert(opcode);
}

void EclMachine::ignore_cells(EclAddress first, EclAddress last)
{
    require_configurable();
    if (last.location < first.location || program_address(*program_, first) ||
        program_address(*program_, last))
    {
        throw EclError("Invalid ignored cells");
    }
    ignored_cells_.emplace_back(first.location, last.location);
}

void EclMachine::alias_cell(EclAddress alias, EclAddress cell)
{
    require_configurable();
    aliases_.emplace_back(alias.location, cell.location);
}

EclAddress EclMachine::named(EclAddress address) const
{
    for (const auto &[alias, cell] : aliases_)
    {
        if (address.location == alias)
        {
            return EclAddress{cell};
        }
    }
    return address;
}

void EclMachine::bind_variable(EclAddress address, std::uint16_t v)
{
    require_configurable();
    if (program_address(*program_, address))
    {
        throw EclError("Program addresses cannot be bound as variables");
    }
    const std::uint16_t value = byte_address(*program_, address) ? v & 255 : v;
    const auto found = std::lower_bound(variables_.begin(), variables_.end(), address.location,
                                        [](const auto &entry, std::uint16_t key)
                                        {
                                            return entry.first < key;
                                        });
    if (found != variables_.end() && found->first == address.location)
    {
        found->second = value;
    }
    else
    {
        variables_.insert(found, {address.location, value});
    }
}

bool EclMachine::refresh_bound_variable(EclAddress address, std::uint16_t value) noexcept
{
    if (executing_)
    {
        return false;
    }
    auto *binding = bound_variable(variables_, named(address).location);
    if (!binding)
    {
        return false;
    }
    binding->second = byte_address(*program_, named(address)) ? value & 255 : value;
    return true;
}

void EclMachine::bind_string(EclAddress address, std::string_view v)
{
    require_configurable();
    validate_string(address, v);
    // Check the whole range before changing any binding.
    for (std::size_t n = 0; n <= v.size(); ++n)
    {
        if (program_address(*program_, indexed_address(address, n)))
        {
            throw EclError("Program addresses cannot be bound as strings");
        }
    }
    for (std::size_t n = 0; n <= v.size(); ++n)
    {
        bind_variable(indexed_address(address, n),
                      n == v.size() ? 0 : static_cast<unsigned char>(v[n]));
    }
}

std::uint16_t EclMachine::variable(EclAddress cell) const
{
    const auto address = named(cell);
    if (program_address(*program_, address))
    {
        const auto offset =
            address.location - program_->memory().origin + program_->memory().record_header_size;
        // The originals clear the whole script zone before a script loads
        // (eclmenu.pas LoadEclScript), so past its end it reads 0: an ambush
        // of Pools of Darkness (ECL1:74 91B3h) looks a west-facing party up
        // one past its table. Secret and Dark Queen (eclcmds.c ecl_load) do
        // not clear theirs and would read what a longer script left there.
        return offset < image_.size() ? image_[offset] : std::uint16_t{0};
    }
    const auto ignored = [&](const auto &range)
    {
        return address.location >= range.first && address.location <= range.second;
    };
    if (std::any_of(ignored_cells_.begin(), ignored_cells_.end(), ignored))
    {
        return 0;
    }
    const auto *bound = bound_variable(variables_, address.location);
    if (!bound)
    {
        throw EclError("Unbound variable address " + std::to_string(address.location));
    }
    return bound->second;
}

std::string EclMachine::string(EclAddress address) const
{
    std::string result;
    for (std::size_t n = 0; n <= 255; ++n)
    {
        const auto ch = variable(indexed_address(address, n)) & 255;
        if (!ch)
        {
            return result;
        }
        if (n == 255)
        {
            break;
        }
        result.push_back(static_cast<char>(ch));
    }
    throw EclError("Unterminated ECL string");
}

bool EclMachine::consume_script_write(EclAddress address)
{
    return script_writes_.erase(named(address)) > 0;
}

void EclMachine::replace_after_read(EclAddress address, std::uint16_t after)
{
    read_replacements_[named(address).location] = ReadReplacement{after, false};
}

void EclMachine::cancel_read_replacement(EclAddress address)
{
    read_replacements_.erase(named(address).location);
}

bool EclMachine::read_replacement_pending(EclAddress address) const
{
    return read_replacements_.contains(named(address).location);
}

void EclMachine::note_script_read(EclAddress address) const
{
    if (!executing_ || read_replacements_.empty())
    {
        return;
    }
    if (const auto replacement = read_replacements_.find(named(address).location);
        replacement != read_replacements_.end())
    {
        replacement->second.read = true;
    }
}

void EclMachine::apply_read_replacements()
{
    for (auto replacement = read_replacements_.begin(); replacement != read_replacements_.end();)
    {
        if (!replacement->second.read)
        {
            ++replacement;
            continue;
        }
        (void)refresh_bound_variable(EclAddress{replacement->first}, replacement->second.after);
        replacement = read_replacements_.erase(replacement);
    }
}

void EclMachine::write(EclAddress cell, std::uint16_t v)
{
    const auto address = named(cell);
    // Native gb_write normalizes the four-way dungeon heading immediately.
    // Teleporters deliberately add/subtract two past the byte's bounds, and
    // following instructions read the wrapped direction back.
    if (program_->game() == GoldBoxGame::dark_queen_of_krynn && address == EclAddress{0x11})
    {
        v &= 3;
    }
    if (std::any_of(ignored_cells_.begin(), ignored_cells_.end(),
                    [&](const auto &range)
                    {
                        return address.location >= range.first && address.location <= range.second;
                    }))
    {
        return;
    }
    (void)variable(address);
    if (executing_)
    {
        script_writes_.insert(address);
    }
    if (program_address(*program_, address))
    {
        const auto offset =
            address.location - program_->memory().origin + program_->memory().record_header_size;
        if (offset >= image_.size())
        {
            throw EclError("Write beyond loaded script image");
        }
        image_[offset] = static_cast<std::uint8_t>(v);
        // A table may share the script image with code. Invalidate affected decoded
        // spans after a write so subsequent fetches see this machine's new bytes.
        for (auto it = instruction_spans_.begin(); it != instruction_spans_.end();)
        {
            if (address.location >= it->first && address.location < it->second)
            {
                it = instruction_spans_.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }
    else
    {
        // variable() above has checked the address is bound.
        bound_variable(variables_, address.location)->second =
            byte_address(*program_, address) ? v & 255 : v;
    }
}

void EclMachine::write_string(EclAddress address, std::string_view v)
{
    validate_string(address, v);
    for (std::size_t n = 0; n <= v.size(); ++n)
    {
        (void)variable(indexed_address(address, n));
    }
    for (std::size_t n = 0; n <= v.size(); ++n)
    {
        write(indexed_address(address, n), n == v.size() ? 0 : static_cast<unsigned char>(v[n]));
    }
}

std::uint16_t EclMachine::value(const EclOperand &a) const
{
    // GetEclVariable returns the encoded length/address for strings in numeric roles.
    if (a.tag == 0 || a.tag == 2 || a.tag == 128 || a.tag == 129)
    {
        return a.value;
    }
    if (a.tag == 1 || a.tag == 3)
    {
        note_script_read(EclAddress{a.value});
        return variable(EclAddress{a.value});
    }
    throw EclError("Numeric operand required");
}

EclAddress EclMachine::destination(const EclOperand &a) const
{
    if (a.tag == 128)
    {
        throw EclError("Inline text is not a destination");
    }
    // String destinations in real scripts use tag 129 as well as numeric address tags.
    const EclAddress address{a.value};
    (void)variable(address); // Validate before any mutation or request.
    return address;
}

std::string EclMachine::text(const EclOperand &a) const
{
    if (a.tag == 128)
    {
        return a.text;
    }
    if (a.tag == 129)
    {
        return string(EclAddress{a.value});
    }
    return std::to_string(value(a));
}

EclInstruction EclMachine::decode(std::uint32_t address)
{
    if (address < program_->body_start())
    {
        throw EclError("Target points into the entry table");
    }
    auto result = program_->instruction(address, image_);
    // A Buck Rogers operand whose width the shipped script names wrongly is
    // read with the width it means (original::script_operand_tag; the
    // hospital's fee check, docs/PROJECT-REFERENCE.md, Bugs). The program's
    // source names its archive and record, "ECL6.DAX:99".
    if (is_buck_rogers(program_->game()))
    {
        const auto &source = program_->source();
        const auto colon = source.find(':');
        if (colon != std::string::npos)
        {
            const std::string_view archive(source.data(), colon);
            unsigned script = 0;
            (void)std::from_chars(source.data() + colon + 1, source.data() + source.size(), script);
            for (std::size_t n = 0; n < result.operands.size(); ++n)
            {
                result.operands[n].tag = original::script_operand_tag(
                    program_->game(), archive, script, result.address, n, result.operands[n].tag);
            }
        }
    }
    for (const auto &[start, end] : instruction_spans_)
    {
        if (start != address && address < end && result.next > start)
        {
            throw EclError("Overlapping instruction or target inside operand data");
        }
    }
    instruction_spans_[address] = result.next;
    return result;
}

void EclMachine::jump(std::uint32_t address)
{
    (void)decode(address);
    pc_ = address;
}

// A script's run starts at `address` with nothing left of the run before it.
void EclMachine::begin_run(std::uint32_t address)
{
    pc_ = address;
    state_ = EclState::running;
    stack_.clear();
    trace_.clear();
    conditions_.fill(false);
    pending_.reset();
    destination_.reset();
    menu_values_.clear();
    diagnostic_.clear();
    total_instructions_ = 0;
}

bool EclMachine::start(std::size_t slot)
{
    if (slot >= program_->entries().size() ||
        (state_ != EclState::idle && state_ != EclState::completed))
    {
        return false;
    }
    begin_run(program_->entries()[slot]);
    try
    {
        auto cursor = program_->memory().origin;
        for (std::size_t n = 0; n <= slot; ++n)
        {
            const auto entry = program_->instruction(cursor, image_);
            if (entry.opcode != 1)
            {
                throw EclError("Modified entry is not GOTO");
            }
            pc_ = encoded_address(entry.operands[0]);
            cursor = entry.next;
        }
    }
    catch (const EclError &e)
    {
        diagnostic_ = program_->source() + ": Invalid runtime entry table: " + e.what();
        state_ = EclState::faulted;
        return false;
    }
    return true;
}

bool EclMachine::start_at_for_inspection(std::uint32_t address)
{
    if (state_ != EclState::idle && state_ != EclState::completed)
    {
        return false;
    }
    try
    {
        (void)decode(address);
    }
    catch (const EclError &)
    {
        return false;
    }
    begin_run(address);
    return true;
}

void EclMachine::execute(const EclInstruction &i)
{
    const auto &spec = ecl_opcode(i.opcode, program_->game());
    if (!spec.executable)
    {
        throw EclError("Unsupported execution: " + std::string(spec.name));
    }
    if (is_buck_rogers(program_->game()) && execute_buck_rogers_command(i))
    {
        return;
    }
    if (later_ecl_commands(program_->game()) && execute_later_command(i))
    {
        return;
    }
    const auto &a = i.operands;
    // SPELL is an explicit no-op in PoR PC, unlike later games.
    // A host may still answer it (Kovel Mansion's Knock, KOVEL-1).
    if (i.opcode == 59 && !host_opcodes_.contains(59))
    {
        pc_ = i.next;
        return;
    }
    // Never call a DOS pointer.
    if (i.opcode == 45)
    {
        const auto address = encoded_address(a[0]);
        const auto routines = ecl_engine_routines(program_->game());
        if (address != 0 && (address == routines.wait_for_enter || address == routines.ask_yes_no))
        {
            request_engine_prompt(i, address == routines.ask_yes_no);
            pc_ = i.next;
            return;
        }
        if (!routines.contains(address))
        {
            pc_ = i.next;
            return;
        }
    }
    if (i.opcode == 56)
    {
        // Pools of Darkness's PROGRAM 1 saves the party and leaves the game for
        // its closing film: its win (exitdos.pas).
        constexpr unsigned darkness_win = 1;
        const auto id = value(a[0]) & 255;
        const bool darkness_won = (program_->game() == GoldBoxGame::pools_of_darkness ||
                                   program_->game() == GoldBoxGame::dark_queen_of_krynn) &&
                                  id == darkness_win;
        // Gateway's PROGRAM 12h heals the party, and its 3 ends the game, as
        // Curse's does.
        const bool gateway_program =
            (id == 0x12 || id == 3) &&
            program_->game() == GoldBoxGame::gateway_to_the_savage_frontier;
        const bool curse_defeat =
            id == 3 && program_->game() == GoldBoxGame::curse_of_the_azure_bonds;
        // Treasures' PROGRAM 3 reads the luck, 4 is the camp's Fix, 5 makes
        // the party whole.
        const bool treasures_program =
            id >= 3 && id <= 5 && program_->game() == GoldBoxGame::treasures_of_the_savage_frontier;
        const bool native_drain = id == 3 && program_->game() == GoldBoxGame::dark_queen_of_krynn;
        const bool matrix_win = id == 2 && program_->game() == GoldBoxGame::matrix_cubed;
        if (id != 0 && id != 8 && id != 9 && !darkness_won && !gateway_program && !curse_defeat &&
            !treasures_program && !native_drain && !matrix_win)
        {
            pc_ = i.next;
            return;
        }
    }
    if (spec.requires_host)
    {
        request_host(i);
        pc_ = i.next;
        return;
    }
    switch (i.opcode)
    {
    case 0:
        state_ = EclState::completed;
        stack_.clear();
        break;
    case 1:
        jump(encoded_address(a[0]));
        return;
    case 2:
        if (stack_.size() >= 256)
        {
            throw EclError("Subroutine stack limit exceeded");
        }
        jump(encoded_address(a[0]));
        stack_.push_back(i.next);
        return;
    case 19:
        if (stack_.empty())
        {
            // Champions uses a top-level RETURN to end an event (ECL3:81).
            if (program_->game() == GoldBoxGame::champions_of_krynn ||
                program_->game() == GoldBoxGame::death_knights_of_krynn)
            {
                state_ = EclState::completed;
            }
            break; // Pool ignores an empty return stack.
        }
        jump(stack_.back());
        stack_.pop_back();
        return;
    case 3:
    {
        if (a[0].tag >= 128 && a[1].tag >= 128)
        {
            const auto lhs = text(a[0]), rhs = text(a[1]);
            conditions_ = relation(lhs < rhs ? -1 : lhs > rhs ? 1 : 0);
        }
        else
        {
            const auto lhs = value(a[0]), rhs = value(a[1]);
            conditions_ = relation(lhs < rhs ? -1 : lhs > rhs ? 1 : 0);
        }
        break;
    }
    case 20:
    {
        const auto equals = [&](std::size_t n)
        {
            if (a[n].tag >= 128 && a[n + 1].tag >= 128)
            {
                return text(a[n]) == text(a[n + 1]);
            }
            return value(a[n]) == value(a[n + 1]);
        };
        const bool first = equals(0), second = equals(2);
        conditions_ = equality(first && second);
        break;
    }
    case 4:
    case 5:
    case 6:
    case 7:
    case 47:
    case 48:
    {
        const std::uint32_t lhs = value(a[0]), rhs = value(a[1]);
        const auto dest = destination(a[2]);
        std::uint32_t v = 0;
        if (i.opcode == 4)
        {
            v = lhs + rhs;
        }
        if (i.opcode == 5)
        {
            // Reference SUBTRACT operand order; a mended count stops at 0.
            v = lhs > rhs && program_->floors_at_zero(i.address) ? 0 : rhs - lhs;
        }
        if (i.opcode == 6)
        {
            if (!rhs)
            {
                throw EclError("Division by zero");
            }
            v = lhs / rhs;
            if (const auto remainder_cell = divide_remainder_cell(program_->game()))
            {
                write(*remainder_cell, static_cast<std::uint16_t>(lhs % rhs));
            }
        }
        if (i.opcode == 7)
        {
            v = lhs * rhs;
        }
        if (i.opcode == 47)
        {
            v = lhs & rhs;
        }
        if (i.opcode == 48)
        {
            v = lhs | rhs;
        }
        // Death Knights and the VGA games store a result in as many bytes as
        // its destination's operand names (their WriteGbvm): a byte cell
        // counting down from 0 reads 255, as Luskan's script waits for.
        const bool byte_cell = later_ecl_commands(program_->game()) && a[2].tag < 2;
        write(dest, static_cast<std::uint16_t>(v & (byte_cell ? 255 : 65535)));
        if (i.opcode == 47 || i.opcode == 48)
        {
            conditions_ = equality(v == 0);
        }
        break;
    }
    case 8:
    {
        // DOS increments a uint8 upper bound, saturating that increment at 255.
        const auto count = std::min<unsigned>((value(a[0]) & 255) + 1, 255);
        const auto dest = destination(a[1]);
        write(dest, static_cast<std::uint16_t>(this->draw(count)));
        break;
    }
    case 9:
    {
        const auto dest = destination(a[1]);
        if (a[0].tag == 128 || (a[0].tag == 129 && a[1].tag == 129))
        {
            write_string(dest, text(a[0]));
        }
        else
        {
            write(dest, a[0].tag == 129 ? a[0].value : value(a[0]));
        }
        break;
    }
    case 42:
    {
        const auto source = indexed_address(EclAddress{encoded_address(a[0])}, value(a[1]));
        const auto v = variable(source);
        const auto dest = destination(a[2]);
        write(dest, v);
        break;
    }
    case 53:
    {
        const auto v = value(a[0]);
        const auto dest = indexed_address(EclAddress{encoded_address(a[1])}, value(a[2]));
        write(dest, v);
        break;
    }
    case 15:
    case 16:
    {
        const auto dest = destination(a[1]);
        EclRequest request;
        request.kind = i.opcode == 15 ? EclRequestKind::input_number : EclRequestKind::input_string;
        // The PC 1.3 routines ignore the encoded limit; use 6 digits / 40 chars.
        request.input_limit = i.opcode == 15 ? 6 : 40;
        request.instruction = i;
        request.id = next_request_++;
        destination_ = dest;
        pending_ = std::move(request);
        state_ = EclState::waiting;
        break;
    }
    case 17:
    case 18:
    case 51:
    case 61:
    {
        EclRequest request;
        request.kind = EclRequestKind::text;
        if (i.opcode == 17 || i.opcode == 18)
        {
            request.text = text(a[0]);
        }
        if (i.opcode == 51)
        {
            request.text = "\n";
        }
        request.clear = i.opcode == 18 || i.opcode == 61;
        request.instruction = i;
        request.id = next_request_++;
        pending_ = std::move(request);
        state_ = EclState::waiting;
        break;
    }
    case 21:
    case 43:
    case 44:
    // The 256-color engine's ACTION MENU, a horizontal menu that asks first; in
    // the other games 31h is a host command and never comes here.
    case vga_action_menu:
    {
        const auto dest = destination(a[i.opcode == 44 ? 5 : 0]);
        const auto count = i.opcode == 44 ? 5 : a[spec.operands - 1].value;
        if (!count)
        {
            throw EclError("Empty menu is not supported");
        }
        EclRequest request;
        request.kind = EclRequestKind::menu;
        request.vertical = i.opcode == 21;
        if (request.vertical)
        {
            request.text = text(a[1]);
        }
        if (i.opcode == vga_action_menu)
        {
            request.text = "WHAT DO YOU DO?";
        }
        std::vector<std::uint16_t> results;
        if (i.opcode == 44)
        {
            request.choices = {"HAUGHTY", "SLY", "NICE", "MEEK", "ABUSIVE"};
            for (std::size_t n = 0; n < 5; ++n)
            {
                results.push_back(value(a[n]));
            }
        }
        else
        {
            for (std::size_t n = spec.operands; n < a.size(); ++n)
            {
                request.choices.push_back(text(a[n]));
            }
            for (std::uint16_t n = 0; n < count; ++n)
            {
                results.push_back(n);
            }
        }
        request.instruction = i;
        request.id = next_request_++;
        pending_ = std::move(request);
        destination_ = dest;
        menu_values_ = std::move(results);
        state_ = EclState::waiting;
        break;
    }
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    {
        if (!conditions_[i.opcode - 22])
        {
            pc_ = decode(i.next).next;
            return;
        }
        break;
    }
    case 37:
    case 38:
    {
        const auto index = value(a[0]) & 255;
        if (index < a[1].value)
        {
            if (i.opcode == 38 && stack_.size() >= 256)
            {
                throw EclError("Subroutine stack limit exceeded");
            }
            jump(encoded_address(a[2 + index]));
            if (i.opcode == 38)
            {
                stack_.push_back(i.next);
            }
            return;
        }
        break; // Zero-based dispatch; out-of-range falls through.
    }
    default:
        throw EclError("Missing opcode implementation");
    }
    pc_ = i.next;
}

EclHostArgument::EclHostArgument(std::uint16_t number) noexcept
    : kind_(EclArgumentKind::number), value_(number)
{
}

EclHostArgument::EclHostArgument(EclAddress address) noexcept
    : kind_(EclArgumentKind::address), value_(address.location)
{
}

EclHostArgument::EclHostArgument(std::string text) noexcept
    : kind_(EclArgumentKind::text), text_(std::move(text))
{
}

std::uint16_t EclHostArgument::number() const
{
    if (kind_ != EclArgumentKind::number)
    {
        throw EclError("Host argument is not a number");
    }
    return value_;
}

EclAddress EclHostArgument::address() const
{
    if (kind_ != EclArgumentKind::address)
    {
        throw EclError("Host argument is not an address");
    }
    return EclAddress{value_};
}

const std::string &EclHostArgument::text() const
{
    if (kind_ != EclArgumentKind::text)
    {
        throw EclError("Host argument is not text");
    }
    return text_;
}

// Gateway's engine prompts (its CALL 880Ah and 880Dh): a menu of one choice
// that waits for Enter, or Yes (0) and No (1) stored in the menu choice cell.
void EclMachine::request_engine_prompt(const EclInstruction &i, bool yes_or_no)
{
    constexpr EclAddress menu_choice{0x7F79};
    EclRequest request;
    request.kind = EclRequestKind::menu;
    request.instruction = i;
    request.id = next_request_++;
    if (yes_or_no)
    {
        request.choices = {"YES", "NO"};
        destination_ = menu_choice;
        menu_values_ = {0, 1};
    }
    else
    {
        request.choices = {"PRESS ENTER TO CONTINUE."};
        menu_values_ = {0};
    }
    pending_ = std::move(request);
    state_ = EclState::waiting;
}

// A Yes or No whose answer only sets the comparison (resume); no cell keeps it.
void EclMachine::request_yes_no_comparison(const EclInstruction &i)
{
    EclRequest request;
    request.kind = EclRequestKind::menu;
    request.instruction = i;
    request.id = next_request_++;
    request.choices = {"YES", "NO"};
    menu_values_ = {0, 1};
    pending_ = std::move(request);
    state_ = EclState::waiting;
}

// The text box is cleared, then the script ends (resume).
void EclMachine::request_clear_and_stop(const EclInstruction &i)
{
    EclRequest request;
    request.kind = EclRequestKind::text;
    request.clear = true;
    request.instruction = i;
    request.id = next_request_++;
    pending_ = std::move(request);
    state_ = EclState::waiting;
}

bool EclMachine::execute_later_command(const EclInstruction &i)
{
    switch (i.opcode)
    {
    case vga_wait_key:
        request_engine_prompt(i, false);
        break;
    case vga_journal_entry:
        // The entry's number is told, and the player goes on (its
        // EclJournalEntry).
        request_engine_prompt(i, false);
        pending_->text = "THIS IS RECORDED AS JOURNAL ENTRY " +
                         std::to_string(value(i.operands.at(0)) & 255) + ".";
        pending_->clear = true;
        break;
    case vga_yes_no:
        request_yes_no_comparison(i);
        break;
    case vga_clear_and_exit:
        request_clear_and_stop(i);
        break;
    case vga_unused:
        break;
    default:
        return false;
    }
    pc_ = i.next;
    return true;
}

std::int64_t EclMachine::operand_value(const EclOperand &a) const
{
    switch (a.tag)
    {
    case 0:
        return a.value & 255;
    case 2:
    case 128:
    case 129:
        return a.value;
    case 1:
        note_script_read(EclAddress{a.value});
        return variable(EclAddress{a.value}) & 255;
    case 3:
        note_script_read(EclAddress{a.value});
        return variable(EclAddress{a.value});
    case 4:
        return static_cast<std::int32_t>(a.value | static_cast<std::uint32_t>(a.high_word) << 16);
    case 5:
        return static_cast<std::int32_t>(
            variable(EclAddress{a.value}) |
            static_cast<std::uint32_t>(variable(indexed_address(EclAddress{a.value}, 2))) << 16);
    default:
        throw EclError("Numeric operand required");
    }
}

std::vector<EclMemoryWrite> EclMachine::sized_writes(EclAddress address, std::int64_t value,
                                                     std::uint8_t tag)
{
    const auto bits = static_cast<std::uint32_t>(value);
    if (tag == 4 || tag == 5)
    {
        return {{address, static_cast<std::uint16_t>(bits & 0xFFFF)},
                {indexed_address(address, 2), static_cast<std::uint16_t>(bits >> 16)}};
    }
    return {{address, static_cast<std::uint16_t>(bits & (tag < 2 ? 0xFF : 0xFFFF))}};
}

void EclMachine::write_sized(EclAddress address, std::int64_t value, std::uint8_t tag)
{
    for (const auto &cell : sized_writes(address, value, tag))
    {
        write(cell.address, cell.value);
    }
}

// The Buck Rogers games' script machine (eclvm.pas DispatchEclCommand;
// docs/PROJECT-REFERENCE.md, "Scripts"): numbers are LongInts, read and written
// in the width each operand names, and a few commands are new.
bool EclMachine::execute_buck_rogers_command(const EclInstruction &i)
{
    constexpr std::uint8_t compare = 0x03, add = 0x04, subtract = 0x05, divide = 0x06,
                           multiply = 0x07, save = 0x09, print = 0x11, print_clear = 0x12,
                           return_command = 0x13, compare_and = 0x14, and_command = 0x2F,
                           or_command = 0x30, continue_prompt = 0x29, yes_no = 0x2C,
                           logbook_entry = 0x3F, clear_and_stop = 0x42, skip = 0x44,
                           loop_start = 0x46, loop_next = 0x47;
    // The operand tag that names a LongInt's four bytes.
    constexpr std::uint8_t longint_tag = 4;
    // The loop's counter and limit (types.pas TZone0 eclLoopCounter, eclLoopLimit).
    constexpr EclAddress loop_counter{0x4CF6}, loop_limit{0x4CF7};
    const auto &a = i.operands;
    const auto numbers = [&a](std::size_t count)
    {
        return std::all_of(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(count),
                           [](const EclOperand &operand)
                           {
                               return operand.tag < 128;
                           });
    };
    switch (i.opcode)
    {
    case compare:
    {
        if (!numbers(2))
        {
            return false;
        }
        const auto lhs = operand_value(a[0]), rhs = operand_value(a[1]);
        conditions_ = relation(lhs < rhs ? -1 : lhs > rhs ? 1 : 0);
        break;
    }
    case compare_and:
        if (!numbers(4))
        {
            return false;
        }
        conditions_ = equality(operand_value(a[0]) == operand_value(a[1]) &&
                               operand_value(a[2]) == operand_value(a[3]));
        break;
    case add:
    case subtract:
    case divide:
    case multiply:
    case and_command:
    case or_command:
    {
        const auto lhs = operand_value(a[0]), rhs = operand_value(a[1]);
        const auto dest = destination(a[2]);
        std::int64_t result = 0;
        switch (i.opcode)
        {
        case add:
            result = lhs + rhs;
            break;
        case subtract:
            result = rhs - lhs; // EclArithmetic stores v2 - v1.
            break;
        case divide:
            if (rhs == 0)
            {
                throw EclError("Division by zero");
            }
            result = lhs / rhs;
            // The remainder is a LongInt in zone 1 (eclvm.pas EclArithmetic).
            write_sized(*divide_remainder_cell(program_->game()), lhs % rhs, longint_tag);
            break;
        case multiply:
            result = lhs * rhs;
            break;
        default:
            // AND and OR keep a byte and compare 0 with it (EclAndOr).
            result = (i.opcode == and_command ? lhs & rhs : lhs | rhs) & 0xFF;
            conditions_ = relation(result > 0 ? -1 : 0);
            break;
        }
        write_sized(dest, result, a[2].tag);
        break;
    }
    case save:
        if (a[0].tag >= 128)
        {
            return false;
        }
        write_sized(destination(a[1]), operand_value(a[0]), a[1].tag);
        break;
    case print:
    case print_clear:
    {
        if (a[0].tag >= 128)
        {
            return false;
        }
        EclRequest request;
        request.kind = EclRequestKind::text;
        request.text = std::to_string(operand_value(a[0]));
        request.clear = i.opcode == print_clear;
        request.instruction = i;
        request.id = next_request_++;
        pending_ = std::move(request);
        state_ = EclState::waiting;
        break;
    }
    case return_command:
        // RETURN with nothing to return to ends the script (EclReturn).
        if (!stack_.empty())
        {
            return false;
        }
        state_ = EclState::completed;
        return true;
    case continue_prompt:
        request_engine_prompt(i, false);
        break;
    case yes_no:
        // Yes sets the equal flag, No the not-equal one (EclYesNoCompare).
        request_yes_no_comparison(i);
        break;
    case logbook_entry:
        // The Log Book entry the team is to read, by its number, and what it
        // holds, which ends the script's own sentence (EclLogbookEntry); the
        // player goes on with a key.
        request_engine_prompt(i, false);
        pending_->text = "AND YOU RECORD " + text(a.at(0)) + " AS LOGBOOK ENTRY " +
                         std::to_string(operand_value(a.at(1))) + ".";
        break;
    case clear_and_stop:
        // The text window is cleared and the script ends (EclClearAndStop).
        request_clear_and_stop(i);
        break;
    case skip:
        break;
    case loop_start:
        loop_start_ = i.next;
        write(loop_counter, static_cast<std::uint16_t>(operand_value(a[0]) & 0xFF));
        write(loop_limit, static_cast<std::uint16_t>(operand_value(a[1]) & 0xFF));
        break;
    case loop_next:
    {
        const auto counter = static_cast<std::uint16_t>((variable(loop_counter) + 1) & 0xFF);
        write(loop_counter, counter);
        if (counter <= variable(loop_limit))
        {
            jump(loop_start_);
            return true;
        }
        break;
    }
    default:
        return false;
    }
    pc_ = i.next;
    return true;
}

void EclMachine::request_host(const EclInstruction &i)
{
    if (!host_opcodes_.contains(i.opcode))
    {
        throw EclError("Host capability unavailable: " +
                       std::string(ecl_opcode(i.opcode, program_->game()).name));
    }
    EclRequest request;
    request.kind = EclRequestKind::host;
    request.instruction = i;
    // The Buck Rogers host reads each operand's value as the original does
    // (operand_value) and the cells it writes from the instruction itself:
    // its commands' numbers name other operands than the earlier games'.
    for (std::size_t n = 0; is_buck_rogers(program_->game()) && n < i.operands.size(); ++n)
    {
        const auto &operand = i.operands[n];
        constexpr std::uint8_t call = 0x2D;
        if (operand.tag == 128 || operand.tag == 129)
        {
            request.arguments.emplace_back(text(operand));
        }
        else if (i.opcode == call)
        {
            request.arguments.emplace_back(EclAddress{encoded_address(operand)});
        }
        else
        {
            request.arguments.emplace_back(static_cast<std::uint16_t>(operand_value(operand)));
        }
    }
    for (std::size_t n = 0; !is_buck_rogers(program_->game()) && n < i.operands.size(); ++n)
    {
        const auto &operand = i.operands[n];
        const auto op = i.opcode;
        const bool named_npc =
            op == vga_find_npc &&
            (vga_engine(program_->game()) || program_->game() == GoldBoxGame::dark_queen_of_krynn);
        const bool later = later_ecl_commands(program_->game());
        const bool output =
            later ? (op == 30 && n >= 2) || (named_npc && n == 1) || (op == 59 && n >= 1)
                  : (op == 29 && n == 0) || (op == 30 && n >= 2) || op == 34 ||
                        (op == 41 && n == 3) || (op == 59 && n >= 1);
        const bool address = output || (op == 30 && n == 0) || op == 45 ||
                             (!later && ((op == 35 && n < 2) || op == 60));
        const bool is_text =
            op == 57 || (!later && op == 41 && n >= 9 && n <= 11) || (named_npc && n == 0);
        if (address)
        {
            request.arguments.emplace_back(output ? destination(operand)
                                                  : EclAddress{op == 60 && operand.tag == 129
                                                                   ? operand.value
                                                                   : encoded_address(operand)});
        }
        else if (is_text)
        {
            request.arguments.emplace_back(text(operand));
        }
        else
        {
            std::uint16_t number = value(operand);
            const bool word_award = op == award_experience && n == 1;
            const bool word = later ? (op == vga_treasure && n < 3) || word_award
                                    : (op == 39 && n != 7) || word_award;
            if (!word)
            {
                number &= 255;
            }
            request.arguments.emplace_back(number);
        }
    }
    request.id = next_request_++;
    pending_ = std::move(request);
    state_ = EclState::waiting;
}

EclRunResult EclMachine::run(std::size_t budget)
{
    std::size_t count = 0;
    while (state_ == EclState::running && count < budget)
    {
        try
        {
            if (total_instructions_ >= 1000000)
            {
                throw EclError("Invocation instruction limit exceeded");
            }
            const auto instruction = decode(pc_);
            if (trace_.size() == 64)
            {
                trace_.erase(trace_.begin());
            }
            trace_.push_back(pc_);
            ++count;
            ++total_instructions_;

            {
                const ExecutingInstruction executing(executing_);
                execute(instruction);
            }

            apply_read_replacements();
        }
        catch (const EclError &error)
        {
            std::ostringstream message;
            message << program_->source() << " @ 0x" << std::hex << pc_ << " (record offset 0x"
                    << (pc_ - program_->memory().origin + program_->memory().record_header_size)
                    << ", stack depth " << std::dec << stack_.size() << "): " << error.what();
            diagnostic_ = message.str();
            state_ = EclState::faulted;
        }
    }
    return {state_, count, pending_, diagnostic_};
}

bool EclMachine::resume(std::uint64_t id, std::optional<std::size_t> choice,
                        std::optional<std::uint32_t> continue_at)
{
    if (state_ != EclState::waiting || !pending_ || pending_->id != id)
    {
        return false;
    }

    if (continue_at)
    {
        // An address that is no instruction refuses the reply before a choice is written.
        try
        {
            (void)decode(*continue_at);
        }
        catch (const EclError &)
        {
            return false;
        }
    }

    if (pending_->kind == EclRequestKind::menu)
    {
        if (!choice || *choice >= pending_->choices.size())
        {
            return false;
        }
        const auto chosen = menu_values_[*choice];
        if (destination_)
        {
            write(*destination_, chosen);
        }
        // Gateway's Yes or No compares the choice with 1 (its CALL 880Dh).
        if (pending_->instruction && pending_->instruction->opcode == 45 && destination_)
        {
            conditions_ = relation(chosen < 1 ? -1 : chosen > 1 ? 1 : 0);
        }
        // The 256-color engine's YES NO: yes sets the equal flag, no the not-equal.
        if (pending_->instruction && later_ecl_commands(program_->game()) &&
            pending_->instruction->opcode == vga_yes_no)
        {
            conditions_ = equality(*choice == 0);
        }
        // Buck Rogers' YES NO (EclYesNoCompare, 2Ch) also sets only
        // the comparison, replacing whichever result preceded the menu.
        if (pending_->instruction && is_buck_rogers(program_->game()) &&
            pending_->instruction->opcode == 0x2C)
        {
            conditions_ = equality(*choice == 0);
        }
    }
    else if (pending_->kind != EclRequestKind::text || choice)
    {
        return false;
    }
    // The Buck Rogers games' CLEAR AND STOP (42h) ends the script the same way.
    constexpr std::uint8_t buck_rogers_clear_and_stop = 0x42;
    const bool ends_script =
        pending_->instruction && ((later_ecl_commands(program_->game()) &&
                                   pending_->instruction->opcode == vga_clear_and_exit) ||
                                  (is_buck_rogers(program_->game()) &&
                                   pending_->instruction->opcode == buck_rogers_clear_and_stop));
    finish_request();

    if (continue_at)
    {
        jump(*continue_at);
    }

    if (ends_script)
    {
        state_ = EclState::completed;
        stack_.clear();
    }
    return true;
}

void EclMachine::finish_request()
{
    pending_.reset();
    destination_.reset();
    menu_values_.clear();
    state_ = EclState::running;
}

bool EclMachine::resume_input(std::uint64_t id, std::string_view input)
{
    if (state_ != EclState::waiting || !pending_ || pending_->id != id ||
        input.size() > pending_->input_limit)
    {
        return false;
    }
    try
    {
        if (pending_->kind == EclRequestKind::input_number)
        {
            std::uint16_t v{};
            const auto [end, ec] = std::from_chars(input.data(), input.data() + input.size(), v);
            if (input.empty() || ec != std::errc{} || end != input.data() + input.size())
            {
                return false;
            }
            write(*destination_, v);
        }
        else if (pending_->kind == EclRequestKind::input_string)
        {
            // The original input routine returns the typed text in upper case,
            // so answers such as OHLO match however they were typed.
            std::string typed(input.empty() ? std::string_view(" ") : input);
            for (auto &c : typed)
            {
                if (c >= 'a' && c <= 'z')
                {
                    c = static_cast<char>(c - 'a' + 'A');
                }
            }
            write_string(*destination_, typed);
        }
        else
        {
            return false;
        }
    }
    catch (const EclError &)
    {
        return false;
    }
    finish_request();
    return true;
}

unsigned EclMachine::host_random(std::uint64_t id, unsigned count)
{
    if (state_ != EclState::waiting || !pending_ || pending_->id != id ||
        pending_->kind != EclRequestKind::host || !count || count > 65536)
    {
        throw EclError("Invalid host random request");
    }
    return draw(count);
}

unsigned EclMachine::engine_random(unsigned count)
{
    if (state_ == EclState::waiting || !count || count > 65536)
    {
        throw EclError("Invalid engine random request");
    }
    return draw(count);
}

// Rejection sampling keeps the bounded result unbiased and portable.
unsigned EclMachine::draw(unsigned count)
{
    const std::uint32_t threshold = (0U - count) % count;
    std::uint32_t value;
    do
    {
        value = static_cast<std::uint32_t>(random_());
    } while (value < threshold);
    if (diagnostic_log_enabled())
    {
        log_diagnostic(LogPriority::debug, "dice",
                       "script random " + std::to_string(value % count) + " of 0-" +
                           std::to_string(count - 1));
    }
    return value % count;
}

bool EclMachine::refresh_host_variables(std::uint64_t id, std::span<const EclMemoryWrite> writes)
{
    if (state_ != EclState::waiting || !pending_ || pending_->id != id)
    {
        return false;
    }
    std::set<EclAddress> addresses;
    try
    {
        for (const auto &update : writes)
        {
            const auto address = named(update.address);
            if (program_address(*program_, address) || !addresses.insert(address).second)
            {
                return false;
            }
            (void)variable(address);
        }
    }
    catch (const EclError &)
    {
        return false;
    }
    for (const auto &update : writes)
    {
        write(update.address, update.value);
    }
    return true;
}

bool EclMachine::resume_host(std::uint64_t id, const EclHostReply &reply)
{
    if (state_ != EclState::waiting || !pending_ || pending_->id != id ||
        pending_->kind != EclRequestKind::host)
    {
        return false;
    }
    const auto opcode = pending_->instruction->opcode;
    // FIND ITEM answers with the flags, as Treasures' FIND NAMED ITEM and
    // Dark Queen's, Curse's and Pools of Darkness's FIND SPECIAL do;
    // Gateway's PROGRAM 12h may (whether it healed), and so may the
    // 256-color engine's COMBAT (the fight's result, its PostCombat).
    constexpr std::uint8_t find_named_item = 0x43, combat = 36;
    const bool finds = opcode == 50 ||
                       (program_->game() == GoldBoxGame::treasures_of_the_savage_frontier &&
                        opcode == find_named_item) ||
                       ((program_->game() == GoldBoxGame::dark_queen_of_krynn ||
                         program_->game() == GoldBoxGame::curse_of_the_azure_bonds ||
                         program_->game() == GoldBoxGame::pools_of_darkness) &&
                        opcode == 63);
    const bool may_answer =
        finds || opcode == 56 ||
        (opcode == combat &&
         (vga_engine(program_->game()) || program_->game() == GoldBoxGame::dark_queen_of_krynn));
    if ((opcode == 32) != static_cast<bool>(reply.next_program) || (finds && !reply.conditions) ||
        (reply.conditions && !may_answer) ||
        (reply.continue_at && (reply.exit || reply.next_program)))
    {
        return false;
    }
    if (reply.conditions && ((*reply.conditions)[0] == (*reply.conditions)[1] ||
                             std::any_of(reply.conditions->begin() + 2, reply.conditions->end(),
                                         [](bool v)
                                         {
                                             return v;
                                         })))
    {
        return false;
    }
    // Validate the entire reply, including required output arguments, before applying writes.
    std::set<EclAddress> addresses;
    try
    {
        for (const auto &w : reply.writes)
        {
            (void)variable(w.address);
            if (!addresses.insert(w.address).second)
            {
                return false;
            }
        }
        for (const auto &[address, text] : reply.strings)
        {
            validate_string(address, text);
        }
        if (reply.continue_at)
        {
            (void)decode(*reply.continue_at);
        }
        for (std::size_t n = 0; !is_buck_rogers(program_->game()) && n < pending_->arguments.size();
             ++n)
        {
            if (((opcode == 29 && n == 0) || (opcode == 30 && n >= 2) || opcode == 34 ||
                 (opcode == 41 && n == 3) || (opcode == 59 && n >= 1)) &&
                !addresses.contains(pending_->arguments[n].address()))
            {
                return false;
            }
        }
    }
    catch (const EclError &)
    {
        return false;
    }
    auto next_image = reply.next_program ? reply.next_program->raw() : std::vector<std::uint8_t>{};
    for (const auto &w : reply.writes)
    {
        write(w.address, w.value);
    }
    for (const auto &[address, text] : reply.strings)
    {
        write_string(address, text);
    }
    if (reply.conditions)
    {
        conditions_ = *reply.conditions;
    }
    finish_request();
    if (reply.continue_at)
    {
        jump(*reply.continue_at);
    }
    if (reply.exit)
    {
        state_ = EclState::completed;
        stack_.clear();
    }
    if (reply.next_program)
    {
        load_program(reply.next_program, std::move(next_image));
        // Host installs map/party state, then starts slot 4; old-script fallthrough is forbidden.
    }
    return true;
}

void EclMachine::switch_program(std::shared_ptr<const EclProgram> next)
{
    require_configurable();
    if (!next)
    {
        throw EclError("Missing program");
    }
    auto image = next->raw();
    load_program(std::move(next), std::move(image));
}

void EclMachine::load_program(std::shared_ptr<const EclProgram> next,
                              std::vector<std::uint8_t> image)
{
    program_ = std::move(next);
    image_ = std::move(image);
    instruction_spans_.clear();
    stack_.clear();
    conditions_.fill(false);
    for (auto &[address, v] : variables_)
    {
        if (cleared_by_new_script(address, program_->game()))
        {
            v = 0;
        }
    }
    state_ = EclState::completed;
    pc_ = program_->entries()[4];
}
} // namespace opengold::por
