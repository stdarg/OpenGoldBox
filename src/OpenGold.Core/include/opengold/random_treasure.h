#ifndef OPENGOLD_RANDOM_TREASURE_H
#define OPENGOLD_RANDOM_TREASURE_H
#include "opengold/equipment.h"
#include "opengold/pool_radiance.h"
#include <cstdint>
#include <functional>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace opengold::por
{
// Rolls one die: returns 1..sides.
using DieRoller = std::function<unsigned(unsigned sides)>;

// Whose table a Pool of Radiance party's random treasure rolls. Pool's own names
// its wands' and potions' powers by Pool's numbers; some of its rolls make
// nothing. The original rules roll Curse's.
enum class PoolTreasure : std::uint8_t
{
    as_curse,
    own
};

enum class TreasureAmmunition : std::uint8_t
{
    none,
    enchanted,
    all
};

// The Gold Box random treasure behind TREASURE item code 128 + count: the item
// type tables and generated records described in docs/CAMPAIGN-GUIDE.md#random-items.
// Champions of Krynn and Secret of the Silver Blades each roll their own
// tables, and Pool of Radiance its own when asked. Other games use Curse's item
// numbers. Each record is an original
// 63-byte item with an empty stored name.
[[nodiscard]] std::vector<ItemRecord>
random_treasure_items(unsigned count, const DieRoller &roll,
                      GoldBoxGame game = GoldBoxGame::pool_of_radiance,
                      TreasureAmmunition ammunition = TreasureAmmunition::enchanted,
                      PoolTreasure pool_treasure = PoolTreasure::as_curse);

// The item types the game's random treasure hands out: the types its odds
// give (Curse's in Pool of Radiance, Curse and Gateway, Secret's, and
// Champions of Krynn's own, eclvm.pas, EclTreasure); none in a game whose
// treasure is all its own fixed items.
[[nodiscard]] const std::set<unsigned> &random_treasure_types(GoldBoxGame game);

// The record the game's random treasure makes of a type, its plus the
// lowest: named as its money.pas, GenerateRandomItem, names the item.
[[nodiscard]] ItemRecord plain_treasure_item(GoldBoxGame game, unsigned type);

// The same treasure as the party finds it: each item with its type's template
// (none when `templates` is empty) and named by the game's words when available.
[[nodiscard]] std::vector<Equipment>
random_treasure(GoldBoxGame game, unsigned count, const DieRoller &roll,
                std::span<const ItemTemplate> templates, std::span<const std::string> words,
                PoolTreasure pool_treasure,
                TreasureAmmunition ammunition = TreasureAmmunition::enchanted);
} // namespace opengold::por
#endif
