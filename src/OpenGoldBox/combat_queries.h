#ifndef OPENGOLDBOX_COMBAT_QUERIES_H
#define OPENGOLDBOX_COMBAT_QUERIES_H

#include "opengold/rules.h"
#include <functional>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

// Questions the combat screen asks of the rules' snapshots, kept apart from
// Godot so that they can be tested by themselves.
namespace presentation
{
// The creature with this id, or nullptr when the snapshot has none.
[[nodiscard]] const opengold::rules::CombatantView *
combatant_of(const opengold::rules::Snapshot &snapshot, opengold::rules::EntityId id);

// An enemy lying unconscious at 0 Hit Points in a Pool of Radiance fight. It has
// fallen at once, and the screen takes it off the field unless downed monsters
// block. Other games' enemies fall only when they die.
[[nodiscard]] bool pool_of_radiance_downed_enemy(const opengold::rules::Snapshot &state,
                                                 const opengold::rules::CombatantView &actor);

// Whether the screen leaves a downed monster off the field: Pool of Radiance
// shows none unless the player has it block movement.
[[nodiscard]] bool hides_downed_monster(const opengold::rules::Snapshot &state,
                                        const opengold::rules::CombatantView &actor,
                                        bool block_downed_monsters);

// A party member brought down under the original rules, alive or not: the
// original flashes its skull over whoever falls (cbtmap.pas, CreatureDowned).
[[nodiscard]] bool original_downed_member(const opengold::rules::Snapshot &state,
                                          const opengold::rules::CombatantView &actor);

// Whether the creature fell between `previous`, its view in `before`, and
// `actor`, its view in `after`.
[[nodiscard]] bool has_fallen(const opengold::rules::Snapshot &before,
                              const opengold::rules::CombatantView &previous,
                              const opengold::rules::Snapshot &after,
                              const opengold::rules::CombatantView &actor);

// Whether any creature in both snapshots fell between them.
[[nodiscard]] bool fell_during(const opengold::rules::Snapshot &before,
                               const opengold::rules::Snapshot &after);

// What an arrow key does: the command to give, or why the step cannot be taken.
// At most one is set; both are null when the key does nothing.
struct ArrowKeyStep
{
    const opengold::rules::Command *command{}; // One of `offered`.
    const char *refusal{};                     // A message for the catalogs.
};

// The arrow key pressed toward `direction` with the creature `selected`: a move,
// a melee attack on an enemy in that square, or flight off the edge.
[[nodiscard]] ArrowKeyStep arrow_key_step(const opengold::rules::Snapshot &state,
                                          std::span<const opengold::rules::Command> offered,
                                          opengold::rules::EntityId selected,
                                          opengold::rules::Cell direction,
                                          bool block_downed_monsters);

// The squares the keyboard can choose among for the command `mode`: none unless
// it is one aimed at a square.
[[nodiscard]] std::vector<opengold::rules::Cell>
offered_squares(std::span<const opengold::rules::Command> offered, std::string_view mode);

// The offered command `mode` aimed at `cell`, or nullptr.
[[nodiscard]] const opengold::rules::Command *
square_command(std::span<const opengold::rules::Command> offered, std::string_view mode,
               opengold::rules::Cell cell);

// Where the keyboard's square starts: on the nearest enemy one can launch at,
// else on the square of `cells` nearest the creature whose turn it is (a flyer
// lands where it is). Nothing when there are no squares.
[[nodiscard]] std::optional<opengold::rules::Cell>
first_square_cell(const opengold::rules::Snapshot &state,
                  std::span<const opengold::rules::Cell> cells, std::string_view mode);

// The next of `cells` from `from` toward `direction`, or `from` when no offered
// square lies that way.
[[nodiscard]] opengold::rules::Cell next_square_cell(std::span<const opengold::rules::Cell> cells,
                                                     const opengold::rules::Battlefield &board,
                                                     opengold::rules::Cell from,
                                                     opengold::rules::Cell direction);

// The first offered command of `verb`, or none.
[[nodiscard]] const opengold::rules::Command *
offered_command(std::span<const opengold::rules::Command> offered, std::string_view verb);

// What a left click on a square of the field asks for.
struct SquareClick
{
    enum class Kind
    {
        nothing,    // The click is not the combat screen's to take.
        taken,      // Taken, with nothing to do.
        select,     // Select the party member `member`.
        give,       // Give `command`.
        show_route, // Show the way to the square.
        refuse      // Say `refusal`.
    };

    Kind kind{Kind::nothing};
    opengold::rules::EntityId member{};
    const opengold::rules::Command *command{}; // One of `offered`.
    const char *refusal{};                     // A message for the catalogs.
};

// What the screen knows of a click besides the fight.
struct ClickContext
{
    opengold::rules::EntityId selected{};
    std::string_view mode; // The command the player has chosen.
    bool targeting{};      // The selected member may aim a command now.
    bool may_walk{};       // A route may be shown now.
    // Whether a command of `mode` uses the item the player chose.
    std::function<bool(const opengold::rules::Command &)> uses_chosen_item;
};

// A left click on `cell`, once no area or shot is being aimed.
[[nodiscard]] SquareClick square_click(const opengold::rules::Snapshot &state,
                                       std::span<const opengold::rules::Command> offered,
                                       const ClickContext &context, opengold::rules::Cell cell);
} // namespace presentation

#endif
