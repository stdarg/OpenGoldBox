#ifndef OPENGOLDBOX_CHARACTER_SHEET_DATA_H
#define OPENGOLDBOX_CHARACTER_SHEET_DATA_H
#include "character_sheet_model.h"
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <cstdint>
#include <string_view>

namespace presentation
{
// An original-rules character sheet (character_sheet_model.h) in the player's
// language, with its section titles and column headings, as
// character_sheet.gd draws it. `portrait` and `combat_icon` may be null: the
// sheet then keeps its text and leaves the art out.
[[nodiscard]] godot::Dictionary
character_sheet_data(const character_sheet::CharacterSheet &sheet,
                     const godot::Ref<godot::Texture2D> &portrait,
                     const godot::Ref<godot::Texture2D> &combat_icon);

// What came of readying an item that the sheet says on the item's row; empty
// when there is nothing to say.
struct ItemNotice
{
    std::uint64_t item{};
    godot::String text;
};

// A click on a party member's item, as the sheet's rows ask (item_activated):
// readies it with the party's equip, in place of the readied items in its
// way (TakenPlace::swap), or puts a readied one away with its
// unequip. An alignment-bound sword that burns the member stays in the pack,
// and the notice says so. Throws what the party throws for a refused change.
[[nodiscard]] ItemNotice toggle_readied(opengold::CampaignParty &party, opengold::MemberId member,
                                        std::uint64_t item);

// Offers a party member's auto-equip strategy (opengold::GearPreference) at
// the right of the sheet's Inventory heading, `current` chosen; the sheet
// says which the player picks with strategy_chosen.
void offer_auto_equip(godot::Dictionary &data, opengold::GearPreference current);

// Adds a notice to its item's row in a sheet's data.
void show_item_notice(godot::Dictionary &data, const ItemNotice &notice);

// Whether a character has this sheet: a D&D character under the original
// rules. The SRD's characters and Buck Rogers's, whose `game_record` holds
// their record (the party's, or a draft's rules data), keep their text sheets.
[[nodiscard]] bool has_character_sheet(const opengold::rules::RulesModule &rules,
                                       const opengold::Character &character,
                                       std::string_view game_record);
} // namespace presentation
#endif
