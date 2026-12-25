#ifndef OPENGOLD_AUTHORED_ITEMS_H
#define OPENGOLD_AUTHORED_ITEMS_H
#include "opengold/gold_box_game.h"
#include "opengold/pool_radiance.h"
#include <cstdint>

namespace opengold
{
// Original Pool of Radiance item types the game converts specially.
namespace original_item
{
inline constexpr std::uint8_t quarrels = 28, arrows = 73, flask_of_oil = 86;
// The same in the games that renumber their item types (renumbers_item_types),
// whose 28 is a sling.
inline constexpr std::uint8_t renumbered_quarrels = 12, renumbered_arrows = 30;
// Treasures' firepot and flask of oil share a type; its name's last word tells
// the flask (its nameParts, gdconsts.pas).
inline constexpr std::uint8_t treasures_fire_flask = 87, treasures_oil_word = 169;

// Standalone launcher ammunition, including silver and enchanted stacks.
// Slings and hoopaks use no standalone item in the native tables.
[[nodiscard]] inline constexpr bool is_ammunition(GoldBoxGame game, std::uint8_t type) noexcept
{
    if (is_buck_rogers(game))
    {
        return false;
    }
    if (type == 74 &&
        (game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::pools_of_darkness ||
         game == GoldBoxGame::treasures_of_the_savage_frontier ||
         game == GoldBoxGame::unlimited_adventures))
    {
        return true;
    }
    if (renumbers_item_types(game) || game == GoldBoxGame::dark_queen_of_krynn ||
        game == GoldBoxGame::unlimited_adventures)
    {
        return type == renumbered_quarrels || type == renumbered_arrows;
    }
    return type == quarrels || type == arrows;
}

[[nodiscard]] inline bool is_ammunition(GoldBoxGame game, const por::ItemRecord &item) noexcept
{
    // Pool's Bag of Holding uses the arrow type with different name words
    // (gdconsts.pas, magic item template 18).
    static constexpr std::array<std::uint8_t, 3> bag_of_holding{186, 167, 73};
    return item.name_components != bag_of_holding && is_ammunition(game, item.type);
}

// Gateway's monster weapons that never drop after a fight (postcbt.pas,
// DetermineLootExp): the giants' boulders (87 to 89) and the manticore's tail
// spines (98).
[[nodiscard]] inline constexpr bool never_left_as_loot(GoldBoxGame game, std::uint8_t type) noexcept
{
    constexpr std::uint8_t first_boulder = 87, last_boulder = 89, manticore_tail = 98;
    return game == GoldBoxGame::gateway_to_the_savage_frontier &&
           ((type >= first_boulder && type <= last_boulder) || type == manticore_tail);
}
} // namespace original_item

// SRD 5.2.1 adventuring gear OpenGoldBox adds to the original game, numbered
// above the original's 128 item types. They give every party Fire and Acid,
// which stop a troll's Regeneration, and Magic Ink, which writes a scroll or
// copies a scroll's spell into a Wizard's spellbook (MAGIC-6). Magic Ink of
// level 1 is magic_ink; levels 2 to 9 follow it. A Poisoner's Kit lets a Rogue
// poison with Cunning Strike (#233); Basic Poison coats a weapon (#271);
// Thieves' Tools double a Rogue's chance to pick a lock (LOCK-1). The Rogue's
// Shop's magic items follow them (SECRET-1).
namespace authored_item
{
inline constexpr std::uint8_t torch = 200, acid = 201, alchemists_fire = 202, magic_ink = 203,
                              poisoners_kit = 212, basic_poison = 213,
                              thieves_tools = 214, magic_lock_picks = 215,
                              boots_of_elvenkind = 216, cloak_of_elvenkind = 217,
                              stone_of_good_luck = 218, wand_of_secrets = 219;

// The level of Magic Ink an item type is, if it is Magic Ink.
[[nodiscard]] inline constexpr unsigned magic_ink_level(std::uint8_t type) noexcept
{
    return type >= magic_ink && type < magic_ink + 9 ? type - magic_ink + 1u : 0u;
}
} // namespace authored_item
} // namespace opengold
#endif
