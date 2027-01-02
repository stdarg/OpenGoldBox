#ifndef OPENGOLD_ECL_MACHINE_H
#define OPENGOLD_ECL_MACHINE_H
#include "opengold/ecl.h"
#include "opengold/ecl_address.h"
#include "opengold/mersenne_twister.h"
#include <filesystem>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>

namespace opengold
{
template <bool Reading> struct SaveCodec;
}

namespace opengold::por
{
struct ScriptId
{
    std::string archive;
    std::uint8_t record{};
    auto operator<=>(const ScriptId &) const = default;
};

class EclCatalog
{
  public:
    // The game's scripts in the folder; Pool of Radiance's unless told otherwise.
    [[nodiscard]] static EclCatalog load(const std::filesystem::path &directory,
                                         GoldBoxGame game = GoldBoxGame::pool_of_radiance);

    [[nodiscard]] const auto &all() const noexcept
    {
        return programs_;
    }

    [[nodiscard]] std::shared_ptr<const EclProgram> find(const ScriptId &id) const;

  private:
    std::map<ScriptId, std::shared_ptr<const EclProgram>> programs_;
};

enum class EclState
{
    idle,
    running,
    waiting,
    completed,
    faulted
};
enum class EclRequestKind
{
    text,
    menu,
    input_number,
    input_string,
    host
};
enum class EclArgumentKind
{
    number,
    address,
    text
};

// A resolved host operand: a number, the address of a script cell, or text.
// The caller names the kind it expects, so an address is never read as a number
// or a number as an address without saying so (Effective C++ Item 18). Reading
// the wrong kind throws EclError.
class EclHostArgument
{
  public:
    explicit EclHostArgument(std::uint16_t number) noexcept;
    explicit EclHostArgument(EclAddress address) noexcept;
    explicit EclHostArgument(std::string text) noexcept;

    [[nodiscard]] EclArgumentKind kind() const noexcept
    {
        return kind_;
    }

    [[nodiscard]] std::uint16_t number() const;
    [[nodiscard]] EclAddress address() const;
    [[nodiscard]] const std::string &text() const;

  private:
    EclArgumentKind kind_;
    std::uint16_t value_{};
    std::string text_;
};

using EclConditions = std::array<bool, 6>; // =, <>, <, >, <=, >=

struct EclMemoryWrite
{
    EclAddress address;
    std::uint16_t value{};
};

struct EclHostReply
{
    std::vector<EclMemoryWrite> writes;
    // Text cells the host sets, such as a monster group's name.
    std::vector<std::pair<EclAddress, std::string>> strings;
    // FIND ITEM must return its condition flags; other host operations preserve them.
    std::optional<EclConditions> conditions;
    // Required only for NEW ECL. The host resolves the current disk/script ID.
    std::shared_ptr<const EclProgram> next_program;
    // Ends the script after the operation, as PROGRAM 9 does once the camp
    // menu closes (coab CMD_Program).
    bool exit{};
    // Where the script goes on after the operation instead of its next
    // instruction: the host mends a check an original script leaves out
    // (Secret's Vala's cage, ECL2:50). Not with `exit` or `next_program`.
    std::optional<std::uint32_t> continue_at;
};

struct EclRequest
{
    std::uint64_t id{};
    EclRequestKind kind{};
    std::string text; // Text to display, or vertical-menu header/delay text operand.
    bool clear{}, vertical{};
    std::vector<std::string> choices;
    std::size_t input_limit{};
    std::optional<EclInstruction> instruction; // Original encoded operands and source PC.
    std::vector<EclHostArgument> arguments;    // Resolved numbers/text, encoded addresses.
};

struct EclRunResult
{
    EclState state{};
    std::size_t instructions{}; // Running means the caller's instruction budget was exhausted.
    std::optional<EclRequest> request;
    std::string diagnostic;
};

// PoR VM with private writable script bytes and explicitly bound logical variables.
// Engine-dependent operations require opt-in host capabilities, never pretend to
// run combat or DOS machine code. See docs/PROJECT-REFERENCE.md for compatibility limits.
class EclMachine
{
  public:
    explicit EclMachine(std::shared_ptr<const EclProgram> program);
    // Variables persist across invocations; binding is allowed only while idle/completed.
    void bind_variable(EclAddress address, std::uint16_t value);
    // Refresh an existing logical binding between executions, including while
    // waiting for input. Never inserts a binding, patches code or marks a script write.
    [[nodiscard]] bool refresh_bound_variable(EclAddress address, std::uint16_t value) noexcept;
    void bind_string(EclAddress address, std::string_view value);
    void seed_random(std::uint32_t seed);
    void enable_host(std::uint8_t opcode);
    // Cells from `first` to `last` the host does not model: writes to them are
    // dropped and reads give 0, such as the original's tile colours a script
    // patches when the Pyramid falls.
    void ignore_cells(EclAddress first, EclAddress last);
    // A second name for a bound cell: the script's reads and writes of
    // `alias` go to `cell` (Gateway names the party's facing 3B2h as well as
    // C04Dh).
    void alias_cell(EclAddress alias, EclAddress cell);
    [[nodiscard]] std::uint16_t variable(EclAddress address) const;
    // An operand as the Buck Rogers games read it (eclmenu.pas GetEclVar): a
    // byte, word or four-byte literal, or the byte, word or four-byte cell it
    // names, a four-byte cell kept as its low word and the word two cells
    // on, and read signed as the original's LongInt does.
    [[nodiscard]] std::int64_t operand_value(const EclOperand &operand) const;
    // The cells a Buck Rogers write to a destination operand of this tag
    // makes (WriteGbvm): a byte (tag 0 or 1), a word (2 or 3) or a four-byte
    // number (4 or 5) as two words.
    [[nodiscard]] static std::vector<EclMemoryWrite>
    sized_writes(EclAddress address, std::int64_t value, std::uint8_t tag);
    // Whether a script instruction (not a host reply or binding) wrote the
    // cell since the last call for it, such as a script setting the clock.
    [[nodiscard]] bool consume_script_write(EclAddress address);
    // The next script instruction that reads the bound cell gets its value,
    // and then the cell holds `after`: a read the original's engine answers
    // and then changes, as Curse's record status clears a failed search.
    void replace_after_read(EclAddress address, std::uint16_t after);
    void cancel_read_replacement(EclAddress address);
    [[nodiscard]] bool read_replacement_pending(EclAddress address) const;
    [[nodiscard]] std::string string(EclAddress address) const;
    [[nodiscard]] bool start(std::size_t entry_slot);
    // Load another script while idle, keeping the variables, as the original's
    // NEW ECL does; the host then installs the map and party and starts slot 4.
    void switch_program(std::shared_ptr<const EclProgram> next);
    // Explicit isolated research entry, and the instruction after a PROGRAM 9
    // whose camp the script goes on from. Bypasses campaign entry scheduling; the
    // caller must identify an instruction boundary from its compatibility profile.
    [[nodiscard]] bool start_at_for_inspection(std::uint32_t address);
    [[nodiscard]] EclRunResult run(std::size_t budget = 1000);
    // Text expects no choice; menus use zero-based indices (PARLAY stores its value).
    // Invalid/stale replies do not change machine state or spend the pending request.
    // `continue_at` is where the script goes on afterwards instead of its next
    // instruction, as EclHostReply::continue_at is for a host command.
    [[nodiscard]] bool resume(std::uint64_t request_id,
                              std::optional<std::size_t> choice = std::nullopt,
                              std::optional<std::uint32_t> continue_at = std::nullopt);
    [[nodiscard]] bool resume_input(std::uint64_t request_id, std::string_view input);
    [[nodiscard]] bool resume_host(std::uint64_t request_id, const EclHostReply &reply);
    // Refresh live host data while keeping the current request paused. Only
    // its active ticket may update bound data cells; no control flow changes.
    // Invalid/stale updates are atomic and leave the request available.
    [[nodiscard]] bool refresh_host_variables(std::uint64_t request_id,
                                              std::span<const EclMemoryWrite> writes);
    // Host dice share the checkpointed script RNG. Returns [0, count).
    [[nodiscard]] unsigned host_random(std::uint64_t request_id, unsigned count);
    // Engine dice rolled between scripts, such as camp interruption checks. They
    // share the same saved RNG so a reload reproduces them. Returns [0, count).
    [[nodiscard]] unsigned engine_random(unsigned count);

    // The dice's state, to roll ahead and take the rolls back (a rest's
    // interruption foreseen before its spells are chosen).
    [[nodiscard]] MersenneTwister dice_state() const
    {
        return random_;
    }

    void restore_dice(const MersenneTwister &state)
    {
        random_ = state;
    }

    [[nodiscard]] EclState state() const noexcept
    {
        return state_;
    }

    [[nodiscard]] std::uint32_t address() const noexcept
    {
        return pc_;
    }

    // The request the machine waits on, if any.
    [[nodiscard]] const std::optional<EclRequest> &pending_request() const noexcept
    {
        return pending_;
    }

    [[nodiscard]] const auto &trace() const noexcept
    {
        return trace_;
    }

  private:
    template <bool Reading> friend struct opengold::SaveCodec;
    std::shared_ptr<const EclProgram> program_;
    EclState state_{EclState::idle};
    std::uint32_t pc_{};
    // Address and value, sorted by address: copying the machine, as every
    // rollback point does, takes one allocation for them.
    std::vector<std::pair<std::uint16_t, std::uint16_t>> variables_;
    std::vector<std::uint8_t> image_;
    MersenneTwister random_{5489U}; // Reproducible OpenGoldBox RNG, not the DOS RNG sequence.
    std::set<std::uint8_t> host_opcodes_;
    std::vector<std::pair<std::uint16_t, std::uint16_t>> ignored_cells_;
    std::vector<std::pair<std::uint16_t, std::uint16_t>> aliases_;
    [[nodiscard]] EclAddress named(EclAddress address) const;
    // Cells script instructions wrote, and whether one is executing now.
    std::set<EclAddress> script_writes_;

    // replace_after_read's cells: the value each takes once read, and whether
    // the executing instruction has read it. Reads are const, so they only
    // note it; the instruction's end applies the change.
    struct ReadReplacement
    {
        std::uint16_t after{};
        bool read{};
    };

    mutable std::map<std::uint16_t, ReadReplacement> read_replacements_;
    void note_script_read(EclAddress address) const;
    void apply_read_replacements();
    bool executing_{};
    std::map<std::uint32_t, std::uint32_t> instruction_spans_;
    std::vector<std::uint32_t> stack_, trace_;
    EclConditions conditions_{};
    std::optional<EclRequest> pending_;
    std::optional<EclAddress> destination_;
    std::vector<std::uint16_t> menu_values_;
    std::uint64_t next_request_{1}, total_instructions_{};
    std::string diagnostic_;
    [[nodiscard]] EclInstruction decode(std::uint32_t address);
    [[nodiscard]] std::uint16_t value(const EclOperand &arg) const;
    [[nodiscard]] EclAddress destination(const EclOperand &arg) const;
    [[nodiscard]] std::string text(const EclOperand &arg) const;
    void require_configurable() const;
    void load_program(std::shared_ptr<const EclProgram> next, std::vector<std::uint8_t> image);
    void write(EclAddress address, std::uint16_t value);
    void write_string(EclAddress address, std::string_view value);
    void finish_request();
    [[nodiscard]] unsigned draw(unsigned count);
    void request_host(const EclInstruction &instruction);
    void request_engine_prompt(const EclInstruction &instruction, bool yes_or_no);
    void request_yes_no_comparison(const EclInstruction &instruction);
    void request_clear_and_stop(const EclInstruction &instruction);
    // The 256-color engine's commands that need no host: true when it ran one.
    [[nodiscard]] bool execute_later_command(const EclInstruction &instruction);
    // The Buck Rogers games' commands the machine runs itself, and their
    // arithmetic on four-byte numbers: true when it ran one.
    [[nodiscard]] bool execute_buck_rogers_command(const EclInstruction &instruction);
    void write_sized(EclAddress address, std::int64_t value, std::uint8_t tag);
    // Where a Buck Rogers LOOP START left its loop's first command, while the
    // script runs (eclvm.pas eclLoopStart); a script is never saved mid-run.
    std::uint32_t loop_start_{};
    void jump(std::uint32_t address);
    void begin_run(std::uint32_t address);
    void execute(const EclInstruction &instruction);
};
} // namespace opengold::por
#endif
