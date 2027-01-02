#include "opengold/campaign_party.h"
#include "opengold/authored_items.h"
#include "opengold/appraisal_service.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/original_game.h"
#include "opengold/original_spells.h"
#include "opengold/diagnostic_log.h"
#include "opengold/campaign_encounter.h"
#include "opengold/dice.h"
#include "opengold/ecl_party_host.h"
#include "opengold/item_key.h"
#include "opengold/loot_knapsack.h"
#include "opengold/scroll_key.h"
#include "opengold/magic_item_catalog.h"
#include "opengold/original_combat.h"
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <limits>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

// The party between fights: who is in it, what each member has and does.
// Map of this file, top to bottom (campaign_rest.cpp has the rests):
//   members       member, edit, join, add_pc, recruit, remove, modify, raising
//                 and reincarnating
//   gear          equip and change_equipment, auto_equip, purchase, take_item,
//                 sell, trade_item, scrolls joined and split
//   wealth        distribute_champions_wealth to appraise_gem, award_loot
//   experience    award_experience, the halls' training, advance, drain_level
//   spells chosen preview_spell_choices to keep_rest_training
//   time          advance_time, elapse
//   doors         try_door, search_for_secret_door, cast_knock
//   temples, harm temple_service, hazard_attack, restore_every_member
//   camp magic    camp_actions, use_camp_action, reading and copying scrolls
//   saving        validate, restore
//   fights        participants, begin_combat, reported_items, member_after_fight,
//                 apply_combat, finish_combat
// What an item or a spell does is the rules module's to say; the party asks it
// and applies the answer.
namespace opengold
{
// Commits that install a prepared member in place rely on this not throwing.
// MSVC's std::map allocates a node when move-constructed, so there moving an
// engaged std::optional of a map can throw std::bad_alloc; libstdc++ and
// libc++ move maps without allocating.
#ifndef _MSVC_STL_VERSION
static_assert(std::is_nothrow_move_assignable_v<PartyMember>);
#endif

namespace
{
// Erases the spells read from a scroll, keeping those whose bits are set in
// `kept` (a bit for each spell on it, in order), by clearing their spell
// numbers in the original record (MAGIC-6). A scroll with no spell left is
// gone, as is a scroll a member wrote: it has no original record and holds
// one spell.
void keep_scroll_spells(PartyMember &member, std::uint64_t id, unsigned kept, GoldBoxGame game)
{
    std::string definition;
    if (const auto source = member.item_sources.find(id); source != member.item_sources.end())
    {
        if (auto left = item_after_uses(source->second, kept, game))
        {
            source->second = std::move(*left);
            definition = equipment_conversion(source->second, game);
        }
    }
    auto inventory = member.character.inventory();
    if (rules::parse_scroll_key(definition))
    {
        inventory.redefine(id, definition);
    }
    else
    {
        inventory.remove(id, 1);
        std::erase(member.equipped, id);
        member.item_sources.erase(id);
    }
    member.character.replace_inventory(std::move(inventory));
}

bool supports_scroll_bundles(GoldBoxGame game)
{
    return original::original_scroll_type(game, 73, 0);
}

// Whether the member's item is an original scroll under the original rules:
// a native record in the slots or item types accepted by that title.
bool original_scroll(const PartyMember &member, std::uint64_t id)
{
    const auto item = member.character.inventory().find(id);
    const auto source = member.item_sources.find(id);
    if (!item || source == member.item_sources.end() ||
        !por::item_of_original_key(item->get().definition_id))
    {
        return false;
    }
    const int slot = source->second.base.worn_location;
    return original::original_scroll_type(original::game_of(member.character.sheet().identity),
                                          source->second.stored.type, slot);
}

// Erases the spells read or scribed from an original scroll, keeping the
// record's spell bytes whose bits are set in `kept`; a scroll with none left
// is gone (magic.pas, RemoveSpellFromScroll).
void keep_original_scroll_spells(PartyMember &member, std::uint64_t id, unsigned kept)
{
    auto &raw = member.item_sources.at(id).stored;
    for (std::size_t n = 0; n < raw.effect_codes.size(); ++n)
    {
        if (!(kept & (1U << n)))
        {
            original::clear_scroll_entry(raw, static_cast<unsigned>(n),
                                         original::game_of(member.character.sheet().identity));
        }
    }
    auto inventory = member.character.inventory();
    if (std::ranges::any_of(raw.effect_codes,
                            [](auto code)
                            {
                                return code != 0;
                            }))
    {
        inventory.redefine(id, por::original_item_key(raw));
    }
    else
    {
        inventory.remove(id, 1);
        std::erase(member.equipped, id);
        member.item_sources.erase(id);
    }
    member.character.replace_inventory(std::move(inventory));
}

// RemoveSpellFromScroll / item_spend scan by spell ID, independently of the selected
// menu row. They use the last matching slot on the first matching child.
void spend_bundle_spell(PartyMember &member, std::uint64_t id, unsigned spell,
                        const rules::RulesModule &rules)
{
    auto &bundle = member.item_sources.at(id);
    auto &children = bundle.bundle_scrolls;
    for (auto it = children.begin(); it != children.end(); ++it)
    {
        auto &raw = it->stored;
        const auto hit = std::find_if(raw.effect_codes.rbegin(), raw.effect_codes.rend(),
                                      [spell](auto byte)
                                      {
                                          return (byte & 0x7fU) == spell;
                                      });
        if (hit == raw.effect_codes.rend())
        {
            continue;
        }
        const auto slot =
            static_cast<unsigned>(std::distance(raw.effect_codes.begin(), hit.base()) - 1);
        original::clear_scroll_entry(raw, slot, original::game_of(rules.identity()));
        if (std::ranges::any_of(raw.effect_codes,
                                [](auto byte)
                                {
                                    return byte != 0;
                                }))
        {
            return;
        }
        children.erase(it);
        if (children.size() == 1)
        {
            auto last = std::move(children.front());
            bundle = {.index = bundle.index,
                      .stored = std::move(last.stored),
                      .base = last.base,
                      .decoded_name = std::move(last.decoded_name),
                      .unidentified_name = std::move(last.unidentified_name)};
            bundle.bonuses = por::equipment_bonuses(bundle.stored, bundle.base);
            if (!bundle.stored.readied())
            {
                std::erase(member.equipped, id);
            }
        }
        else
        {
            bundle.stored.stack_size = static_cast<std::uint8_t>(children.size());
            bundle.stored.stored_name = "Bundle of " + std::to_string(children.size()) + " Scrolls";
            bundle.stored.write_item_fields();
        }
        auto inventory = member.character.inventory();
        inventory.replace(id, {item_definition(rules, bundle, original::game_of(rules.identity())),
                               bundle.label(), std::max<unsigned>(1, bundle.stored.stack_size),
                               bundle.stored.type});
        member.character.replace_inventory(std::move(inventory));
        return;
    }
}

void keep_bundle_uses(PartyMember &member, const rules::BundleSpellUses &result,
                      const rules::RulesModule &rules)
{
    const auto id = result.inventory_id;
    const auto source = member.item_sources.find(id);
    if (source == member.item_sources.end())
    {
        return;
    }
    auto &record = source->second;
    const auto count = [&](por::ItemRecord &raw, const por::ItemTemplate &type)
    {
        if (result.reveals_all || (result.reveals_cleric && type.worn_location == 12))
        {
            raw.raw[53] = raw.hidden_name_words &= 0xf8;
        }
        return std::ranges::count_if(raw.effect_codes,
                                     [](auto code)
                                     {
                                         return code != 0;
                                     });
    };
    unsigned unread = 0;
    if (record.bundle_scrolls.empty())
    {
        unread = static_cast<unsigned>(count(record.stored, record.base));
    }
    else
    {
        for (auto &child : record.bundle_scrolls)
        {
            unread += static_cast<unsigned>(count(child.stored, child.base));
        }
    }
    if (unread <= result.remaining || unread - result.remaining > result.read.size())
    {
        return;
    }
    for (std::size_t n = result.read.size() - (unread - result.remaining); n < result.read.size();
         ++n)
    {
        const auto number = result.read[n];
        if (!record.bundle_scrolls.empty())
        {
            spend_bundle_spell(member, id, number, rules);
        }
        else
        {
            auto &codes = record.stored.effect_codes;
            const auto slot = std::find_if(codes.rbegin(), codes.rend(),
                                           [number](auto b)
                                           {
                                               return (b & 0x7fU) == number;
                                           });
            if (slot != codes.rend())
            {
                keep_original_scroll_spells(member, id,
                                            7U ^ (1U << (slot.base() - codes.begin() - 1)));
            }
        }
    }
}

// Marks a spell on an original scroll to be scribed at the next rest
// (camp.pas, CampScribeMenu's pending flag on its record's spell byte).
void mark_original_scroll_spell(PartyMember &member, std::uint64_t id, unsigned entry)
{
    constexpr std::uint8_t pending = 0x80;
    auto &source = member.item_sources.at(id);
    auto &raw =
        source.bundle_scrolls.empty() ? source.stored : source.bundle_scrolls.at(entry / 3).stored;
    const auto slot = entry % 3;
    raw.effect_codes[slot] |= pending;
    raw.raw[60 + slot] = raw.effect_codes[slot];
    if (!source.bundle_scrolls.empty())
    {
        return;
    }
    auto inventory = member.character.inventory();
    inventory.redefine(id, por::original_item_key(raw));
    member.character.replace_inventory(std::move(inventory));
}

// CampScribeMenu and scribe_menu identify the spell by number and mark its
// first unmarked occurrence in the carried scrolls, regardless of the row
// selected from the list. Each child is scanned from its first slot.
void mark_first_scribing_copy(PartyMember &member, unsigned spell)
{
    for (const auto &item : member.character.inventory().items())
    {
        if (!original_scroll(member, item.id))
        {
            continue;
        }
        const auto &source = member.item_sources.at(item.id);
        const auto &children = source.bundle_scrolls;
        for (unsigned child = 0; child < std::max<std::size_t>(1, children.size()); ++child)
        {
            const auto &raw = children.empty() ? source.stored : children[child].stored;
            const auto match = std::ranges::find(raw.effect_codes, spell);
            if (match != raw.effect_codes.end())
            {
                const auto slot = static_cast<unsigned>(match - raw.effect_codes.begin());
                mark_original_scroll_spell(member, item.id, 3 * child + slot);
                return;
            }
        }
    }
    throw std::runtime_error("That spell cannot be copied into the spellbook");
}

// Spends the member's lowest bottle of Magic Ink that writes a spell of
// `level` (MAGIC-6).
void spend_magic_ink(PartyMember &member, unsigned level)
{
    auto inventory = member.character.inventory();
    std::optional<std::uint64_t> bottle;
    unsigned bottle_level = 0;
    for (const auto &carried : inventory.items())
    {
        const auto ink = rules::magic_ink_level(carried.definition_id);
        if (ink && *ink >= level && (!bottle || *ink < bottle_level))
        {
            bottle = carried.id;
            bottle_level = *ink;
        }
    }
    if (!bottle)
    {
        throw std::runtime_error("It takes a bottle of Magic Ink of the spell's level or higher");
    }
    inventory.remove(*bottle, 1);
    if (!inventory.find(*bottle))
    {
        member.item_sources.erase(*bottle);
    }
    member.character.replace_inventory(std::move(inventory));
}

// Removes the thrown gear (Acid, Alchemist's Fire, Oil) a fight used up, so the
// member carries `left` of `definition`, taking from the newest stacks first.
void keep_thrown_gear(PartyMember &member, const std::string &definition, unsigned left)
{
    std::vector<std::pair<std::uint64_t, std::uint32_t>> stacks;
    unsigned carried = 0;
    for (const auto &item : member.character.inventory().items())
    {
        if (item.definition_id == definition)
        {
            stacks.emplace_back(item.id, item.quantity);
            carried += item.quantity;
        }
    }
    if (left > carried)
    {
        throw std::runtime_error("Combat reported more thrown gear than was carried");
    }
    auto inventory = member.character.inventory();
    for (auto stack = stacks.rbegin(); stack != stacks.rend() && carried > left; ++stack)
    {
        const auto used = std::min(stack->second, carried - left);
        inventory.remove(stack->first, used);
        carried -= used;
        if (used == stack->second)
        {
            member.item_sources.erase(stack->first);
        }
    }
    member.character.replace_inventory(std::move(inventory));
}

// Trims a charged item (MAGIC-3) to the charges, missiles or potions a fight left
// it; one with none left is gone, as in the original.
void keep_item_uses(PartyMember &member, std::uint64_t id, unsigned left, GoldBoxGame game)
{
    const auto item = member.character.inventory().find(id);
    // A scroll reports the spells still on it (MAGIC-6), an original scroll
    // by its record's spell bytes.
    if (item && rules::parse_scroll_key(item->get().definition_id))
    {
        keep_scroll_spells(member, id, left, game);
        return;
    }
    if (item && original_scroll(member, id))
    {
        keep_original_scroll_spells(member, id, left);
        return;
    }
    // Combat reports the uses left after every action, so an item an earlier
    // report used up is already gone.
    if (!item && left == 0)
    {
        return;
    }
    if (!item || left > item->get().quantity)
    {
        throw std::runtime_error("Combat reported more item uses than were carried");
    }
    const auto used = item->get().quantity - left;
    if (!used)
    {
        return;
    }
    auto inventory = member.character.inventory();
    inventory.remove(id, used);
    if (!left)
    {
        std::erase(member.equipped, id);
        member.item_sources.erase(id);
    }
    member.character.replace_inventory(std::move(inventory));
}

// A use outside a fight takes one of a stack or a charge; an original item of
// no charges never runs out (viewchar.pas, UseItem).
void spend_item_use(PartyMember &member, std::uint64_t id, GoldBoxGame game)
{
    const auto &item = member.character.inventory().find(id)->get();
    const auto record = por::item_of_original_key(item.definition_id);
    if (record && record->effect_codes[0] == 0)
    {
        return;
    }
    keep_item_uses(member, id, item.quantity - 1, game);
}

// An original item, not a scroll, whose power works outside a fight.
bool charged_original(const rules::RulesModule &rules, const PartyMember &member, std::uint64_t id)
{
    const auto item = member.character.inventory().find(id);
    return rules.plays_original_records() && item && !original_scroll(member, id) &&
           rules.usable_outside_combat(item->get().definition_id);
}

// An original item whose magic the fight changed (a black pudding's acid on
// armor) keeps the plus it has left in its record, and so in its key; its name
// stays, as the original's does.
void keep_item_plus(PartyMember &member, std::uint64_t id, int plus)
{
    const auto item = member.character.inventory().find(id);
    const auto source = member.item_sources.find(id);
    if (!item || source == member.item_sources.end() ||
        !por::item_of_original_key(item->get().definition_id) ||
        source->second.stored.magic_bonus == plus)
    {
        return;
    }
    auto &stored = source->second.stored;
    stored.magic_bonus = plus;
    stored.raw[50] = static_cast<std::uint8_t>(plus);
    auto inventory = member.character.inventory();
    inventory.redefine(id, por::original_item_key(stored));
    member.character.replace_inventory(std::move(inventory));
}

// Lifts the curse on one of the member's items, for good.
void lift_item_curse(PartyMember &member, std::uint64_t id)
{
    const auto source = member.item_sources.find(id);
    if (source == member.item_sources.end() || source->second.stored.cursed_raw == 0)
    {
        return;
    }
    auto &stored = source->second.stored;
    stored.cursed_raw = stored.raw[54] = 0;
    auto inventory = member.character.inventory();
    inventory.redefine(id, por::original_item_key(stored));
    member.character.replace_inventory(std::move(inventory));
}

// Experience belongs to the campaign. Give a rules query its live value
// without changing the character's replayable creation and level history.
rules::CharacterSheet sheet_with_current_experience(const PartyMember &member)
{
    auto sheet = member.character.sheet();
    if (sheet.original)
    {
        sheet.original->experience = static_cast<int>(std::min<unsigned>(
            member.experience, static_cast<unsigned>(std::numeric_limits<int>::max())));
    }
    return sheet;
}

void match_campaign_calendar(PartyMember &member, const rules::AdvancementRules &rules,
                             std::uint64_t minutes)
{
    if (const auto change = rules.join_calendar(member.character.sheet(), minutes))
    {
        if (!member.character.advance(rules, member.vitals, *change))
        {
            throw std::runtime_error("The character could not join the campaign calendar");
        }
    }
}

// What a spell or service changed on a member for good goes into its level
// history (the original rules' Restoration: the drained level it gives back),
// with the experience the change sets.
void keep_lasting_changes(const rules::AdvancementRules &rules, PartyMember &patient)
{
    for (const auto &change :
         rules.lasting_changes(sheet_with_current_experience(patient), patient.vitals))
    {
        if (!patient.character.advance(rules, patient.vitals, change))
        {
            throw std::runtime_error("A spell's lasting change cannot be kept");
        }
        patient.experience = rules.experience_after_lasting_change(patient.character.sheet(),
                                                                   change, patient.experience);
    }
}

// The inventory entry of an item a fight or a spell made.
NewItem made_item(const rules::GainedItem &gained)
{
    const auto record = por::item_of_original_key(gained.definition);

    return {.definition_id = gained.definition,
            .name = gained.name,
            .original_type = record ? record->type : -1};
}

// An item a fight made that outlasts it (the original's Spiritual Hammer)
// joins the member's inventory, readied as the fight left it.
void keep_gained_item(PartyMember &member, const rules::GainedItem &gained)
{
    auto inventory = member.character.inventory();
    const auto id = inventory.add(made_item(gained));
    member.character.replace_inventory(std::move(inventory));
    if (gained.readied)
    {
        member.equipped.push_back(id);
    }
}

// The character's inventory without the items that go as time passes (the
// original's Spiritual Hammer as its spell ends), when any goes.
std::optional<Inventory> lasting_inventory(const rules::RestRules &rules,
                                           const Character &character,
                                           const rules::VitalState &vitals)
{
    auto inventory = character.inventory();
    bool lost = false;
    for (const auto &item : character.inventory().items())
    {
        if (!rules.item_lasts(vitals, character.sheet(), item.definition_id))
        {
            inventory.remove(item.id, item.quantity);
            lost = true;
        }
    }
    return lost ? std::optional{std::move(inventory)} : std::nullopt;
}

// A dispelled item disappears immediately, including its equipped and source entries.
void remove_ended_items(const rules::RestRules &rules, PartyMember &member)
{
    if (auto inventory = lasting_inventory(rules, member.character, member.vitals))
    {
        std::erase_if(member.equipped,
                      [&](auto id)
                      {
                          return !inventory->find(id);
                      });
        std::erase_if(member.item_sources,
                      [&](const auto &entry)
                      {
                          return !inventory->find(entry.first);
                      });
        member.character.replace_inventory(std::move(*inventory));
    }
}

// Remove Curse lets a member put down its cursed items, which are then lost:
// the original's Remove Curse let a character drop a cursed object (MAGIC-1).
void put_down_cursed_items(const rules::EquipmentRules &rules, PartyMember &member)
{
    auto inventory = member.character.inventory();
    std::erase_if(member.equipped,
                  [&](std::uint64_t worn)
                  {
                      const auto &definition = inventory.find(worn)->get().definition_id;
                      if (!rules.cursed_item(definition))
                      {
                          return false;
                      }
                      inventory.remove(worn, 1);
                      member.item_sources.erase(worn);
                      return true;
                  });
    member.character.replace_inventory(std::move(inventory));
}

// The whole entry is gone, taken off first when equipped.
void remove_item(PartyMember &member, std::uint64_t id)
{
    const auto carried = member.character.inventory().find(id);
    if (!carried)
    {
        throw std::runtime_error("Unknown item");
    }
    const auto quantity = carried->get().quantity;
    auto inventory = member.character.inventory();
    inventory.remove(id, quantity);
    std::erase(member.equipped, id);
    member.item_sources.erase(id);
    member.character.replace_inventory(std::move(inventory));
}

// Takes a whole inventory entry from the member, taking it off first when it
// is equipped, for the shop's Sell and for Drop (SELL-1). A cursed item, worn
// or packed, stays.
// The original rules let a cursed item go from the pack, as they do any item
// that is not readied (viewchar.pas, CheckItemAvail).
void give_up_item(const rules::EquipmentRules &rules, PartyMember &member, std::uint64_t id)
{
    const auto carried = member.character.inventory().find(id);
    if (!carried)
    {
        throw std::runtime_error("Unknown item");
    }
    const bool held = !rules.plays_original_records() ||
                      std::ranges::find(member.equipped, id) != member.equipped.end();
    if (held && rules.cursed_item(carried->get().definition_id))
    {
        throw std::runtime_error("This item is cursed. It cannot be sold or dropped.");
    }
    remove_item(member, id);
}

// Whether an original alignment-bound sword (#267) the member carries refuses
// the member's alignment.
bool refuses_wielder(const PartyMember &member, std::uint64_t item)
{
    const auto carried = member.character.inventory().find(item);
    if (!carried || !member.item_sources.contains(item))
    {
        return false;
    }
    const auto power = rules::parse_item_key(carried->get().definition_id).power;
    const auto &alignment = member.character.creation_data().alignment;
    return (power == rules::ItemPower::good && !alignment.ends_with("good")) ||
           (power == rules::ItemPower::evil && !alignment.ends_with("evil"));
}

// Whether Remove Curse is for the member's items: it holds a cursed one it
// cannot put down or, under the original rules, carries one at all
// (temple.pas, RemoveCurse).
bool needs_item_uncursed(const rules::EquipmentRules &rules, const PartyMember &member)
{
    const auto &inventory = member.character.inventory();
    if (rules.plays_original_records())
    {
        return std::ranges::any_of(inventory.items(),
                                   [&rules](const InventoryItem &item)
                                   {
                                       return rules.cursed_item(item.definition_id);
                                   });
    }
    return std::any_of(member.equipped.begin(), member.equipped.end(),
                       [&](std::uint64_t worn)
                       {
                           const auto &definition = inventory.find(worn)->get().definition_id;
                           return rules.cursed_item(definition);
                       });
}

// The definitions of a member's equipped items, which the rules read as gear,
// and of a Stone of Good Luck it carries, which works from the pack
// (SECRET-1); a second stone adds nothing.
std::vector<std::string> equipped_definitions(const PartyMember &member,
                                              const rules::CombatantView *combatant = nullptr)
{
    if (combatant && combatant->equipment_destroyed)
    {
        return {};
    }
    std::vector<std::string> definitions;
    const auto &readied =
        combatant && combatant->readied_items ? *combatant->readied_items : member.equipped;
    for (const auto equipped : readied)
    {
        const auto item = member.character.inventory().find(equipped);
        if (!item)
        {
            throw std::runtime_error("Equipped item is missing");
        }
        definitions.push_back(rules_definition(member, item->get()));
    }
    const auto items = member.character.inventory().items();
    if (std::any_of(items.begin(), items.end(),
                    [](const auto &item)
                    {
                        return item.definition_id == "stone_of_good_luck";
                    }))
    {
        definitions.emplace_back("stone_of_good_luck");
    }
    return definitions;
}

// The member's gear keys as the party knows them: an unidentified item's key
// is its plain item's, so auto-equip judges it by what the party can see.
std::vector<std::string> known_definitions(const PartyMember &member)
{
    auto definitions = equipped_definitions(member);
    for (auto &definition : definitions)
    {
        if (const auto parsed = rules::parse_item_key(definition); parsed.unidentified)
        {
            definition = std::string(parsed.base);
        }
    }
    return definitions;
}

// Whether `a` is better gear than `b` for a member of that preference.
bool better_gear(const rules::GearRating &a, const rules::GearRating &b, GearPreference preference)
{
    constexpr double same = 1e-9;
    const bool more_damage = a.round_damage > b.round_damage + same;
    const bool equal_damage = !more_damage && a.round_damage + same >= b.round_damage;
    return preference == GearPreference::defense
               ? a.better_armor_than(b) || (a.armor_class == b.armor_class && more_damage)
               : more_damage || (equal_damage && a.better_armor_than(b));
}

} // namespace

std::string rules_definition(const PartyMember &member, const InventoryItem &item)
{
    const auto source = member.item_sources.find(item.id);
    return source == member.item_sources.end() ? item.definition_id
                                               : rules_key(item.definition_id, source->second);
}

namespace
{
// One inventory entry's weight in hundredths of a pound: the rules' weight,
// each of a bundle of weapons counted (a charged item's quantity is its
// charges); otherwise the original record's, which weighs in coins, ten to
// the pound.
unsigned entry_weight(const rules::EquipmentRules &rules, std::string_view definition,
                      std::uint32_t quantity, const por::Equipment *source)
{
    const auto info = rules.equipment_info(definition);
    if (info.weight_hundredths)
    {
        const auto count =
            info.slot == rules::EquipmentSlot::weapon ? std::max<std::uint32_t>(quantity, 1) : 1u;
        return *info.weight_hundredths * count;
    }
    return source ? source->stored.weight * 10u : 0u;
}
} // namespace

// The wand's record counts its charges, down to 0; the pack shows at least one.
unsigned wand_charges(const PartyMember &member, std::uint64_t item)
{
    const auto carried = member.character.inventory().find(item);
    const auto source = member.item_sources.find(item);
    if (!carried || carried->get().definition_id != "wand_of_secrets" ||
        source == member.item_sources.end())
    {
        throw std::runtime_error("That is not a Wand of Secrets");
    }
    return source->second.stored.stack_size;
}

void set_wand_charges(PartyMember &member, std::uint64_t item, unsigned charges)
{
    (void)wand_charges(member, item);
    member.item_sources.at(item).stored.stack_size = static_cast<std::uint8_t>(charges);
    auto inventory = member.character.inventory();
    inventory.set_quantity(item, std::max(charges, 1U));
    member.character.replace_inventory(std::move(inventory));
}

bool identify_item(PartyMember &member, std::uint64_t item)
{
    if (!member.character.inventory().find(item))
    {
        throw std::runtime_error("Unknown item");
    }
    const auto source = member.item_sources.find(item);
    if (source == member.item_sources.end())
    {
        return false;
    }
    const bool scroll = original_scroll(member, item);
    const auto mask = scroll ? original::scroll_identification_mask(
                                   original::game_of(member.character.sheet().identity))
                             : std::uint8_t{7};
    if (source->second.identified() &&
        !(scroll && (source->second.stored.hidden_name_words & mask)))
    {
        return false;
    }
    source->second.identify(mask);
    auto inventory = member.character.inventory();
    inventory.rename(item, source->second.label());
    // An item the original rules key by its record is known in its key too.
    if (por::item_of_original_key(inventory.find(item)->get().definition_id))
    {
        inventory.redefine(item, por::original_item_key(source->second.stored));
    }
    member.character.replace_inventory(std::move(inventory));
    return true;
}

CampaignParty::CampaignParty(std::unique_ptr<rules::RulesModule> rules) : rules_(std::move(rules))
{
    if (!rules_)
    {
        throw std::runtime_error("Party requires a rules module");
    }
    if (rules_->plays_original_records())
    {
        game_ = original::game_of(rules_->identity());
    }
}

CampaignParty::CampaignParty(std::unique_ptr<rules::RulesModule> rules, GoldBoxGame game)
    : CampaignParty(std::move(rules))
{
    if (game_ && *game_ != game)
    {
        throw std::invalid_argument("The original rules play another game");
    }
    game_ = game;
}

CampaignParty::CampaignParty(std::unique_ptr<rules::RulesModule> rules,
                             std::shared_ptr<const rules::CharacterRules> creation)
    : CampaignParty(std::move(rules))
{
    if (!creation)
    {
        throw std::runtime_error("Party requires character rules");
    }
    creation_ = std::move(creation);
}

CampaignParty::CampaignParty(std::unique_ptr<rules::RulesModule> rules,
                             std::shared_ptr<const rules::CharacterRules> creation,
                             GoldBoxGame game)
    : CampaignParty(std::move(rules), game)
{
    if (!creation)
    {
        throw std::runtime_error("Party requires character rules");
    }
    creation_ = std::move(creation);
}

namespace
{
GoldBoxGame game_for_items(std::optional<GoldBoxGame> game)
{
    if (!game)
    {
        throw std::logic_error("This party has no game to read its items by");
    }

    return *game;
}
} // namespace

GoldBoxGame CampaignParty::game() const
{
    return game_for_items(game_);
}

const std::shared_ptr<const rules::CharacterRules> &CampaignParty::character_rules() const
{
    if (!creation_)
    {
        throw std::logic_error("This party has no character rules");
    }
    return creation_;
}

void CampaignParty::outside_combat() const
{
    if (combat_)
    {
        throw std::runtime_error("Finish combat before changing the party");
    }
}

void CampaignParty::editable() const
{
    outside_combat();
    if (state_.short_rest)
    {
        throw std::runtime_error("Finish Short Rest spending before changing the party");
    }
    if (state_.spell_rest)
    {
        throw std::runtime_error("Finish Long Rest spell choices before changing the party");
    }
    if (state_.training_rest)
    {
        throw std::runtime_error("Finish Long Rest training choices before changing the party");
    }
}

const PartyMember &CampaignParty::member(MemberId id) const
{
    return member_in(state_, id);
}

namespace
{
// A member of `state`, const when the state is: one body serves both
// member_in() overloads without casting const away.
template <typename State> [[nodiscard]] auto &find_member(State &state, MemberId id)
{
    const auto found = std::ranges::find(state.roster, id, &PartyMember::id);

    if (found == state.roster.end())
    {
        throw std::runtime_error("Unknown party member");
    }

    return *found;
}
} // namespace

const PartyMember &CampaignParty::member_in(const PartyState &state, MemberId id)
{
    return find_member(state, id);
}

PartyMember &CampaignParty::member_in(PartyState &state, MemberId id)
{
    return find_member(state, id);
}

namespace
{
// A copy that gains no levels (create_simulacrum).
bool made_by_simulacrum(const PartyMember &m)
{
    return m.npc_source.starts_with("simulacrum:");
}

// game_record() of a character that may be in no party.
std::string record_of(const PartyMember &m)
{
    if (original::holds_buck_rogers_record(m.vitals.resources))
    {
        return m.vitals.resources;
    }
    const auto &original = m.character.sheet().original;
    return original ? original->game_record : std::string{};
}
} // namespace

std::string CampaignParty::game_record(MemberId id) const
{
    return record_of(member(id));
}

namespace
{
void apply_record(PartyMember &member, std::string bytes,
                  const original::GroundRecord &record) noexcept
{
    const auto status = static_cast<original::BuckRogersStatus>(record.creature.status);
    member.vitals.hit_points = record.creature.hit_points;
    member.vitals.dead =
        status == original::BuckRogersStatus::dead || status == original::BuckRogersStatus::gone;
    member.vitals.resources = std::move(bytes);
    member.experience = record.creature.experience;
}
} // namespace

void CampaignParty::keep_game_record(MemberId id, std::string record)
{
    const auto kept = original::buck_rogers_record_of(record);
    if (!kept)
    {
        throw std::invalid_argument("Not a Buck Rogers record");
    }
    apply_record(edit(id), std::move(record), *kept);
}

void CampaignParty::keep_game_record_pair(MemberId first, std::string first_record, MemberId second,
                                          std::string second_record)
{
    auto &source = edit(first);
    auto &target = edit(second);
    const auto from = original::buck_rogers_record_of(first_record);
    const auto to = original::buck_rogers_record_of(second_record);
    if (first == second || !from || !to)
    {
        throw std::invalid_argument("A crew trade needs two distinct native records");
    }
    apply_record(source, std::move(first_record), *from);
    apply_record(target, std::move(second_record), *to);
}

PartyMember &CampaignParty::edit(MemberId id)
{
    return member_in(state_, id);
}

void CampaignParty::select(PartySlot slot)
{
    outside_combat();
    if (slot.index >= 8 || !state_.slots[slot.index])
    {
        throw std::runtime_error("Empty party position");
    }
    state_.selected_slot = slot;
}

MemberId CampaignParty::leader() const
{
    if (state_.leader &&
        std::find(state_.slots.begin(), state_.slots.end(), state_.leader) != state_.slots.end())
    {
        return state_.leader;
    }
    for (const auto id : state_.slots)
    {
        if (id)
        {
            return id;
        }
    }
    return 0;
}

namespace
{
void require_in_party(const PartyState &state, MemberId id)
{
    if (!id || std::ranges::find(state.slots, id) == state.slots.end())
    {
        throw std::runtime_error("Member is not in party");
    }
}
} // namespace

void CampaignParty::make_leader(MemberId id)
{
    require_in_party(state_, id);
    state_.leader = id;
}

void CampaignParty::set_quick(MemberId id, bool on)
{
    require_in_party(state_, id);
    edit(id).quick = on;
}

void CampaignParty::take_control()
{
    for (auto &member : state_.roster)
    {
        member.quick = false;
    }
}

void CampaignParty::set_quick_magic(bool on)
{
    state_.quick_magic = on;
}

void CampaignParty::lose(MemberId id)
{
    editable();
    auto &member = member_in(state_, id);
    // remove() refuses before changing anything, so the member is marked dead
    // only once it has left the party (Effective C++ Item 29).
    remove(id);
    member.vitals.hit_points = 0;
    member.vitals.dead = true;
}

MemberId CampaignParty::spokesman() const
{
    const auto conscious = [&](MemberId id)
    {
        const auto &vitals = member(id).vitals;
        return id && !vitals.dead && vitals.hit_points > 0;
    };
    if (const auto first = leader(); first && conscious(first))
    {
        return first;
    }
    for (const auto id : state_.slots)
    {
        if (id && conscious(id))
        {
            return id;
        }
    }
    return 0;
}

unsigned CampaignParty::player_characters_in(const PartyState &state)
{
    return static_cast<unsigned>(
        std::ranges::count_if(state.slots,
                              [&](MemberId id)
                              {
                                  return id && member_in(state, id).npc_source.empty();
                              }));
}

std::optional<unsigned> CampaignParty::free_position(bool npc) const
{
    if (!npc && npc_positions_ == NpcPositions::shared && player_characters_in(state_) >= 6)
    {
        return std::nullopt;
    }
    const auto free = std::ranges::find(state_.slots, MemberId{});
    return free == state_.slots.end()
               ? std::nullopt
               : std::optional<unsigned>{static_cast<unsigned>(free - state_.slots.begin())};
}

unsigned CampaignParty::make_last_position()
{
    const auto occupied = [&](unsigned slot)
    {
        return state_.slots[slot] != MemberId{};
    };
    unsigned after_everyone = 0;
    for (unsigned slot = 0; slot < 8; ++slot)
    {
        if (occupied(slot))
        {
            after_everyone = slot + 1;
        }
    }
    for (const unsigned npc_position : {6U, 7U})
    {
        if (npc_position >= after_everyone && !occupied(npc_position))
        {
            return npc_position;
        }
    }
    if (after_everyone < 8)
    {
        return after_everyone;
    }
    // The members after the last free position move up one, the selected
    // one keeping its selection.
    const auto selected_member = selected();
    auto gap = 7U;
    while (occupied(gap))
    {
        --gap;
    }
    std::shift_left(state_.slots.begin() + gap, state_.slots.end(), 1);
    state_.slots[7] = MemberId{};
    if (selected_member)
    {
        state_.selected_slot = PartySlot{static_cast<unsigned>(
            std::ranges::find(state_.slots, selected_member) - state_.slots.begin())};
    }
    return 7;
}

const char *CampaignParty::no_position_reason(bool npc) const
{
    const bool six_player_characters =
        npc_positions_ == NpcPositions::shared && player_characters_in(state_) >= 6;
    return !npc && six_player_characters ? "All six PC positions are occupied"
                                         : "All eight positions are occupied";
}

void CampaignParty::join(MemberId id, bool npc)
{
    if (std::find(state_.slots.begin(), state_.slots.end(), id) != state_.slots.end())
    {
        throw std::runtime_error("Already in party");
    }
    auto position = free_position(npc);
    if (!position)
    {
        throw std::runtime_error(no_position_reason(npc));
    }
    if (npc)
    {
        position = make_last_position();
    }
    match_campaign_calendar(member_in(state_, id), *rules_, state_.time_minutes);
    state_.slots[*position] = id;
    reconcile_wealth(state_);
    if (!selected())
    {
        state_.selected_slot = PartySlot{*position};
    }
}

void CampaignParty::require_party_admission(const rules::CharacterSheet &candidate) const
{
    std::array<const rules::CharacterSheet *, 8> occupied{};
    std::ranges::transform(state_.slots, occupied.begin(),
                           [&](MemberId id)
                           {
                               return id ? &member(id).character.sheet() : nullptr;
                           });
    if (original::ranger_party_full(candidate, occupied))
    {
        throw std::runtime_error("Too many rangers in party.");
    }
}

MemberId CampaignParty::add_pc(Character character, std::optional<rules::VitalState> saved)
{
    require_party_admission(character.sheet());
    return insert_pc(std::move(character), std::move(saved));
}

MemberId CampaignParty::insert_pc(Character character, std::optional<rules::VitalState> saved)
{
    editable();
    if (state_.roster.size() >= 128)
    {
        throw std::runtime_error("Roster is full");
    }
    if (!free_position(false))
    {
        throw std::runtime_error(no_position_reason(false));
    }
    const auto id = state_.next_id;
    auto hp = character.sheet().hit_points;
    // Curse's characters start with experience (the original rules' sheet says).
    const auto &original = character.sheet().original;
    const auto experience = original ? static_cast<unsigned>(original->experience) : 0U;
    // A Buck Rogers character keeps its record in its vitals from the start,
    // with the Hit Points its record has.
    std::string record = original ? original->game_record : std::string{};
    if (const auto kept = opengold::original::buck_rogers_record_of(record))
    {
        hp = kept->creature.hit_points;
    }
    if (saved)
    {
        rules_->validate_character_state(character.sheet(), *saved);
    }
    if (original && record.empty())
    {
        record = original->starting_resources;
    }
    auto vitals = saved ? std::move(*saved) : rules::VitalState{hp, false, std::move(record)};
    state_.roster.push_back({id, std::move(character), {}, std::move(vitals)});
    state_.roster.back().experience = experience;
    ++state_.next_id;
    join(id, false);
    return id;
}

MemberId CampaignParty::bring_across(const PartyMember &from, const ItemConversion &convert_item,
                                     std::optional<BroughtMoney> own_money,
                                     ConvertedItems converted, TransferRoster roster)
{
    const auto id = take_in(from, convert_item, converted, {}, roster);
    if (own_money)
    {
        add_coins(Coin::platinum, own_money->platinum, id);
        add_coins(Coin::gems, own_money->gems, id);
        add_coins(Coin::jewelry, own_money->jewelry, id);
        add_coins(Coin::copper, own_money->copper, id);
        add_coins(Coin::silver, own_money->silver, id);
        add_coins(Coin::electrum, own_money->electrum, id);
        add_coins(Coin::gold, own_money->gold, id);
        return id;
    }
    add_coins(Coin::platinum,
              static_cast<std::uint32_t>(member(id).character.sheet().original
                                             ? member(id).character.sheet().original->platinum
                                             : 0),
              id);
    return id;
}

MemberId CampaignParty::bring_npc_across(const PartyMember &from, std::string_view from_game,
                                         const ItemConversion &convert_item,
                                         ConvertedItems converted, TransferRoster roster)
{
    if (from.npc_source.empty())
    {
        throw std::invalid_argument("Only an NPC comes across into an NPC position");
    }
    auto source = "from:" + std::string(from_game) + ":" + from.npc_source;
    if (std::ranges::find(state_.roster, source, &PartyMember::npc_source) != state_.roster.end())
    {
        throw std::runtime_error("This NPC is already with the party");
    }
    return take_in(from, convert_item, converted, std::move(source), roster);
}

MemberId CampaignParty::take_in(const PartyMember &from, const ItemConversion &convert_item,
                                ConvertedItems converted, std::string npc_source,
                                TransferRoster roster)
{
    const auto draft = character_rules()->imported_draft(from.character.sheet(), from.experience);
    if (!draft)
    {
        throw std::runtime_error("These rules take in no character from another game");
    }
    Character converted_character(*character_rules(), *draft, from.character.appearance());
    const auto converted_state =
        rules_->imported_state(from.character.sheet(), from.vitals, converted_character.sheet());
    if (converted_state)
    {
        rules_->validate_character_state(converted_character.sheet(), *converted_state);
    }
    const auto experience =
        converted_character.sheet().original
            ? static_cast<unsigned>(converted_character.sheet().original->experience)
            : 0U;
    if (roster == TransferRoster::individual)
    {
        require_party_admission(converted_character.sheet());
    }
    const auto id = npc_source.empty() ? insert_pc(std::move(converted_character), {})
                                       : recruit(std::move(npc_source),
                                                 std::move(converted_character), from.morale);
    // An NPC joins with its own experience, which recruiting leaves out.
    edit(id).experience = experience;
    if (converted_state)
    {
        edit(id).vitals = *converted_state;
    }
    if (converted == ConvertedItems::left_behind)
    {
        return id;
    }
    for (const auto &item : from.character.inventory().items())
    {
        const auto source = from.item_sources.find(item.id);
        if (source == from.item_sources.end())
        {
            continue;
        }
        const auto taken = convert_item ? convert_item(source->second) : source->second;
        if (!taken)
        {
            continue;
        }
        const auto before = member(id).character.inventory().items().size();
        take_item(id, *taken);
        const auto &now = member(id).character.inventory().items();
        const bool stays_readied =
            !convert_item || converted == ConvertedItems::readied_as_they_were;
        if (now.size() > before && stays_readied &&
            std::ranges::find(from.equipped, item.id) != from.equipped.end())
        {
            // An item this game's rules will not ready with the others (its
            // hands full, its class refused) stays in the pack, as a new
            // character's starting gear does (outfit_original_character).
            try
            {
                (void)equip(id, now.back().id);
            }
            catch (const std::runtime_error &)
            {
            }
        }
    }
    return id;
}

bool CampaignParty::modifiable(MemberId id) const
{
    const auto &m = member(id);
    return m.npc_source.empty() &&
           character_rules()->modifiable(m.character.creation_data(), m.experience);
}

rules::CharacterDraft CampaignParty::modify_draft(MemberId id) const
{
    const auto &m = member(id);
    auto draft = m.character.creation_data();
    if (original::holds_buck_rogers_record(m.vitals.resources))
    {
        draft.rules_data = m.vitals.resources;
    }
    return draft;
}

void CampaignParty::modify(MemberId id, const rules::CharacterDraft &draft)
{
    editable();
    if (!modifiable(id))
    {
        throw std::runtime_error("This character can no longer be modified");
    }
    auto &m = edit(id);
    const auto &before = m.character.creation_data();
    if (draft.race != before.race || draft.gender != before.gender ||
        draft.character_class != before.character_class || draft.alignment != before.alignment)
    {
        throw std::invalid_argument("Modify changes only the scores, Hit Points and name");
    }
    // A Buck Rogers record carries the name too.
    auto named = character_rules()->renamed(draft, draft.name);
    auto changed = m.character.recreated(*character_rules(), *rules_, std::move(named));
    const auto &changed_data = changed.creation_data().rules_data;
    if (const auto record = original::buck_rogers_record_of(changed_data))
    {
        apply_record(m, changed_data, *record);
    }
    else
    {
        m.vitals.hit_points = changed.sheet().hit_points;
    }
    m.character = std::move(changed);
}

MemberId CampaignParty::recruit(std::string source, Character converted, unsigned morale,
                                std::optional<RecordedStanding> standing)
{
    editable();
    if (source.empty() || morale > 255)
    {
        throw std::runtime_error("NPC conversion requires a source identity and byte morale");
    }
    const auto found = std::find_if(state_.roster.begin(), state_.roster.end(),
                                    [&](const auto &m)
                                    {
                                        return m.npc_source == source;
                                    });
    if (found != state_.roster.end())
    {
        // A script that adds an NPC who is with the party already changes
        // nothing.
        const auto id = found->id;
        if (std::ranges::find(state_.slots, id) == state_.slots.end())
        {
            join(id, true); // Scripted recruitment bypasses the Add Character menu.
        }
        return id;
    }
    if (state_.roster.size() >= 128)
    {
        throw std::runtime_error("Roster is full");
    }
    if (!has_room_for_npc())
    {
        throw std::runtime_error(no_position_reason(true));
    }
    (void)rules_->character_profile(converted.sheet(),
                                    {}); // Reject unknown conversion before recruitment.
    const auto id = state_.next_id;
    const auto maximum = converted.sheet().hit_points;
    const auto hp = standing ? std::clamp(standing->hit_points, 0, maximum) : maximum;
    state_.roster.push_back({.id = id,
                             .character = std::move(converted),
                             .npc_source = std::move(source),
                             .vitals = {hp, false, {}},
                             .morale = morale,
                             .experience = standing ? standing->experience : 0});
    ++state_.next_id;
    join(id, true);
    return id;
}

bool CampaignParty::has_room_for_npc() const
{
    return free_position(true).has_value();
}

bool CampaignParty::has_room_for_player_character() const
{
    return free_position(false).has_value();
}

void CampaignParty::require_active(std::initializer_list<MemberId> ids) const
{
    for (const auto id : ids)
    {
        if (std::find(state_.slots.begin(), state_.slots.end(), id) == state_.slots.end())
        {
            throw std::runtime_error("Camp actions are for active members");
        }
    }
}

std::vector<rules::CampTarget> CampaignParty::camp_targets(PartyState &state)
{
    std::vector<rules::CampTarget> party;

    for (const auto id : state.slots)
    {
        if (id)
        {
            auto &m = member_in(state, id);
            party.push_back({m.character.sheet(), m.vitals, !m.npc_source.empty()});
        }
    }

    return party;
}

MemberId CampaignParty::create_simulacrum(MemberId caster, MemberId original,
                                          std::string_view action, std::string name)
{
    editable();
    if (state_.short_rest || state_.spell_rest || state_.training_rest)
    {
        throw std::runtime_error("Finish the rest's choices before casting Simulacrum");
    }
    require_active({caster, original});
    const auto actions = camp_actions(caster);
    if (!action.starts_with("simulacrum") || action == "simulacrum_repair" ||
        std::none_of(actions.begin(), actions.end(),
                     [&](const auto &a)
                     {
                         return a.id == action;
                     }))
    {
        throw std::runtime_error("That spell or feature cannot be used now");
    }
    if (state_.roster.size() >= 128)
    {
        throw std::runtime_error("Roster is full");
    }
    auto next = state_;
    // The caster's earlier simulacrum is destroyed.
    const auto source = "simulacrum:" + std::to_string(caster) + ":";
    for (auto &slot : next.slots)
    {
        if (slot && member_in(next, slot).npc_source.starts_with(source))
        {
            auto &old = member_in(next, slot);
            old.vitals.hit_points = 0;
            old.vitals.dead = true;
            if (next.leader == slot)
            {
                next.leader = 0;
            }
            slot = 0;
        }
    }
    const auto position = std::find(next.slots.begin() + 6, next.slots.end(), MemberId{});
    if (position == next.slots.end())
    {
        throw std::runtime_error("Both NPC positions are occupied");
    }
    // Copying oneself passes one state as both, as camp actions do.
    auto &wizard = member_in(next, caster);
    auto &copied = member_in(next, original);
    rules_->use_camp_action(wizard.character.sheet(), wizard.vitals, copied.character.sheet(),
                            caster == original ? wizard.vitals : copied.vitals, action,
                            next.random_state);
    // A copy of the creature, not of what it carries.
    auto copy = copied.character;
    copy.rename(std::move(name));
    copy.replace_inventory({});
    auto vitals = rules_->simulacrum_state(copy.sheet());
    const auto id = next.next_id++;
    next.roster.push_back({.id = id,
                           .character = std::move(copy),
                           .npc_source = source + std::to_string(id),
                           .vitals = std::move(vitals)});
    *position = id;
    if (!next.slots[next.selected_slot.index])
    {
        next.selected_slot = PartySlot{static_cast<unsigned>(position - next.slots.begin())};
    }
    // The casting takes twelve hours.
    elapse(next, std::chrono::hours{12});
    next.short_rest.reset();
    state_ = std::move(next);
    return id;
}

bool CampaignParty::is_simulacrum(MemberId id) const
{
    return made_by_simulacrum(member(id));
}

std::string CampaignParty::reincarnation_species() const
{
    auto dice = state_.random_state;
    return rules_->reincarnation_species(dice);
}

void CampaignParty::reincarnate(const rules::CharacterRules &creation, MemberId caster,
                                MemberId target, std::string_view action,
                                ReincarnationChoices choices, por::CharacterAppearance appearance)
{
    editable();
    if (state_.short_rest || state_.spell_rest || state_.training_rest)
    {
        throw std::runtime_error("Finish the rest's choices before casting Reincarnate");
    }
    require_active({caster, target});
    const auto actions = camp_actions(caster);
    if (!action.starts_with("reincarnate") || caster == target ||
        std::none_of(actions.begin(), actions.end(),
                     [&](const auto &a)
                     {
                         return a.id == action;
                     }))
    {
        throw std::runtime_error("That spell or feature cannot be used now");
    }
    auto next = state_;
    // Rolled first, so the body is the species reincarnation_species() read.
    const auto species = rules_->reincarnation_species(next.random_state);
    for (const auto &[group, picks] : choices.training)
    {
        if (!group.starts_with("species:" + species + ":") || group.ends_with(":kept"))
        {
            throw std::runtime_error("A choice that is not the new species'");
        }
    }
    for (const auto &[group, picks] : choices.initiate_spells)
    {
        if (!group.starts_with("feat:magic_initiate_"))
        {
            throw std::runtime_error("A spell choice that is not Magic Initiate's");
        }
    }
    auto &druid = member_in(next, caster);
    auto &body = member_in(next, target);
    const auto gold = rules_->camp_action_gold(body.character.sheet(), body.vitals, action);
    if (gold > gold_value(next.wealth, coin_rates()))
    {
        throw std::runtime_error("The party purse cannot pay the offering");
    }
    rules_->use_camp_action(druid.character.sheet(), druid.vitals, body.character.sheet(),
                            body.vitals, action, next.random_state);
    next.wealth = pay_gold(next.wealth, gold, coin_rates()).purse;
    reconcile_wealth(next);
    // The old species' traits and choices go; the rest of the character stays.
    auto draft = reincarnation_draft(body.character, species);
    draft.training.merge(choices.training);
    if (!choices.initiate_spells.empty())
    {
        if (!draft.spells)
        {
            draft.spells.emplace();
        }
        for (auto &[group, picks] : choices.initiate_spells)
        {
            if (!draft.spells->learning.emplace(group, std::move(picks)).second)
            {
                throw std::runtime_error("A spell choice the character already made");
            }
        }
    }
    const auto before = body.character.sheet();
    body.character = body.character.recreated(creation, *rules_, std::move(draft));
    body.character.appearance(std::move(appearance));
    const auto &after = body.character.sheet();
    body.vitals = rules_->fitted_state(before, body.vitals, after);
    rules_->set_hit_points(body.vitals, after, rules_->hit_point_maximum(after, body.vitals));
    validate(next, npc_positions_);
    state_ = std::move(next);
}

void CampaignParty::end_combat() noexcept
{
    combat_ = false;
    combat_gained_.clear();
    combat_items_.clear();
    for (auto &slot : state_.slots)
    {
        for (const auto &m : state_.roster)
        {
            if (slot && m.id == slot && m.vitals.dead && m.npc_source.starts_with("simulacrum:"))
            {
                if (state_.leader == slot)
                {
                    state_.leader = 0;
                }
                slot = 0;
            }
        }
    }
    if (state_.slots[state_.selected_slot.index])
    {
        return;
    }
    for (unsigned i = 0; i < 8; ++i)
    {
        if (state_.slots[i])
        {
            state_.selected_slot = PartySlot{i};
            return;
        }
    }
}

void CampaignParty::rejoin(MemberId id)
{
    editable();
    const auto &joining = member(id);
    require_party_admission(joining.character.sheet());
    join(id, !joining.npc_source.empty());
}

void CampaignParty::rename(MemberId id, std::string name)
{
    editable();
    edit(id).character.rename(std::move(name));
}

void CampaignParty::remove(MemberId id)
{
    editable();
    (void)member(id);
    auto it = std::find(state_.slots.begin(), state_.slots.end(), id);
    if (it == state_.slots.end())
    {
        throw std::runtime_error("Member is not in party");
    }
    *it = 0;
    edit(id).personal_wealth = {};
    reconcile_wealth(state_);
    if (state_.leader == id)
    {
        state_.leader = 0;
    }
    if (!selected())
    {
        for (unsigned i = 0; i < 8; ++i)
        {
            if (state_.slots[i])
            {
                state_.selected_slot = PartySlot{i};
                break;
            }
        }
    }
}

void CampaignParty::move_member(MemberId id, std::size_t place)
{
    editable();
    std::vector<unsigned> positions;
    std::vector<MemberId> order;
    for (unsigned i = 0; i < 8; ++i)
    {
        if (state_.slots[i])
        {
            positions.push_back(i);
            order.push_back(state_.slots[i]);
        }
    }
    const auto moved = std::find(order.begin(), order.end(), id);
    if (!id || moved == order.end())
    {
        throw std::runtime_error("Only a member of the party can be moved");
    }
    if (place >= order.size())
    {
        throw std::runtime_error("No such place in the party");
    }
    const auto selected_member = selected();
    order.erase(moved);
    order.insert(order.begin() + static_cast<std::ptrdiff_t>(place), id);
    for (std::size_t n = 0; n < positions.size(); ++n)
    {
        state_.slots[positions[n]] = order[n];
        if (order[n] == selected_member)
        {
            state_.selected_slot = PartySlot{positions[n]};
        }
    }
}

rules::RecoveryInfo CampaignParty::recovery_info(MemberId id) const
{
    const auto &who = member(id);
    return rules_->recovery_info(who.character.sheet(), who.vitals);
}

rules::CharacterProfile CampaignParty::profile(MemberId id) const
{
    const auto &m = member(id);
    return rules_->character_profile(m.character.sheet(), equipped_definitions(m));
}

rules::AbilityCheckModifier CampaignParty::ability_check(MemberId id, rules::Ability ability,
                                                         std::string_view skill) const
{
    const auto &m = member(id);
    return rules_->ability_check(m.character.sheet(), equipped_definitions(m), ability, skill);
}

std::vector<rules::EquipmentChoice> CampaignParty::equipment_choices(MemberId id,
                                                                     std::uint64_t item) const
{
    const auto &m = member(id);
    const auto selected = m.character.inventory().find(item);
    if (!selected)
    {
        throw std::runtime_error("Unknown item");
    }
    if (selected->get().quantity == 1 &&
        std::find(m.equipped.begin(), m.equipped.end(), item) != m.equipped.end())
    {
        return {};
    }
    auto keys = equipped_definitions(m);
    keys.push_back(selected->get().definition_id);
    return rules_->equipment_choices(m.character.sheet(), keys,
                                     static_cast<unsigned>(keys.size() - 1));
}

std::optional<rules::HazardAttackResult> CampaignParty::equip(MemberId id, std::uint64_t item,
                                                              rules::EquipmentOperation operation,
                                                              TakenPlace taken_place)
{
    if (operation == rules::EquipmentOperation::unequip)
    {
        throw std::runtime_error("Invalid equip operation");
    }
    // The original asks a weapon whom it is for once nothing else keeps it
    // from the hand (viewchar.pas, ToggleReadyItem).
    if (rules_->plays_original_records() && !equipment_outcome(id, item, operation, taken_place))
    {
        return std::nullopt;
    }
    if (auto burn = refuse_bound_weapon(id, item))
    {
        return burn;
    }
    const auto carried = member(id).character.inventory().find(item);
    const bool stones = carried && rules_->stones_wielder(carried->get().definition_id);
    change_equipment(id, item, operation, taken_place);
    if (stones && !member(id).vitals.dead)
    {
        turn_to_stone(id);
    }
    return std::nullopt;
}

std::optional<rules::HazardAttackResult> CampaignParty::refuse_bound_weapon(MemberId id,
                                                                            std::uint64_t item)
{
    editable();
    const auto &wielder = member(id);
    rules::HazardAttack burn;
    burn.damage_type = "force";
    if (refuses_wielder(wielder, item))
    {
        // Byte 61's high four bits are the damage, as Force (the user, 2026-10-22).
        burn.damage_bonus = wielder.item_sources.at(item).stored.effect_codes[1] >> 4;
    }
    else if (const auto carried = wielder.character.inventory().find(item))
    {
        const auto rebuff =
            rules_->wielder_rebuff(wielder.character.sheet(), wielder.vitals,
                                   equipped_definitions(wielder), carried->get().definition_id);
        if (!rebuff.refusal.empty())
        {
            throw std::runtime_error(std::string(rebuff.refusal));
        }
        if (!rebuff.burn)
        {
            return std::nullopt;
        }
        burn.damage_bonus = *rebuff.burn;
        burn.damage_type = "magic";
    }
    else
    {
        return std::nullopt;
    }
    burn.automatic = true;
    auto next = state_;
    auto &burned = member_in(next, id);
    rules::HazardAttackResult result;
    result.hit = true;
    // A member already down is not burned again; the sword still stays put.
    if (burned.vitals.hit_points > 0)
    {
        result = rules_->hazard_attack(burned.vitals, burned.character.sheet(),
                                       equipped_definitions(burned), burn, next.random_state);
    }
    state_ = std::move(next);
    return result;
}

void CampaignParty::ready_as_saved(MemberId id, std::uint64_t item)
{
    editable();
    change_equipment(id, item, rules::EquipmentOperation::equip);
}

void CampaignParty::unequip(MemberId id, std::uint64_t item)
{
    change_equipment(id, item, rules::EquipmentOperation::unequip);
}

void CampaignParty::save_equipment_set(MemberId id, unsigned slot)
{
    auto &member = edit(id);
    member.equipment_sets.at(slot) = member.equipped;
}

const std::vector<std::uint64_t> &CampaignParty::equipment_set(MemberId id, unsigned slot) const
{
    const auto &owner = member(id);
    const auto &set = owner.equipment_sets.at(slot);
    if (!set)
    {
        throw std::runtime_error("This equipment set has not been saved.");
    }
    for (const auto item : *set)
    {
        if (!owner.character.inventory().find(item))
        {
            throw std::runtime_error("This character no longer carries an item in that set.");
        }
    }
    return *set;
}

void CampaignParty::load_equipment_set(MemberId id, unsigned slot)
{
    editable();
    const auto wanted = equipment_set(id, slot);
    const auto equipped = member(id).equipped;
    if (std::ranges::is_permutation(equipped, wanted))
    {
        return;
    }
    // A set is one operation. Use the ordinary gear rules for each item and
    // put the party back if any of those changes is refused.
    auto before = state_;
    try
    {
        for (const auto item : equipped)
        {
            if (std::ranges::find(wanted, item) == wanted.end())
            {
                unequip(id, item);
            }
        }
        for (const auto item : wanted)
        {
            if (std::ranges::find(equipped, item) == equipped.end())
            {
                if (equip(id, item))
                {
                    throw std::runtime_error("A weapon in this set refuses this character.");
                }
            }
        }
        if (!std::ranges::is_permutation(member(id).equipped, wanted))
        {
            throw std::runtime_error("The entire equipment set cannot be readied.");
        }
    }
    catch (...)
    {
        state_ = std::move(before);
        throw;
    }
}

std::optional<std::string> CampaignParty::equipment_refusal(MemberId id, std::uint64_t item,
                                                            rules::EquipmentOperation operation,
                                                            TakenPlace taken_place) const
{
    try
    {
        (void)equipment_outcome(id, item, operation, taken_place);
        return std::nullopt;
    }
    catch (const std::exception &refusal)
    {
        return refusal.what();
    }
}

std::vector<std::uint64_t> CampaignParty::swapped_out(MemberId id, std::uint64_t item) const
{
    const auto &m = member(id);
    const auto chosen = m.character.inventory().find(item);
    if (!chosen)
    {
        return {};
    }
    std::vector<std::string> readied;
    for (const auto worn : m.equipped)
    {
        readied.push_back(m.character.inventory().find(worn)->get().definition_id);
    }
    std::vector<std::uint64_t> out;
    for (const auto at :
         rules_->readied_in_the_way(m.character.sheet(), readied, chosen->get().definition_id))
    {
        if (at >= m.equipped.size())
        {
            return {};
        }
        if (const auto refusal =
                equipment_refusal(id, m.equipped[at], rules::EquipmentOperation::unequip))
        {
            throw std::runtime_error(*refusal);
        }
        out.push_back(m.equipped[at]);
    }
    return out;
}

std::optional<CampaignParty::EquipmentOutcome>
CampaignParty::equipment_outcome(MemberId id, std::uint64_t item,
                                 rules::EquipmentOperation operation, TakenPlace taken_place) const
{
    editable();
    const auto &before = member(id);
    auto candidates = before.equipped;
    const auto found = std::find(candidates.begin(), candidates.end(), item);
    if (operation == rules::EquipmentOperation::equip && found != candidates.end())
    {
        return std::nullopt;
    }
    if (operation == rules::EquipmentOperation::unequip && found == candidates.end())
    {
        return std::nullopt;
    }
    if (operation == rules::EquipmentOperation::equip && taken_place == TakenPlace::swap)
    {
        for (const auto out : swapped_out(id, item))
        {
            std::erase(candidates, out);
        }
    }
    const unsigned selected = operation != rules::EquipmentOperation::unequip
                                  ? static_cast<unsigned>(candidates.size())
                                  : static_cast<unsigned>(found - candidates.begin());
    if (operation != rules::EquipmentOperation::unequip)
    {
        candidates.push_back(item);
    }
    std::vector<std::string> keys;
    for (auto candidate_id : candidates)
    {
        const auto entry = before.character.inventory().find(candidate_id);
        if (!entry)
        {
            throw std::runtime_error("Unknown item");
        }
        keys.push_back(entry->get().definition_id);
    }
    const auto plan = rules_->equipment_change(before.character.sheet(), keys, selected, operation);
    EquipmentOutcome outcome{{}, before.character.inventory(), before.item_sources, false};
    if (plan.separate_selected_unit)
    {
        const auto unit = outcome.inventory.find(item)->get();
        if (unit.quantity > 1)
        {
            outcome.inventory_changed = true;
            outcome.inventory.remove(item, 1);
            candidates[selected] = outcome.inventory.add({.definition_id = unit.definition_id,
                                                          .name = unit.name,
                                                          .quantity = 1,
                                                          .original_type = unit.original_type});
            if (const auto source = outcome.sources.find(item); source != outcome.sources.end())
            {
                outcome.sources.emplace(candidates[selected], source->second);
            }
        }
    }
    outcome.equipped.reserve(plan.indices.size());
    for (auto index : plan.indices)
    {
        if (index >= candidates.size() ||
            std::find(outcome.equipped.begin(), outcome.equipped.end(), candidates[index]) !=
                outcome.equipped.end())
        {
            throw std::runtime_error("Invalid equipment result from rules module");
        }
        outcome.equipped.push_back(candidates[index]);
    }
    // A cursed item cannot be put down until Remove Curse is cast on its
    // wielder (MAGIC-1).
    for (const auto worn : before.equipped)
    {
        const auto &definition = before.character.inventory().find(worn)->get().definition_id;
        if (std::find(outcome.equipped.begin(), outcome.equipped.end(), worn) ==
                outcome.equipped.end() &&
            rules::parse_item_key(definition).power == rules::ItemPower::cursed)
        {
            throw std::runtime_error("This item is cursed. It cannot be unequipped until Remove "
                                     "Curse is cast on its wielder.");
        }
    }
    return outcome;
}

void CampaignParty::change_equipment(MemberId id, std::uint64_t item,
                                     rules::EquipmentOperation operation, TakenPlace taken_place)
{
    auto outcome = equipment_outcome(id, item, operation, taken_place);
    if (!outcome)
    {
        return;
    }
    const auto gear_before = equipped_definitions(member(id));
    auto &target = edit(id);
    if (outcome->inventory_changed)
    {
        target.character.replace_inventory(std::move(outcome->inventory));
        target.item_sources = std::move(outcome->sources);
    }
    target.equipped = std::move(outcome->equipped);
    forget_spells_lost_with_gear(target, gear_before);
}

void CampaignParty::forget_spells_past_worn_slots(bool on)
{
    rules_->forget_spells_past_worn_slots(on);
}

void CampaignParty::gifts_raise_npc_morale(bool on) noexcept
{
    gifts_raise_npc_morale_ = on;
}

void CampaignParty::forget_spells_lost_with_gear(PartyMember &member,
                                                 const std::vector<std::string> &gear_before) const
{
    member.character.apply_gear_hit_points(*rules_, &member.vitals, gear_before,
                                           equipped_definitions(member));
    rules_->forget_spells_lost_with_gear(member.vitals, member.character.sheet(), gear_before,
                                         equipped_definitions(member));
}

rules::EquipmentInfo CampaignParty::equipment_info(MemberId id, std::uint64_t item) const
{
    const auto found = member(id).character.inventory().find(item);
    if (!found)
    {
        throw std::runtime_error("Unknown item");
    }
    return rules_->equipment_info(found->get().definition_id);
}

void CampaignParty::set_gear_preference(MemberId id, GearPreference preference)
{
    edit(id).gear_preference = preference;
}

void CampaignParty::set_appearance(MemberId id, por::CharacterAppearance appearance)
{
    edit(id).character.appearance(std::move(appearance));
}

rules::GearRating CampaignParty::known_gear_rating(const PartyMember &m) const
{
    return rules_->gear_rating(m.character.sheet(), known_definitions(m), rated_armor_class);
}

std::vector<CampaignParty::EquipmentPlan>
CampaignParty::equipment_plans(const PartyMember &m, std::uint64_t item,
                               UnidentifiedMagic unidentified) const
{
    using rules::EquipmentOperation;
    using rules::EquipmentSlot;
    const auto rebuffed = [&](std::string_view definition)
    {
        const auto rebuff = rules_->wielder_rebuff(m.character.sheet(), m.vitals,
                                                   equipped_definitions(m), definition);
        return rebuff.burn || !rebuff.refusal.empty();
    };
    // Whether auto-equip may put this item on at all.
    const auto may_equip = [&](std::uint64_t id)
    {
        const auto &entry = m.character.inventory().find(id)->get();
        const auto known = rules::parse_item_key(rules_definition(m, entry));
        const auto info = rules_->equipment_info(entry.definition_id);
        const bool gear = (info.slot == EquipmentSlot::weapon && !info.ranged) ||
                          info.slot == EquipmentSlot::armor || info.slot == EquipmentSlot::shield ||
                          info.slot == EquipmentSlot::worn;
        const bool refused = known.unidentified
                                 ? unidentified == UnidentifiedMagic::skip
                                 : rules_->cursed_item(entry.definition_id) ||
                                       refuses_wielder(m, id) || rebuffed(entry.definition_id);
        return gear && !refused && rules_->suits(m.character.sheet(), entry.definition_id);
    };
    if (!m.character.inventory().find(item) || !may_equip(item) ||
        std::find(m.equipped.begin(), m.equipped.end(), item) != m.equipped.end())
    {
        return {};
    }
    const auto slot_of = [&](std::uint64_t id)
    {
        return rules_->equipment_info(m.character.inventory().find(id)->get().definition_id);
    };
    std::vector<std::uint64_t> weapons, shields, armor, worn;
    for (const auto id : m.equipped)
    {
        switch (slot_of(id).slot)
        {
        case EquipmentSlot::weapon:
            weapons.push_back(id);
            break;
        case EquipmentSlot::shield:
            shields.push_back(id);
            break;
        case EquipmentSlot::armor:
            armor.push_back(id);
            break;
        case EquipmentSlot::worn:
            worn.push_back(id);
            break;
        default:
            break;
        }
    }
    const auto taking_off = [](const std::vector<std::uint64_t> &ids)
    {
        EquipmentPlan plan;
        for (const auto id : ids)
        {
            plan.emplace_back(id, EquipmentOperation::unequip);
        }
        return plan;
    };
    const auto then = [](EquipmentPlan plan, std::uint64_t id, EquipmentOperation operation)
    {
        plan.emplace_back(id, operation);
        return plan;
    };
    const auto gained = slot_of(item);
    std::vector<EquipmentPlan> plans;
    if (gained.slot == EquipmentSlot::worn)
    {
        // In a free place first; or in place of a worn item. The rules refuse
        // a plan that leaves too many rings, or two of another kind.
        plans.push_back({{item, EquipmentOperation::equip}});
        for (const auto id : worn)
        {
            plans.push_back({{id, EquipmentOperation::unequip}, {item, EquipmentOperation::equip}});
        }
    }
    else if (gained.slot == EquipmentSlot::armor)
    {
        plans.push_back(then(taking_off(armor), item, EquipmentOperation::equip));
    }
    else if (gained.slot == EquipmentSlot::shield)
    {
        const auto off_shield = taking_off(shields);
        const bool two_handed = std::any_of(weapons.begin(), weapons.end(),
                                            [&](std::uint64_t id)
                                            {
                                                return slot_of(id).hands == 2;
                                            });
        if (two_handed)
        {
            // The two-handed weapon goes to the pack, and a one-handed one the
            // member carries may take its place.
            auto plan = off_shield;
            for (const auto id : weapons)
            {
                plan.emplace_back(id, EquipmentOperation::unequip);
            }
            plan.emplace_back(item, EquipmentOperation::equip);
            plans.push_back(plan);
            for (const auto &carried : m.character.inventory().items())
            {
                const auto info = rules_->equipment_info(carried.definition_id);
                if (info.slot == EquipmentSlot::weapon && info.hands == 1 && !info.ranged &&
                    std::find(m.equipped.begin(), m.equipped.end(), carried.id) ==
                        m.equipped.end() &&
                    may_equip(carried.id))
                {
                    plans.push_back(then(plan, carried.id, EquipmentOperation::equip));
                }
            }
        }
        else if (weapons.size() == 2)
        {
            // Either weapon makes room for the shield.
            for (const auto id : weapons)
            {
                plans.push_back(then(then(off_shield, id, EquipmentOperation::unequip), item,
                                     EquipmentOperation::equip));
            }
        }
        else
        {
            plans.push_back(then(off_shield, item, EquipmentOperation::equip));
        }
    }
    else if (gained.hands == 2)
    {
        plans.push_back(then(taking_off(shields), item, EquipmentOperation::equip));
    }
    else
    {
        // In place of every weapon held; with both hands on it, a Versatile
        // weapon, when the shield goes to the pack; or beside, or in place
        // of, either weapon held.
        plans.push_back({{item, EquipmentOperation::equip}});
        if (!shields.empty())
        {
            plans.push_back(then(taking_off(shields), item, EquipmentOperation::equip));
        }
        const bool one_handed = std::all_of(weapons.begin(), weapons.end(),
                                            [&](std::uint64_t id)
                                            {
                                                return slot_of(id).hands == 1;
                                            });
        if (shields.empty() && !weapons.empty() && one_handed)
        {
            plans.push_back({{item, EquipmentOperation::equip_main}});
            plans.push_back({{item, EquipmentOperation::equip_other}});
        }
    }
    return plans;
}

std::optional<GearChange> CampaignParty::auto_equip(MemberId id, std::uint64_t item,
                                                    UnidentifiedMagic unidentified)
{
    editable();
    if (member(id).vitals.dead)
    {
        return std::nullopt;
    }
    const auto plans = equipment_plans(member(id), item, unidentified);
    const auto count_weapons = [&](const PartyMember &m)
    {
        return std::count_if(
            m.equipped.begin(), m.equipped.end(),
            [&](std::uint64_t worn)
            {
                return rules_
                           ->equipment_info(m.character.inventory().find(worn)->get().definition_id)
                           .slot == rules::EquipmentSlot::weapon;
            });
    };
    const auto preference = member(id).gear_preference;
    const auto armed = count_weapons(member(id)) > 0;
    const auto worn_item =
        rules_->equipment_info(member(id).character.inventory().find(item)->get().definition_id)
            .slot == rules::EquipmentSlot::worn;
    const auto current = known_gear_rating(member(id));
    auto best = current;
    std::optional<std::size_t> chosen;
    // Each plan is tried on the party itself and the party put back after.
    const auto before = state_;
    for (std::size_t n = 0; n < plans.size(); ++n)
    {
        try
        {
            for (const auto &[step, operation] : plans[n])
            {
                change_equipment(id, step, operation);
            }
            const auto &trial = member(id);
            // A member who held a weapon keeps one.
            if (!armed || count_weapons(trial) > 0)
            {
                const auto rating = known_gear_rating(trial);
                // A worn item in a free place goes on unless it makes the gear
                // worse: a Ring of Fire Resistance helps in ways the rating
                // does not measure.
                const bool free_place = worn_item && n == 0;
                if (better_gear(rating, best, preference) ||
                    (free_place && !better_gear(current, rating, preference)))
                {
                    best = rating;
                    chosen = n;
                }
            }
        }
        catch (const std::runtime_error &)
        {
            // The rules refuse this plan (a cursed item cannot come off).
        }
        state_ = before;
    }
    if (!chosen)
    {
        return std::nullopt;
    }
    const auto name_of = [&](std::uint64_t worn)
    {
        return member(id).character.inventory().find(worn)->get().name;
    };
    GearChange change{.member = id, .name = member(id).character.creation_data().name};
    // An unidentified alignment-bound sword burns its taker and stays put.
    if (auto burn = refuse_bound_weapon(id, item))
    {
        change.burned_by = name_of(item);
        change.burn_damage = burn->damage;
        return change;
    }
    for (const auto &[step, operation] : plans[*chosen])
    {
        change_equipment(id, step, operation);
    }
    const auto worn_before = member_in(before, id).equipped;
    const auto &worn_after = member(id).equipped;
    const auto wears = [](const std::vector<std::uint64_t> &worn, std::uint64_t one)
    {
        return std::find(worn.begin(), worn.end(), one) != worn.end();
    };
    // The gained item first: a stack's unit taken up has an id of its own.
    for (const auto worn : worn_after)
    {
        if (!wears(worn_before, worn))
        {
            const bool gained = name_of(worn) == name_of(item);
            change.equipped.insert(gained ? change.equipped.begin() : change.equipped.end(),
                                   name_of(worn));
        }
    }
    for (const auto worn : worn_before)
    {
        if (!wears(worn_after, worn))
        {
            change.unequipped.push_back(name_of(worn));
        }
    }
    return change;
}

namespace
{
constexpr unsigned pack_records = 16, stack_limit = 255;

bool shop_joins_stacks(GoldBoxGame game)
{
    return game == GoldBoxGame::pools_of_darkness ||
           game == GoldBoxGame::treasures_of_the_savage_frontier ||
           game == GoldBoxGame::death_knights_of_krynn ||
           game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures;
}

// The native CannotCarryItem compares the magic bytes on admission. JoinItem
// tests the candidate's charge count, and preserves the selected item's other bytes.
bool same_stack(const por::ItemRecord &a, const por::ItemRecord &b, bool exact = false)
{
    return a.name_components == b.name_components && a.type == b.type &&
           a.magic_bonus == b.magic_bonus && a.save_bonus == b.save_bonus &&
           a.cursed_raw == b.cursed_raw && a.weight == b.weight &&
           (!exact ||
            (a.effect_codes == b.effect_codes && a.hidden_name_words == b.hidden_name_words));
}

void set_stack_size(PartyMember &holder, Inventory &inventory, std::uint64_t id, unsigned count)
{
    auto &stored = holder.item_sources.at(id).stored;
    stored.stack_size = static_cast<std::uint8_t>(count);
    stored.raw[57] = stored.stack_size;
    inventory.set_quantity(id, count);
}

enum class StackJoin
{
    acquisition,
    dart_purchase,
    manual,
    manual_srd,
};

void join_pack_stacks(PartyMember &holder, Inventory &inventory, std::uint64_t selected,
                      GoldBoxGame game, StackJoin mode)
{
    const bool match_identification = game == GoldBoxGame::pools_of_darkness ||
                                      game == GoldBoxGame::treasures_of_the_savage_frontier ||
                                      game == GoldBoxGame::dark_queen_of_krynn ||
                                      game == GoldBoxGame::unlimited_adventures;
    const auto dest = holder.item_sources.at(selected).stored;
    const auto selected_item = inventory.find(selected)->get();
    const bool manual = mode == StackJoin::manual || mode == StackJoin::manual_srd;
    const bool exact = mode != StackJoin::acquisition;
    auto kept = selected;
    unsigned count = selected_item.quantity;
    // Keep the selected record out of the candidate list even when another
    // stack becomes the destination after filling the selected one.
    const std::vector<InventoryItem> entries(inventory.items().begin(), inventory.items().end());
    for (const auto &entry : entries)
    {
        const auto candidate = holder.item_sources.find(entry.id);
        if (entry.id == selected || candidate == holder.item_sources.end())
        {
            continue;
        }
        const auto &source = candidate->second;
        const bool different_srd_item =
            mode == StackJoin::manual_srd && (entry.definition_id != selected_item.definition_id ||
                                              entry.name != selected_item.name);
        if (different_srd_item ||
            (manual && (std::ranges::find(holder.equipped, entry.id) != holder.equipped.end() ||
                        !source.bundle_scrolls.empty())) ||
            (mode != StackJoin::dart_purchase && source.stored.stack_size == 0 &&
             !(manual && is_dart(source, game))) ||
            source.stored.effect_codes[0] >= 2 || !same_stack(source.stored, dest, exact) ||
            (match_identification && source.stored.hidden_name_words != dest.hidden_name_words))
        {
            continue;
        }
        if (count + entry.quantity <= stack_limit)
        {
            count += entry.quantity;
            inventory.remove(entry.id, entry.quantity);
            holder.item_sources.erase(candidate);
            std::erase(holder.equipped, entry.id);
        }
        else
        {
            set_stack_size(holder, inventory, kept, stack_limit);
            count = entry.quantity - (stack_limit - count);
            kept = entry.id;
        }
    }
    set_stack_size(holder, inventory, kept, count);
}

} // namespace

ShopCurrency CampaignParty::shop_currency() const
{
    const auto game = original::game_of(identity());
    if (krynn_game(game))
    {
        return ShopCurrency::steel;
    }
    return game == GoldBoxGame::pools_of_darkness ||
                   game == GoldBoxGame::treasures_of_the_savage_frontier ||
                   game == GoldBoxGame::unlimited_adventures
               ? ShopCurrency::platinum
               : ShopCurrency::gold;
}

CoinRates CampaignParty::shop_rates() const
{
    auto rates = coin_rates();
    rates.price_coin = static_cast<std::size_t>(
        shop_currency() == ShopCurrency::gold ? Coin::gold : Coin::platinum);
    return rates;
}

std::uint64_t CampaignParty::shop_balance() const
{
    return gold_value(state_.wealth, coin_rates());
}

unsigned CampaignParty::identification_fee() const
{
    const auto game = original::game_of(identity());
    const auto currency = shop_currency();
    const auto fee =
        currency == ShopCurrency::platinum || game == GoldBoxGame::dark_queen_of_krynn ? 20U
        : currency == ShopCurrency::steel || game == GoldBoxGame::secret_of_the_silver_blades
            ? 100U
            : 200U;
    const auto rates = coin_rates();
    return static_cast<unsigned>(
        whole_coins(fee * rates.worth[shop_rates().price_coin], rates.worth[rates.price_coin]));
}

void CampaignParty::purchase(MemberId id, const por::Equipment &item)
{
    const auto rates = coin_rates();
    const auto price = whole_coins(item.stored.value * rates.worth[shop_rates().price_coin],
                                   rates.worth[rates.price_coin]);
    purchase(id, item, price);
}

void CampaignParty::purchase(MemberId id, const por::Equipment &item, std::uint64_t price)
{
    editable();
    if (shop_balance() < price)
    {
        throw std::runtime_error("Not enough money");
    }
    const auto paid = pay_gold(state_.wealth, price, coin_rates()).purse;
    take_item(id, item, ItemAcquisition::purchase);
    state_.wealth = paid;
    reconcile_wealth(state_);
}

void CampaignParty::take_item(MemberId id, const por::Equipment &item, ItemAcquisition acquisition)
{
    editable();
    take_into(state_, id, item, acquisition);
}

void CampaignParty::take_into(PartyState &state, MemberId id, const por::Equipment &item,
                              ItemAcquisition acquisition) const
{
    const auto game = this->game();
    if (original_item::excludes_ammunition(game, item.stored, rules_->plays_original_records()))
    {
        if (acquisition == ItemAcquisition::native_import)
        {
            return;
        }
        throw std::runtime_error("This ammunition is no longer used");
    }
    const bool original_pack = rules_->plays_original_records() && !is_buck_rogers(game);
    if (!item.bundle_scrolls.empty() &&
        (item.stored.type != 73 || item.bundle_scrolls.size() != item.stored.stack_size ||
         std::ranges::any_of(item.bundle_scrolls,
                             [](const auto &child)
                             {
                                 return child.stored.type != 39 && child.stored.type != 40;
                             })))
    {
        throw std::runtime_error("Invalid scroll bundle");
    }
    const bool purchase = acquisition == ItemAcquisition::purchase;
    const bool darts = purchase && item.stored.effect_codes[0] < 2 && is_dart(item, game);
    const bool native_join = original_pack &&
                             (purchase || acquisition == ItemAcquisition::shop_or_loot) &&
                             item.stored.stack_size && shop_joins_stacks(game);
    auto &member = member_in(state, id);
    std::optional<std::uint64_t> existing_darts;
    if (darts)
    {
        for (const auto &entry : member.character.inventory().items())
        {
            const auto source = member.item_sources.find(entry.id);
            if (source != member.item_sources.end() &&
                same_stack(source->second.stored, item.stored, true) &&
                (!existing_darts ||
                 std::ranges::find(member.equipped, entry.id) != member.equipped.end()))
            {
                existing_darts = entry.id;
            }
        }
    }
    if (original_pack && acquisition != ItemAcquisition::native_import &&
        member.character.inventory().items().size() >= pack_records)
    {
        const bool duplicate =
            darts
                ? existing_darts.has_value()
                : native_join && std::ranges::any_of(member.item_sources,
                                                     [&](const auto &source)
                                                     {
                                                         const auto &record = source.second.stored;
                                                         return record.effect_codes[0] < 2 &&
                                                                record.effect_codes ==
                                                                    item.stored.effect_codes &&
                                                                same_stack(record, item.stored);
                                                     });
        if (!duplicate)
        {
            throw std::runtime_error("Inventory is full");
        }
    }
    if (native_join && item.stored.type == 0x49 &&
        (game == GoldBoxGame::dark_queen_of_krynn || game == GoldBoxGame::unlimited_adventures))
    {
        unsigned scrolls = item.stored.stack_size;
        for (const auto owner : state.slots)
        {
            if (owner)
            {
                for (const auto &[key, source] : member_in(state, owner).item_sources)
                {
                    if (source.stored.type == 0x49)
                    {
                        scrolls += source.stored.stack_size;
                    }
                }
            }
        }
        if (scrolls > (game == GoldBoxGame::dark_queen_of_krynn ? 0U : 120U))
        {
            throw std::runtime_error("Too many bundles");
        }
    }
    const auto weight = entry_weight(*rules_, item_definition(*rules_, item, this->game()),
                                     carried_quantity(*rules_, item, this->game()), &item);
    if (acquisition != ItemAcquisition::native_import &&
        std::uint64_t{carried_weight(member)} + weight > carrying_capacity(id) * 100u)
    {
        throw std::runtime_error("Too heavy to carry");
    }
    auto holder = member;
    auto inventory = holder.character.inventory();
    const auto key = inventory.add({.definition_id = item_definition(*rules_, item, this->game()),
                                    .name = item.label(),
                                    .quantity = carried_quantity(*rules_, item, this->game()),
                                    .original_type = item.stored.type});
    holder.item_sources.emplace(key, item);
    if (native_join || existing_darts)
    {
        join_pack_stacks(holder, inventory, existing_darts.value_or(key), game,
                         darts ? StackJoin::dart_purchase : StackJoin::acquisition);
    }
    holder.character.replace_inventory(std::move(inventory));
    member = std::move(holder);
}

unsigned CampaignParty::inventory_item_weight(const PartyMember &member, const InventoryItem &item,
                                              std::optional<unsigned> remaining) const
{
    const auto source = member.item_sources.find(item.id);
    return entry_weight(*rules_, item.definition_id, remaining.value_or(item.quantity),
                        source == member.item_sources.end() ? nullptr : &source->second);
}

unsigned CampaignParty::carried_weight(MemberId id) const
{
    return carried_weight(member(id));
}

rules::InventoryLoad CampaignParty::inventory_load(MemberId id,
                                                   const rules::CombatantView *combatant) const
{
    const auto &m = member(id);
    const auto record = game_record(id);
    const auto live_record = combatant && !combatant->persistent.resources.empty()
                                 ? std::string_view(combatant->persistent.resources)
                                 : std::string_view(record);
    return rules_->inventory_load(m.character.sheet(), equipped_definitions(m, combatant),
                                  carried_weight(m, combatant), live_record);
}

unsigned CampaignParty::carried_weight(const PartyMember &m,
                                       const rules::CombatantView *combatant) const
{
    if (combatant && combatant->equipment_destroyed)
    {
        return 0;
    }
    const auto &worn =
        combatant && combatant->readied_items ? *combatant->readied_items : m.equipped;
    std::uint64_t total = 0, readied = 0;
    bool bag = false;
    const bool pool = rules_->plays_original_records() &&
                      original::game_of(rules_->identity()) == GoldBoxGame::pool_of_radiance;
    for (const auto &item : m.character.inventory().items())
    {
        const auto source = m.item_sources.find(item.id);
        const auto remaining = combatant ? combatant->remaining_item_uses(item.id) : std::nullopt;
        if (remaining == 0u)
        {
            continue;
        }
        const auto weight = inventory_item_weight(m, item, remaining);
        total += weight;
        if (pool && std::ranges::find(worn, item.id) != worn.end())
        {
            readied += weight;
            bag = bag || (source != m.item_sources.end() &&
                          source->second.stored.name_components[0] == original::holding_word);
        }
    }
    if (bag)
    {
        // Original records weigh in coins, ten hundredths of a pound each.
        total = original::bag_of_holding_load(total / 10, readied / 10) * 10;
    }
    return static_cast<unsigned>(
        std::min<std::uint64_t>(total, std::numeric_limits<unsigned>::max()));
}

unsigned CampaignParty::carrying_capacity(MemberId id) const
{
    return rules_->carrying_capacity_pounds(member(id).character.sheet());
}

bool CampaignParty::can_use(MemberId id, const por::Equipment &item) const
{
    return rules_->can_use_item(member(id).character.sheet(),
                                rules_key(item_definition(*rules_, item, game()), item));
}

CampaignParty::GearInPlace CampaignParty::gear_in_place(const PartyMember &m,
                                                        const por::Equipment &item) const
{
    return gear_in_place(m, rules_key(item_definition(*rules_, item, game()), item));
}

CampaignParty::GearInPlace CampaignParty::gear_in_place(const PartyMember &m, std::string key) const
{
    using rules::EquipmentSlot;
    GearInPlace result{.key = std::move(key)};
    if (const auto parsed = rules::parse_item_key(result.key); parsed.unidentified)
    {
        result.key = std::string(parsed.base);
    }
    const auto info = rules_->equipment_info(result.key);
    result.slot = info.slot;
    if (info.slot != EquipmentSlot::weapon && info.slot != EquipmentSlot::armor &&
        info.slot != EquipmentSlot::shield)
    {
        return result;
    }
    result.gear = known_definitions(m);
    std::erase_if(result.gear,
                  [&](const std::string &definition)
                  {
                      const auto worn = rules_->equipment_info(definition).slot;
                      switch (info.slot)
                      {
                      case EquipmentSlot::weapon:
                          return worn == EquipmentSlot::weapon ||
                                 (info.hands == 2 && worn == EquipmentSlot::shield);
                      case EquipmentSlot::shield:
                          // The weapons whose hand it takes add nothing to
                          // Armor Class.
                          return worn == EquipmentSlot::shield || worn == EquipmentSlot::weapon;
                      default:
                          return worn == info.slot;
                      }
                  });
    result.gear.push_back(result.key);
    return result;
}

std::vector<std::string> CampaignParty::readied_gear(MemberId id) const
{
    return equipped_definitions(member(id));
}

std::vector<std::string> CampaignParty::gear_with_weapon(MemberId id, std::uint64_t item) const
{
    const auto &m = member(id);
    const auto carried = m.character.inventory().find(item);
    if (!carried)
    {
        throw std::invalid_argument("The member carries no such item");
    }
    auto in_place = gear_in_place(m, rules_definition(m, carried->get()));
    if (in_place.slot != rules::EquipmentSlot::weapon)
    {
        return {};
    }
    auto &gear = in_place.gear;
    const auto weapon = gear.back();
    const auto shot = [&](const std::string &key)
    {
        return rules_->shoots(weapon, key);
    };
    if (std::any_of(gear.begin(), std::prev(gear.end()), shot))
    {
        return std::move(gear);
    }
    // A bow or crossbow is compared with what it shoots readied, as the
    // member would ready the arrows or quarrels it carries.
    for (const auto &held : m.character.inventory().items())
    {
        if (held.id == item || std::ranges::find(m.equipped, held.id) != m.equipped.end())
        {
            continue;
        }
        auto key = rules_definition(m, held);
        if (const auto parsed = rules::parse_item_key(key); parsed.unidentified)
        {
            key = std::string(parsed.base);
        }
        if (shot(key))
        {
            gear.insert(std::prev(gear.end()), std::move(key));
            break;
        }
    }
    return std::move(gear);
}

bool CampaignParty::adds_no_armor_class(MemberId id, const por::Equipment &item) const
{
    const auto &m = member(id);
    return adds_no_armor_class(m, gear_in_place(m, item));
}

bool CampaignParty::adds_no_armor_class(MemberId id, const InventoryItem &item) const
{
    const auto &m = member(id);
    return adds_no_armor_class(m, gear_in_place(m, rules_definition(m, item)));
}

bool CampaignParty::adds_no_armor_class(const PartyMember &m, const GearInPlace &item) const
{
    using rules::EquipmentSlot;
    if (item.slot != EquipmentSlot::armor && item.slot != EquipmentSlot::shield)
    {
        return false;
    }
    const auto now = known_gear_rating(m);
    const auto after = rules_->gear_rating(m.character.sheet(), item.gear, rated_armor_class);
    return now.descending_armor_class ? after.armor_class >= now.armor_class
                                      : after.armor_class <= now.armor_class;
}

rules::EquipmentSlot CampaignParty::equipment_slot(const por::Equipment &item) const
{
    return rules_->equipment_info(item_definition(*rules_, item, game())).slot;
}

ItemPreview CampaignParty::preview(MemberId id, const por::Equipment &item) const
{
    const auto &m = member(id);
    const auto in_place = gear_in_place(m, item);
    const auto now = known_gear_rating(m);
    ItemPreview result{.armor_class_now = now.armor_class,
                       .descending_armor_class = now.descending_armor_class,
                       .weight_hundredths =
                           entry_weight(*rules_, item_definition(*rules_, item, game()),
                                        carried_quantity(*rules_, item, game()), &item)};
    const auto &sheet = m.character.sheet();
    if (in_place.slot == rules::EquipmentSlot::weapon)
    {
        result.attack = rules_->weapon_attack(sheet, in_place.gear, rated_armor_class);
    }
    else if (!in_place.gear.empty())
    {
        result.armor_class =
            rules_->gear_rating(sheet, in_place.gear, rated_armor_class).armor_class;
    }
    return result;
}

void CampaignParty::read_manual(MemberId id, std::uint64_t item)
{
    editable();
    auto reader = member(id);
    const auto book = reader.character.inventory().find(item);
    if (!book || book->get().definition_id != "manual_of_bodily_health")
    {
        throw std::runtime_error("That is not a Manual of Bodily Health");
    }
    if (reader.vitals.dead)
    {
        throw std::runtime_error("The dead cannot read");
    }
    const int before = reader.character.sheet().hit_points;
    // Recorded with the hall training, so a save rebuilds it at its level.
    reader.character.train_at_hall(*rules_, "boon:bodily_health");
    reader.vitals.hit_points += reader.character.sheet().hit_points - before;
    reader.character.remove_item(item);
    reader.item_sources.erase(item);
    std::erase(reader.equipped, item);
    edit(id) = std::move(reader);
}

CampCasting CampaignParty::drink_potion(MemberId id, std::uint64_t item)
{
    editable();
    auto next = state_;
    auto &drinker = member_in(next, id);
    const auto potion = drinker.character.inventory().find(item);
    if (!potion)
    {
        throw std::runtime_error("Unknown item");
    }
    const auto miscast = rules_->camp_miscast(drinker.character.sheet(),
                                              equipped_definitions(drinker), next.random_state);
    if (miscast != rules::CampMiscast::none)
    {
        if (miscast == rules::CampMiscast::spends_use)
        {
            spend_item_use(drinker, item, game());
        }
        state_ = std::move(next);
        return {.worked = false, .miscast = true};
    }
    rules_->drink_potion(drinker.character.sheet(), drinker.vitals, potion->get().definition_id,
                         next.random_state);
    // What it changes for good goes into the level history (the original
    // rules' Youth: the years it takes off).
    for (const auto &change : rules_->lasting_changes(drinker.character.sheet(), drinker.vitals))
    {
        if (!drinker.character.advance(*rules_, drinker.vitals, change))
        {
            throw std::runtime_error("An item's lasting change cannot be kept");
        }
    }
    spend_item_use(drinker, item, game());
    state_ = std::move(next);
    return {};
}

void CampaignParty::use_wand_of_secrets(MemberId id, std::uint64_t item)
{
    editable();
    auto user = member(id);
    const auto charges = wand_charges(user, item);
    if (user.vitals.dead || user.vitals.hit_points <= 0)
    {
        throw std::runtime_error("Only a conscious member can use the wand.");
    }
    if (!charges)
    {
        throw std::runtime_error("The Wand of Secrets has no charges left.");
    }
    set_wand_charges(user, item, charges - 1);
    edit(id) = std::move(user);
}

bool CampaignParty::identify_at_shop(MemberId id, std::uint64_t item)
{
    const auto identify_fee = identification_fee();
    editable();
    if (shop_balance() < identify_fee)
    {
        throw std::runtime_error("Not enough money");
    }
    auto holder = member(id);
    const bool revealed = identify_item(holder, item);
    state_.wealth = pay_gold(state_.wealth, identify_fee, coin_rates()).purse;
    edit(id) = std::move(holder);
    reconcile_wealth(state_);
    return revealed;
}

unsigned CampaignParty::sale_offer(MemberId id, std::uint64_t item, const SaleMarket &market) const
{
    const auto &m = member(id);
    const auto carried = m.character.inventory().find(item);
    const auto source = m.item_sources.find(item);
    if (!carried || source == m.item_sources.end())
    {
        return 0;
    }
    return quote_sale(id, source->second, carried->get().quantity, market);
}

unsigned CampaignParty::quote_sale(MemberId id, const por::Equipment &item, unsigned quantity,
                                   const SaleMarket &market) const
{
    if (por::valuable_kind(game(), item))
    {
        return por::valuable_sale_price(*this, item);
    }
    const auto charisma_modifier = [&](MemberId who)
    {
        return who ? member(who).character.sheet().modifiers[rules::Ability::charisma] : 0;
    };
    const auto speaker = leader();
    const int bargainer = speaker ? std::max(charisma_modifier(id), charisma_modifier(speaker))
                                  : charisma_modifier(id);
    return shop_offer(item, quantity, bargainer, market,
                      rules_->plays_original_records() ? GoldBoxGame::pool_of_radiance : game(),
                      coin_rates(), shop_rates().price_coin);
}

LootAppraisal CampaignParty::appraise_loot(const por::Equipment &item,
                                           const SaleMarket &market) const
{
    LootAppraisal appraisal{
        .value = quote_sale(leader(), item, carried_quantity(*rules_, item, game()), market),
        .known = item.identified()};
    for (const auto id : state_.slots)
    {
        if (id && !member(id).vitals.dead)
        {
            if (!appraisal.known || can_use(id, item))
            {
                appraisal.eligible.push_back(id);
            }
            else
            {
                appraisal.restricted = true;
            }
        }
    }
    return appraisal;
}

LootPlanner CampaignParty::plan_loot(std::span<const por::Equipment> items,
                                     const SaleMarket &market, bool eligible_only) const
{
    editable();
    std::vector<MemberId> ids;
    std::vector<LootCarrier> carriers;
    const bool native_pack =
        rules_->plays_original_records() && !is_buck_rogers(original::game_of(rules_->identity()));
    for (const auto id : state_.slots)
    {
        if (!id || member(id).vitals.dead)
        {
            continue;
        }
        ids.push_back(id);
        const auto held = carried_weight(id);
        const auto maximum = carrying_capacity(id) * 100u;
        const auto records = member(id).character.inventory().items().size();
        carriers.push_back(
            {maximum - std::min(maximum, held),
             native_pack ? pack_records -
                               static_cast<unsigned>(std::min<std::size_t>(records, pack_records))
                         : std::numeric_limits<unsigned>::max(),
             held});
    }
    std::vector<LootCandidate> candidates;
    candidates.reserve(items.size());
    for (const auto &item : items)
    {
        const auto appraisal = appraise_loot(item, market);
        const auto quantity = carried_quantity(*rules_, item, game());
        const auto weight =
            entry_weight(*rules_, item_definition(*rules_, item, game()), quantity, &item);
        std::uint8_t mask = 0;
        for (std::size_t i = 0; i < ids.size(); ++i)
        {
            if (std::ranges::find(appraisal.eligible, ids[i]) != appraisal.eligible.end())
            {
                mask |= static_cast<std::uint8_t>(1U << i);
            }
        }
        const auto priority = por::valuable_kind(game(), item) ? LootPriority::valuables
                              : !por::is_magic(item.stored)    ? LootPriority::ordinary
                              : appraisal.known                ? LootPriority::identified_magic
                                                               : LootPriority::unidentified_magic;
        candidates.push_back({weight, appraisal.value, mask, appraisal.restricted, priority});
    }

    const auto stacking = native_pack && shop_joins_stacks(game()) &&
                          std::ranges::any_of(items,
                                              [](const por::Equipment &item)
                                              {
                                                  return item.stored.stack_size != 0;
                                              });
    std::shared_ptr<const CampaignParty> packing_party;
    std::vector<por::Equipment> loot;
    if (stacking)
    {
        auto worker_party = std::make_shared<CampaignParty>(rules_->clone(), game());
        worker_party->state_ = state_;
        packing_party = std::move(worker_party);
        loot.assign(items.begin(), items.end());
    }
    return [packing_party = std::move(packing_party), loot = std::move(loot), ids = std::move(ids),
            carriers = std::move(carriers), candidates = std::move(candidates),
            eligible_only](const std::atomic_bool *stop)
    {
        auto packed = packing_party ? packing_party->state_ : PartyState{};
        // Native stack merges can free a pack record or change the running weight.
        // Try those placements in a copy with the ordinary pickup rules.
        std::vector<std::pair<MemberId, PartyMember>> undo;
        const LootPacking packing{.place =
                                      [&](LootPlacement placement)
                                  {
                                      const auto id = ids[placement.carrier];
                                      undo.emplace_back(id, member_in(packed, id));
                                      try
                                      {
                                          packing_party->take_into(packed, id, loot[placement.item],
                                                                   ItemAcquisition::shop_or_loot);
                                      }
                                      catch (const std::runtime_error &)
                                      {
                                          undo.pop_back();
                                          return false;
                                      }
                                      return true;
                                  },
                                  .undo =
                                      [&]
                                  {
                                      auto &previous = undo.back();
                                      member_in(packed, previous.first) =
                                          std::move(previous.second);
                                      undo.pop_back();
                                  }};
        auto placements = assign_loot(candidates, carriers, eligible_only,
                                      packing_party ? &packing : nullptr, stop, true);
        std::vector<LootPickup> pickups;
        pickups.reserve(placements.size());
        for (const auto &placement : placements)
        {
            pickups.push_back({placement.item, ids[placement.carrier]});
        }
        return pickups;
    };
}

std::vector<std::size_t> CampaignParty::collect_loot(std::span<const por::Equipment> items,
                                                     std::span<const LootPickup> pickups)
{
    editable();
    if (pickups.empty())
    {
        return {};
    }
    auto packed = state_;
    std::vector<bool> assigned(items.size());
    std::vector<std::size_t> taken;
    taken.reserve(pickups.size());
    for (const auto &pickup : pickups)
    {
        if (pickup.item >= items.size() || assigned[pickup.item])
        {
            throw std::logic_error("Invalid loot assignment");
        }
        take_into(packed, pickup.recipient, items[pickup.item], ItemAcquisition::shop_or_loot);
        assigned[pickup.item] = true;
        taken.push_back(pickup.item);
    }
    state_ = std::move(packed);
    return taken;
}

std::vector<std::size_t> CampaignParty::take_all_loot(std::span<const por::Equipment> items,
                                                      const SaleMarket &market, bool eligible_only)
{
    return collect_loot(items, plan_loot(items, market, eligible_only)(nullptr));
}

unsigned CampaignParty::sell(MemberId id, std::uint64_t item, const SaleMarket &market)
{
    const auto offer = sale_offer(id, item, market);
    sell_for(id, item, static_cast<Coin>(coin_rates().price_coin), offer);
    return offer;
}

void CampaignParty::sell_for(MemberId id, std::uint64_t item, Coin coin, unsigned offer)
{
    editable();
    if (unappraised_valuable(id, item))
    {
        throw std::runtime_error("Have the valuable appraised before selling it.");
    }
    if (offer > purse_limit - coins(state_.wealth, coin))
    {
        throw std::runtime_error("The party purse cannot hold more coins");
    }
    drop(id, item);
    coins(state_.wealth, coin) += offer;
    reconcile_wealth(state_);
}

ShopSale CampaignParty::sell_with_receipt(MemberId id, std::uint64_t item, const SaleMarket &market)
{
    const auto &seller = member(id);
    const auto carried = seller.character.inventory().find(item);
    if (!carried)
    {
        throw std::runtime_error("Unknown item");
    }
    const auto amount = sale_offer(id, item, market);
    const auto coin = static_cast<Coin>(coin_rates().price_coin);
    ShopSale sale{id, carried->get(), std::nullopt, coin, amount};
    if (const auto source = seller.item_sources.find(item); source != seller.item_sources.end())
    {
        sale.source = source->second;
        sale.source->stored.readied_raw = 0;
    }
    sell_for(id, item, coin, amount);
    return sale;
}

std::uint64_t CampaignParty::undo_shop_sale(const ShopSale &sale)
{
    editable();
    if (coins(state_.wealth, sale.coin) < sale.amount)
    {
        throw std::runtime_error("The party cannot repay that sale.");
    }
    auto holder = member(sale.seller);
    auto inventory = holder.character.inventory();
    if (rules_->plays_original_records() && !is_buck_rogers(game()) &&
        inventory.items().size() >= pack_records)
    {
        throw std::runtime_error("Inventory is full");
    }
    const auto &item = sale.item;
    const auto restored =
        inventory.add({item.definition_id, item.name, item.quantity, item.original_type});
    if (sale.source)
    {
        holder.item_sources.emplace(restored, *sale.source);
    }
    holder.character.replace_inventory(std::move(inventory));
    if (carried_weight(holder) > carrying_capacity(sale.seller) * 100u)
    {
        throw std::runtime_error("Too heavy to carry");
    }

    edit(sale.seller) = std::move(holder);
    coins(state_.wealth, sale.coin) -= sale.amount;
    reconcile_wealth(state_);
    return restored;
}

void CampaignParty::drop_member_item(PartyMember &holder, std::uint64_t item) const
{
    const auto gear_before = equipped_definitions(holder);
    give_up_item(*rules_, holder, item);
    forget_spells_lost_with_gear(holder, gear_before);
}

namespace
{
// `places_taken` counts what the pack must hold besides its inventory: the
// items a fight has made, which join it when the fight is over.
std::uint64_t split_stack(PartyMember &holder, std::uint64_t item, const rules::RulesModule &rules,
                          GoldBoxGame game, std::optional<unsigned> retained,
                          std::size_t places_taken)
{
    auto inventory = holder.character.inventory();
    const auto found = inventory.find(item);
    const auto source = holder.item_sources.find(item);
    if (!rules.plays_original_records() || !found || source == holder.item_sources.end() ||
        !source->second.stored.stack_size || found->get().quantity < 2 ||
        source->second.stored.stack_size == 1 ||
        inventory.items().size() + places_taken >= pack_records)
    {
        throw std::runtime_error("Cannot halve that item.");
    }
    const auto entry = found->get();
    const auto keep = retained.value_or(entry.quantity - entry.quantity / 2);
    if (keep == 0 || keep >= entry.quantity)
    {
        throw std::runtime_error("Cannot split that item.");
    }
    const auto split_quantity = entry.quantity - keep;
    if (!source->second.bundle_scrolls.empty())
    {
        auto &bundle = source->second;
        if (bundle.stored.type != 73 || bundle.bundle_scrolls.size() != entry.quantity)
        {
            throw std::runtime_error("Invalid scroll bundle count");
        }
        const auto split = [&](std::span<const por::ScrollRecord> children)
        {
            por::Equipment result;
            if (children.size() == 1)
            {
                const auto &child = children.front();
                result.stored = child.stored;
                result.base = child.base;
                result.bonuses = por::equipment_bonuses(result.stored, result.base);
                result.decoded_name = child.decoded_name;
                result.unidentified_name = child.unidentified_name;
            }
            else
            {
                result = bundle;
                result.bundle_scrolls.assign(children.begin(), children.end());
                result.stored.stack_size = static_cast<std::uint8_t>(children.size());
                result.stored.weight = result.stored.name_components[1] = result.stored.stack_size;
                result.stored.value = 0;
                for (const auto &child : children)
                {
                    result.stored.value += child.stored.value;
                }
                result.stored.stored_name =
                    "Bundle of " + std::to_string(children.size()) + " Scrolls";
            }
            result.stored.write_item_fields();
            return result;
        };
        const auto children = std::span<const por::ScrollRecord>(bundle.bundle_scrolls);
        auto detached = split(children.first(split_quantity));
        auto kept = split(children.subspan(split_quantity));
        detached.stored.readied_raw = detached.stored.raw[52] = 0;
        const auto row = [&](const por::Equipment &record)
        {
            // An individual scroll can hold three spell numbers; none is a charge.
            return NewItem{item_definition(rules, record, game), record.label(),
                           std::max<unsigned>(1, record.stored.stack_size), record.stored.type};
        };
        inventory.replace(item, row(kept));
        const auto added = inventory.add_after(item, row(detached));
        bundle = std::move(kept);
        holder.item_sources.emplace(added, std::move(detached));
        holder.character.replace_inventory(std::move(inventory));
        return added;
    }
    auto other = source->second;
    other.stored.readied_raw = 0;
    other.stored.raw[52] = 0;
    const auto added = inventory.add_after(
        item, {entry.definition_id, entry.name, split_quantity, entry.original_type});
    holder.item_sources.emplace(added, std::move(other));
    set_stack_size(holder, inventory, item, keep);
    set_stack_size(holder, inventory, added, split_quantity);
    holder.character.replace_inventory(std::move(inventory));
    return added;
}

} // namespace

void CampaignParty::drop(MemberId id, std::uint64_t item)
{
    editable();
    auto holder = member(id);
    drop_member_item(holder, item);
    edit(id) = std::move(holder);
}

std::uint64_t CampaignParty::halve_item(MemberId id, std::uint64_t item)
{
    return split_item(id, item, std::nullopt);
}

std::uint64_t CampaignParty::split_item(MemberId id, std::uint64_t item,
                                        std::optional<unsigned> retained)
{
    editable();
    auto holder = member(id);
    const auto added =
        split_stack(holder, item, *rules_, game(), retained, places_made_by_fight(id));
    edit(id) = std::move(holder);
    return added;
}

bool CampaignParty::can_trade_item(MemberId donor, std::uint64_t item) const
{
    if (!rules_->plays_original_records() ||
        std::ranges::find(state_.slots, donor) == state_.slots.end())
    {
        return false;
    }
    const auto &from = member(donor);
    // The DOS menu permits an NPC's gear only while disabled or animated.
    return from.item_sources.contains(item) &&
           std::ranges::find(from.equipped, item) == from.equipped.end() &&
           (from.npc_source.empty() || !original::enabled_for_battle_experience(
                                           from.vitals, original::game_of(rules_->identity())));
}

bool CampaignParty::trade_loses_scribing(MemberId donor, std::uint64_t item) const
{
    const auto &from = member(donor);
    const auto entry = from.character.inventory().find(item);
    return entry &&
           !rules_->pending_scribing(from.character.sheet(), rules_definition(from, entry->get()))
                .empty();
}

void CampaignParty::trade_item(MemberId donor, std::uint64_t item, MemberId recipient)
{
    editable();
    if (!donor || !recipient || donor == recipient || !can_trade_item(donor, item) ||
        std::ranges::find(state_.slots, recipient) == state_.slots.end())
    {
        throw std::runtime_error("Cannot trade that item.");
    }
    // Finish preparing removal before committing the recipient. Moving the
    // donor's remaining state into place after take_item succeeds cannot throw.
    auto &from = edit(donor);
    auto next = from;
    auto transferred = next.item_sources.at(item);
    transferred.stored.readied_raw = 0;
    transferred.stored.raw[52] = 0;
    remove_item(next, item);
    const unsigned item_value = transferred.stored.value;
    take_item(recipient, transferred, ItemAcquisition::separate);
    from = std::move(next);
    move_gift_morale(donor, recipient, item_value);
}

void CampaignParty::move_gift_morale(MemberId donor, MemberId recipient, unsigned item_value)
{
    const unsigned points = item_value / 100;
    if (!gifts_raise_npc_morale_ || !points || !rules_->plays_original_records())
    {
        return;
    }
    // Taking a gift back costs what giving it earned, so passing an item to
    // and fro gains nothing.
    if (auto &giver = edit(donor); !giver.npc_source.empty())
    {
        giver.morale -= std::min(giver.morale, points);
    }
    if (auto &taker = edit(recipient); !taker.npc_source.empty())
    {
        taker.morale = std::min(taker.morale + points, 100U);
    }
}

bool CampaignParty::joins_scrolls(MemberId id, std::uint64_t item) const
{
    const auto game = original::game_of(rules_->identity());
    const auto &holder = member(id);
    const auto &sources = holder.item_sources;
    const auto source = sources.find(item);
    if (!rules_->plays_original_records() || source == sources.end() ||
        std::ranges::find(holder.equipped, item) != holder.equipped.end() ||
        (game != GoldBoxGame::unlimited_adventures &&
         game != GoldBoxGame::secret_of_the_silver_blades))
    {
        return false;
    }
    const auto type = source->second.stored.type;
    return type == 39 || type == 40 || type == 73;
}

// Secret viewchar.pas, JoinItem / UA charview.c, join_item: keep the selected row, then append
// eligible rows in inventory order. A linked bundle is taken whole only when it fits.
void CampaignParty::join_scrolls(MemberId id, std::uint64_t item,
                                 const por::ItemTemplate &bundle_type)
{
    editable();
    const auto &before = member(id);
    const auto &source = before.item_sources.at(item);
    const auto loose = [](unsigned type)
    {
        return type == 39 || type == 40;
    };
    if (!joins_scrolls(id, item))
    {
        throw std::runtime_error("That cannot be joined with other items.");
    }
    if (source.stored.stack_size >= 10)
    {
        throw std::runtime_error("Bundles are limited to 10 scrolls.");
    }
    if (source.stored.type == 73 && source.bundle_scrolls.empty())
    {
        throw std::runtime_error("This save contains no linked scroll records.");
    }
    if (original::game_of(rules_->identity()) == GoldBoxGame::unlimited_adventures)
    {
        unsigned total = 0;
        for (const auto owner : state_.slots)
        {
            if (!owner)
            {
                continue;
            }
            for (const auto &[key, record] : member(owner).item_sources)
            {
                if (record.stored.type == 73)
                {
                    total += record.stored.stack_size;
                }
                else if (owner == id && loose(record.stored.type))
                {
                    ++total;
                }
            }
        }
        if (total > 120)
        {
            throw std::runtime_error("Too many bundles");
        }
    }

    auto holder = before;
    auto inventory = holder.character.inventory();
    auto &bundle = holder.item_sources.at(item);
    const auto child = [&](const por::Equipment &record, std::uint64_t key)
    {
        por::ScrollRecord result{record.stored, record.base, record.decoded_name,
                                 record.unidentified_name};
        result.stored.readied_raw =
            std::ranges::find(holder.equipped, key) != holder.equipped.end();
        result.stored.write_item_fields();
        return result;
    };
    if (loose(bundle.stored.type))
    {
        bundle.bundle_scrolls.push_back(child(bundle, item));
        bundle.base = bundle_type;
        bundle.stored.type = 73;
        bundle.stored.name_components = {39, 1, 77};
        bundle.stored.effect_codes = {};
        bundle.stored.readied_raw = bundle.stored.hidden_name_words = 0;
        bundle.decoded_name.clear();
        bundle.unidentified_name.clear();
        std::erase(holder.equipped, item);
    }
    const auto initial = bundle.bundle_scrolls.size();
    for (const auto &entry : before.character.inventory().items())
    {
        if (entry.id == item || bundle.bundle_scrolls.size() == 10 ||
            std::ranges::find(holder.equipped, entry.id) != holder.equipped.end())
        {
            continue;
        }
        const auto found = holder.item_sources.find(entry.id);
        if (found == holder.item_sources.end())
        {
            continue;
        }
        const auto &other = found->second;
        if (loose(other.stored.type))
        {
            bundle.bundle_scrolls.push_back(child(other, entry.id));
        }
        else if (other.stored.type == 73 && !other.bundle_scrolls.empty() &&
                 other.bundle_scrolls.size() + bundle.bundle_scrolls.size() <= 10)
        {
            bundle.bundle_scrolls.insert(bundle.bundle_scrolls.end(), other.bundle_scrolls.begin(),
                                         other.bundle_scrolls.end());
        }
        else
        {
            continue;
        }
        bundle.stored.value += other.stored.value;
        inventory.remove(entry.id, entry.quantity);
        std::erase(holder.equipped, entry.id);
        holder.item_sources.erase(found);
    }
    if (bundle.bundle_scrolls.size() == initial)
    {
        throw std::runtime_error("There are no similar items to join with.");
    }
    bundle.stored.stack_size = static_cast<std::uint8_t>(bundle.bundle_scrolls.size());
    bundle.stored.name_components[1] = bundle.stored.stack_size;
    bundle.stored.weight = bundle.stored.stack_size;
    bundle.stored.stored_name =
        "Bundle of " + std::to_string(bundle.stored.stack_size) + " Scrolls";
    bundle.stored.write_item_fields();
    bundle.bonuses = por::equipment_bonuses(bundle.stored, bundle.base);
    inventory.replace(item, {item_definition(*rules_, bundle, game()), bundle.label(),
                             bundle.stored.stack_size, 73});
    holder.character.replace_inventory(std::move(inventory));
    edit(id) = std::move(holder);
}

namespace
{
void join_stacks(PartyMember &holder, std::uint64_t item, const rules::RulesModule &rules)
{
    // The original joins a stack (its record's count above 0) whose charges
    // are fewer than two; potions and wands stay apart.
    const auto game = original::game_of(rules.identity());
    const auto joinable = [&holder, game](std::uint64_t entry)
    {
        const auto source = holder.item_sources.find(entry);
        return source != holder.item_sources.end() &&
               (source->second.stored.stack_size > 0 || is_dart(source->second, game)) &&
               source->second.stored.effect_codes[0] < 2 && source->second.bundle_scrolls.empty() &&
               std::ranges::find(holder.equipped, entry) == holder.equipped.end();
    };
    const auto selected = holder.character.inventory().find(item);
    if (!selected || !joinable(item))
    {
        throw std::runtime_error("That cannot be joined");
    }
    auto inventory = holder.character.inventory();
    const auto mode = rules.plays_original_records() ? StackJoin::manual : StackJoin::manual_srd;
    join_pack_stacks(holder, inventory, item, game, mode);
    holder.character.replace_inventory(std::move(inventory));
}

} // namespace

std::size_t CampaignParty::places_made_by_fight(MemberId member) const
{
    if (!in_combat())
    {
        return 0;
    }

    const auto made = std::ranges::find_if(combat_gained_,
                                           [member](const auto &entry)
                                           {
                                               return entry.first == member;
                                           });

    return made == combat_gained_.end() ? 0 : made->second.size();
}

void CampaignParty::change_member_pack(PartyMember &holder, std::uint64_t item, PackAction action,
                                       std::optional<unsigned> retained) const
{
    switch (action)
    {
    case PackAction::drop:
        drop_member_item(holder, item);
        break;
    case PackAction::halve:
        (void)split_stack(holder, item, *rules_, game(), retained, places_made_by_fight(holder.id));
        break;
    case PackAction::join:
    {
        const auto before = holder.character.inventory();
        join_stacks(holder, item, *rules_);
        if (std::ranges::equal(before.items(), holder.character.inventory().items()))
        {
            throw std::runtime_error("There are no similar items to join with.");
        }
        break;
    }
    }
}

void CampaignParty::join_like_items(MemberId id, std::uint64_t item)
{
    editable();
    auto holder = member(id);
    change_member_pack(holder, item, PackAction::join);
    edit(id) = std::move(holder);
}

std::string CampaignParty::pack_action_refusal(MemberId id, std::uint64_t item,
                                               PackAction action) const
{
    try
    {
        auto holder = member(id);
        change_member_pack(holder, item, action);
        return {};
    }
    catch (const std::runtime_error &failure)
    {
        return failure.what();
    }
}

CoinRates CampaignParty::coin_rates() const
{
    return {rules_->coin_worth(), rules_->price_coin()};
}

std::uint64_t CampaignParty::purse_gold() const
{
    return gold_value(state_.wealth, coin_rates());
}

void CampaignParty::remove_items(MemberId id, std::span<const std::uint64_t> items)
{
    auto holder = member(id);
    const auto gear_before = equipped_definitions(holder);

    for (const auto item : items)
    {
        remove_item(holder, item);
    }

    // Also with nothing removed, as each caller did before.
    forget_spells_lost_with_gear(holder, gear_before);
    edit(id) = std::move(holder);
}

// The original lowered the chance for good at the first heavy item, so every
// item after it went at the lower chance too: a slip, since the weight is
// the item's own. Each item's chance is lowered by its own weight here
// (docs/CAMPAIGN-GUIDE.md, Bugs).
void CampaignParty::rob_items(MemberId id, unsigned chance_percent)
{
    editable();
    constexpr unsigned light_limit = 24, heavy_limit = 255;
    constexpr unsigned light_loss = 50, heavy_loss = 90;
    const auto &holder = member(id);
    std::vector<std::uint64_t> taken;
    for (const auto &item : holder.character.inventory().items())
    {
        const auto source = holder.item_sources.find(item.id);
        // The weight in coins, ten to the pound.
        const unsigned weight =
            source != holder.item_sources.end()
                ? source->second.stored.weight
                : entry_weight(*rules_, item.definition_id, item.quantity, nullptr) / 10;
        const unsigned loss = weight > heavy_limit   ? heavy_loss
                              : weight > light_limit ? light_loss
                                                     : 0;
        const unsigned chance = chance_percent > loss ? chance_percent - loss : 0;
        const RollPurpose purpose(holder.character.sheet().name + ": robbed of " + item.name);
        if (static_cast<unsigned>(roll_die(state_.random_state, 100)) <= chance)
        {
            taken.push_back(item.id);
        }
    }
    remove_items(id, taken);
}

void CampaignParty::destroy_items(std::uint8_t type)
{
    editable();
    for (const auto id : state_.slots)
    {
        if (!id)
        {
            continue;
        }
        std::vector<std::uint64_t> gone;
        for (const auto &[item, source] : member(id).item_sources)
        {
            if (source.stored.type == type)
            {
                gone.push_back(item);
            }
        }
        remove_items(id, gone);
    }
}

bool CampaignParty::find_named_item(std::uint8_t type, std::array<std::uint8_t, 3> words, bool take)
{
    for (const auto id : state_.slots)
    {
        if (!id)
        {
            continue;
        }
        const auto &sources = member(id).item_sources;
        const auto match =
            std::ranges::find_if(sources,
                                 [&](const auto &entry)
                                 {
                                     const auto &stored = entry.second.stored;
                                     return (type == 0 || stored.type == type) &&
                                            (words[2] == 0 || stored.name_components == words);
                                 });
        if (match == sources.end())
        {
            continue;
        }
        if (take)
        {
            const auto item = match->first;
            editable();
            remove_items(id, std::span<const std::uint64_t>(&item, 1));
        }
        return true;
    }
    return false;
}

bool CampaignParty::uses_personal_wealth() const
{
    return rules_->plays_original_records() &&
           original::game_of(rules_->identity()) == GoldBoxGame::champions_of_krynn;
}

void CampaignParty::distribute_champions_wealth(PartyState &state)
{
    std::array<Purse *, 8> active{};
    unsigned count = 0;
    for (const auto id : state.slots)
    {
        if (id)
        {
            active[count++] = &member_in(state, id).personal_wealth;
        }
    }
    if (count == 0)
    {
        return;
    }
    // Shared income and old saves split evenly, with remainder in party order.
    // A pooled payment draws proportionally from the coins each member owns.
    for (std::size_t coin = 0; coin < state.wealth.size(); ++coin)
    {
        std::uint64_t assigned = 0;
        for (unsigned i = 0; i < count; ++i)
        {
            assigned += (*active[i])[coin];
        }
        const auto total = state.wealth[coin];
        if (assigned < total)
        {
            const auto unassigned = static_cast<std::uint32_t>(total - assigned);
            for (unsigned i = 0; i < count; ++i)
            {
                (*active[i])[coin] += unassigned / count + (i < unassigned % count);
            }
        }
        else if (assigned > total)
        {
            std::uint32_t remaining = total;
            for (unsigned i = 0; i < count && assigned; ++i)
            {
                auto &held = (*active[i])[coin];
                const auto keep =
                    static_cast<std::uint32_t>(std::uint64_t{held} * remaining / assigned);
                assigned -= held;
                remaining -= keep;
                held = keep;
            }
        }
    }
}

namespace
{
void clear_empty_pool_quotes(PartyState &state)
{
    if (coins(state.wealth, Coin::gems) == 0)
    {
        state.pooled_appraisal_quotes[0] = 0;
    }
    if (coins(state.wealth, Coin::jewelry) == 0)
    {
        state.pooled_appraisal_quotes[1] = 0;
    }
}
} // namespace

void CampaignParty::reconcile_wealth(PartyState &state) const
{
    clear_empty_pool_quotes(state);
    if (uses_personal_wealth())
    {
        distribute_champions_wealth(state);
    }
}

void CampaignParty::set_personal_wealth(MemberId owner, const Purse &amount)
{
    editable();
    if (!owner || !uses_personal_wealth() ||
        std::ranges::find(state_.slots, owner) == state_.slots.end())
    {
        throw std::runtime_error("Personal wealth needs an active Champions character");
    }
    auto &held = edit(owner).personal_wealth;
    auto pooled = state_.wealth;
    for (std::size_t i = 0; i < pooled.size(); ++i)
    {
        const auto others = pooled[i] - held[i];
        if (amount[i] > purse_limit - others)
        {
            throw std::runtime_error("The party purse cannot hold more coins");
        }
        pooled[i] = others + amount[i];
    }
    held = amount;
    state_.wealth = pooled;
    clear_empty_pool_quotes(state_);
}

void CampaignParty::set_wealth(Purse wealth)
{
    editable();
    state_.wealth = wealth;
    reconcile_wealth(state_);
}

void CampaignParty::bank_steel(std::uint32_t steel)
{
    editable();
    state_.banked_steel = steel;
}

std::uint32_t CampaignParty::take_banked_steel()
{
    editable();
    return std::exchange(state_.banked_steel, 0);
}

void CampaignParty::add_coins(Coin coin, std::uint32_t count, MemberId owner)
{
    editable();
    add_coins_to_purse(coin, count, owner);
}

#ifndef PRODUCTION_BUILD
void CampaignParty::add_gold_for_testing(std::uint32_t gold)
{
    if (!combat_)
    {
        editable();
    }

    add_coins_to_purse(Coin::gold, gold, {});
}
#endif

void CampaignParty::add_coins_to_purse(Coin coin, std::uint32_t count, MemberId owner)
{
    auto &held = coins(state_.wealth, coin);
    if (count > purse_limit - held)
    {
        throw std::runtime_error("The party purse cannot hold more coins");
    }
    if (owner && uses_personal_wealth())
    {
        auto own = member(owner).personal_wealth;
        coins(own, coin) += count;
        set_personal_wealth(owner, own);
        return;
    }
    held += count;
    reconcile_wealth(state_);
}

namespace
{
// Gateway's gem values in gold by the d100 (money.pas, AppraiseMenu).
[[nodiscard]] unsigned gem_value(unsigned roll)
{
    static constexpr std::array<std::pair<unsigned, unsigned>, 6> table{
        {{25, 10}, {50, 50}, {70, 100}, {90, 500}, {99, 1000}, {100, 5000}}};
    return std::ranges::find_if(table,
                                [roll](const auto &row)
                                {
                                    return roll <= row.first;
                                })
        ->second;
}

// A piece of jewelry's: the d100 picks a base and a span, the value the base
// and a roll below the span.
struct JewelryValue
{
    unsigned highest_roll, base, span;
};

constexpr std::array<JewelryValue, 7> jewelry_values{{{10, 100, 900},
                                                      {20, 200, 1000},
                                                      {40, 300, 1500},
                                                      {50, 500, 2500},
                                                      {70, 1000, 5000},
                                                      {90, 2000, 6000},
                                                      {100, 2000, 10000}}};

unsigned roll_appraisal(Coin kind, GoldBoxGame game, RandomState &random_state)
{
    const auto roll = static_cast<unsigned>(roll_die(random_state, 100));
    const unsigned scale = por::pool_appraisal_table(game) ? 1 : 2;
    if (kind == Coin::gems)
    {
        return gem_value(roll) / scale;
    }
    const auto &row = *std::ranges::find_if(jewelry_values,
                                            [roll](const JewelryValue &value)
                                            {
                                                return roll <= value.highest_roll;
                                            });
    return row.base / scale +
           static_cast<unsigned>(roll_die(random_state, static_cast<int>(row.span / scale))) - 1;
}
} // namespace

unsigned CampaignParty::appraise_gem(Coin kind, GoldBoxGame game, bool quote_only)
{
    if (kind != Coin::gems && kind != Coin::jewelry)
    {
        throw std::invalid_argument("Only gems and jewelry are appraised");
    }
    editable();
    auto &held = coins(state_.wealth, kind);
    if (held == 0)
    {
        throw std::runtime_error(kind == Coin::gems ? "The party has no gems"
                                                    : "The party has no jewelry");
    }
    auto &quote = state_.pooled_appraisal_quotes[kind == Coin::gems ? 0 : 1];
    if (!quote)
    {
        quote = roll_appraisal(kind, game, state_.random_state);
    }
    if (quote_only)
    {
        return quote;
    }
    const auto value = std::exchange(quote, 0U);
    --held;
    reconcile_wealth(state_);
    return value;
}

bool CampaignParty::unappraised_valuable(MemberId owner, std::uint64_t item) const
{
    const auto &sources = member(owner).item_sources;
    const auto source = sources.find(item);
    return source != sources.end() && source->second.stored.value == 0 &&
           por::valuable_kind(game(), source->second).has_value();
}

unsigned CampaignParty::appraise_valuable(MemberId owner, std::uint64_t item)
{
    editable();
    auto &holder = edit(owner);
    auto &source = holder.item_sources.at(item);
    const auto kind = por::valuable_kind(game(), source);
    if (!kind)
    {
        throw std::runtime_error("Only gems and jewelry are appraised");
    }
    if (source.stored.value == 0)
    {
        const auto value = roll_appraisal(*kind, game(), state_.random_state);
        source.stored.value = static_cast<std::uint16_t>(
            game() == GoldBoxGame::dark_queen_of_krynn ? 2U * value : value);
        source.stored.write_item_fields();
        source.decoded_name = source.unidentified_name;
        auto inventory = holder.character.inventory();
        inventory.rename(item, source.label());
        holder.character.replace_inventory(std::move(inventory));
    }
    return por::valuable_sale_price(*this, source);
}

bool CampaignParty::award_loot(const std::array<unsigned, 7> &wealth,
                               const std::vector<por::Equipment> &items, std::string reward_id)
{
    editable();
    if (reward_id.empty() || reward_id.size() > 160)
    {
        throw std::runtime_error("Loot requires a bounded stable identity");
    }
    if (std::find(state_.claimed_rewards.begin(), state_.claimed_rewards.end(), reward_id) !=
        state_.claimed_rewards.end())
    {
        return true;
    }
    if (state_.claimed_rewards.size() >= max_claimed_rewards || items.size() > 256)
    {
        throw std::runtime_error("Loot collection exceeds supported limits");
    }
    auto next = state_;
    // Items go to the living player characters; companions come and go and
    // leave with what they carry (Fatima from the kobold caves), so one gets
    // items only when no player character lives.
    std::vector<std::size_t> recipients, companions;
    for (auto id : next.slots)
    {
        if (id)
        {
            const auto &member = member_in(next, id);
            if (!member.vitals.dead)
            {
                (member.npc_source.empty() ? recipients : companions)
                    .push_back(static_cast<std::size_t>(&member - next.roster.data()));
            }
        }
    }
    if (recipients.empty())
    {
        recipients = std::move(companions);
    }
    if (recipients.empty())
    {
        return false;
    }
    const auto receipt = coin_receipt(wealth, coin_rates());
    if (!receipt)
    {
        return false;
    }
    for (unsigned coin = 0; coin < 7; ++coin)
    {
        auto &purse = next.wealth[coin];
        if ((*receipt)[coin] > purse_limit - purse)
        {
            return false;
        }
        purse += (*receipt)[coin];
    }
    reconcile_wealth(next);
    for (const auto &item : items)
    {
        if (original_item::excludes_ammunition(game(), item.stored,
                                               rules_->plays_original_records()))
        {
            continue;
        }
        const auto recipient =
            *std::min_element(recipients.begin(), recipients.end(),
                              [&](auto a, auto b)
                              {
                                  return next.roster[a].character.inventory().items().size() <
                                         next.roster[b].character.inventory().items().size();
                              });
        auto &m = next.roster[recipient];
        // Encounter rewards are retained even beyond the shop's purchase cap.
        const auto id =
            m.character.add_item({.definition_id = item_definition(*rules_, item, game()),
                                  .name = item.label(),
                                  .quantity = carried_quantity(*rules_, item, game()),
                                  .original_type = item.stored.type});
        m.item_sources.emplace(id, item);
    }
    next.claimed_rewards.push_back(std::move(reward_id));
    state_ = std::move(next);
    return true;
}

namespace
{
// The member with `share` more experience; throws, adding none, when its
// count cannot hold it.
void gain_experience(PartyMember &member, unsigned share)
{
    if (share > std::numeric_limits<unsigned>::max() - member.experience)
    {
        throw std::runtime_error("Experience overflow");
    }

    member.experience += share;
}

// Gives the member its share of `amount`; false when its state gets none.
bool gain_experience_share(const rules::RulesModule &rules, PartyMember &member, unsigned amount)
{
    const auto &sheet = member.character.sheet();
    if (!rules.receives_experience(sheet, member.vitals))
    {
        return false;
    }
    gain_experience(member, rules.experience_share(sheet, amount));
    return true;
}
} // namespace

#ifndef PRODUCTION_BUILD
void CampaignParty::give_experience_for_testing(MemberId id, unsigned amount)
{
    editable();
    auto &target = member_in(state_, id);

    if (!rules_->receives_experience(target.character.sheet(), target.vitals))
    {
        throw std::runtime_error("This character gains no experience");
    }

    // The original rules read a member's experience as an int.
    constexpr auto most = static_cast<unsigned>(std::numeric_limits<int>::max());

    if (amount > most || target.experience > most - amount)
    {
        throw std::runtime_error("This character cannot hold that much experience");
    }

    gain_experience(target, amount);
}
#endif

void CampaignParty::award_experience(unsigned amount, std::string reward_id, MemberId only)
{
    award_experience(amount, std::move(reward_id),
                     only ? std::span<const MemberId>(&only, 1)
                          : std::span<const MemberId>(state_.slots));
}

void CampaignParty::award_experience(unsigned amount, std::string reward_id,
                                     std::span<const MemberId> recipients)
{
    editable();
    if (reward_id.empty() || reward_id.size() > 160)
    {
        throw std::runtime_error("Reward requires a bounded stable identity");
    }
    if (std::find(state_.claimed_rewards.begin(), state_.claimed_rewards.end(), reward_id) !=
        state_.claimed_rewards.end())
    {
        return;
    }
    if (state_.claimed_rewards.size() >= max_claimed_rewards)
    {
        throw std::runtime_error("Reward history is full");
    }
    auto next = state_;
    bool awarded = false;
    for (auto id : next.slots)
    {
        if (id && std::ranges::find(recipients, id) != recipients.end())
        {
            awarded |= gain_experience_share(*rules_, member_in(next, id), amount);
        }
    }
    // A fight that also killed every member awards no one, as the original's
    // AwardExperience shares among the living only (postcbt.pas).
    if (!awarded)
    {
        return;
    }
    next.claimed_rewards.push_back(std::move(reward_id));
    state_ = std::move(next);
}

void CampaignParty::grant_script_experience(unsigned amount, MemberId only)
{
    grant_script_experience(amount, only ? std::span<const MemberId>(&only, 1)
                                         : std::span<const MemberId>(state_.slots));
}

void CampaignParty::grant_script_experience(unsigned amount, std::span<const MemberId> recipients)
{
    editable();
    auto next = state_;
    for (auto id : next.slots)
    {
        if (!id || std::ranges::find(recipients, id) == recipients.end())
        {
            continue;
        }
        auto &member = member_in(next, id);
        if (!rules_->receives_experience(member.character.sheet(), member.vitals))
        {
            continue;
        }
        const auto &sheet = member.character.sheet();
        const auto classes = sheet.original ? std::ranges::count_if(sheet.original->class_levels,
                                                                    [](int level)
                                                                    {
                                                                        return level > 0;
                                                                    })
                                            : 1;
        const auto share = amount / static_cast<unsigned>(std::max<std::ptrdiff_t>(classes, 1));
        gain_experience(member, share);
    }
    state_ = std::move(next);
}

void CampaignParty::grant_experience_share(unsigned amount, MemberId id)
{
    grant_experience_shares(amount, {&id, 1});
}

void CampaignParty::grant_experience_shares(unsigned amount, std::span<const MemberId> recipients)
{
    editable();
    auto next = state_;
    for (const auto id : recipients)
    {
        gain_experience_share(*rules_, member_in(next, id), amount);
    }
    state_ = std::move(next);
}

unsigned CampaignParty::hall_class_mask(TrainingHall hall) const
{
    const auto mask = original_class_mask(hall);

    if (hall != TrainingHall::clerics || !rules_->trains_at_halls() ||
        original::game_of(rules_->identity()) != GoldBoxGame::pool_of_radiance)
    {
        return mask;
    }

    constexpr unsigned paladins = 0x10;
    const auto playable = character_rules()->choices(rules::CreationField::character_class);
    const auto enabled = std::ranges::find(playable, "paladin", &rules::CreationChoice::id);
    return mask | (enabled != playable.end() ? paladins : 0U);
}

std::vector<std::string> CampaignParty::classes_trained(TrainingHall hall) const
{
    const auto playable = character_rules()->choices(rules::CreationField::character_class);
    std::vector<std::string> classes;

    for (const auto klass :
         rules_->trains_at_halls()
             ? original_mask_classes(hall_class_mask(hall), original::game_of(rules_->identity()))
             : hall_classes(hall))
    {
        if (std::ranges::find(playable, klass, &rules::CreationChoice::id) != playable.end())
        {
            classes.emplace_back(klass);
        }
    }
    return classes;
}

CampaignParty::HallTraining CampaignParty::hall_training(MemberId id, TrainingHall hall) const
{
    return hall_training(id, hall_class_mask(hall));
}

CampaignParty::HallTraining CampaignParty::hall_training(MemberId id, unsigned class_mask) const
{
    const auto &m = member(id);
    const auto &sheet = m.character.sheet();
    const auto taught = original_mask_classes(class_mask, original::game_of(rules_->identity()));
    const auto here = [&taught](const std::string &klass)
    {
        return std::ranges::find(taught, klass) != taught.end();
    };
    HallTraining offer;
    const bool active = std::ranges::find(state_.slots, id) != state_.slots.end();
    if (!active || m.vitals.dead)
    {
        offer.denial = TrainingDenial::not_active;
    }
    else if (m.vitals.hit_points <= 0)
    {
        offer.denial = TrainingDenial::not_conscious;
    }
    else if (std::ranges::none_of(sheet.level_classes, here))
    {
        offer.denial = TrainingDenial::other_hall;
    }
    else if (gold_value(state_.wealth, coin_rates()) <
             original_training_fee(original::game_of(rules_->identity())))
    {
        offer.denial = TrainingDenial::gold;
    }
    else
    {
        for (auto &klass : rules_->classes_to_train(sheet, m.experience))
        {
            if (here(klass))
            {
                offer.classes.push_back(std::move(klass));
            }
        }
        offer.fee = original_training_fee(original::game_of(rules_->identity()),
                                          static_cast<std::uint32_t>(offer.classes.size()));
        if (offer.classes.empty())
        {
            offer.denial = TrainingDenial::experience;
        }
        else if (gold_value(state_.wealth, coin_rates()) < offer.fee)
        {
            offer.denial = TrainingDenial::gold;
        }
    }
    return offer;
}

void CampaignParty::train_at_hall_level(MemberId id, TrainingHall hall,
                                        std::vector<std::string> spells)
{
    train_at_hall_level(id, hall_class_mask(hall), std::move(spells));
}

void CampaignParty::train_at_hall_level(MemberId id, unsigned class_mask,
                                        std::vector<std::string> spells)
{
    editable();
    const auto offer = hall_training(id, class_mask);
    if (offer.denial != TrainingDenial::none)
    {
        throw std::runtime_error("The hall cannot train this member now");
    }
    auto choice = rules_->default_advancement(member(id).character.sheet());
    for (const auto klass :
         original_mask_classes(class_mask, original::game_of(rules_->identity())))
    {
        choice.training["hall"].emplace_back(klass);
    }
    choice.spells = std::move(spells);
    const auto purse = pay_gold(state_.wealth, offer.fee, coin_rates()).purse;
    advance(id, choice);
    state_.wealth = purse;
    reconcile_wealth(state_);
}

CampaignParty::HallTraining CampaignParty::sting_training(MemberId id) const
{
    HallTraining offer;
    if (std::ranges::find(state_.slots, id) == state_.slots.end())
    {
        offer.denial = TrainingDenial::not_active;
        return offer;
    }
    // Any experience is enough: only the race's limit and the end of the
    // class's experience table hold a class back.
    offer.classes = rules_->classes_to_train(member(id).character.sheet(),
                                             std::numeric_limits<unsigned>::max());
    if (offer.classes.empty())
    {
        offer.denial = TrainingDenial::highest_level;
    }
    return offer;
}

void CampaignParty::train_by_sting(MemberId id, std::vector<std::string> spells)
{
    editable();
    if (sting_training(id).denial != TrainingDenial::none)
    {
        throw std::runtime_error("No class of this member can rise");
    }
    const auto &before = member(id);
    auto choice = rules_->default_advancement(before.character.sheet());
    choice.spells = std::move(spells);
    auto random = state_.random_state;
    rules_->roll_advancement(before.character.sheet(), std::numeric_limits<unsigned>::max(), choice,
                             random);
    auto advanced = preview_level(id, choice);
    advanced.experience =
        rules_->experience_after_advance(before.character.sheet(), before.experience);
    edit(id) = std::move(advanced);
    state_.random_state = random;
}

rules::TrainingChoiceGroup CampaignParty::hall_lessons(MemberId id, unsigned class_mask) const
{
    if (!rules_->trains_at_halls())
    {
        return {};
    }
    auto sheet = member(id).character.sheet();
    if (sheet.original)
    {
        sheet.original->experience = static_cast<int>(member(id).experience);
    }
    std::vector<std::string> classes;
    for (const auto klass :
         original_mask_classes(class_mask, original::game_of(rules_->identity())))
    {
        classes.emplace_back(klass);
    }
    return rules_->hall_training_options(sheet, classes);
}

void CampaignParty::train_hall_lesson(MemberId id, unsigned class_mask, const std::string &grant)
{
    editable();
    const auto &before = member(id);
    const auto options = hall_lessons(id, class_mask).options;
    const auto fee = original_training_fee(original::game_of(rules_->identity()));
    if (std::ranges::find(state_.slots, id) == state_.slots.end() || before.vitals.dead ||
        before.vitals.hit_points <= 0 || gold_value(state_.wealth, coin_rates()) < fee ||
        std::ranges::none_of(options,
                             [&grant](const auto &option)
                             {
                                 return option.id == grant;
                             }))
    {
        throw std::runtime_error("The hall cannot teach this lesson now");
    }
    // A petition can change level. Record it in the chronological advancement
    // stream, as drains are, so later rests and regained levels replay in order.
    auto changed = before;
    auto random = state_.random_state;
    rules::AdvancementChoice choice;
    choice.training["hall_petition"] = {grant};
    rules_->roll_advancement(changed.character.sheet(), changed.experience, choice, random);
    if (!changed.character.advance(*rules_, changed.vitals, choice))
    {
        throw std::runtime_error("The hall could not complete this petition");
    }
    const auto purse = pay_gold(state_.wealth, fee, coin_rates()).purse;
    edit(id) = std::move(changed);
    state_.wealth = purse;
    reconcile_wealth(state_);
    state_.random_state = random;
}

ExperienceOffer CampaignParty::experience_offer(MemberId id, TrainingHall hall) const
{
    const auto &m = member(id);
    const auto next_level = this->next_level(m);
    ExperienceOffer offer;
    if (next_level)
    {
        const auto level = next_level - 1;
        offer.fee = experience_session_fee(level);
        offer.experience =
            (rules_->experience_for_level(next_level) - rules_->experience_for_level(level)) / 2;
    }
    const auto active =
        std::find(state_.slots.begin(), state_.slots.end(), id) != state_.slots.end();
    if (!trains_any(hall, m.character.sheet().level_classes))
    {
        offer.denial = TrainingDenial::other_hall;
    }
    else if (!active || m.vitals.dead)
    {
        offer.denial = TrainingDenial::not_active;
    }
    else if (!next_level)
    {
        offer.denial = TrainingDenial::highest_level;
    }
    else if (m.experience >= rules_->experience_for_level(next_level))
    {
        offer.denial = TrainingDenial::ready_to_advance;
    }
    else if (m.hall_experience_level == next_level - 1)
    {
        offer.denial = TrainingDenial::already_trained;
    }
    else if (gold_value(state_.wealth, coin_rates()) < offer.fee)
    {
        offer.denial = TrainingDenial::gold;
    }
    return offer;
}

void CampaignParty::buy_experience(MemberId id, TrainingHall hall)
{
    editable();
    const auto offer = experience_offer(id, hall);
    if (offer.denial != TrainingDenial::none)
    {
        throw std::runtime_error("The training hall cannot sell this member experience");
    }
    auto &m = edit(id);
    m.experience += offer.experience;
    m.hall_experience_level = rules_->advancement_options(m.character.sheet()).level - 1;
    state_.wealth = pay_gold(state_.wealth, offer.fee, coin_rates()).purse;
    reconcile_wealth(state_);
}

TrainingDenial CampaignParty::skill_training_denial(MemberId id, TrainingHall hall) const
{
    const auto &m = member(id);
    const auto active =
        std::find(state_.slots.begin(), state_.slots.end(), id) != state_.slots.end();
    const auto &trained = m.character.hall_training();
    if (!trains_any(hall, m.character.sheet().level_classes))
    {
        return TrainingDenial::other_hall;
    }
    if (!active || m.vitals.dead)
    {
        return TrainingDenial::not_active;
    }
    // A Manual of Bodily Health is recorded with the hall training, but is none.
    const auto last_trained = std::find_if(trained.rbegin(), trained.rend(),
                                           [](const auto &entry)
                                           {
                                               return !entry.grant.starts_with("boon:");
                                           });
    if (last_trained != trained.rend() &&
        last_trained->level == static_cast<unsigned>(m.character.sheet().level))
    {
        return TrainingDenial::already_trained;
    }
    if (gold_value(state_.wealth, coin_rates()) < proficiency_training_fee)
    {
        return TrainingDenial::gold;
    }
    return TrainingDenial::none;
}

rules::TrainingChoiceGroup CampaignParty::skill_lessons(MemberId id, TrainingHall hall) const
{
    std::vector<std::string> classes;
    for (const auto klass : hall_classes(hall))
    {
        classes.emplace_back(klass);
    }
    return rules_->hall_training_options(member(id).character.sheet(), classes);
}

void CampaignParty::train_skill(MemberId id, TrainingHall hall, const std::string &grant)
{
    editable();
    const auto lessons = skill_lessons(id, hall).options;
    const auto fee = skill_training_fee(grant);
    if (skill_training_denial(id, hall) != TrainingDenial::none ||
        std::none_of(lessons.begin(), lessons.end(),
                     [&](const auto &lesson)
                     {
                         return lesson.id == grant;
                     }) ||
        gold_value(state_.wealth, coin_rates()) < fee)
    {
        throw std::runtime_error("The training hall cannot teach this lesson");
    }
    auto character = member(id).character;
    character.train_at_hall(*rules_, grant);
    edit(id).character = std::move(character);
    state_.wealth = pay_gold(state_.wealth, fee, coin_rates()).purse;
    reconcile_wealth(state_);
}

bool CampaignParty::can_advance(MemberId id) const
{
    // Under rules that train at halls a level is gained only there.
    return !rules_->trains_at_halls() && ready_to_advance(id);
}

bool CampaignParty::ready_to_advance(MemberId id) const
{
    if (combat_ || state_.short_rest || state_.spell_rest || state_.training_rest)
    {
        return false;
    }

    return level_due(member(id));
}

bool CampaignParty::level_due(const PartyMember &character) const
{
    if (character.vitals.dead || made_by_simulacrum(character))
    {
        return false;
    }

    // A Buck Rogers character's career and level are in its record.
    if (const auto crew = original::buck_rogers_record_of(record_of(character)))
    {
        return original::training_refusal(crew->creature, original::game_of(rules_->identity())) ==
               original::TrainingRefusal::none;
    }

    return next_level(character) &&
           rules_->ready_to_advance(character.character.sheet(), character.experience);
}

unsigned CampaignParty::next_level(const PartyMember &m) const
{
    const auto level = rules_->advancement_options(m.character.sheet()).level;
    const auto hall = training_hall_for_class(m.character.creation_data().character_class);
    // The cap is the SRD's; the original rules' own tables cap their levels
    // (Pools of Darkness's at 40, Curse's at its classes' limits).
    const bool srd_cap = hall && !m.character.sheet().original;
    return srd_cap && level > hall_level_limit ? 0 : level;
}

std::vector<rules::AdvancementOption> CampaignParty::advancement_classes(MemberId id) const
{
    return rules_->advancement_classes(member(id).character.sheet());
}

rules::AdvancementOptions
CampaignParty::advancement_options(MemberId id, const rules::AdvancementChoice &choice) const
{
    return rules_->advancement_options(member(id).character.sheet(), choice);
}

rules::AdvancementChoice CampaignParty::default_advancement(MemberId id) const
{
    return rules_->default_advancement(member(id).character.sheet());
}

PartyMember CampaignParty::preview_advancement(MemberId id,
                                               const rules::AdvancementChoice &choice) const
{
    if (!ready_to_advance(id))
    {
        throw std::runtime_error("This character is not ready to level up");
    }
    return preview_level(id, choice);
}

PartyMember CampaignParty::preview_level(MemberId id, const rules::AdvancementChoice &choice) const
{
    auto next = member(id);
    const auto level = next.character.sheet().level;
    // The rules check a level taken in another class (MULTI-1) themselves.
    const auto &starting = next.character.creation_data().character_class;
    if ((choice.character_class.empty() || choice.character_class == starting) &&
        rules_->default_advancement(next.character.sheet()).spell_learning &&
        !choice.spell_learning)
    {
        throw std::runtime_error("Independent spell learning choices are required");
    }
    for (const auto &group : rules_->advancement_options(next.character.sheet(), choice).training)
    {
        const auto found = choice.training.find(group.id);
        if (found == choice.training.end() || found->second.size() != group.count)
        {
            throw std::runtime_error("Complete required advancement training");
        }
    }
    if (!next.character.advance(*rules_, next.vitals, choice) ||
        next.character.sheet().level != level + 1)
    {
        throw std::runtime_error("Unsupported advancement");
    }
    return next;
}

void CampaignParty::advance(MemberId id, const rules::AdvancementChoice &choice)
{
    editable();
    // What the level leaves to chance is rolled into the choice, so the saved
    // level is made again the same.
    const auto &before = member(id);
    auto random = state_.random_state;
    auto rolled = choice;
    rules_->roll_advancement(before.character.sheet(), before.experience, rolled, random);
    auto advanced = preview_advancement(id, rolled);
    advanced.experience =
        rules_->experience_after_advance(before.character.sheet(), before.experience);
    // The preview did everything that can throw; installing it cannot, so
    // the party is not copied to commit it (Effective C++ Item 29).
    edit(id) = std::move(advanced);
    state_.random_state = random;
}

void CampaignParty::keep_lasting_change(MemberId id, const rules::AdvancementChoice &change)
{
    editable();
    auto changed = member(id);
    if (!changed.character.advance(*rules_, changed.vitals, change))
    {
        throw std::runtime_error("The change cannot be kept");
    }
    changed.experience = rules_->experience_after_lasting_change(changed.character.sheet(), change,
                                                                 changed.experience);
    edit(id) = std::move(changed);
}

void CampaignParty::keep_class_change(MemberId id, const rules::AdvancementChoice &change)
{
    editable();
    const auto &candidate = member(id);
    if (!original::changes_class(candidate.character.sheet(), candidate.vitals))
    {
        throw std::invalid_argument("The character cannot change to that class");
    }
    const auto before = state_;
    try
    {
        keep_lasting_change(id, change);
        for (const auto item : std::vector(member(id).equipped))
        {
            const auto entry = member(id).character.inventory().find(item);
            if (!entry)
            {
                continue;
            }
            const auto &key = entry->get().definition_id;
            if (!rules_->can_use_item(member(id).character.sheet(), key) &&
                !rules_->cursed_item(key))
            {
                unequip(id, item);
            }
        }
    }
    catch (...)
    {
        state_ = before;
        throw;
    }
}

bool CampaignParty::drain_level(MemberId id)
{
    editable();
    const auto &before = member(id);
    if (before.vitals.dead)
    {
        return true;
    }
    auto random = state_.random_state;
    const auto change = rules_->scripted_level_drain(sheet_with_current_experience(before), random);
    if (!change)
    {
        return false;
    }
    keep_lasting_change(id, *change);
    state_.random_state = random;
    return true;
}

rules::SpellChoiceOptions CampaignParty::spell_choice_options(MemberId id) const
{
    return rules_->spell_choice_options(sheet_as_worn(member(id)), rest_spell_context());
}

const std::vector<std::string> &CampaignParty::spell_plan(MemberId id) const
{
    const auto &m = member(id);
    const auto plan = state_.spell_plans.find(id);
    return plan == state_.spell_plans.end() ? m.character.sheet().prepared_spells : plan->second;
}

void CampaignParty::set_spell_plan(MemberId id, std::vector<std::string> prepared)
{
    constexpr auto context = rules::SpellChoiceContext::long_rest;
    auto sheet = sheet_as_worn(member(id));
    const rules::SpellChoices asked{{}, prepared};
    rules_->validate_rest_preparations(sheet, asked, context);
    rules_->apply_spell_choices(sheet, asked, context, rules::ChoiceCompleteness::complete);
    state_.spell_plans.insert_or_assign(id, std::move(prepared));
}

rules::SpellChoices CampaignParty::planned_rest_spells(const PartyMember &m) const
{
    constexpr auto context = rules::SpellChoiceContext::long_rest;
    const auto can_prepare = [&](const rules::SpellChoices &choice)
    {
        auto sheet = sheet_as_worn(m);
        try
        {
            rules_->validate_rest_preparations(sheet, choice, context);
            rules_->apply_spell_choices(sheet, choice, context,
                                        rules::ChoiceCompleteness::complete);
            return true;
        }
        catch (const std::runtime_error &)
        {
            return false;
        }
    };
    if (const auto plan = state_.spell_plans.find(m.id); plan != state_.spell_plans.end())
    {
        rules::SpellChoices asked{{}, plan->second};
        if (can_prepare(asked))
        {
            return asked;
        }
    }
    const auto &previous = m.character.sheet().prepared_spells;
    rules::SpellChoices fallback{{}, previous};
    if (previous.empty() || can_prepare(fallback))
    {
        return fallback;
    }
    // A loss of levels or equipment may invalidate the current preparation as
    // well as the saved plan. Relearn the copies the caster can still prepare.
    fallback.prepared->clear();
    for (const auto &spell : previous)
    {
        fallback.prepared->push_back(spell);
        if (!can_prepare(fallback))
        {
            fallback.prepared->pop_back();
        }
    }
    return fallback;
}

void CampaignParty::apply_available_spell_plans()
{
    while (state_.spell_rest && !state_.spells_after_short_rest)
    {
        const auto id = state_.spell_rest->members.front();
        if (!state_.spell_plans.contains(id))
        {
            return;
        }
        choose_spells(id, planned_rest_spells(member(id)));
    }
}

rules::CharacterSheet CampaignParty::sheet_as_worn(const PartyMember &m) const
{
    return rules_->sheet_as_worn(m.character.sheet(), equipped_definitions(m));
}

rules::CharacterSheet CampaignParty::spell_target_as_worn(const PartyMember &m) const
{
    return rules_->spell_target_as_worn(m.character.sheet(), equipped_definitions(m));
}

rules::SpellChoiceContext CampaignParty::rest_spell_context() const
{
    return state_.spells_after_short_rest ? rules::SpellChoiceContext::short_rest
                                          : rules::SpellChoiceContext::long_rest;
}

PartyMember CampaignParty::preview_spell_choices(MemberId id,
                                                 const rules::SpellChoices &choices) const
{
    outside_combat();
    if (state_.short_rest)
    {
        throw std::runtime_error("Finish resting before spell choices");
    }
    if (!state_.spell_rest || state_.spell_rest->completed_minutes != state_.time_minutes ||
        state_.spell_rest->completed_subminute_milliseconds != state_.subminute_milliseconds ||
        std::find(state_.spell_rest->members.begin(), state_.spell_rest->members.end(), id) ==
            state_.spell_rest->members.end())
    {
        throw std::runtime_error("No completed Long Rest spell choices");
    }
    auto candidate = member(id);
    rules_->validate_rest_preparations(sheet_as_worn(candidate), choices, rest_spell_context());
    candidate.character.choose_spells(*rules_, choices, state_.spell_rest->ticket.session,
                                      rest_spell_context());
    rules_->validate_character_state(candidate.character.sheet(), candidate.vitals);
    return candidate;
}

void CampaignParty::choose_spells(MemberId id, const rules::SpellChoices &choices)
{
    (void)preview_spell_choices(id, choices);
    // Under rules that rest any length the rest goes on while the member
    // memorizes what its choice adds, and only then are its spells back.
    const auto memorized = rest_to_memorize(id, choices);
    auto candidate = preview_spell_choices(id, memorized);
    if (rules_->rests_any_length())
    {
        rules_->end_rest(candidate.vitals, candidate.character.sheet());
    }
    // The preview did everything that can throw; what is left cannot.
    edit(id) = std::move(candidate);
    std::erase(state_.spell_rest->members, id);
    if (state_.spell_rest->members.empty())
    {
        last_rest_minutes_ = state_.spell_rest->rested_minutes;
        state_.spell_rest.reset();
    }
}

void CampaignParty::keep_rest_spells(MemberId id)
{
    outside_combat();
    if (!state_.spell_rest ||
        std::find(state_.spell_rest->members.begin(), state_.spell_rest->members.end(), id) ==
            state_.spell_rest->members.end())
    {
        throw std::runtime_error("No Long Rest spell choice to decline");
    }
    // A member that memorizes nothing still scribes what it marked.
    (void)rest_to_memorize(id, {});
    std::erase(state_.spell_rest->members, id);
    if (state_.spell_rest->members.empty())
    {
        last_rest_minutes_ = state_.spell_rest->rested_minutes;
        state_.spell_rest.reset();
    }
}

PartyMember CampaignParty::preview_rest_training(RestTicket ticket, MemberId id,
                                                 std::span<const std::string> selections) const
{
    outside_combat();
    const auto &rest = state_.training_rest;
    if (state_.spell_rest || state_.short_rest || !rest || rest->ticket != ticket ||
        rest->completed_minutes != state_.time_minutes ||
        rest->completed_subminute_milliseconds != state_.subminute_milliseconds ||
        std::find(rest->members.begin(), rest->members.end(), id) == rest->members.end())
    {
        throw std::runtime_error("No completed Long Rest training choice");
    }
    // A Short Rest changes only some choices; the rules accept any of them.
    const auto offered = rules_->rest_training_options(
        member(id).character.sheet(),
        state_.training_after_short_rest ? RestKind::short_rest : RestKind::long_rest);
    for (const auto &pick : selections)
    {
        if (std::none_of(offered.begin(), offered.end(),
                         [&](const auto &choice)
                         {
                             return std::any_of(choice.group.options.begin(),
                                                choice.group.options.end(),
                                                [&](const auto &option)
                                                {
                                                    return option.id == pick;
                                                });
                         }))
        {
            throw std::runtime_error("Not a choice this rest can change");
        }
    }
    auto candidate = member(id);
    candidate.character.replace_rest_training(*rules_, selections, ticket.session);
    rules_->validate_character_state(candidate.character.sheet(), candidate.vitals);
    return candidate;
}

void CampaignParty::replace_rest_training(RestTicket ticket, MemberId id,
                                          std::span<const std::string> selections)
{
    auto candidate = preview_rest_training(ticket, id, selections);
    // The preview did everything that can throw; what is left cannot.
    edit(id) = std::move(candidate);
    std::erase(state_.training_rest->members, id);
    if (state_.training_rest->members.empty())
    {
        state_.training_rest.reset();
    }
}

void CampaignParty::keep_rest_training(RestTicket ticket, MemberId id)
{
    // Keeping the current legal set consumes exactly the same entitlement.
    const auto options = rules_->rest_training_options(
        member(id).character.sheet(),
        state_.training_after_short_rest ? RestKind::short_rest : RestKind::long_rest);
    if (options.empty())
    {
        throw std::runtime_error("No Long Rest training choice to decline");
    }
    std::vector<std::string> current;
    for (const auto &choice : options)
    {
        current.insert(current.end(), choice.selected.begin(), choice.selected.end());
    }
    replace_rest_training(ticket, id, current);
}

void CampaignParty::advance_time(std::chrono::milliseconds elapsed)
{
    outside_combat();
    const bool passes = elapsed != std::chrono::milliseconds::zero();
    if ((state_.spell_rest || state_.training_rest) && passes)
    {
        throw std::runtime_error("Finish Long Rest spell choices before advancing time");
    }
    // Everything that can throw comes first; then only moves.
    apply(state_, this->elapsed(state_, elapsed));
    if (passes)
    {
        state_.short_rest.reset();
    }
}

void CampaignParty::elapse(PartyState &state, std::chrono::milliseconds elapsed,
                           std::span<const MemberId> in_combat) const
{
    apply(state, this->elapsed(state, elapsed, in_combat));
}

CampaignParty::Elapsed CampaignParty::elapsed(const PartyState &state,
                                              std::chrono::milliseconds elapsed,
                                              std::span<const MemberId> in_combat) const
{
    if (elapsed < std::chrono::milliseconds::zero())
    {
        throw std::runtime_error("Time cannot run backwards");
    }
    const auto milliseconds = static_cast<std::uint64_t>(elapsed.count());
    const auto remainder = state.subminute_milliseconds + milliseconds % 60000;
    const auto minutes = milliseconds / 60000 + remainder / 60000;
    if (minutes > std::numeric_limits<std::uint64_t>::max() - state.time_minutes)
    {
        throw std::runtime_error("Campaign clock overflow");
    }
    Elapsed result{{},
                   {},
                   state.random_state,
                   state.time_minutes + minutes,
                   static_cast<unsigned>(remainder % 60000)};
    // The profile only feeds the rules' elapse, which changes nothing when no
    // time passes. A fight asks after every command, mostly with none.
    const bool time_passes = elapsed != std::chrono::milliseconds::zero();
    std::vector<rules::Participant> participants;
    for (const auto &member : state.roster)
    {
        if (std::find(in_combat.begin(), in_combat.end(), member.id) != in_combat.end())
        {
            continue;
        }
        std::string profile_data;

        if (time_passes)
        {
            profile_data =
                rules_->character_profile(member.character.sheet(), equipped_definitions(member))
                    .data;
        }

        participants.push_back({member.id,
                                "campaign-character",
                                member.character.sheet().name,
                                rules::Side::party,
                                {},
                                std::move(profile_data),
                                member.vitals});
    }

    if (time_passes)
    {
        rules_->elapse(participants, elapsed, result.random);
    }

    for (auto &participant : participants)
    {
        auto &vitals = *participant.state;
        const auto &sheet = member_in(state, participant.id).character.sheet();
        rules_->pass_time(vitals, sheet, state.time_minutes, result.time_minutes);
        // What the clock changes on the member for good (AD&D aging's years)
        // and the items that go with the time.
        std::optional<Character> changed;
        for (const auto &change :
             rules_->clock_changes(sheet, vitals, state.time_minutes, result.time_minutes))
        {
            if (!changed)
            {
                changed = member_in(state, participant.id).character;
            }
            if (!changed->advance(*rules_, vitals, change))
            {
                throw std::runtime_error("The clock's change cannot be kept");
            }
        }
        const auto &character = changed ? *changed : member_in(state, participant.id).character;
        if (auto inventory = lasting_inventory(*rules_, character, vitals))
        {
            if (!changed)
            {
                changed = character;
            }
            changed->replace_inventory(std::move(*inventory));
        }
        if (changed)
        {
            result.characters.emplace_back(participant.id, std::move(*changed));
        }
        result.vitals.emplace_back(participant.id, std::move(vitals));
    }
    return result;
}

void CampaignParty::apply(PartyState &state, Elapsed elapsed) noexcept
{
    for (auto &[id, vitals] : elapsed.vitals)
    {
        for (auto &member : state.roster)
        {
            if (member.id == id)
            {
                member.vitals = std::move(vitals);
                break; // A roster holds an id once (validate).
            }
        }
    }
    for (auto &[id, character] : elapsed.characters)
    {
        for (auto &member : state.roster)
        {
            if (member.id != id)
            {
                continue;
            }
            member.character = std::move(character);
            const auto &kept = member.character.inventory();
            std::erase_if(member.equipped,
                          [&kept](std::uint64_t item)
                          {
                              return !kept.find(item);
                          });
            std::erase_if(member.item_sources,
                          [&kept](const auto &source)
                          {
                              return !kept.find(source.first);
                          });
            break; // A roster holds an id once (validate).
        }
    }
    state.random_state = elapsed.random;
    state.time_minutes = elapsed.time_minutes;
    state.subminute_milliseconds = elapsed.subminute_milliseconds;
}

namespace
{
bool tries_door(const PartyMember &m, DoorMethod method)
{
    const bool conscious = !m.vitals.dead && m.vitals.hit_points > 0;
    // A Rogue's levels, starting or taken later (MULTI-1), or under the
    // original rules a thief's: the original offers Pick to a party with one.
    const auto &classes = m.character.sheet().level_classes;
    const bool picks = std::ranges::find(classes, "rogue") != classes.end() ||
                       std::ranges::find(classes, "thief") != classes.end();
    return conscious && (method == DoorMethod::bash || picks);
}

bool carries_thieves_tools(const PartyMember &m)
{
    const auto &items = m.character.inventory().items();
    return std::any_of(items.begin(), items.end(),
                       [](const auto &item)
                       {
                           return item.definition_id == "thieves_tools";
                       });
}

// The Magic Lock Picks a member carries, if any (SECRET-1).
std::optional<std::uint64_t> magic_lock_picks(const PartyMember &m)
{
    const auto &items = m.character.inventory().items();
    const auto picks = std::find_if(items.begin(), items.end(),
                                    [](const auto &item)
                                    {
                                        return item.definition_id == "magic_lock_picks";
                                    });
    return picks == items.end() ? std::nullopt : std::optional{picks->id};
}

// The difficulty that gives a check with `modifier` twice as many winning d20
// faces as `difficulty` does, which doubles the chance (LOCK-1).
int doubled_chance_difficulty(int difficulty, int modifier)
{
    const int winning_faces = std::clamp(21 - (difficulty - modifier), 0, 20);
    return std::min(difficulty, 21 - 2 * winning_faces + modifier);
}
} // namespace

bool CampaignParty::can_try_door(DoorMethod method) const
{
    return std::any_of(state_.slots.begin(), state_.slots.end(),
                       [&](MemberId id)
                       {
                           if (!id)
                           {
                               return false;
                           }
                           const auto &m = member(id);
                           return method == DoorMethod::knock
                                      ? rules_->can_cast_exploration_spell(m.character.sheet(),
                                                                           m.vitals, "knock")
                                      : tries_door(m, method);
                       });
}

std::vector<DoorAttempt> CampaignParty::try_door(DoorMethod method, int difficulty)
{
    editable();
    if (method == DoorMethod::knock)
    {
        return cast_knock(difficulty);
    }
    std::vector<DoorAttempt> attempts;
    auto random_state = state_.random_state;
    for (auto id : state_.slots)
    {
        if (!id)
        {
            continue;
        }
        const auto &m = member(id);
        if (!tries_door(m, method))
        {
            continue;
        }
        auto gear = equipped_definitions(m);
        // A Rogue with Magic Lock Picks picks with Advantage and uses a set up.
        const auto picks = method == DoorMethod::pick ? magic_lock_picks(m) : std::nullopt;
        if (picks)
        {
            gear.emplace_back("magic_lock_picks");
        }
        const auto roll =
            method == DoorMethod::bash
                ? rules_->roll_ability_check_against(m.character.sheet(), m.vitals, gear,
                                                     rules::Ability::strength, "athletics",
                                                     difficulty, random_state)
                : rules_->roll_ability_check_against(m.character.sheet(), m.vitals, gear,
                                                     rules::Ability::dexterity, "sleight_of_hand",
                                                     difficulty, random_state);
        const bool thieves_tools = method == DoorMethod::pick && carries_thieves_tools(m);
        const int needed = thieves_tools
                               ? doubled_chance_difficulty(difficulty, roll.total - roll.die)
                               : difficulty;
        attempts.push_back({id, roll, needed, thieves_tools, picks.has_value()});
        if (picks)
        {
            keep_item_uses(member_in(state_, id), *picks,
                           m.character.inventory().find(*picks)->get().quantity - 1, game());
        }
        if (roll.total >= needed)
        {
            break;
        }
    }
    state_.random_state = random_state;
    return attempts;
}

std::vector<SecretDoorRoll> CampaignParty::search_for_secret_door(bool searching)
{
    editable();
    std::vector<SecretDoorRoll> rolls;
    for (const auto id : state_.slots)
    {
        if (!id)
        {
            continue;
        }
        const auto &m = member(id);
        const int needed =
            (searching ? 1 : 0) + (m.character.creation_data().race == "elf" ? 1 : 0);
        if (m.vitals.dead || m.vitals.hit_points <= 0 || needed == 0)
        {
            continue;
        }
        const RollPurpose purpose(m.character.sheet().name + ": search for a secret door");
        rolls.push_back({id, roll_die(state_.random_state, 6), needed});
        if (rolls.back().die <= needed)
        {
            break;
        }
    }
    return rolls;
}

std::optional<MemberId> CampaignParty::cast_exploration_spell(std::string_view spell, MemberId only)
{
    editable();
    auto next = state_;
    for (const auto id : next.slots)
    {
        if (!id || (only && id != only))
        {
            continue;
        }
        auto &caster = member_in(next, id);
        if (rules_->can_cast_exploration_spell(caster.character.sheet(), caster.vitals, spell))
        {
            rules_->cast_exploration_spell(caster.character.sheet(), caster.vitals, spell);
            state_ = std::move(next);
            return id;
        }
    }
    return std::nullopt;
}

std::vector<DoorAttempt> CampaignParty::cast_knock(int difficulty)
{
    // The first active member able to cast it does; the lock always opens.
    auto next = state_;
    for (const auto id : next.slots)
    {
        if (!id)
        {
            continue;
        }
        auto &caster = member_in(next, id);
        if (!rules_->can_cast_exploration_spell(caster.character.sheet(), caster.vitals, "knock"))
        {
            continue;
        }
        rules_->cast_exploration_spell(caster.character.sheet(), caster.vitals, "knock");
        state_ = std::move(next);
        return {{id, {0, difficulty}, difficulty}};
    }
    throw std::runtime_error("No member can cast Knock");
}

void CampaignParty::recover_duelist(MemberId id)
{
    editable();
    auto next = state_;
    auto &champion = member_in(next, id);
    if (champion.vitals.dead || champion.vitals.hit_points > 0)
    {
        return;
    }
    rules_->set_hit_points(champion.vitals, champion.character.sheet(), 1);
    state_ = std::move(next);
}

bool CampaignParty::temple_service_helps(MemberId target, rules::TempleService service) const
{
    if (std::find(state_.slots.begin(), state_.slots.end(), target) == state_.slots.end())
    {
        return false;
    }
    const auto &current = member(target);
    return rules_->temple_service_helps(current.character.sheet(), current.vitals, service) ||
           (service == rules::TempleService::remove_curse && !current.vitals.dead &&
            needs_item_uncursed(*rules_, current));
}

bool CampaignParty::under_bestowed_curse(const PartyMember &member) const
{
    // A temple refuses the dead, whom the spell still helps.
    auto state = member.vitals;
    state.dead = false;
    return rules_->temple_service_helps(member.character.sheet(), state,
                                        rules::TempleService::remove_curse);
}

void CampaignParty::relieve_of_cursed_items(PartyMember &member, bool curse_lifted) const
{
    using Relief = rules::CursedItemRelief;
    const auto relief = rules_->cursed_item_relief();
    if (relief == Relief::all_worn_lost)
    {
        put_down_cursed_items(*rules_, member);
        return;
    }
    if (curse_lifted)
    {
        return;
    }
    const auto worn = [&member](std::uint64_t id)
    {
        return std::ranges::find(member.equipped, id) != member.equipped.end();
    };
    const auto items = member.character.inventory().items();
    const auto cursed =
        std::ranges::find_if(items,
                             [&](const InventoryItem &item)
                             {
                                 return rules_->cursed_item(item.definition_id) &&
                                        (worn(item.id) || relief != Relief::first_worn_put_away);
                             });
    if (cursed == items.end())
    {
        return;
    }
    const auto id = cursed->id;
    if (relief == Relief::first_uncursed)
    {
        lift_item_curse(member, id);
        return;
    }
    const auto gear_before = equipped_definitions(member);
    std::erase(member.equipped, id);
    forget_spells_lost_with_gear(member, gear_before);
}

bool CampaignParty::stone_to_flesh_blocked(MemberId target) const
{
    if (!temple_service_helps(target, rules::TempleService::stone_to_flesh))
    {
        return false;
    }
    const auto &m = member(target);
    return !rules_->temple_service_helps(spell_target_as_worn(m), m.vitals,
                                         rules::TempleService::stone_to_flesh);
}

// What coming back from death costs the member for good, in its level history.
void CampaignParty::take_revival_changes(PartyMember &raised, rules::Revival by) const
{
    for (const auto &change : rules_->revival_changes(raised.character.sheet(), by, raised.vitals))
    {
        if (!raised.character.advance(*rules_, raised.vitals, change))
        {
            throw std::runtime_error("The raised member cannot take its change");
        }
    }
}

void CampaignParty::temple_service(MemberId target, rules::TempleService service,
                                   std::uint32_t price_gp)
{
    editable();
    if (std::find(state_.slots.begin(), state_.slots.end(), target) == state_.slots.end())
    {
        throw std::runtime_error("Temple target must be active");
    }
    if (!temple_service_helps(target, service))
    {
        throw std::runtime_error("The temple's service would not help the member");
    }
    if (gold_value(state_.wealth, coin_rates()) < price_gp)
    {
        throw std::runtime_error("Party cannot afford temple service");
    }
    auto next = state_;
    auto &patient = member_in(next, target);
    next.wealth = pay_gold(next.wealth, price_gp, coin_rates()).purse;
    reconcile_wealth(next);
    const auto sheet = spell_target_as_worn(patient);
    const bool cursed = under_bestowed_curse(patient);
    if (rules_->temple_service_helps(sheet, patient.vitals, service))
    {
        const bool was_dead = patient.vitals.dead;
        rules_->temple_service(patient.vitals, sheet, service, next.random_state);
        if (was_dead && !patient.vitals.dead)
        {
            take_revival_changes(patient, rules::Revival::temple);
        }
        if (service == rules::TempleService::restoration)
        {
            keep_lasting_changes(*rules_, patient);
        }
    }
    if (service == rules::TempleService::remove_curse)
    {
        relieve_of_cursed_items(patient, cursed);
    }
    state_ = std::move(next);
}

void CampaignParty::repair_at_temple()
{
    editable();
    if (!rules_->offers_temple_repair())
    {
        throw std::runtime_error("This temple does not offer Repair");
    }
    auto next = state_;
    for (const auto id : next.slots)
    {
        if (!id)
        {
            continue;
        }
        auto &patient = member_in(next, id);
        while (const auto change =
                   rules_->repair_temple_member(sheet_as_worn(patient), patient.vitals))
        {
            if (!patient.character.advance(*rules_, patient.vitals, *change))
            {
                throw std::runtime_error("Temple Repair could not restore the character");
            }
            patient.experience = rules_->experience_after_lasting_change(
                patient.character.sheet(), *change, patient.experience);
        }
    }
    state_ = std::move(next);
}

bool CampaignParty::can_be_harmed(MemberId id, const rules::HazardAttack &attack) const
{
    const auto &vitals = member(id).vitals;
    if (vitals.dead)
    {
        return false;
    }
    if (vitals.hit_points > 0)
    {
        return true;
    }
    // Only Secret's EclInflictDamage passes over a statue too.
    return attack.original_harms_fallen &&
           (vitals.description != original::stoned_description ||
            original::game_of(rules_->identity()) != GoldBoxGame::secret_of_the_silver_blades);
}

std::optional<HazardHit> CampaignParty::hazard_attack(const rules::HazardAttack &attack)
{
    editable();
    std::vector<MemberId> candidates;
    for (const auto id : state_.slots)
    {
        if (id && (attack.original_picks_anyone || can_be_harmed(id, attack)))
        {
            candidates.push_back(id);
        }
    }
    if (candidates.empty())
    {
        return std::nullopt;
    }
    const RollPurpose purpose("the member a hazard strikes");
    const auto target =
        candidates[roll_die(state_.random_state, static_cast<int>(candidates.size())) - 1];
    const auto result = hazard_attack(target, attack);
    return result ? std::optional<HazardHit>{{target, *result}} : std::nullopt;
}

std::optional<rules::HazardAttackResult>
CampaignParty::hazard_attack(MemberId target, const rules::HazardAttack &attack)
{
    editable();
    if (!can_be_harmed(target, attack))
    {
        return std::nullopt;
    }
    auto next = state_;
    auto &struck = member_in(next, target);
    auto result = rules_->hazard_attack(struck.vitals, struck.character.sheet(),
                                        equipped_definitions(struck), attack, next.random_state);
    state_ = std::move(next);
    return result;
}

unsigned CampaignParty::climbing_chance(MemberId id) const
{
    const auto &m = member(id);
    return rules_->climbing_chance(m.character.sheet(), m.vitals, equipped_definitions(m));
}

unsigned CampaignParty::thieves_tools_chance(MemberId id) const
{
    constexpr int difficulty = 15;
    const auto &m = member(id);
    if (!tries_door(m, DoorMethod::pick))
    {
        return 0;
    }
    const auto chance =
        rules_->check_chance(m.character.sheet(), m.vitals, equipped_definitions(m),
                             rules::Ability::dexterity, "sleight_of_hand", difficulty);
    return carries_thieves_tools(m) ? std::min(100U, chance * 2) : chance;
}

void CampaignParty::turn_to_stone(MemberId id)
{
    outside_combat();
    auto &m = edit(id);
    rules_->turn_to_stone(m.vitals, m.character.sheet());
}

std::optional<int> CampaignParty::saving_throw_bonus(MemberId id, rules::Ability ability) const
{
    const auto &m = member(id);
    return rules_->saving_throw_bonus(m.character.sheet(), equipped_definitions(m), ability);
}

unsigned CampaignParty::bash_chance(MemberId id, int difficulty) const
{
    const auto &m = member(id);
    return rules_->check_chance(m.character.sheet(), m.vitals, equipped_definitions(m),
                                rules::Ability::strength, "athletics", difficulty);
}

int CampaignParty::hit_point_maximum(MemberId id) const
{
    const auto &m = member(id);
    return rules_->hit_point_maximum(m.character.sheet(), m.vitals);
}

void CampaignParty::heal_living_members()
{
    editable();
    for (const auto id : state_.slots)
    {
        if (!id || member(id).vitals.dead || member(id).vitals.hit_points >= hit_point_maximum(id))
        {
            continue;
        }
        const auto maximum = hit_point_maximum(id);
        auto &m = edit(id);
        auto vitals = m.vitals;
        rules_->set_hit_points(vitals, m.character.sheet(), maximum);
        m.vitals = std::move(vitals);
    }
}

bool CampaignParty::restore_every_member()
{
    editable();
    auto next = state_;
    bool changed = false;
    for (const auto id : next.slots)
    {
        if (!id)
        {
            continue;
        }
        auto &restored = member_in(next, id);
        const auto maximum = rules_->hit_point_maximum(restored.character.sheet(), restored.vitals);
        changed = changed || restored.vitals.dead || restored.vitals.hit_points != maximum;
        // The original sets each status to okay: a statue's stone and death
        // go, and nothing else the member carries changes.
        restored.vitals.dead = false;
        restored.vitals.description.clear();
        rules_->set_hit_points(restored.vitals, restored.character.sheet(), maximum);
    }
    state_ = std::move(next);
    return changed;
}

void CampaignParty::keep_record_effects(MemberId id, std::span<const por::EffectRecord> effects)
{
    outside_combat();
    auto &joined = edit(id);
    const auto game = original::game_of(rules_->identity());
    const auto derived = original::Combatant::decode(profile(id).data, game);
    auto kept = original::saved_character_effects(effects, game);
    std::erase_if(kept,
                  [&derived](const original::Effect &effect)
                  {
                      return derived &&
                             std::ranges::find(derived->effects, effect.code,
                                               &original::Effect::code) != derived->effects.end();
                  });
    joined.vitals.resources = original::rested_state(kept);
}

int CampaignParty::restore_hit_points(MemberId id, int amount)
{
    editable();
    if (member(id).vitals.dead || amount <= 0)
    {
        return 0;
    }
    const int restored =
        std::min(amount, hit_point_maximum(id) - std::max(member(id).vitals.hit_points, 0));
    if (restored <= 0)
    {
        return 0;
    }
    auto &m = edit(id);
    auto vitals = m.vitals;
    rules_->set_hit_points(vitals, m.character.sheet(), std::max(vitals.hit_points, 0) + restored);
    m.vitals = std::move(vitals);
    return restored;
}

std::vector<rules::StatusEffectView> CampaignParty::status_effects(MemberId id) const
{
    const auto &m = member(id);
    auto effects = rules_->status_effects(m.character.sheet(), m.vitals);
    for (auto &worn : rules_->gear_effects(m.character.sheet(), readied_gear(id)))
    {
        const bool shown = std::ranges::any_of(effects,
                                               [&](const auto &effect)
                                               {
                                                   return effect.name.source == worn.name.source;
                                               });
        if (!shown)
        {
            effects.push_back(std::move(worn));
        }
    }
    return effects;
}

std::vector<std::string> CampaignParty::memorized_spells(MemberId id) const
{
    const auto &m = member(id);
    return rules_->memorized_spells(m.character.sheet(), m.vitals);
}

std::vector<rules::CampAction> CampaignParty::camp_actions(MemberId id) const
{
    const auto &m = member(id);
    if (std::find(state_.slots.begin(), state_.slots.end(), id) == state_.slots.end())
    {
        return {};
    }
    auto actions = rules_->camp_actions(m.character.sheet(), m.vitals);
    std::erase_if(actions,
                  [](const auto &action)
                  {
                      return action.id.starts_with("identify");
                  });
    return actions;
}

std::optional<MemberId> CampaignParty::identifier() const
{
    for (const auto id : state_.slots)
    {
        if (!id)
        {
            continue;
        }
        const auto &m = member(id);
        const auto actions = rules_->camp_actions(m.character.sheet(), m.vitals);
        if (std::any_of(actions.begin(), actions.end(),
                        [](const auto &action)
                        {
                            return action.id.starts_with("identify");
                        }))
        {
            return id;
        }
    }
    return std::nullopt;
}

bool CampaignParty::cast_identify(MemberId caster_id, MemberId holder_id, std::uint64_t item)
{
    editable();
    for (const auto id : {caster_id, holder_id})
    {
        if (std::find(state_.slots.begin(), state_.slots.end(), id) == state_.slots.end())
        {
            throw std::runtime_error("Identify is for active members");
        }
    }
    auto next = state_;
    auto &caster = member_in(next, caster_id);
    // The lowest slot first, as the rules offer them.
    const auto actions = rules_->camp_actions(caster.character.sheet(), caster.vitals);
    const auto spell = std::find_if(actions.begin(), actions.end(),
                                    [](const auto &action)
                                    {
                                        return action.id.starts_with("identify");
                                    });
    if (spell == actions.end())
    {
        throw std::runtime_error("That spell or feature cannot be used now");
    }
    auto &holder = member_in(next, holder_id);
    rules_->use_camp_action(caster.character.sheet(), caster.vitals, holder.character.sheet(),
                            holder.vitals, spell->id, next.random_state);
    const bool revealed = identify_item(holder, item);
    state_ = std::move(next);
    return revealed;
}

bool CampaignParty::magical(MemberId id, std::uint64_t item) const
{
    const auto &sources = member(id).item_sources;
    const auto source = sources.find(item);
    return source != sources.end() && por::is_magic(source->second.stored);
}

namespace
{
bool is_readied(const PartyMember &member, std::uint64_t item)
{
    return std::find(member.equipped.begin(), member.equipped.end(), item) != member.equipped.end();
}

// CampaignParty::scroll_actions() of a scroll taken as readied or not.
std::vector<rules::CampAction> scroll_actions_when(const rules::RulesModule &rules,
                                                   const PartyMember &reader, std::uint64_t item,
                                                   bool as_readied, bool shopkeeper = false)
{
    const auto carried = reader.character.inventory().find(item);
    // An original scroll is read readied, as its game's items menu asks
    // (viewchar.pas, UseItemMenu).
    const bool readied_original = carried && original_scroll(reader, item) && as_readied;

    if (!carried || (!rules::parse_scroll_key(carried->get().definition_id) && !readied_original &&
                     !charged_original(rules, reader, item)))
    {
        return {};
    }

    const auto key = rules_definition(reader, carried->get());

    if (readied_original && (shopkeeper || !is_readied(reader, item)) &&
        !rules.can_use_item(reader.character.sheet(), key))
    {
        return {};
    }

    const auto actions_for = [&](std::string_view definition)
    {
        return shopkeeper
                   ? rules.shopkeeper_scroll_actions(reader.character.sheet(), reader.vitals,
                                                     definition)
                   : rules.scroll_actions(reader.character.sheet(), reader.vitals, definition);
    };

    const auto game = original::game_of(reader.character.sheet().identity);
    if (readied_original && reader.item_sources.at(item).stored.type == 73 &&
        supports_scroll_bundles(game))
    {
        // Bundle selection appends each child's entries, including duplicates, in link order.
        // Old saves with a head only never supplied any child spells.
        std::vector<rules::CampAction> actions;
        const auto &children = reader.item_sources.at(item).bundle_scrolls;
        for (std::size_t n = 0; n < children.size(); ++n)
        {
            auto entries = actions_for(por::original_item_key(children[n].stored));

            for (auto &entry : entries)
            {
                entry.id = std::to_string(n) + "/" + entry.id;
                actions.push_back(std::move(entry));
            }
        }
        return actions;
    }

    return actions_for(key);
}
} // namespace

std::vector<rules::CampAction> CampaignParty::scroll_actions(MemberId id, std::uint64_t item) const
{
    const auto &reader = member(id);
    return scroll_actions_when(*rules_, reader, item, is_readied(reader, item));
}

namespace
{
// What a spell cast outside combat leaves to the campaign, for the spells
// Detect Magic, Friends, Read Magic, Find Traps and Remove Curse (MAGIC-2,
// MAGIC-6).
void keep_camp_spell(const rules::EquipmentRules &rules, PartyState &state, PartyMember &caster,
                     PartyMember &patient, std::string_view verb)
{
    if (verb.starts_with("detect_magic"))
    {
        constexpr std::uint64_t detect_magic_minutes = 10;
        state.detect_magic_until = state.time_minutes + detect_magic_minutes;
    }
    // Friends, as the original's from a scroll, which casts at the 6th level:
    // 2d4 more Charisma for six minutes, to at most 25.
    if (verb.starts_with("friends"))
    {
        state.friends_member = caster.id;
        const RollPurpose purpose("Friends' Charisma");
        state.friends_bonus = roll_die(state.random_state, 4) + roll_die(state.random_state, 4);
        state.friends_until = state.time_minutes + 6;
    }
    // Read Magic reveals the caster's scrolls, as the original's did when they
    // were opened while it lasted.
    if (verb.starts_with("read_magic"))
    {
        for (const auto &carried : caster.character.inventory().items())
        {
            if (rules::parse_scroll_key(carried.definition_id))
            {
                (void)identify_item(caster, carried.id);
            }
        }
    }
    // Find Traps lasts 30 minutes, as the original's.
    if (verb.starts_with("find_traps"))
    {
        state.find_traps_until = state.time_minutes + 30;
    }
    if (verb.starts_with("remove_curse"))
    {
        put_down_cursed_items(rules, patient);
    }
}
} // namespace

namespace
{
// What an original-rules spell cast outside a fight leaves the campaign
// (camp_spell_outcome): the party's item lists mark magic items while Detect
// Magic lasts, the caster's Charisma rises 2d4 to at most 25 while Friends
// lasts (magic.pas, SpellFriends), the party is warned of traps while Find
// Traps lasts, and the caster gains Spiritual Hammer's hammer unless it has
// one or carries 16 items (effhndlr.pas, EffSpiritualHammer).
void keep_spell_outcome(PartyState &state, PartyMember &caster,
                        const rules::CampSpellOutcome &outcome, const rules::RulesModule &module)
{
    const auto game = original::game_of(module.identity());
    const auto until = [&state](std::chrono::minutes lasting)
    {
        return state.time_minutes + static_cast<std::uint64_t>(lasting.count());
    };
    if (outcome.detect_magic.count() > 0)
    {
        state.detect_magic_until = std::max(state.detect_magic_until, until(outcome.detect_magic));
    }
    if (!outcome.gained)
    {
        return;
    }
    constexpr std::size_t most_items = 16;
    const auto &items = caster.character.inventory().items();
    const auto prior =
        std::ranges::find_if(items,
                             [game](const InventoryItem &item)
                             {
                                 const auto record = por::item_of_original_key(item.definition_id);
                                 return record && original::is_spiritual_hammer(*record, game);
                             });
    if (prior != items.end())
    {
        if (game != GoldBoxGame::treasures_of_the_savage_frontier)
        {
            return;
        }
        // Treasures' SpellSpiritualHammer removes the previous effect and
        // its item before dispatching the new hammer handler.
        remove_item(caster, prior->id);
    }
    if (caster.character.inventory().items().size() < most_items)
    {
        auto gained = *outcome.gained;
        if (gained.readied)
        {
            auto gear = equipped_definitions(caster);
            gear.push_back(gained.definition);
            try
            {
                (void)module.equipment_change(caster.character.sheet(), gear,
                                              static_cast<unsigned>(gear.size() - 1),
                                              rules::EquipmentOperation::equip);
            }
            catch (const std::runtime_error &)
            {
                // A blocked hand or class restriction leaves the hammer in the pack.
                gained.readied = false;
            }
        }
        keep_gained_item(caster, gained);
    }
}
} // namespace

CampCasting CampaignParty::read_scroll(MemberId user, std::uint64_t item, MemberId target,
                                       std::string_view action, bool underwater)
{
    return read_scroll_on(user, item, target, action, underwater, false);
}

CampCasting CampaignParty::read_shopkeeper_scroll(MemberId user, std::uint64_t item,
                                                  std::string_view action)
{
    return read_scroll_on(user, item, user, action, false, true);
}

CampCasting CampaignParty::read_scroll_on(MemberId user, std::uint64_t item, MemberId target,
                                          std::string_view action, bool underwater, bool shopkeeper)
{
    editable();
    require_active({user, target});
    // Exploration inventory can use a packed scroll without changing the reader's gear.
    const auto actions = scroll_actions_when(*rules_, member(user), item, true, shopkeeper);
    const auto chosen = std::find_if(actions.begin(), actions.end(),
                                     [&](const auto &a)
                                     {
                                         return a.id == action;
                                     });
    if (chosen == actions.end())
    {
        throw std::runtime_error("That spell cannot be read from the scroll now");
    }
    if (original_scroll(member(user), item) || charged_original(*rules_, member(user), item))
    {
        return read_original_scroll(user, item, target, *chosen, underwater);
    }
    const auto *resources = rules_->rest_resources();
    if (!resources)
    {
        throw std::runtime_error("These rules read no scrolls");
    }
    auto next = state_;
    auto &reader = member_in(next, user);
    const auto key = rules_definition(reader, reader.character.inventory().find(item)->get());
    auto &patient = member_in(next, chosen->whole_party ? user : target);
    bool cast = false;

    if (chosen->on_shopkeeper)
    {
        cast = rules_->use_shopkeeper_scroll(reader.character.sheet(), reader.vitals, key, action,
                                             next.random_state);
    }
    else if (chosen->whole_party)
    {
        auto party = camp_targets(next);
        cast = resources->use_party_scroll(reader.character.sheet(), reader.vitals, party, key,
                                           action, next.random_state);
    }
    else
    {
        cast = resources->use_scroll(reader.character.sheet(), reader.vitals,
                                     patient.character.sheet(), patient.vitals, key, action,
                                     next.random_state);
    }
    if (cast)
    {
        keep_camp_spell(*rules_, next, reader, patient, action.substr(2));
    }
    // The action's id begins with the spell's place on the scroll.
    const auto spells = rules::parse_scroll_key(key)->spells.size();
    keep_scroll_spells(reader, item, ((1U << spells) - 1) & ~(1U << (action[0] - '0')), game());
    state_ = std::move(next);
    return {.worked = cast};
}

// An original scroll's spell read outside a fight (viewchar.pas, UseItem):
// cast as the camp casts it, at the sixth level, and gone from the scroll,
// which goes with its last (magic.pas, RemoveSpellFromScroll). A charged item's
// power is used the same way, for a charge.
CampCasting CampaignParty::read_original_scroll(MemberId user, std::uint64_t item, MemberId target,
                                                const rules::CampAction &choice, bool underwater)
{
    auto next = state_;
    auto &reader = member_in(next, user);
    auto chosen = choice;
    auto &source = reader.item_sources.at(item);
    std::string key;
    unsigned bundled_spell = 0;
    const auto split = chosen.id.find('/');
    if (split != std::string::npos)
    {
        // AddScrollSpells tests identification on each child while building the menu.
        for (auto &child : source.bundle_scrolls)
        {
            if (rules_->reveals_scroll(reader.character.sheet(), reader.vitals,
                                       child.base.worn_location))
            {
                child.stored.hidden_name_words &= 0xf8;
                child.stored.raw[53] = child.stored.hidden_name_words;
            }
        }
        const auto &child = source.bundle_scrolls.at(std::stoul(chosen.id.substr(0, split)));
        chosen.id.erase(0, split + 1);
        key = por::original_item_key(child.stored);
        bundled_spell = child.stored.effect_codes.at(chosen.id[0] - '0') & 0x7f;
    }
    else
    {
        if (original_scroll(reader, item))
        {
            identify_item(reader, item);
        }
        key = rules_definition(reader, reader.character.inventory().find(item)->get());
    }
    const auto miscast = rules_->camp_miscast(reader.character.sheet(),
                                              equipped_definitions(reader), next.random_state);
    if (miscast == rules::CampMiscast::keeps_use)
    {
        state_.random_state = next.random_state;
        return {.worked = false, .miscast = true};
    }
    const bool astray = miscast != rules::CampMiscast::none;
    bool cast = false;

    if (chosen.on_shopkeeper && !astray)
    {
        cast = rules_->use_shopkeeper_scroll(reader.character.sheet(), reader.vitals, key,
                                             chosen.id, next.random_state);
    }
    else if (chosen.whole_party && !astray)
    {
        auto party = camp_targets(next);
        cast = rules_->use_original_party_scroll(reader.character.sheet(), reader.vitals, party,
                                                 key, chosen.id, next.random_state);
    }
    else if (!astray)
    {
        auto &patient = member_in(next, target);
        const bool was_dead = patient.vitals.dead;
        const bool cursed = under_bestowed_curse(patient);
        cast = rules_->use_original_scroll(reader.character.sheet(), reader.vitals,
                                           spell_target_as_worn(patient), patient.vitals, key,
                                           chosen.id, next.random_state, underwater);
        if (was_dead && !patient.vitals.dead)
        {
            take_revival_changes(patient, rules::Revival::spell);
        }
        keep_lasting_changes(*rules_, patient);
        remove_ended_items(*rules_, patient);
        if (cast && chosen.id.ends_with(":remove_curse"))
        {
            relieve_of_cursed_items(patient, cursed);
        }
    }
    if (cast)
    {
        keep_spell_outcome(
            next, reader,
            rules_->camp_spell_outcome(reader.character.sheet(), chosen.id, reader.vitals),
            *rules_);
    }
    if (bundled_spell)
    {
        spend_bundle_spell(reader, item, bundled_spell, *rules_);
        state_ = std::move(next);
        return {.worked = cast, .miscast = astray};
    }
    if (!original_scroll(reader, item))
    {
        spend_item_use(reader, item, game());
        state_ = std::move(next);
        return {.worked = cast, .miscast = astray};
    }
    // RemoveSpellFromScroll consumes the last matching spell in this record.
    const auto &codes = reader.item_sources.at(item).stored.effect_codes;
    auto spent = static_cast<std::size_t>(chosen.id[0] - '0');
    for (std::size_t at = spent + 1; at < codes.size(); ++at)
    {
        if ((codes[at] & 0x7F) == (codes[spent] & 0x7F))
        {
            spent = at;
        }
    }
    keep_original_scroll_spells(reader, item, ~(1U << spent));
    state_ = std::move(next);
    return {.worked = cast, .miscast = astray};
}

namespace
{
// What a walk of a scroll's records collects: the spells to copy, a spell
// once; those marked for the next rest; or every spell the member reads.
enum class ScrollWalk : std::uint8_t
{
    copies,
    marked,
    readings,
};

// Scribe and rest walk the linked scroll records in inventory order. Each native
// record holds three slots. The entry number identifies a slot in that walk.
std::vector<rules::ScrollCopy> original_scribing_entries(const rules::RulesModule &rules,
                                                         const PartyMember &member,
                                                         const InventoryItem &item, ScrollWalk walk)
{
    const auto entries = [&](const std::string &key, std::optional<unsigned> bundle_flags = {})
    {
        const auto &sheet = member.character.sheet();

        switch (walk)
        {
        case ScrollWalk::marked:
            return rules.pending_scribing(sheet, key);
        case ScrollWalk::readings:
            return rules.scroll_readings(sheet, member.vitals, key, bundle_flags);
        case ScrollWalk::copies:
            break;
        }

        return rules.scroll_copies(sheet, member.vitals, key, bundle_flags);
    };
    const auto source = member.item_sources.find(item.id);
    if (source == member.item_sources.end() || source->second.stored.type != 73 ||
        !supports_scroll_bundles(original::game_of(member.character.sheet().identity)))
    {
        return entries(rules_definition(member, item));
    }

    std::vector<rules::ScrollCopy> result;
    const auto &children = source->second.bundle_scrolls;
    const auto flags = source->second.stored.hidden_name_words;
    for (unsigned child = 0; child < children.size(); ++child)
    {
        for (auto copy : entries(por::original_item_key(children[child].stored), flags))
        {
            copy.entry += 3 * child;
            if (walk != ScrollWalk::copies ||
                std::ranges::find(result, copy.spell, &rules::ScrollCopy::spell) == result.end())
            {
                result.push_back(std::move(copy));
            }
        }
    }
    return result;
}
} // namespace

std::vector<CampaignParty::ScrollCopy> CampaignParty::copyable_spells(MemberId id,
                                                                      std::uint64_t item) const
{
    std::vector<ScrollCopy> copies;
    const auto &wizard = member(id);
    const auto carried = wizard.character.inventory().find(item);
    // The parsed key's spell names point into `key`.
    const auto key = carried ? rules_definition(wizard, carried->get()) : std::string{};
    if (rules_->plays_original_records())
    {
        // A spell marked on any scroll is being scribed already.
        const auto pending = pending_scribing(wizard);
        if (!carried)
        {
            return {};
        }
        copies = original_scribing_entries(*rules_, wizard, carried->get(), ScrollWalk::copies);
        std::erase_if(copies,
                      [&pending](const ScrollCopy &copy)
                      {
                          return std::ranges::any_of(pending,
                                                     [&copy](const auto &marked)
                                                     {
                                                         return marked.second.spell == copy.spell;
                                                     });
                      });
        return copies;
    }
    const auto scroll = rules::parse_scroll_key(key);
    if (!scroll || scroll->unidentified || !scroll->arcane || wizard.vitals.dead)
    {
        return copies;
    }
    for (unsigned n = 0; n < scroll->spells.size(); ++n)
    {
        const auto spell = std::string(scroll->spells[n].id);
        const bool listed = std::any_of(copies.begin(), copies.end(),
                                        [&](const auto &copy)
                                        {
                                            return copy.spell == spell;
                                        });
        if (const auto level = rules_->copyable_spell_level(wizard.character.sheet(), spell);
            level && !listed)
        {
            copies.push_back({n, spell, *level});
        }
    }
    return copies;
}

void CampaignParty::copy_scroll_spell(MemberId id, std::uint64_t item, unsigned entry)
{
    editable();
    if (std::find(state_.slots.begin(), state_.slots.end(), id) == state_.slots.end())
    {
        throw std::runtime_error("Only an active member copies a spell");
    }
    const auto copies = copyable_spells(id, item);
    const auto copy = std::find_if(copies.begin(), copies.end(),
                                   [&](const auto &c)
                                   {
                                       return c.entry == entry;
                                   });
    if (copy == copies.end())
    {
        throw std::runtime_error("That spell cannot be copied into the spellbook");
    }
    auto next = state_;
    auto &wizard = member_in(next, id);
    // The original's scribing takes no ink: the spell is marked, to be
    // scribed at the next rest (camp.pas, CampScribeMenu).
    if (rules_->plays_original_records())
    {
        const auto game = original::game_of(wizard.character.sheet().identity);
        if (supports_scroll_bundles(game))
        {
            const auto number = original::spell_number(copy->spell, game).value();
            mark_first_scribing_copy(wizard, original::native_spell(number, game));
        }
        else
        {
            mark_original_scroll_spell(wizard, item, entry);
        }
        state_ = std::move(next);
        return;
    }
    spend_magic_ink(wizard, copy->level);
    // Recorded with the hall training, so a save rebuilds the spellbook.
    wizard.character.train_at_hall(*rules_, "boon:scroll:" + copy->spell);
    const auto spells =
        rules::parse_scroll_key(wizard.character.inventory().find(item)->get().definition_id)
            ->spells.size();
    keep_scroll_spells(wizard, item, ((1U << spells) - 1) & ~(1U << entry), game());
    elapse(next, rules_->copying_time(copy->level));
    state_ = std::move(next);
}

namespace
{
// The place on its scroll of the spell a scroll action reads, as
// original_scribing_entries() numbers a linked scroll's: "1/2:..." reads the
// second record's third spell.
unsigned scroll_action_entry(std::string_view action)
{
    const auto split = action.find('/');

    if (split == std::string_view::npos)
    {
        return static_cast<unsigned>(action[0] - '0');
    }

    const auto child = static_cast<unsigned>(std::stoul(std::string(action.substr(0, split))));
    return 3 * child + static_cast<unsigned>(action[split + 1] - '0');
}

// The inventory's Use offers no Cast for Haste outside a fight, though the
// originals' camps read it from a scroll there
// (docs/POOL-OF-RADIANCE-DEVIATIONS.md, Scroll use).
bool read_in_fights_only(std::string_view spell)
{
    return spell == "magic_user:haste";
}
} // namespace

std::vector<CampaignParty::ScrollUse> CampaignParty::scroll_uses(MemberId id, std::uint64_t item,
                                                                 bool with_shopkeeper) const
{
    const auto &reader = member(id);
    const auto carried = reader.character.inventory().find(item);

    if (!carried)
    {
        return {};
    }

    const auto key = rules_definition(reader, carried->get());
    const auto copies = copyable_spells(id, item);

    if (original_scroll(reader, item) && !is_readied(reader, item) && copies.empty() &&
        !rules_->can_use_item(reader.character.sheet(), key))
    {
        return {};
    }

    const auto readings =
        rules_->plays_original_records()
            ? original_scribing_entries(*rules_, reader, carried->get(), ScrollWalk::readings)
            : rules_->scroll_readings(reader.character.sheet(), reader.vitals, key, std::nullopt);
    auto casts = scroll_actions_when(*rules_, reader, item, true);

    if (with_shopkeeper)
    {
        auto shop_casts = scroll_actions_when(*rules_, reader, item, true, true);
        casts.insert(casts.end(), std::make_move_iterator(shop_casts.begin()),
                     std::make_move_iterator(shop_casts.end()));
    }

    const auto marked = pending_scribing(reader);
    std::vector<ScrollUse> uses;

    for (const auto &reading : readings)
    {
        if (std::ranges::find(uses, reading.spell, &ScrollUse::spell) != uses.end())
        {
            continue;
        }

        ScrollUse use;
        use.spell = reading.spell;
        use.name = reading.name;
        use.level = reading.level;

        for (const auto &cast : casts)
        {
            if (scroll_action_entry(cast.id) == reading.entry && !read_in_fights_only(use.spell))
            {
                use.casts.push_back(cast);
            }
        }

        if (use.casts.empty())
        {
            use.cast_refusal = ScrollCastRefusal::combat_only;
        }

        const auto copy = std::ranges::find(copies, use.spell, &ScrollCopy::spell);

        const bool marked_elsewhere =
            std::ranges::any_of(marked,
                                [&use](const auto &pending)
                                {
                                    return pending.second.spell == use.spell;
                                });

        if (copy != copies.end())
        {
            use.copy_entry = copy->entry;
        }
        else if (reading.refusal != rules::ScrollCopyRefusal::none)
        {
            use.copy_refusal = reading.refusal;
        }
        else
        {
            use.copy_refusal = marked_elsewhere ? rules::ScrollCopyRefusal::marked
                                                : rules::ScrollCopyRefusal::unavailable;
        }

        uses.push_back(std::move(use));
    }

    return uses;
}

std::vector<std::pair<std::uint64_t, rules::ScrollCopy>>
CampaignParty::pending_scribing(const PartyMember &member) const
{
    std::vector<std::pair<std::uint64_t, rules::ScrollCopy>> pending;
    for (const auto &carried : member.character.inventory().items())
    {
        for (auto &marked : original_scribing_entries(*rules_, member, carried, ScrollWalk::marked))
        {
            pending.emplace_back(carried.id, std::move(marked));
        }
    }
    return pending;
}

// The marked spells the member has slots for go into its book, recorded with
// the hall training so a save rebuilds it, and leave their scrolls
// (gametime.pas, CheckScribeDone); one it lost the slots for stays marked.
void CampaignParty::scribe_pending(PartyMember &member, std::size_t count) const
{
    auto pending = pending_scribing(member);
    pending.resize(std::min(count, pending.size()));
    const auto game = original::game_of(member.character.sheet().identity);
    for (const auto &[item, marked] : pending)
    {
        const auto &sheet = member.character.sheet();
        const auto number = original::spell_number(marked.spell, game).value();
        const auto &book = sheet.original->known_spells;
        const bool already_known = std::ranges::find(book, number) != book.end();
        if (already_known && !supports_scroll_bundles(game))
        {
            continue;
        }
        if (!already_known)
        {
            if (!rules_->copyable_spell_level(sheet, marked.spell))
            {
                continue;
            }
            member.character.train_at_hall(*rules_, "boon:scroll:" + marked.spell);
        }
        const auto &source = member.item_sources.at(item);
        if (source.bundle_scrolls.empty())
        {
            // An earlier spell in this rest may have promoted the last child.
            auto spent = marked.entry % 3;
            if (supports_scroll_bundles(game))
            {
                const auto native = original::native_spell(number, game);
                for (unsigned i = 0; i < source.stored.effect_codes.size(); ++i)
                {
                    if ((source.stored.effect_codes[i] & 0x7F) == native)
                    {
                        spent = i;
                    }
                }
            }
            keep_original_scroll_spells(member, item, ~(1U << spent));
        }
        else
        {
            spend_bundle_spell(member, item, original::native_spell(number, game), *rules_);
        }
    }
}

std::vector<rules::ScrollWriting> CampaignParty::writable_spells(MemberId id) const
{
    const auto &writer = member(id);
    unsigned ink = 0;
    for (const auto &carried : writer.character.inventory().items())
    {
        ink = std::max(ink, rules::magic_ink_level(carried.definition_id).value_or(0));
    }
    if (writer.vitals.dead || !ink)
    {
        return {};
    }
    auto writable = rules_->writable_spells(writer.character.sheet());
    std::erase_if(writable,
                  [&](const auto &w)
                  {
                      return w.level > ink;
                  });
    return writable;
}

void CampaignParty::write_scroll(MemberId id, std::string_view spell)
{
    editable();
    if (std::find(state_.slots.begin(), state_.slots.end(), id) == state_.slots.end())
    {
        throw std::runtime_error("Only an active member writes a scroll");
    }
    const auto writable = writable_spells(id);
    const auto writing = std::find_if(writable.begin(), writable.end(),
                                      [&](const auto &w)
                                      {
                                          return w.spell == spell;
                                      });
    if (writing == writable.end())
    {
        throw std::runtime_error("That spell cannot be written on a scroll");
    }
    auto next = state_;
    auto &writer = member_in(next, id);
    spend_magic_ink(writer, writing->level);
    const std::array<std::string, 1> entries{writing->spell};
    (void)writer.character.add_item(
        {.definition_id = rules::scroll_key(writing->arcane, entries), .name = "Scroll"});
    elapse(next, std::chrono::hours{2 * writing->level});
    state_ = std::move(next);
}

bool CampaignParty::detecting_magic() const
{
    if (state_.time_minutes < state_.detect_magic_until)
    {
        return true;
    }
    if (original::game_of(rules_->identity()) != GoldBoxGame::unlimited_adventures)
    {
        return false;
    }
    return std::ranges::any_of(
        state_.slots,
        [this](MemberId id)
        {
            return id &&
                   rules_->script_has_effect(profile(id), member(id).vitals, 5).value_or(false);
        });
}

bool CampaignParty::finding_traps() const
{
    // Earlier saves and the shared scroll action can carry a party timer.
    if (state_.time_minutes < state_.find_traps_until)
    {
        return true;
    }
    if (!rules_->plays_original_records())
    {
        return false;
    }
    return std::ranges::any_of(
        state_.slots,
        [this](MemberId id)
        {
            return id &&
                   rules_->script_has_effect(profile(id), member(id).vitals, 19).value_or(false);
        });
}

int CampaignParty::reaction_charisma(MemberId id) const
{
    const auto &speaker = member(id);
    const auto &sheet = speaker.character.sheet();
    const int charisma = sheet.scores[rules::Ability::charisma];
    const bool friends = state_.friends_member == id && state_.time_minutes < state_.friends_until;
    return friends ? std::min(25, charisma + state_.friends_bonus)
                   : charisma + rules_->friends_bonus(sheet, speaker.vitals);
}

bool CampaignParty::camp_action_needs_confirmation(MemberId target, std::string_view action) const
{
    const auto &patient = member(target);
    return rules_->camp_action_needs_confirmation(patient.character.sheet(), patient.vitals,
                                                  action);
}

CampCasting CampaignParty::use_camp_action(MemberId user, MemberId target, std::string_view action,
                                           bool confirmed)
{
    editable();
    if (action.starts_with("identify"))
    {
        throw std::runtime_error("Identify is cast on an item from the inventory");
    }
    require_active({user, target});
    auto next = state_;
    const auto find = [&](MemberId id) -> PartyMember &
    {
        return member_in(next, id);
    };
    auto &caster = find(user);
    // Reincarnate's new body takes the species' choices: reincarnate().
    if (action.starts_with("reincarnate"))
    {
        throw std::runtime_error("Reincarnate needs the new species' choices");
    }
    const auto actions = camp_actions(user);
    const auto chosen = std::find_if(actions.begin(), actions.end(),
                                     [&](const auto &a)
                                     {
                                         return a.id == action;
                                     });
    if (chosen != actions.end() && action.starts_with("cast:") &&
        rules_->camp_miscast(caster.character.sheet(), equipped_definitions(caster),
                             next.random_state) != rules::CampMiscast::none)
    {
        state_ = std::move(next);
        return {.worked = false, .miscast = true};
    }
    // A whole-party action such as Prayer of Healing picks its own members
    // among the active ones; `target` is not used.
    if (chosen != actions.end() && chosen->whole_party)
    {
        auto party = camp_targets(next);
        rules_->use_party_camp_action(caster.character.sheet(), caster.vitals, party, action,
                                      next.random_state);
        keep_camp_spell(*rules_, next, caster, caster, action);
    }
    else
    {
        auto &patient = find(target);
        if (!confirmed && camp_action_needs_confirmation(target, action))
        {
            throw std::runtime_error("Confirm curing a healthy target");
        }
        // An offering, such as Revivify's, is paid from the party purse's coins.
        const auto gold =
            rules_->camp_action_gold(patient.character.sheet(), patient.vitals, action);
        if (gold > gold_value(next.wealth, coin_rates()))
        {
            throw std::runtime_error("The party purse cannot pay the offering");
        }
        const bool was_dead = patient.vitals.dead;
        const bool cursed = under_bestowed_curse(patient);
        rules_->use_camp_action(caster.character.sheet(), caster.vitals,
                                spell_target_as_worn(patient), patient.vitals, action,
                                next.random_state);
        if (was_dead && !patient.vitals.dead)
        {
            take_revival_changes(patient, rules::Revival::spell);
        }
        keep_lasting_changes(*rules_, patient);
        remove_ended_items(*rules_, patient);
        keep_spell_outcome(next, caster,
                           rules_->camp_spell_outcome(caster.character.sheet(), action), *rules_);
        next.wealth = pay_gold(next.wealth, gold, coin_rates()).purse;
        reconcile_wealth(next);
        if (action.starts_with("remove_curse") || action.ends_with(":remove_curse"))
        {
            relieve_of_cursed_items(patient, cursed);
        }
    }
    state_ = std::move(next);
    return {};
}

std::optional<CoinExchange> CampaignParty::read_character(PartySlot slot, const por::EclMachine &vm,
                                                          GoldBoxGame game)
{
    outside_combat();
    if (slot.index > ecl_scanned_slots)
    {
        throw std::runtime_error("Invalid ECL party position");
    }
    const auto id = slot.index < 8 ? state_.slots[slot.index] : MemberId{};
    if (!id)
    {
        return {};
    }
    const auto &current = member(id);
    const auto hp = vm.variable(por::game_address(por::ecl_character_hit_points, game));
    if (hp != current.vitals.hit_points && diagnostic_log_enabled())
    {
        log_diagnostic(LogPriority::info, "party",
                       "script changes " + current.character.sheet().name + "'s hit points from " +
                           std::to_string(current.vitals.hit_points) + " to " + std::to_string(hp) +
                           " (maximum " + std::to_string(hit_point_maximum(id)) + ", sheet " +
                           std::to_string(current.character.sheet().hit_points) + ")");
    }
    // The 256-color games' scripts stand a dead member up by setting its
    // status to okay (0) with its Hit Points: Pools of Darkness's finale
    // heals so (ECL1:75 0x95BF, "A FOG OF PAIN LIFTS").
    // Secret's write of okay (1) makes the member okay and in play, raising
    // the dead and the stoned alike (its SpecialWriteZ1): Derf's healing
    // after the staff does so (ECL2:52 8B42h).
    // Only these games' scripts have the status cell to read.
    const bool secret = game == GoldBoxGame::secret_of_the_silver_blades;
    const bool status_writable =
        vga_engine(game) || game == GoldBoxGame::dark_queen_of_krynn || secret;
    const std::uint16_t okay = secret ? 1 : 0;
    const bool okay_written =
        status_writable && vm.variable(por::game_address(por::ecl_character_status, game)) == okay;
    const bool stood_up = current.vitals.dead && hp > 0 && okay_written;
    const bool unstoned =
        secret && okay_written && temple_service_helps(id, rules::TempleService::stone_to_flesh);
    if (hp > hit_point_maximum(id) ||
        (current.vitals.dead && hp && !stood_up && hp != current.vitals.hit_points))
    {
        throw std::runtime_error("Unsupported script HP change");
    }
    // Death Knights reuses the former low-denomination fields for robes and
    // knightly orders. Its SpecialRead/WriteZ1 exposes only steel, gems and
    // jewelry here; the other four denominations remain in the shared purse.
    const bool personal = uses_personal_wealth();
    auto after_script =
        personal ? current.personal_wealth : script_coins(state_.wealth, coin_rates());
    for (unsigned n = game == GoldBoxGame::death_knights_of_krynn ||
                              game == GoldBoxGame::dark_queen_of_krynn
                          ? 4U
                          : 0U;
         n < 7; ++n)
    {
        const auto word = vm.variable(por::game_address(por::ecl_coin_addresses[n], game));
        if (!personal || word != std::min(after_script[n], script_coin_limit))
        {
            after_script[n] = word;
        }
    }
    // A script read changes only HP and coins, which pending Long Rest spell or
    // training choices do not depend on; the inn's script continues after its rest.
    if (state_.short_rest)
    {
        throw std::runtime_error("Finish Short Rest spending before changing the party");
    }
    auto settled =
        personal ? SettledPurse{} : settle_script_gold(state_.wealth, after_script, coin_rates());
    auto &m = edit(id);
    auto vitals = m.vitals;
    if (stood_up)
    {
        // The script only changes the record's status: nothing of a raising's
        // cost (take_revival_changes) is taken.
        vitals.dead = false;
        vitals.hit_points = 0;
    }
    if (unstoned)
    {
        rules_->temple_service(vitals, m.character.sheet(), rules::TempleService::stone_to_flesh,
                               state_.random_state);
    }
    rules_->set_hit_points(vitals, m.character.sheet(), hp);
    if (personal)
    {
        if (after_script != current.personal_wealth)
        {
            set_personal_wealth(id, after_script);
        }
    }
    else
    {
        state_.wealth = settled.purse;
    }
    m.vitals = std::move(vitals);
    return settled.exchange;
}

namespace
{
// A rest the checkpoint holds open must have just been completed, by members of
// the party; `kind` names it in the errors.
void validate_rest_session(const PartyState &state, const ShortRestSession &rest,
                           const std::set<MemberId> &active, const std::string &kind)
{
    const bool another_open = state.short_rest && &rest != &*state.short_rest;
    if (another_open || !rest.ticket.session || rest.ticket.session >= state.next_rest_session ||
        !rest.ticket.revision || rest.completed_minutes != state.time_minutes ||
        rest.completed_subminute_milliseconds != state.subminute_milliseconds ||
        rest.members.empty() || rest.members.size() > 8)
    {
        throw std::runtime_error("Invalid " + kind + " checkpoint");
    }
    std::set<MemberId> members;
    for (const auto id : rest.members)
    {
        if (!active.contains(id) || !members.insert(id).second)
        {
            throw std::runtime_error("Invalid " + kind + " member");
        }
    }
}

// The members a rest gives choices to have finished it and not yet chosen.
template <typename Edits>
void validate_choice_rest(const PartyState &state, const ShortRestSession &rest,
                          bool after_short_rest, Edits edits, const char *invalid)
{
    for (const auto id : rest.members)
    {
        const auto &m = *std::ranges::find(state.roster, id, &PartyMember::id);
        // Only a Long Rest is recorded as the member's last rest.
        const bool rested =
            after_short_rest ||
            (m.last_rest_minutes && *m.last_rest_minutes == rest.completed_minutes &&
             m.last_rest_subminute_milliseconds == rest.completed_subminute_milliseconds);
        if (!rested || std::ranges::any_of((m.character.*edits)(),
                                           [&](const auto &edit)
                                           {
                                               return edit.rest_session >= rest.ticket.session;
                                           }))
        {
            throw std::runtime_error(invalid);
        }
    }
}
} // namespace

void CampaignParty::validate(const PartyState &state, NpcPositions npc_positions)
{
    if (state.roster.size() > 128 || state.selected_slot.index >= 8 || !state.next_id ||
        state.claimed_rewards.size() > max_claimed_rewards || state.spell_plans.size() > 128 ||
        state.subminute_milliseconds >= 60000 || !state.next_combat_scope ||
        !state.next_rest_session ||
        (state.leader &&
         std::find(state.slots.begin(), state.slots.end(), state.leader) == state.slots.end()) ||
        // Friends adds 2d4 to one member's Charisma (MAGIC-6).
        state.friends_bonus < 0 || state.friends_bonus > 8 ||
        (state.friends_member && std::none_of(state.roster.begin(), state.roster.end(),
                                              [&](const auto &m)
                                              {
                                                  return m.id == state.friends_member;
                                              })))
    {
        throw std::runtime_error("Invalid party checkpoint");
    }
    for (const auto &[id, spells] : state.spell_plans)
    {
        if (!id || std::ranges::find(state.roster, id, &PartyMember::id) == state.roster.end() ||
            spells.size() > 128 ||
            std::ranges::any_of(spells,
                                [](const auto &spell)
                                {
                                    return spell.empty() || spell.size() > 160;
                                }))
        {
            throw std::runtime_error("Invalid planned spell preparation");
        }
    }
    std::set<MemberId> ids, active;
    std::set<std::string> sources, creation_sources;
    for (const auto &m : state.roster)
    {
        if (!m.creation_source.empty() &&
            (m.creation_source.size() > 160 || !creation_sources.insert(m.creation_source).second))
        {
            throw std::runtime_error("Invalid creation source checkpoint");
        }
        // Pools RepairParty fills a corpse's HP byte as well as a survivor's.
        // The dead flag still excludes it from play and from hazard targeting.
        const auto &sheet = m.character.sheet();
        const bool native_dead_hp =
            sheet.original && original::game_of(sheet.identity) == GoldBoxGame::pools_of_darkness &&
            m.vitals.hit_points == sheet.hit_points;
        if (!m.id || m.id >= state.next_id || !ids.insert(m.id).second || m.vitals.hit_points < 0 ||
            (m.last_rest_minutes &&
             (*m.last_rest_minutes > state.time_minutes ||
              (*m.last_rest_minutes == state.time_minutes &&
               m.last_rest_subminute_milliseconds > state.subminute_milliseconds))) ||
            m.last_rest_subminute_milliseconds >= 60000 ||
            (!m.last_rest_minutes && m.last_rest_subminute_milliseconds) ||
            (m.vitals.dead && m.vitals.hit_points && !native_dead_hp) || m.morale > 255 ||
            (!m.npc_source.empty() && !sources.insert(m.npc_source).second))
        {
            throw std::runtime_error("Invalid roster checkpoint");
        }
        std::set<std::uint64_t> equipment;
        for (auto item : m.equipped)
        {
            if (!m.character.inventory().find(item) || !equipment.insert(item).second)
            {
                throw std::runtime_error("Invalid equipment checkpoint");
            }
        }
    }
    if (std::any_of(state.claimed_rewards.begin(), state.claimed_rewards.end(),
                    [](const auto &id)
                    {
                        return id.empty() || id.size() > 160;
                    }) ||
        std::set<std::string>(state.claimed_rewards.begin(), state.claimed_rewards.end()).size() !=
            state.claimed_rewards.size())
    {
        throw std::runtime_error("Invalid claimed rewards");
    }
    for (unsigned slot = 0; slot < 8; ++slot)
    {
        if (auto id = state.slots[slot])
        {
            if (!ids.contains(id) || !active.insert(id).second)
            {
                throw std::runtime_error("Invalid active party checkpoint");
            }
        }
    }
    if (npc_positions == NpcPositions::shared && player_characters_in(state) > 6)
    {
        throw std::runtime_error("Invalid PC/NPC checkpoint position");
    }
    if (!active.empty() && !state.slots[state.selected_slot.index])
    {
        throw std::runtime_error("Invalid selected member checkpoint");
    }
    if (state.spell_rest)
    {
        validate_rest_session(state, *state.spell_rest, active, "spell-choice rest");
        validate_choice_rest(state, *state.spell_rest, state.spells_after_short_rest,
                             &Character::spell_edits, "Invalid completed-rest entitlement");
    }
    if (state.training_rest)
    {
        validate_rest_session(state, *state.training_rest, active, "training-choice rest");
        if (state.spell_rest && state.spell_rest->ticket != state.training_rest->ticket)
        {
            throw std::runtime_error("Rest choice tickets disagree");
        }
        validate_choice_rest(state, *state.training_rest, state.training_after_short_rest,
                             &Character::training_edits,
                             "Invalid completed-rest training entitlement");
    }
    if (state.short_rest)
    {
        validate_rest_session(state, *state.short_rest, active, "Short Rest");
    }
}

void CampaignParty::validate_rest_choices(const PartyState &state, const rules::RulesModule &rules,
                                          NpcPositions npc_positions)
{
    validate(state, npc_positions);
    // The maximum is the rules': Aid raises it above the sheet's.
    for (const auto &m : state.roster)
    {
        if (m.vitals.hit_points > rules.hit_point_maximum(m.character.sheet(), m.vitals))
        {
            throw std::runtime_error("Invalid party checkpoint");
        }
    }
    for (const auto &m : state.roster)
    {
        for (const auto &e : m.character.spell_edits())
        {
            if (e.rest_session >= state.next_rest_session)
            {
                throw std::runtime_error("Spell history exceeds rest sequence");
            }
        }
    }
    for (const auto &m : state.roster)
    {
        for (const auto &e : m.character.training_edits())
        {
            if (e.rest_session >= state.next_rest_session)
            {
                throw std::runtime_error("Training history exceeds rest sequence");
            }
        }
    }
    if (state.training_rest)
    {
        for (auto id : state.training_rest->members)
        {
            const auto &m = member_in(state, id);
            if (!rules.recovery_info(m.character.sheet(), m.vitals).can_rest ||
                rules
                    .rest_training_options(m.character.sheet(), state.training_after_short_rest
                                                                    ? RestKind::short_rest
                                                                    : RestKind::long_rest)
                    .empty())
            {
                throw std::runtime_error("Invalid Long Rest training eligibility");
            }
        }
    }
    if (state.spell_rest)
    {
        for (auto id : state.spell_rest->members)
        {
            const auto &m = member_in(state, id);
            const auto options = rules.spell_choice_options(
                m.character.sheet(), state.spells_after_short_rest
                                         ? rules::SpellChoiceContext::short_rest
                                         : rules::SpellChoiceContext::long_rest);
            if (!rules.recovery_info(m.character.sheet(), m.vitals).can_rest ||
                (!options.may_prepare && !options.may_replace))
            {
                throw std::runtime_error("Invalid Long Rest spell eligibility");
            }
        }
    }
    if (state.short_rest)
    {
        for (auto id : state.short_rest->members)
        {
            const auto &m = member_in(state, id);
            if (!rules.recovery_info(m.character.sheet(), m.vitals).can_rest)
            {
                throw std::runtime_error("Invalid Short Rest vitality");
            }
        }
    }
}

void CampaignParty::restore(PartyState state)
{
    outside_combat();
    validate_rest_choices(state, *rules_, npc_positions_);
    reconcile_wealth(state);
    for (auto &m : state.roster)
    {
        match_campaign_calendar(m, *rules_, state.time_minutes);
        (void)rules_->character_profile(m.character.sheet(), equipped_definitions(m));
    }
    state_ = std::move(state);
}

namespace
{
std::vector<rules::CarriedEquipment> carried_equipment(const PartyMember &m)
{
    std::vector<rules::CarriedEquipment> inventory;
    inventory.reserve(m.character.inventory().items().size());
    for (const auto &item : m.character.inventory().items())
    {
        const auto equipped = std::find(m.equipped.begin(), m.equipped.end(), item.id);
        inventory.push_back(
            {item.id, rules_definition(m, item), item.quantity,
             equipped == m.equipped.end() ? -1 : static_cast<int>(equipped - m.equipped.begin()),
             item.name});
        const auto source = m.item_sources.find(item.id);
        if (source != m.item_sources.end())
        {
            for (const auto &child : source->second.bundle_scrolls)
            {
                por::Equipment record{.stored = child.stored,
                                      .base = child.base,
                                      .decoded_name = child.decoded_name,
                                      .unidentified_name = child.unidentified_name};
                inventory.back().linked_scrolls.push_back({por::original_item_key(child.stored),
                                                           record.label(), child.stored.readied_raw,
                                                           child.stored.stack_size});
            }
        }
    }
    return inventory;
}
} // namespace

bool CampaignParty::change_combat_pack(rules::CombatSession &combat, MemberId id,
                                       std::uint64_t item, PackAction action,
                                       std::optional<unsigned> retained)
{
    if (!combat_ || !rules_->plays_original_records() || !combat.can_change_pack(id) ||
        std::ranges::find(state_.slots, id) == state_.slots.end() || member(id).quick)
    {
        return false;
    }
    auto &member = edit(id);
    auto holder = member;
    change_member_pack(holder, item, action, retained);
    if (!combat.replace_party_inventory(id, carried_equipment(holder)))
    {
        return false;
    }
    member = std::move(holder);

    // The fight's report no longer describes what the member carries.
    std::erase_if(combat_items_,
                  [id](const auto &entry)
                  {
                      return entry.first == id;
                  });

    return true;
}

#ifndef PRODUCTION_BUILD
void CampaignParty::change_fighting_member_for_testing(rules::CombatSession &combat, MemberId id,
                                                       const std::function<void()> &change)
{
    const auto before = state_;
    try
    {
        // Made as it is outside a fight, where every change to a member has
        // its rules.
        combat_ = false;
        change();
        combat_ = true;

        const auto fielded = participants();
        const auto changed = std::ranges::find(fielded, id, &rules::Participant::id);

        if (changed == fielded.end() || !combat.take_changed_member(*changed))
        {
            throw std::runtime_error("This fight cannot take a change to this character");
        }
    }
    catch (...)
    {
        combat_ = true;
        state_ = before;
        throw;
    }

    // The fight's reports no longer describe the member, which is checked anew.
    std::erase_if(combat_items_,
                  [id](const auto &entry)
                  {
                      return entry.first == id;
                  });

    std::erase_if(combat_checked_,
                  [id](const auto &entry)
                  {
                      return entry.first == id;
                  });
}
#endif

std::vector<rules::Participant> CampaignParty::participants() const
{
    std::vector<rules::Participant> result;
    for (unsigned slot = 0; slot < 8; ++slot)
    {
        if (auto id = state_.slots[slot])
        {
            const auto &m = member(id);
            if (m.vitals.dead)
            {
                continue;
            }
            auto p = rules_->character_profile(sheet_with_current_experience(m),
                                               equipped_definitions(m));
            // A Buck Rogers member fights as its record is now.
            if (auto record = game_record(id); !record.empty())
            {
                p.data = std::move(record);
            }
            result.push_back({id,
                              "campaign-character",
                              m.character.sheet().name,
                              rules::Side::party,
                              {1 + static_cast<int>(slot / 4), 1 + static_cast<int>(slot % 4) * 2},
                              std::move(p.data),
                              m.vitals});
            result.back().character_record = std::move(p.record);
            // An NPC fights marked as one, with half its morale, as the
            // originals' ADD NPC writes its record (eclvm.pas, EclAddNpc).
            if (!m.npc_source.empty())
            {
                result.back().npc_byte = static_cast<std::uint8_t>(0x80U | (m.morale / 2));
            }
            result.back().inventory = carried_equipment(m);
        }
    }
    if (result.empty())
    {
        throw std::runtime_error("Add a living combat-ready character first");
    }
    return result;
}

void CampaignParty::begin_combat()
{
    outside_combat();
    if (state_.spell_rest || state_.training_rest)
    {
        throw std::runtime_error("Finish Long Rest choices before combat");
    }
    if (state_.next_combat_scope == std::numeric_limits<std::uint64_t>::max())
    {
        throw std::runtime_error("Combat identity exhausted");
    }
    combat_ = true;
    combat_registered_ = false;
    combat_elapsed_ = 0;
    combat_offerings_ = 0;
    combat_checked_.clear();
    combat_gained_.clear();
    combat_items_.clear();
}

FightItems reported_items(const rules::CombatantView &actor)
{
    return {.equipment_destroyed = actor.equipment_destroyed,
            .curse_lifted = actor.curse_lifted,
            .thrown_gear_left = actor.thrown_gear_left,
            .item_uses_left = actor.item_uses_left,
            .bundle_uses = actor.bundle_uses,
            .readied_items = actor.readied_items,
            .item_pluses = actor.item_pluses,
            .uncursed_items = actor.uncursed_items,
            .items_gained = actor.items_gained};
}

PartyMember member_after_fight(PartyMember member, const FightItems &items,
                               const rules::RulesModule &rules, std::optional<GoldBoxGame> game)
{
    // The items it readied or put away in the fight, those still
    // readied first in their order (the original rules' View menu).
    if (items.readied_items)
    {
        const auto &readied = *items.readied_items;

        std::erase_if(member.equipped,
                      [&readied](std::uint64_t id)
                      {
                          return std::ranges::find(readied, id) == readied.end();
                      });

        for (const auto id : readied)
        {
            if (std::ranges::find(member.equipped, id) == member.equipped.end())
            {
                member.equipped.push_back(id);
            }
        }
    }

    for (const auto &[definition, left] : items.thrown_gear_left)
    {
        keep_thrown_gear(member, definition, left);
    }

    for (const auto &bundle : items.bundle_uses)
    {
        keep_bundle_uses(member, bundle, rules);
    }

    for (const auto &[item, left] : items.item_uses_left)
    {
        keep_item_uses(member, item, left, game_for_items(game));
    }

    for (const auto &[item, plus] : items.item_pluses)
    {
        keep_item_plus(member, item, plus);
    }

    for (const auto item : items.uncursed_items)
    {
        lift_item_curse(member, item);
    }

    if (items.equipment_destroyed)
    {
        // Keep the inventory's next serial; repeated snapshots must not
        // make a destroyed item's ID available to a new acquisition.
        while (!member.character.inventory().empty())
        {
            remove_item(member, member.character.inventory().items().back().id);
        }
    }

    if (items.curse_lifted)
    {
        put_down_cursed_items(rules, member);
    }

    return member;
}

// A member of the party in a fight's result, on its side or charmed onto the
// monsters' (a monster or ally never has a member's ID).
bool CampaignParty::fights_for_party(const rules::CombatantView &actor) const
{
    // A creature charmed to the party's side fights for it but is not one of
    // it: the original frees it when the fight ends. Its definition names its
    // record (por::CreatureId::key, "MON1CHA.DAX:33").
    if (actor.definition.find("CHA.DAX:") != std::string::npos ||
        actor.definition.starts_with("UA:MONST:"))
    {
        return false;
    }
    return !is_ally(actor.id) &&
           (actor.side == rules::Side::party || std::ranges::any_of(state_.roster,
                                                                    [&actor](const PartyMember &m)
                                                                    {
                                                                        return m.id == actor.id;
                                                                    }));
}

void CampaignParty::apply_combat(const rules::Snapshot &snapshot)
{
    if (!combat_ || snapshot.identity != rules_->identity())
    {
        throw std::runtime_error("Combat rules identity mismatch");
    }
    if (snapshot.elapsed_milliseconds < combat_elapsed_)
    {
        throw std::runtime_error("Combat clock moved backward");
    }
    if (snapshot.offerings_gold < combat_offerings_ ||
        snapshot.offerings_gold - combat_offerings_ > gold_value(state_.wealth, coin_rates()))
    {
        throw std::runtime_error("Combat offerings exceed the party purse");
    }
    // Everything that can throw is worked out first, without touching the
    // party; the commit below only moves. A member is copied only when the
    // fight changed it or reports on its items.
    std::vector<MemberId> active;
    for (const auto &actor : snapshot.combatants)
    {
        if (fights_for_party(actor))
        {
            active.push_back(actor.id);
        }
    }
    // Combat has already advanced active actors' effects and mortality. Only reserves
    // need campaign-side updates, preventing duplicate recovery rolls.
    auto reserves = elapsed(state_,
                            std::chrono::milliseconds{static_cast<std::chrono::milliseconds::rep>(
                                snapshot.elapsed_milliseconds - combat_elapsed_)},
                            active);
    std::vector<std::pair<MemberId, rules::VitalState>> vitals;
    std::vector<PartyMember> thrown;
    std::vector<std::pair<MemberId, int>> newly_checked;
    std::vector<std::pair<MemberId, std::vector<rules::GainedItem>>> gained;
    std::vector<std::pair<MemberId, FightItems>> newly_kept;

    for (const auto &actor : snapshot.combatants)
    {
        if (fights_for_party(actor))
        {
            const auto it = std::find_if(state_.roster.begin(), state_.roster.end(),
                                         [&](const auto &m)
                                         {
                                             return m.id == actor.id;
                                         });
            if (it == state_.roster.end())
            {
                throw std::runtime_error("Combat party identity mismatch");
            }
            auto lasting = actor.persistent;
            std::optional<PartyMember> changed;
            const auto checked = std::find(combat_checked_.begin(), combat_checked_.end(),
                                           std::pair{actor.id, actor.max_hit_points});
            const auto changes =
                checked == combat_checked_.end() || lasting != it->vitals
                    ? rules_->lasting_changes(sheet_with_current_experience(*it), lasting)
                    : std::vector<rules::AdvancementChoice>{};
            if (checked == combat_checked_.end() || !changes.empty())
            {
                // A lasting change need not alter the maximum HP (a final
                // native drain can leave the public dead-character minimum).
                // Keep its progression and XP in the same staged transaction.
                if (!changes.empty())
                {
                    changed = *it;
                    for (const auto &change : changes)
                    {
                        if (!changed->character.advance(*rules_, lasting, change))
                        {
                            throw std::runtime_error("A fight's lasting change cannot be kept");
                        }
                        changed->experience = rules_->experience_after_lasting_change(
                            changed->character.sheet(), change, changed->experience);
                    }
                }
                const auto &member = changed ? *changed : *it;
                if (actor.max_hit_points !=
                    rules_->hit_point_maximum(member.character.sheet(), lasting))
                {
                    throw std::runtime_error("Combat party identity mismatch");
                }
                (void)rules_->character_profile(member.character.sheet(),
                                                equipped_definitions(member));
                newly_checked.emplace_back(actor.id, actor.max_hit_points);
            }
            // Combat advances active actors' transient effects itself. Lasting
            // calendar outcomes still belong in their replayable character history.
            const auto &clock_character = changed ? changed->character : it->character;
            for (const auto &change : rules_->clock_changes(
                     clock_character.sheet(), lasting, state_.time_minutes, reserves.time_minutes))
            {
                if (!changed)
                {
                    changed = *it;
                }
                if (!changed->character.advance(*rules_, lasting, change))
                {
                    throw std::runtime_error("A combat clock change cannot be kept");
                }
            }
            vitals.emplace_back(actor.id, lasting);

            if (!actor.items_gained.empty())
            {
                // The member's own inventory says whether it takes the items, so
                // that the report of one it would refuse is refused as it arrives.
                // It refuses an item for what the item is, or when its IDs have
                // run out, and nothing else a report changes uses an ID: it
                // answers now as it will when the fight ends. Readying an item
                // refuses nothing.
                auto inventory = it->character.inventory();

                for (const auto &item : actor.items_gained)
                {
                    (void)inventory.add(made_item(item));
                }

                gained.emplace_back(actor.id, actor.items_gained);
            }

            auto items = reported_items(actor);
            const auto kept =
                std::ranges::find(combat_items_, actor.id, &std::pair<MemberId, FightItems>::first);
            // Named: GCC 16 misreports vectors inside a temporary aggregate.
            const FightItems nothing_reported{};

            // Keeping a report again changes nothing: an item the fight made is
            // added when the fight is over (finish_combat()), not here. A member
            // with a lasting change is copied anyway, so its report is kept again.
            const bool items_changed =
                items != nothing_reported &&
                (changed || kept == combat_items_.end() || kept->second != items);

            if (changed && !items_changed)
            {
                thrown.push_back(std::move(*changed));
            }
            else if (items_changed)
            {
                thrown.push_back(
                    member_after_fight(changed ? std::move(*changed) : *it, items, *rules_, game_));
                newly_kept.emplace_back(actor.id, std::move(items));
            }
        }
    }
    // Room now, so the commit allocates nothing.
    combat_checked_.reserve(combat_checked_.size() + newly_checked.size());
    combat_items_.reserve(combat_items_.size() + newly_kept.size());
    // Revivify's offering is paid from the party purse as it is made.
    state_.wealth =
        pay_gold(state_.wealth, snapshot.offerings_gold - combat_offerings_, coin_rates()).purse;
    reconcile_wealth(state_);
    apply(state_, std::move(reserves));
    for (auto &member : state_.roster)
    {
        for (auto &changed : thrown)
        {
            if (changed.id == member.id)
            {
                member = std::move(changed);
            }
        }
        for (auto &[id, state] : vitals)
        {
            if (id == member.id)
            {
                member.vitals = std::move(state);
            }
        }
    }
    state_.short_rest.reset();
    if (!combat_registered_)
    {
        ++state_.next_combat_scope;
    }
    std::erase_if(combat_checked_,
                  [&](const auto &entry)
                  {
                      return std::any_of(newly_checked.begin(), newly_checked.end(),
                                         [&](const auto &now)
                                         {
                                             return now.first == entry.first;
                                         });
                  });
    combat_checked_.insert(combat_checked_.end(), newly_checked.begin(), newly_checked.end());
    combat_gained_ = std::move(gained);

    std::erase_if(combat_items_,
                  [&](const auto &entry)
                  {
                      return std::ranges::find(newly_kept, entry.first,
                                               &std::pair<MemberId, FightItems>::first) !=
                             newly_kept.end();
                  });

    std::ranges::move(newly_kept, std::back_inserter(combat_items_));
    combat_elapsed_ = snapshot.elapsed_milliseconds;
    combat_offerings_ = snapshot.offerings_gold;
    combat_registered_ = true;
}

void CampaignParty::finish_combat()
{
    // Everything that can throw works on a copy of the roster while the fight
    // still stands, so that a refusal leaves the party as it was.
    auto roster = state_.roster;

    for (const auto &[id, items] : combat_gained_)
    {
        const auto member = std::ranges::find(roster, id, &PartyMember::id);

        // No one leaves the roster in a fight; an ID it lacks adds nothing.
        if (member == roster.end())
        {
            continue;
        }

        for (const auto &gained : items)
        {
            keep_gained_item(*member, gained);
        }
    }

    state_.roster = std::move(roster);
    end_combat();
}
} // namespace opengold
