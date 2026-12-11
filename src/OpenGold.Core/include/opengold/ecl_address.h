#ifndef OPENGOLD_ECL_ADDRESS_H
#define OPENGOLD_ECL_ADDRESS_H
#include <compare>
#include <cstdint>

#include "opengold/gold_box_game.h"

namespace opengold::por
{
// A cell of the original script memory. Addresses and the values stored in
// them are both 16-bit, so a distinct type with explicit construction keeps a
// swapped (address, value) pair from compiling (Effective C++ Item 18).
struct EclAddress
{
    constexpr explicit EclAddress(std::uint16_t cell) noexcept : location(cell)
    {
    }

    std::uint16_t location;
    auto operator<=>(const EclAddress &) const = default;
};

// The script cells the engine itself reads or writes. See docs/CAMPAIGN-GUIDE.md,
// docs/RECOVERY-GUIDE.md for how each was identified.

// The party's map position and facing (0 north, 1 east, 2 south, 3 west), then
// the wall on the facing side of its cell and that cell's raw event byte.
inline constexpr EclAddress ecl_party_x{0xC04B};
inline constexpr EclAddress ecl_party_y{0xC04C};
inline constexpr EclAddress ecl_party_facing{0xC04D};
inline constexpr EclAddress ecl_wall_ahead{0xC04E};
inline constexpr EclAddress ecl_cell_event{0xC04F};
// The 3D map LOAD FILES last loaded (coab's current_3DMap_block_id).
inline constexpr EclAddress ecl_current_map{0x49C5};

// On the wilderness map: the party's square in its window (0-15, 0-35), the
// direction it steps (the original's party_Dir: 0 north and on clockwise to
// 7), whether the area is a 3D map (0 on the wilderness map), the scratch
// cells a wilderness script computes a step's target in, and the terrain cell
// it reads after CALL 0xC01B, which the original leaves unset.
inline constexpr EclAddress ecl_overland_x{0x49C3};
inline constexpr EclAddress ecl_overland_y{0x49C4};
inline constexpr EclAddress ecl_overland_direction{0x033D};
inline constexpr EclAddress ecl_in_3d_area{0x49E6};
inline constexpr EclAddress ecl_overland_target_x{0x00FB};
inline constexpr EclAddress ecl_overland_target_y{0x00FC};
inline constexpr EclAddress ecl_overland_terrain{0x035F};
// A wilderness script's tile for the square at 0x00FB/0x00FC, which the
// original's engine stores but never draws.
inline constexpr EclAddress ecl_overland_tile{0x00B1};

// The game clock: minute digits, hour, day of month and month (both from 1),
// and year.
inline constexpr EclAddress ecl_clock_minute_ones{0x49C7};
inline constexpr EclAddress ecl_clock_minute_tens{0x49C8};
inline constexpr EclAddress ecl_clock_hour{0x49C9};
inline constexpr EclAddress ecl_clock_day{0x49CA};
inline constexpr EclAddress ecl_clock_month{0x49CB};
inline constexpr EclAddress ecl_clock_year{0x49CC};

// The selected character's record fields start here; its hit points are one
// of them.
inline constexpr EclAddress ecl_character_record{0x6B00};
// The record's status byte: 1 for a member who can act.
inline constexpr EclAddress ecl_character_status{0x6C00};
inline constexpr EclAddress ecl_character_hit_points{0x6C19};

// Combat: the morale the script sets beforehand, the surprise bits (1 the
// party, 2 the monsters), and the outcome reported back (0 won, 128 fled) with
// the number of monsters defeated.
inline constexpr EclAddress ecl_encounter_morale{0x6DC6};
inline constexpr EclAddress ecl_encounter_surprise{0x6DCB};
inline constexpr EclAddress ecl_combat_result{0x6DC7};
inline constexpr EclAddress ecl_monsters_defeated{0x6DC8};
// Curse's MIRROR_DUEL (its 7EE6h): set, the next fight may be lost without
// the party's end (postcbt.pas, DetermineCombatResults).
inline constexpr EclAddress ecl_fight_spares_party{0x6DE6};

// Camp: how many five-minute rest steps pass between interruption checks, and
// the d100 chance of one (255 forbids resting here).
inline constexpr EclAddress ecl_rest_check_interval{0x6DD2};
inline constexpr EclAddress ecl_rest_interruption_chance{0x6DD3};

// Set to 1 when the script's COMBAT command opens a temple or a shop instead.
inline constexpr EclAddress ecl_temple_service{0x6DE2};
inline constexpr EclAddress ecl_shop_service{0x6E6C};

// A training hall's script stores the class word it trains ("FIGHTERS ") here
// before PROGRAM 0.
inline constexpr EclAddress ecl_training_hall_name{0x982C};
// Curse's halls store the classes they train as a mask here instead
// (training_class_mask in its reconstruction), 127 for every class.
inline constexpr EclAddress ecl_training_class_mask{0x6DA8};

// The loaded character's allegiance (the record's byte 0x10C): 0x81 when it
// fights for the monsters, 0x80 when the computer runs it on the party's side.
inline constexpr EclAddress ecl_character_allegiance{0x6C0C};
// The loaded character's NPC byte (the record's byte 0xB8): from 0x80 up the
// computer runs it, and its low seven bits are half its morale.
inline constexpr EclAddress ecl_character_npc{0x6BB8};

// 1 when a member attacked its own side in the last fight (Attack Ally).
inline constexpr EclAddress ecl_allies_attacked{0x6E33};

// Pool of Radiance's spell ban (types.pas, antimagic): nonzero while the
// area's script forbids magic, as the lizard men's keep does (ECL8:16
// 0x9BEE). Every script load clears it (eclmenu.pas).
inline constexpr EclAddress pool_anti_magic{0x49E5};

// What a script adds to the monsters' and the party's side's attack rolls in
// the next fight, a signed byte each (fxengine.pas, AttackRoll), cleared as
// the fight ends.
inline constexpr EclAddress ecl_monster_thac0_modifier{0x6E70};
inline constexpr EclAddress ecl_party_thac0_modifier{0x6E71};

// The number of members in the party, companions and the dead included.
inline constexpr EclAddress ecl_party_size{0x6E3E};

// The archive bank (ECLn.DAX) of the script a NEW ECL loads.
inline constexpr EclAddress ecl_script_bank{0x6E12};

// Slums event 1 sets this to 255 once its four-orc fight is won.
inline constexpr EclAddress ecl_slums_orc_victory{0x4ACA};

// Secret of the Silver Blades' cells, its own and not translated: Eldamar's
// soul (4CD9h; 1 once the soul is freed, 255 once the mayor has thanked the
// party), and OpenGoldBox's own cell, which none of Secret's scripts names,
// that its mines' scripts read in its place for whether they are safe
// (RolfTourSession::show_mines_safety).
inline constexpr EclAddress secret_soul_cell{0x4CD9};
inline constexpr EclAddress secret_mines_safe{0x4CD4};

// The addresses above are Pool of Radiance's. Later games moved the script
// memory's zones whole: the game's state (Pool of Radiance's 4900h-4CFFh), the
// party's and the current character's (6B00h-6EFFh) and the strings
// (9700h-98FFh). A cell keeps its place within its zone, and the cells outside
// the zones (the party's position at C04Bh and the rest) stay where they are.
// The current character's cells at the start of zone 1 are not its record's
// bytes but the fields the original serves at each offset, the same offsets in
// both games. The address of a Pool of Radiance cell in the game's memory.
[[nodiscard]] EclAddress game_address(EclAddress pool_of_radiance_cell, GoldBoxGame game);
// The Pool of Radiance cell a game's cell is (game_address undone).
[[nodiscard]] EclAddress pool_of_radiance_address(EclAddress game_cell, GoldBoxGame game);
} // namespace opengold::por
#endif
