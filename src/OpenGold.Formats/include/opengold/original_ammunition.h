#ifndef OPENGOLD_ORIGINAL_AMMUNITION_H
#define OPENGOLD_ORIGINAL_AMMUNITION_H

#include "opengold/gold_box_game.h"
#include "opengold/pool_radiance.h"
#include <array>
#include <cstdint>

namespace opengold::original_item
{
inline constexpr std::uint8_t quarrels = 28, arrows = 73;
// The same in the games that renumber their item types, whose 28 is a sling.
inline constexpr std::uint8_t renumbered_quarrels = 12, renumbered_arrows = 30;

// Standalone launcher ammunition, including enchanted stacks.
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

// Ordinary shots are implicit. Keep every enchanted stack, including bolts
// whose special effect is encoded by their type or name rather than a plus.
[[nodiscard]] inline bool has_ammunition_enchantment(GoldBoxGame game,
                                                     const por::ItemRecord &item) noexcept
{
    constexpr std::uint8_t special_bolt = 74, banishing_word = 135;
    return item.type == special_bolt || item.magic_bonus != 0 || item.cursed_raw != 0 ||
           item.effect_codes != std::array<std::uint8_t, 3>{} ||
           (game == GoldBoxGame::curse_of_the_azure_bonds && item.type == quarrels &&
            item.name_components[2] == banishing_word);
}

[[nodiscard]] inline bool is_mundane_ammunition(GoldBoxGame game,
                                                const por::ItemRecord &item) noexcept
{
    return is_ammunition(game, item) && !has_ammunition_enchantment(game, item);
}

} // namespace opengold::original_item
#endif
