#include "portrait_catalog.h"
#include "party_card.h"
#include "character_sheet_model.h"
#include "character_sheet_text.h"
#include "class_text.h"
#include "godot_text.h"
#include "localization.h"
#include "status_effect_text.h"
#include <godot_cpp/variant/packed_string_array.hpp>
#include <vector>

using namespace godot;
using namespace opengold;

namespace
{
using presentation::gs;

struct Vitals
{
    int hit_points{}, maximum{}, armor_class{};
    rules::TemporaryHitPoints temporary;
    std::vector<rules::Message> conditions;
    std::vector<rules::StatusEffectView> effects;
};

// How a member fares, in its rules' words. The SRD rules' also count the uses
// of its features, which are no condition; how it fares is the last line, at
// 0 hit points only.
std::vector<rules::Message> conditions_of(const CampaignParty &party, rules::VitalState state)
{
    if (!party.rule_module().plays_original_records())
    {
        state.description = state.hit_points > 0
                                ? std::string{}
                                : state.description.substr(state.description.rfind('\n') + 1);
    }
    return presentation::character_sheet::vital_conditions(state);
}

Vitals vitals_of(const CampaignParty &party, const PartyMember &member,
                 const rules::CombatantView *combatant)
{
    if (!combatant)
    {
        return {member.vitals.hit_points,
                party.hit_point_maximum(member.id),
                party.profile(member.id).armor_class,
                {},
                conditions_of(party, member.vitals),
                party.status_effects(member.id)};
    }
    // The status effects name everything the combatant's own conditions list.
    return {combatant->hit_points,
            combatant->max_hit_points,
            combatant->armor_class,
            combatant->temporary_hp,
            conditions_of(party, {.hit_points = combatant->hit_points,
                                  .dead = combatant->dead,
                                  .resources = {},
                                  .description = combatant->persistent.description}),
            combatant->status_effects};
}

// The status line: Dead or Downed first, then the name of each condition and effect once. A
// member who can act has no word for it.
PackedStringArray status_names(const Vitals &vitals, bool dead)
{
    PackedStringArray names;
    const bool downed = !dead && vitals.hit_points <= 0;
    if (dead || downed)
    {
        names.push_back(i18n::text(dead ? N_("Dead") : N_("Downed")));
    }
    // Downed says it, and the tooltip tells the rest: "Unconscious; death saves ...".
    const auto unconscious = i18n::text("Unconscious");
    const auto add = [&](const rules::Message &message)
    {
        // Some conditions are worded as sentences ("Turned to stone.").
        const auto name = i18n::render(message).trim_suffix(".");
        const bool told = downed && name.containsn(unconscious);
        if (!name.is_empty() && !told && !names.has(name))
        {
            names.push_back(name);
        }
    };
    for (const auto &condition : vitals.conditions)
    {
        add(condition);
    }
    for (const auto &effect : vitals.effects)
    {
        add(effect.name);
    }
    return names;
}

// The tooltip: exact hit points, then each condition and effect once, an effect with its source
// and the time left.
String vitals_text(const Vitals &vitals)
{
    PackedStringArray lines{i18n::format(
        "HP {current} / {maximum}", {{"current", vitals.hit_points}, {"maximum", vitals.maximum}})};
    if (vitals.temporary.amount)
    {
        lines.push_back(i18n::format("Temp HP {amount}", {{"amount", vitals.temporary.amount}}));
    }
    PackedStringArray effect_names;
    for (const auto &effect : vitals.effects)
    {
        effect_names.push_back(i18n::render(effect.name));
    }
    for (const auto &condition : vitals.conditions)
    {
        const auto name = i18n::render(condition);
        if (!name.is_empty() && !effect_names.has(name) && !lines.has(name))
        {
            lines.push_back(name);
        }
    }
    for (const auto &effect : vitals.effects)
    {
        const auto line = presentation::status_effect_text(effect, false);
        if (!lines.has(line))
        {
            lines.push_back(line);
        }
    }
    return String("\n").join(lines);
}
} // namespace

namespace presentation
{
String member_vitals(const CampaignParty &party, MemberId id, const rules::CombatantView *combatant)
{
    return vitals_text(vitals_of(party, party.member(id), combatant));
}

String member_vitals(int current, int maximum)
{
    return vitals_text({current, maximum, 0, {}, {}, {}});
}

bool level_up_badge(const CampaignParty &party, MemberId id, const rules::CombatantView *combatant)
{
    return !(combatant && combatant->dead) && party.level_due(party.member(id));
}

Dictionary party_card(const CampaignParty &party, MemberId id, const Ref<Texture2D> &portrait,
                      const rules::CombatantView *combatant)
{
    const auto &member = party.member(id);
    const auto &sheet = member.character.sheet();
    const auto vitals = vitals_of(party, member, combatant);
    const auto gear = party_gear(party, member, combatant);

    Dictionary card;
    card["name"] = gs(sheet.name);
    card["portrait"] = portrait;
    if (PortraitCatalog::is_outline(portrait))
    {
        card["portrait_hint"] = PortraitCatalog::guidance();
    }
    card["armor_class"] = i18n::format("AC {ac}", {{"ac", vitals.armor_class}});
    card["hp"] = vitals.hit_points;
    card["maximum"] = vitals.maximum;
    card["identity"] = i18n::text(sheet.race) + "   " + i18n::class_summary(sheet, true);
    card["weapon"] = gear.weapons;
    card["armor"] = gear.armor;
    card["status"] = status_names(vitals, combatant ? combatant->dead : member.vitals.dead);
    card["vitals"] = vitals_text(vitals);
    card["level_up_badge"] = level_up_badge(party, id, combatant);
    return card;
}
} // namespace presentation
