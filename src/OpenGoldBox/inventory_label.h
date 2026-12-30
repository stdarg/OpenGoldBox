#ifndef OPENGOLDBOX_INVENTORY_LABEL_H
#define OPENGOLDBOX_INVENTORY_LABEL_H

#include "localization.h"
#include "display_units.h"
#include <godot_cpp/variant/dictionary.hpp>
#include "opengold/campaign_party.h"
#include "opengold/buck_rogers_combat.h"
#include "opengold/buck_rogers_upkeep.h"
#include "opengold/inventory.h"
#include "opengold/item_conversion.h"
#include "opengold/item_key.h"
#include "opengold/scroll_key.h"
#include "opengold/srd5.h"
#include <algorithm>

// Keep the named inventory action separate from the verb's targeting prompt.
inline godot::String inventory_use_label(const opengold::rules::Command &command, bool scroll)
{
    constexpr std::string_view scroll_suffix = " (scroll)";
    if (command.verb.find("_scroll") != std::string::npos && command.label.ends_with(scroll_suffix))
    {
        const auto spell = std::string_view(command.label);
        return i18n::format(
            N_("Cast {spell}"),
            {{"spell", i18n::text(spell.substr(0, spell.size() - scroll_suffix.size()))}});
    }
    const auto label = i18n::text(command.label);
    if (command.verb.starts_with("potion_") ||
        (command.verb == "use" && command.label.starts_with("Potion ")))
    {
        return i18n::format(N_("Drink {item}"), {{"item", label}});
    }
    if (scroll && command.verb == "use")
    {
        return i18n::format(N_("Cast {spell}"), {{"spell", label}});
    }
    if (command.verb == "use")
    {
        return i18n::format(N_("Use {item}"), {{"item", label}});
    }
    return label;
}

// An inventory line's name and count: "Dagger x2", or for one item holding
// several charges, missiles or doses, "Wand of Magic Missiles (23 charges)" (MAGIC-3).
inline godot::String inventory_label(const opengold::InventoryItem &item, bool count_items = true)
{
    const auto noun = opengold::srd5::charge_noun(item.definition_id);
    const auto count = static_cast<int>(item.quantity);
    const auto name = i18n::text(item.name);
    if (noun == "charges")
    {
        return i18n::plural("{item} ({count} charge)", "{item} ({count} charges)", count,
                            {{"item", name}});
    }
    if (noun == "missiles")
    {
        return i18n::plural("{item} ({count} missile)", "{item} ({count} missiles)", count,
                            {{"item", name}});
    }
    if (noun == "doses")
    {
        return i18n::plural("{item} ({count} dose)", "{item} ({count} doses)", count,
                            {{"item", name}});
    }
    return count_items
               ? i18n::format(N_("{item} x{quantity}"), {{"item", name}, {"quantity", count}})
               : name;
}

// The same for a member's item; an identified scroll also lists the spells
// still on it (MAGIC-6): "Clerical Scroll With 2 Spells x1: Greater Restoration".
inline godot::String inventory_label(const opengold::PartyMember &member,
                                     const opengold::InventoryItem &item, bool count_items = true)
{
    // A Wand of Secrets counts its charges down to 0 (SECRET-1).
    if (item.definition_id == "wand_of_secrets")
    {
        return i18n::plural("{item} ({count} charge)", "{item} ({count} charges)",
                            static_cast<int>(opengold::wand_charges(member, item.id)),
                            {{"item", i18n::text(item.name)}});
    }
    // The parsed key's spell names point into `key`.
    const auto key = opengold::rules_definition(member, item);
    const auto scroll = opengold::rules::parse_scroll_key(key);
    if (!scroll || scroll->unidentified)
    {
        return inventory_label(item, count_items);
    }
    godot::String spells;
    for (const auto &entry : scroll->spells)
    {
        spells += (spells.is_empty() ? "" : ", ") +
                  i18n::text(opengold::srd5::spell_label(entry.id));
    }
    return i18n::format(N_("{item}: {spells}"),
                        {{"item", inventory_label(item, count_items)}, {"spells", spells}});
}

inline godot::String inventory_row_label(const opengold::PartyMember &member,
                                         const opengold::InventoryItem &item,
                                         opengold::GoldBoxGame game,
                                         std::optional<unsigned> remaining = std::nullopt)
{
    const auto source = member.item_sources.find(item.id);
    const bool dart = source != member.item_sources.end()
                          ? opengold::is_dart(source->second, game)
                          : opengold::rules::parse_item_key(item.definition_id).base == "dart";
    if (!dart)
    {
        return inventory_label(member, item, false);
    }
    std::string_view name = item.name;
    const auto gap = name.find(' ');
    if (gap != name.npos && gap > 0 && name.find_first_not_of("0123456789") == gap)
    {
        name.remove_prefix(gap + 1);
    }
    return i18n::format(N_("{item} ×{count}"),
                        {{"item", i18n::text(name)}, {"count", remaining.value_or(item.quantity)}});
}

inline godot::String shop_amount(const opengold::CampaignParty &party, std::uint64_t amount)
{
    return i18n::format(party.coin_rates().price_coin ==
                                static_cast<std::size_t>(opengold::Coin::platinum)
                            ? N_("{amount} steel")
                            : N_("{amount} gp"),
                        {{"amount", amount}});
}

inline godot::String inventory_weight_text(unsigned hundredths)
{
    return display_units::weight(hundredths / 100.0) + " " + display_units::weight_unit();
}

inline godot::Dictionary inventory_display_row(std::int64_t id, const godot::String &label,
                                               bool equipped, const godot::String &status)
{
    godot::Dictionary row;
    row["id"] = id;
    row["name"] = label;
    row["value"] = "—";
    row["status"] = status;
    row["weight"] = "—";
    row["readied"] = equipped;
    row["reason"] = godot::String();
    return row;
}

inline godot::Dictionary inventory_display_row(const opengold::CampaignParty &party,
                                               const opengold::PartyMember &member,
                                               const opengold::InventoryItem &item, bool equipped,
                                               const godot::String &status,
                                               const opengold::SaleMarket &market = {},
                                               std::optional<unsigned> remaining = std::nullopt)
{
    auto row = inventory_display_row(static_cast<std::int64_t>(item.id),
                                     inventory_row_label(member, item, party.game(), remaining),
                                     equipped, status);
    if (member.item_sources.contains(item.id))
    {
        const auto value = party.sale_offer(member.id, item.id, market);
        row["value"] = shop_amount(party, value);
        row["value_amount"] = value;
    }
    const auto weight = party.inventory_item_weight(member, item, remaining);
    row["weight"] = inventory_weight_text(weight);
    row["weight_amount"] = weight;
    row["quantity"] = remaining.value_or(item.quantity);
    if (item.quantity > 1 && opengold::srd5::charge_noun(item.definition_id).empty())
    {
        row["quantity_hint"] =
            i18n::format(N_("Quantity: {count}"), {{"count", remaining.value_or(item.quantity)}});
    }
    return row;
}

inline godot::Dictionary inventory_display_row(std::int64_t id, const godot::String &label,
                                               const opengold::buck_rogers::Item &item)
{
    const bool ready = opengold::original::readied(item);
    auto row =
        inventory_display_row(id, label, ready, i18n::text(ready ? N_("Equipped") : N_("Carried")));
    const auto value = opengold::original::sale_price(item);
    row["value"] = i18n::format(N_("{amount} credits"), {{"amount", value}});
    row["value_amount"] = value;
    // Buck Rogers' original inventory reports the weight in record units.
    const auto weight = opengold::original::buck_rogers_carried_weight(item);
    row["weight"] = godot::String::num_uint64(weight);
    row["weight_amount"] = weight;
    if (item.quantity > 1)
    {
        row["quantity_hint"] = i18n::format(N_("Quantity: {count}"), {{"count", item.quantity}});
    }
    return row;
}

inline godot::String inventory_load_text(const opengold::CampaignParty &party,
                                         opengold::MemberId member,
                                         const opengold::rules::CombatantView *combatant = nullptr)
{
    const auto load = party.inventory_load(member, combatant);
    const auto weight = [&](unsigned value)
    {
        return load.native_units ? godot::String::num_uint64(value) : inventory_weight_text(value);
    };
    const auto remaining = load.capacity - std::min(load.capacity, load.carried);
    auto text = i18n::format(N_("Carried {weight} · Can carry {remaining} more"),
                             {{"weight", weight(load.carried)}, {"remaining", weight(remaining)}});
    if (load.loaded_movement_feet < load.free_movement_feet)
    {
        const auto distance = [](int feet)
        {
            return i18n::format(N_("{feet} ft"), {{"feet", display_units::distance(feet)}});
        };
        text += "\n" + i18n::format(N_("Encumbered: movement {before} → {after}"),
                                    {{"before", distance(load.free_movement_feet)},
                                     {"after", distance(load.loaded_movement_feet)}});
    }
    return text;
}
#endif
