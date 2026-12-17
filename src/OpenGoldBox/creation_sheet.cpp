#include "creation_sheet.h"
#include "creation_sheet_model.h"
#include "hp_presentation.h"
#include "inventory_label.h"
#include "localization.h"
#include "training_control.h"

using namespace godot;
using namespace presentation::creation_sheet;

namespace
{
// Whether a value helps (1) or hurts (-1) the character, or is plain (0).
int benefit(Effect effect)
{
    return effect == Effect::helps ? 1 : effect == Effect::hurts ? -1 : 0;
}

String shown(const Message &message)
{
    return message.source.empty() ? String() : i18n::render(message);
}

// A row of a group: its label, value, benefit and a note under it.
Array row(const Fact &fact, const String &note = {})
{
    return Array::make(shown(fact.label), shown(fact.value), benefit(fact.effect), note);
}

Array value_row(const String &value)
{
    return Array::make(String(), value, 0, String());
}

// A titled table. A table of `prose`, such as the features, shows each value
// as a paragraph under its label rather than beside it.
Dictionary group(const String &title, const Array &rows, bool prose = false)
{
    Dictionary result;
    result["title"] = title;
    result["rows"] = rows;
    result["prose"] = prose;
    return result;
}

Array groups(const std::vector<Group> &from, bool prose = false)
{
    Array result;
    for (const auto &each : from)
    {
        Array rows;
        for (const auto &fact : each.rows)
        {
            rows.push_back(row(fact));
        }
        result.push_back(group(shown(each.title), rows, prose));
    }
    return result;
}

Array abilities(const CreationSheet &sheet)
{
    Array result;
    for (const auto &ability : sheet.abilities)
    {
        Array columns;
        for (const auto &column : ability.columns)
        {
            columns.push_back(row(column));
        }
        Dictionary entry;
        entry["name"] = shown(ability.name);
        entry["score"] = shown(ability.score);
        entry["benefit"] = benefit(ability.score_effect);
        entry["columns"] = columns;
        result.push_back(entry);
    }
    return result;
}

// The large boxes. Hit Points take the colour and the explanation the
// party's sheets give them.
Array combat(const CreationSheet &sheet, const opengold::rules::CharacterSheet &rules_sheet)
{
    Array result;
    for (const auto &fact : sheet.combat)
    {
        const bool hit_points = fact.label.source == "Hit points";
        result.push_back(Array::make(
            shown(fact.label), shown(fact.value),
            hit_points ? presentation::hp_color_name(rules_sheet.hit_points, rules_sheet.hit_points)
                       : String(),
            hit_points ? presentation::hp_hint(rules_sheet.hit_points, rules_sheet.hit_points, false,
                                               rules_sheet.hp_messages)
                       : String()));
    }
    return result;
}

// An SRD skill's training and where it comes from, under its name.
String skill_note(const Skill &skill)
{
    String note = skill.expertise    ? i18n::text(N_("Expertise"))
                  : skill.proficient ? i18n::text(N_("Proficient"))
                                     : String();
    const auto sources = presentation::training_sources(skill.sources);
    if (!sources.is_empty())
    {
        note += (note.is_empty() ? String() : String(" ")) + "(" + sources + ")";
    }
    return note;
}

Array side(const CreationSheet &sheet)
{
    auto result = groups(sheet.side);
    if (!sheet.skills.empty())
    {
        Array rows;
        for (const auto &skill : sheet.skills)
        {
            rows.push_back(row(skill.fact, skill_note(skill)));
        }
        result.push_back(group(i18n::text(N_("Skills")), rows));
    }
    return result;
}

// Features, prepared spells, training and items, after the saving throws or
// the Hit Dice.
Array details(const CreationSheet &sheet)
{
    auto result = groups(sheet.details, true);
    if (sheet.training_complete)
    {
        Array rows;
        rows.push_back(value_row(i18n::text(*sheet.training_complete
                                                ? N_("Supported training choices complete")
                                                : N_("Training choices pending"))));
        result.push_back(group(i18n::text(N_("Training")), rows, true));
    }
    Array masteries;
    for (const auto &mastery : sheet.masteries)
    {
        masteries.push_back(Array::make(String(), i18n::text(mastery.label), 0,
                                        presentation::training_sources(mastery.sources)));
    }
    if (!masteries.is_empty())
    {
        result.push_back(group(i18n::text(N_("Weapon Mastery")), masteries, true));
    }
    Array items;
    for (const auto &item : sheet.inventory)
    {
        items.push_back(value_row(inventory_label(item)));
    }
    if (items.is_empty())
    {
        items.push_back(value_row(i18n::text(N_("Empty"))));
    }
    result.push_back(group(i18n::text(N_("Inventory")), items, true));
    return result;
}

Array facts(const std::vector<Fact> &from)
{
    Array result;
    for (const auto &fact : from)
    {
        result.push_back(row(fact));
    }
    return result;
}

Array messages(const std::vector<Message> &from)
{
    Array result;
    for (const auto &message : from)
    {
        result.push_back(i18n::render(message));
    }
    return result;
}
} // namespace

namespace presentation
{
Dictionary creation_sheet_data(const opengold::rules::RulesModule &rules,
                               const opengold::Character &character)
{
    const auto sheet = creation_sheet::creation_sheet(rules, character);
    const auto &rules_sheet = character.sheet();
    Dictionary data;
    data["name"] = String::utf8(sheet.name.c_str());
    data["identity"] = facts(sheet.identity);
    data["standing"] = facts(sheet.standing);
    data["remarks"] = messages(sheet.remarks);
    data["abilities_title"] = i18n::text(N_("Attributes"));
    data["abilities"] = abilities(sheet);
    data["ability_notes"] = messages(sheet.ability_notes);
    data["combat"] = combat(sheet, rules_sheet);
    data["combat_notes"] = messages(sheet.hit_point_notes);
    data["centre"] = groups(sheet.centre);
    data["details"] = details(sheet);
    data["side"] = side(sheet);
    return data;
}
} // namespace presentation
