#ifndef OPENGOLD_ORIGINAL_CONTENT_H
#define OPENGOLD_ORIGINAL_CONTENT_H

#include "opengold/buck_rogers_records.h"
#include "opengold/campaign_party.h"
#include "opengold/creature_catalog.h"
#include "opengold/gold_box_game.h"
#include "opengold/original_class_facts.h"
#include "opengold/original_combat.h"
#include "opengold/original_rules.h"

#include <filesystem>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace opengold
{

// What the original rules need of a game's folder: every creature as its
// record fights, with its items and effects, and the item types. Throws when
// the folder's creatures or ITEMS cannot be read.
[[nodiscard]] original::Content load_original_content(const std::filesystem::path &folder,
                                                      GoldBoxGame game);

// The item definitions Pools of Darkness copies a new item from (its ITEM0,
// docs/PROJECT-REFERENCE.md, Items), by number from 1, without the empty ones,
// named as the game names them. Throws when the folder's ITEMS, item words or
// definitions cannot be read.
[[nodiscard]] std::map<unsigned, por::Equipment>
load_item_definitions(const std::filesystem::path &folder, GoldBoxGame game);

// A starting item (original::starting_items) as a new character receives
// it: copied from `definitions`, known for what it is, with the count it
// comes with; nothing when the definitions lack it.
[[nodiscard]] std::optional<por::Equipment>
starting_equipment_item(const original::StartingItem &wanted,
                        const std::map<unsigned, por::Equipment> &definitions, GoldBoxGame game);

// The kinds of weapon, shield, armor, other worn item and scroll a game's
// items come in, by item type, named as the game shows them: as most of the
// items it hands out of the type (`shown`: its item definitions, fixed item
// lists and monsters' gear, or an Unlimited Adventures design's items) are
// named, before and once identified, or else as its random treasure names
// a plain item of the type (random_treasure_types, plain_treasure_item).
// Types no class may ready, and types the game never hands out, are left
// out; a scroll may have no name.
[[nodiscard]] std::vector<original::ItemKind>
item_kinds(std::span<const por::ItemTemplate> types, std::span<const por::Equipment> shown,
           std::span<const std::string> words, GoldBoxGame game);

// The item kinds of a game's folder (item_kinds): its ITEMS, its item words,
// its item definitions or fixed item lists, and its monsters' gear. Throws
// when they cannot be read.
[[nodiscard]] std::vector<original::ItemKind> load_item_kinds(const std::filesystem::path &folder,
                                                              GoldBoxGame game);

// Gives a character just made under the original rules the game's starting
// equipment (original::starting_items), copied from `definitions` and known
// for what it is, and readies what the original readies, as its rules allow:
// an item the character's class or hands refuse stays in the pack.
void outfit_original_character(CampaignParty &party, MemberId id,
                               const std::map<unsigned, por::Equipment> &definitions);

// What a Buck Rogers game's creation copies its items from: ITEM0.DAX's item
// templates, ITEMS' rows and the words items are named with (START.EXE).
struct BuckRogersStock
{
    std::vector<buck_rogers::Item> templates;
    std::vector<buck_rogers::ItemType> types;
    std::vector<std::string> item_words;
};

// Throws when the folder's ITEM0.DAX, ITEMS or START.EXE cannot be read.
[[nodiscard]] BuckRogersStock load_buck_rogers_stock(const std::filesystem::path &folder,
                                                     GoldBoxGame game);
// An item's name as the game prints it (charhlp.pas PrintItemString): its
// words, last first, and its bonus.
[[nodiscard]] std::string buck_rogers_item_name(const buck_rogers::Item &item,
                                                std::span<const std::string> words);
// Gives a Buck Rogers character just made its two free items, readied
// (original::buck_rogers_starting_items), with the ITEMS rows they name, in
// its record (CampaignParty::game_record). A member of another game keeps
// what it has.
void outfit_buck_rogers_character(CampaignParty &party, MemberId id, const BuckRogersStock &stock);

} // namespace opengold

#endif
