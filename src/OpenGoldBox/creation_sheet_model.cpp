#include "creation_sheet_model.h"
#include "message_id.h"
#include <algorithm>
#include <array>
#include <exception>
#include <stdexcept>
#include <utility>

namespace presentation::creation_sheet
{
using namespace opengold;
using rules::Ability;

Message literal(std::string value)
{
    return {"{value}", {{"value", std::move(value), false}}, {}, {}};
}

namespace
{
Message text(const char *source)
{
    return {source, {}, {}, {}};
}

// An English label the catalog translates, such as a race the rules name.
Message translated(std::string label)
{
    return {"{value}", {{"value", std::move(label), true}}, {}, {}};
}

Message number(long long value)
{
    return literal(std::to_string(value));
}

std::string signed_text(int value)
{
    return value > 0 ? "+" + std::to_string(value) : std::to_string(value);
}

Message signed_number(int value)
{
    return literal(signed_text(value));
}

// A modifier helps the character when it is above 0, or, for a value that
// is better lower, below 0.
Effect effect_of(int modifier, bool lower_is_better = false)
{
    const int benefit = lower_is_better ? -modifier : modifier;
    return benefit > 0 ? Effect::helps : benefit < 0 ? Effect::hurts : Effect::plain;
}

Fact fact(const char *label, Message value, Effect effect = Effect::plain)
{
    return {text(label), std::move(value), effect, {}};
}

// A message made of translated parts, such as "Fighter 3 / Wizard 2": a
// template the catalog has no entry for, so only its parts are translated.
Message joined(const std::vector<std::pair<std::string, std::string>> &parts,
               std::string_view separator)
{
    Message message;
    for (std::size_t at = 0; at < parts.size(); ++at)
    {
        const auto name = "part" + std::to_string(at);
        message.source += (at == 0 ? "" : std::string(separator)) + "{" + name + "}";
        message.arguments.push_back({name, parts[at].first, true});
        if (!parts[at].second.empty())
        {
            message.source += " {" + name + "_level}";
            message.arguments.push_back({name + "_level", parts[at].second, false});
        }
    }
    return message;
}

const std::array<const char *, 6> &ability_names()
{
    static constexpr std::array<const char *, 6> names{N_("Strength"),     N_("Dexterity"),
                                                       N_("Constitution"), N_("Intelligence"),
                                                       N_("Wisdom"),       N_("Charisma")};
    return names;
}

// Armor Class and speed as `rules` gives them with nothing readied, or why
// it cannot.
void add_armor_and_speed(CreationSheet &result, const rules::RulesModule &rules,
                         const rules::CharacterSheet &sheet)
{
    try
    {
        const auto profile = rules.character_profile(sheet, {});
        result.combat.insert(result.combat.begin(),
                             fact(N_("Armor Class"), number(profile.armor_class)));
        result.combat.push_back(
            fact(N_("Initiative"), signed_number(srd5::initiative_bonus(profile))));
        result.combat.push_back(
            fact(N_("Speed"),
                 {N_("{feet} ft"), {{"feet", std::to_string(profile.movement_feet), false}}, {}, {}}));
    }
    catch (const std::exception &error)
    {
        result.combat.insert(result.combat.begin(), fact(N_("Armor Class"), literal(error.what())));
    }
}

Fact hit_points(const rules::CharacterSheet &sheet)
{
    return fact(N_("Hit points"), {N_("{current} / {maximum}"),
                                   {{"current", std::to_string(sheet.hit_points), false},
                                    {"maximum", std::to_string(sheet.hit_points), false}},
                                   {},
                                   {}});
}

// The SRD class as the sheet names it: "Fighter", or a multiclass
// character's classes with their levels, "Fighter 3 / Wizard 2".
Message srd_classes(const rules::CharacterSheet &sheet, const rules::CharacterRules &creation)
{
    std::vector<std::pair<std::string, int>> held;
    for (const auto &id : sheet.level_classes)
    {
        const auto found = std::ranges::find(held, id, &std::pair<std::string, int>::first);
        if (found == held.end())
        {
            held.emplace_back(id, 1);
        }
        else
        {
            ++found->second;
        }
    }
    if (held.size() <= 1)
    {
        return translated(sheet.character_class);
    }
    const auto options = creation.choices(rules::CreationField::character_class);
    std::vector<std::pair<std::string, std::string>> parts;
    for (const auto &[id, levels] : held)
    {
        const auto option = std::ranges::find(options, id, &rules::CreationChoice::id);
        parts.emplace_back(option == options.end() ? id : option->label, std::to_string(levels));
    }
    return joined(parts, " / ");
}

void add_srd(CreationSheet &result, const rules::RulesModule &rules,
             const opengold::Character &character)
{
    const auto &sheet = character.sheet();
    const auto creation = srd5::character_rules();
    result.identity = {fact(N_("Race"), translated(sheet.race)),
                       fact(N_("Class"), srd_classes(sheet, *creation)),
                       fact(N_("Level"), number(sheet.level)),
                       fact(N_("Alignment"), translated(sheet.alignment)),
                       fact(N_("Background"), translated(sheet.background)),
                       fact(N_("Gender"), translated(sheet.gender))};
    // The current class is not a future goal.
    const auto &draft = character.creation_data();
    const auto options = creation->choices(rules::CreationField::character_class);
    std::vector<std::pair<std::string, std::string>> goals;
    for (const auto &id : draft.target_classes)
    {
        const auto option = std::ranges::find(options, id, &rules::CreationChoice::id);
        if (option != options.end() && id != draft.character_class)
        {
            goals.emplace_back(option->label, "");
        }
    }
    if (!goals.empty())
    {
        result.identity.push_back({text(N_("Future class goals")), joined(goals, ", "), {}, {}});
    }
    for (std::size_t at = 0; at < rules::all_abilities.size(); ++at)
    {
        const auto ability = rules::all_abilities[at];
        const int modifier = sheet.modifiers[ability];
        const int save = sheet.saving_throws[ability];
        result.abilities.push_back(
            {text(ability_names()[at]),
             number(sheet.scores[ability]),
             effect_of(modifier),
             {fact(N_("Modifier"), signed_number(modifier), effect_of(modifier)),
              fact(N_("Saving throw"),
                   literal(signed_text(save) + (sheet.save_proficiencies[ability] ? " *" : "")),
                   effect_of(save))}});
    }
    result.ability_notes.push_back(text(N_("* Proficient saving throw")));
    result.combat = {hit_points(sheet)};
    add_armor_and_speed(result, rules, sheet);
    result.combat.push_back(
        fact(N_("Proficiency bonus"), signed_number(srd5::proficiency_bonus(sheet.level))));
    result.hit_point_notes = sheet.hp_messages;
    // A multiclass character's dice by size, such as "3d10 + 2d6".
    std::string dice;
    for (const auto &held : srd5::hit_dice(sheet))
    {
        dice += (dice.empty() ? "" : " + ") + std::to_string(held.count) + "d" +
                std::to_string(held.die);
    }
    int perception = 0;
    for (const auto &skill : sheet.training.skills)
    {
        if (skill.id == "perception")
        {
            perception = skill.bonus;
        }
        result.skills.push_back({{translated(skill.label), signed_number(skill.bonus),
                                  effect_of(skill.bonus), {}},
                                 skill.proficient,
                                 skill.expertise,
                                 skill.sources});
    }
    // SRD 5.2.1 p. 22: 10 + the Wisdom (Perception) check modifier.
    constexpr int passive_base = 10;
    result.centre.push_back(
        {{},
         {fact(N_("Hit Dice"), literal(dice)),
          fact(N_("Passive Perception"), number(passive_base + perception))}});
    // The species' and class's features and choices, feats, cantrips and spells.
    Group features{text(N_("Features and choices")), {}};
    for (const auto &detail : srd5::sheet_details(sheet, draft))
    {
        std::vector<std::pair<std::string, std::string>> names;
        for (const auto &name : detail.names)
        {
            names.emplace_back(name, "");
        }
        features.rows.push_back({translated(detail.heading), joined(names, ", "), Effect::plain, {}});
    }
    if (!features.rows.empty())
    {
        result.details.push_back(std::move(features));
    }
    if (!sheet.prepared_spells.empty())
    {
        std::vector<std::pair<std::string, std::string>> spells;
        for (const auto &spell : sheet.prepared_spells)
        {
            const auto label = srd5::spell_label(spell);
            auto shown = label.empty() ? spell : std::string(label);
            if (label.empty())
            {
                std::ranges::replace(shown, '_', ' ');
            }
            spells.emplace_back(shown, "");
        }
        result.details.push_back(
            {text(N_("Prepared spells")), {{{}, joined(spells, ", "), Effect::plain, {}}}});
    }
    result.training_complete = sheet.training.complete;
    result.masteries = sheet.training.masteries;
}
} // namespace

CreationSheet creation_sheet(const rules::RulesModule &rules, const opengold::Character &character)
{
    const auto &sheet = character.sheet();
    CreationSheet result;
    result.name = sheet.name;
    if (sheet.original)
    {
        throw std::invalid_argument(
            "The original rules' character sheet is character_sheet_model.h's");
    }
    add_srd(result, rules, character);
    const auto items = character.inventory().items();
    result.inventory.assign(items.begin(), items.end());
    return result;
}
} // namespace presentation::creation_sheet
