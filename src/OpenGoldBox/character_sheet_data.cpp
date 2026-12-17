#include "character_sheet_data.h"
#include "hp_presentation.h"
#include "localization.h"
#include "opengold/buck_rogers_characters.h"
#include <algorithm>

using namespace godot;
using namespace presentation::character_sheet;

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

Array shown(const std::vector<Message> &messages)
{
    Array result;
    for (const auto &message : messages)
    {
        result.push_back(shown(message));
    }
    return result;
}

Array row(const Fact &fact)
{
    return Array::make(shown(fact.label), shown(fact.value), benefit(fact.effect));
}

Array rows(const std::vector<Fact> &facts)
{
    Array result;
    for (const auto &fact : facts)
    {
        result.push_back(row(fact));
    }
    return result;
}

// The kinds of money held, as a list: "5 pp, 42 gp, Gems 3".
String holdings(const std::vector<Message> &held)
{
    String list;
    for (const auto &kind : held)
    {
        list += (list.is_empty() ? String() : String(", ")) + shown(kind);
    }
    return list;
}

Dictionary hit_points(const HitPoints &points)
{
    Dictionary result;
    result["label"] = i18n::text(N_("Hit points"));
    result["value"] = String::num_int64(points.current) + " / " + String::num_int64(points.maximum);
    result["color"] = presentation::hp_color_name(points.current, points.maximum);
    result["hint"] = presentation::hp_hint(points.current, points.maximum, points.dead, {});
    return result;
}

Dictionary advancement(const Advancement &from)
{
    Array lines;
    for (const auto &line : from.lines)
    {
        lines.push_back(Array::make(shown(line.class_name), shown(line.level),
                                    shown(line.next_level_experience),
                                    shown(line.experience_needed), line.ready));
    }
    Dictionary result;
    result["title"] = i18n::text(N_("Advancement"));
    result["experience"] = shown(from.experience);
    result["headers"] = Array::make(i18n::text(N_("Class")), i18n::text(N_("Level")),
                                    i18n::text(N_("Next level XP")), i18n::text(N_("XP needed")));
    result["lines"] = lines;
    return result;
}

Dictionary abilities(const std::vector<AbilityRow> &from)
{
    Array lines;
    for (const auto &ability : from)
    {
        Dictionary line;
        line["name"] = shown(ability.name);
        line["score"] = shown(ability.score);
        line["effects"] = rows(ability.columns);
        lines.push_back(line);
    }
    Dictionary result;
    result["title"] = i18n::text(N_("Ability scores"));
    result["headers"] = Array::make(i18n::text(N_("Ability")), i18n::text(N_("Score")),
                                    i18n::text(N_("Adjustments")));
    result["lines"] = lines;
    return result;
}

Dictionary saving_throws(const CharacterSheet &sheet)
{
    Array lines;
    for (const auto &line : sheet.saving_throws)
    {
        lines.push_back(Array::make(shown(line.name), shown(line.base), shown(line.modifier),
                                    shown(line.target), benefit(line.modifier_effect)));
    }
    Dictionary result;
    result["title"] = i18n::text(N_("Saving throws"));
    // The causes of the modifiers follow the note, each on its own line.
    String note = shown(sheet.saving_throw_note);
    for (const auto &cause : sheet.saving_throw_causes)
    {
        note += String("\n") + shown(cause);
    }
    result["note"] = note;
    result["headers"] = Array::make(i18n::text(N_("Save against")), i18n::text(N_("Base")),
                                    i18n::text(N_("Modifier")),
                                    // Not the command that picks a target.
                                    i18n::in_context("Target", "saving throw"));
    result["lines"] = lines;
    return result;
}

Dictionary combat(const CharacterSheet &sheet)
{
    Array chart;
    for (const auto &entry : sheet.attack.chart)
    {
        chart.push_back(Array::make(String::num_int64(entry.armor_class),
                                    String::num_int64(entry.roll), entry.armor_class == 0));
    }
    Dictionary result;
    result["title"] = i18n::text(N_("Combat"));
    result["parts"] = rows(sheet.defense.parts);
    result["armor_class_label"] = i18n::text(N_("Armor Class"));
    result["armor_class"] = shown(sheet.defense.armor_class);
    result["shield"] = shown(sheet.defense.shield_state);
    result["thac0_label"] = i18n::text(N_("THAC0"));
    result["attack"] = shown(sheet.attack.attack_name);
    result["terms"] = shown(sheet.attack.thac0_terms);
    result["chart_labels"] =
        Array::make(i18n::text(N_("Target AC")), i18n::text(N_("Roll to hit")));
    result["chart"] = chart;
    return result;
}

Dictionary weapons(const Weapons &from)
{
    Array lines;
    for (const auto &line : from.lines)
    {
        Dictionary entry;
        entry["name"] = shown(line.name);
        entry["status"] = shown(line.status);
        entry["readied"] = line.readied;
        // In the order of the headings after the name and status.
        Array values =
            Array::make(Array::make(shown(line.attacks), 0),
                        Array::make(shown(line.to_hit), benefit(line.to_hit_effect)),
                        Array::make(shown(line.damage_bonus), benefit(line.damage_effect)),
                        Array::make(shown(line.thac0), 0), Array::make(shown(line.small_medium), 0),
                        Array::make(shown(line.large), 0));
        if (from.shows_range)
        {
            values.push_back(Array::make(shown(line.range), 0));
        }
        entry["values"] = values;
        lines.push_back(entry);
    }
    // Each heading in full, as a narrow table shortens it, and as a block
    // of labelled values names it.
    Array headers = Array::make(i18n::text(N_("Attacks / round")), i18n::text(N_("To hit")),
                                i18n::text(N_("Damage bonus")), i18n::text(N_("THAC0")),
                                i18n::text(N_("Small / medium")), i18n::text(N_("Large")));
    Array short_headers = Array::make(i18n::text(N_("Attacks/rd.")), i18n::text(N_("To hit")),
                                      i18n::text(N_("Dmg. bonus")), i18n::text(N_("THAC0")),
                                      i18n::text(N_("S / M")), i18n::text(N_("Large")));
    Array block_labels = Array::make(i18n::text(N_("Attacks / round")), i18n::text(N_("To hit")),
                                     i18n::text(N_("Damage")), i18n::text(N_("THAC0")),
                                     i18n::text(N_("S / M")), i18n::text(N_("Large")));
    if (from.shows_range)
    {
        for (auto *each : {&headers, &short_headers, &block_labels})
        {
            each->push_back(i18n::text(N_("Range")));
        }
    }
    Dictionary result;
    result["title"] = shown(from.title);
    result["note"] = shown(from.note);
    result["name_header"] = i18n::text(N_("Weapon"));
    result["status_header"] = i18n::text(N_("Status"));
    result["headers"] = headers;
    result["short_headers"] = short_headers;
    result["block_labels"] = block_labels;
    result["lines"] = lines;
    return result;
}

// The carried items: each row's inventory id, its name with its count when
// there is more than one, whether it is readied, and why it cannot change.
Dictionary inventory(const Inventory &from)
{
    Array lines;
    for (const auto &line : from.lines)
    {
        Dictionary entry;
        entry["id"] = static_cast<std::int64_t>(line.item);
        entry["name"] =
            line.quantity > 1
                ? i18n::format(N_("{item} x{quantity}"), {{"item", shown(line.name)},
                                                          {"quantity", static_cast<int>(line.quantity)}})
                : shown(line.name);
        entry["status"] = i18n::text(line.readied ? N_("Readied") : N_("Carried"));
        entry["notice"] = String();
        entry["readied"] = line.readied;
        entry["reason"] = shown(line.refusal);
        lines.push_back(entry);
    }
    Dictionary result;
    result["title"] = i18n::text(N_("Inventory"));
    result["hint"] = i18n::text(N_("Click an item to ready or unready it"));
    result["changeable"] = from.changeable;
    result["lines"] = lines;
    return result;
}

Dictionary thief_skills(const std::vector<Fact> &skills)
{
    Dictionary result;
    result["title"] = i18n::text(N_("Thief skills"));
    result["headers"] = Array::make(i18n::text(N_("Skill")), i18n::text(N_("Chance")));
    result["lines"] = rows(skills);
    return result;
}

Array spells(const std::vector<SpellList> &lists)
{
    Array result;
    for (const auto &list : lists)
    {
        Array levels;
        for (const auto &level : list.levels)
        {
            Array names;
            for (const auto &spell : level.spells)
            {
                names.push_back(Array::make(shown(spell.name), shown(spell.copies), spell.empty));
            }
            Dictionary entry;
            entry["level"] = shown(level.level);
            entry["slots"] = shown(level.slots);
            entry["spells"] = names;
            levels.push_back(entry);
        }
        Dictionary entry;
        entry["title"] = shown(list.title);
        entry["headers"] = Array::make(i18n::text(N_("Level")), i18n::text(N_("Memorized")),
                                       i18n::text(N_("Copies")), i18n::text(N_("Slots used")));
        entry["levels"] = levels;
        result.push_back(entry);
    }
    return result;
}
} // namespace

namespace presentation
{
Dictionary character_sheet_data(const CharacterSheet &sheet, const Ref<Texture2D> &portrait,
                                const Ref<Texture2D> &combat_icon)
{
    Dictionary data;
    data["name"] = String::utf8(sheet.name.c_str());
    data["identity"] = shown(sheet.identity);
    data["conditions"] = shown(sheet.conditions);
    data["hit_points"] = hit_points(sheet.hit_points);
    Array glance = rows(sheet.glance);
    for (const auto &line : sheet.money)
    {
        glance.push_back(Array::make(shown(line.label), holdings(line.holdings), 0));
    }
    data["glance"] = glance;
    data["advancement"] = advancement(sheet.advancement);
    data["abilities"] = abilities(sheet.abilities);
    data["saving_throws"] = saving_throws(sheet);
    data["combat"] = combat(sheet);
    data["weapons"] = weapons(sheet.weapons);
    data["inventory"] = inventory(sheet.inventory);
    data["thief_skills"] = thief_skills(sheet.thief_skills);
    data["spells"] = spells(sheet.spells);
    data["campaign_title"] = i18n::text(N_("Campaign details"));
    data["campaign"] = shown(sheet.campaign);
    data["portrait"] = portrait;
    data["combat_icon"] = combat_icon;
    return data;
}

ItemNotice toggle_readied(opengold::CampaignParty &party, opengold::MemberId member,
                          std::uint64_t item)
{
    const auto &equipped = party.member(member).equipped;
    if (std::ranges::find(equipped, item) != equipped.end())
    {
        party.unequip(member, item);
        return {};
    }
    const auto burn = party.equip(member, item, opengold::rules::EquipmentOperation::equip,
                                  opengold::TakenPlace::swap);
    if (!burn)
    {
        return {};
    }
    return {item,
            i18n::format(
                N_("The sword will not stay in {name}'s hand and burns for {damage} Force damage."),
                {{"name", String::utf8(party.member(member).character.sheet().name.c_str())},
                 {"damage", burn->damage}})};
}

void offer_auto_equip(Dictionary &data, opengold::GearPreference current)
{
    Dictionary strategy;
    strategy["label"] = i18n::text(N_("Auto-equip"));
    // In the order of opengold::GearPreference.
    strategy["choices"] = Array::make(i18n::text(N_("Maximize defense")),
                                      i18n::text(N_("Maximize damage")));
    strategy["selected"] = static_cast<int>(current);
    Dictionary inventory = data["inventory"];
    inventory["auto_equip"] = strategy;
}

void show_item_notice(Dictionary &data, const ItemNotice &notice)
{
    if (notice.text.is_empty())
    {
        return;
    }
    Array lines = Dictionary(data["inventory"])["lines"];
    for (std::int64_t at = 0; at < lines.size(); ++at)
    {
        Dictionary line = lines[at];
        if (static_cast<std::uint64_t>(static_cast<std::int64_t>(line["id"])) == notice.item)
        {
            line["notice"] = notice.text;
        }
    }
}

bool has_character_sheet(const opengold::rules::RulesModule &rules,
                         const opengold::Character &character, std::string_view game_record)
{
    return rules.sheet_display() != nullptr && character.sheet().original.has_value() &&
           !opengold::original::holds_buck_rogers_record(game_record);
}
} // namespace presentation
