#include "creation_race_page.h"
#include "character_text.h"
#include "godot_text.h"
#include "localization.h"
#include "sheet_format.h"
#include "opengold/srd5_species_facts.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

using namespace opengold;
using opengold::original::Aging;
using opengold::original::RaceFacts;
using opengold::rules::Ability;

namespace
{
// A section's title, a blank line after the section before it.
std::string title(const char *source)
{
    return "\n[theme_title]" + i18n::utf8(source) + "[/theme_title]\n";
}

// A table cell. The two spaces keep the next column clear of it at every
// text size, as the padding after a heading does.
std::string cell(const std::string &text)
{
    return "[cell]" + text + "  [/cell]";
}

// A table's first row; the last heading takes no padding after it.
std::string headings(const std::vector<std::string> &names)
{
    std::string row = "[table=" + std::to_string(names.size()) + "]";
    for (std::size_t at = 0; at < names.size(); ++at)
    {
        const bool last = at + 1 == names.size();
        row += (last ? "[theme_header_last]" : "[theme_header]") + names[at] +
               (last ? "[/theme_header_last]" : "[/theme_header]");
    }
    return row;
}

// A bonus in the color of a gain and a penalty in that of a loss, each with
// its sign (docs/UI-STYLE-GUIDE.md, 6.2); nothing changed is a plain 0.
std::string modifier(int value, const char *suffix = "")
{
    if (value == 0)
    {
        return "0";
    }
    return std::string("[theme_color=") + (value > 0 ? "score_positive" : "score_negative") + "]" +
           presentation::signed_number(value) + suffix + "[/theme_color]";
}

std::string line(const std::string &text)
{
    return "- " + text + "\n";
}

std::string ability_name(Ability ability)
{
    return i18n::utf8(i18n::ability_names.at(rules::ability_index(ability)));
}

std::string profession_name(original::Profession profession)
{
    return i18n::utf8(original::profession_label(profession));
}

// Pool of Radiance and Curse know a dwarf's and a gnome's foes by name; the
// later games by a mark in each monster's record.
bool names_racial_foes(GoldBoxGame game)
{
    return game == GoldBoxGame::pool_of_radiance || game == GoldBoxGame::curse_of_the_azure_bonds;
}

std::string ability_scores(const RaceFacts &facts, GoldBoxGame game)
{
    std::string text =
        title(N_("Ability scores")) + headings({i18n::utf8("Ability"), i18n::utf8("Modifier"),
                                                i18n::utf8("Minimum"), i18n::utf8("Maximum")});
    const int exceptional = facts.limits.exceptional_strength_maximum;
    const bool rolls_exceptional = facts.limits.maximum[Ability::strength] == 18 && exceptional > 0;
    for (const auto ability : rules::all_abilities)
    {
        std::string maximum = std::to_string(facts.limits.maximum[ability]);
        if (ability == Ability::strength && rolls_exceptional)
        {
            const int percent = exceptional % 100;
            maximum += std::string("/") + (percent < 10 ? "0" : "") + std::to_string(percent);
        }
        text += cell(ability_name(ability)) + cell(modifier(facts.adjustments[ability])) +
                cell(std::to_string(facts.limits.minimum[ability])) + cell(maximum);
    }
    text += "[/table]\n";
    text += i18n::utf8(
        "The modifier is added to each roll, and the score is then kept between the minimum and the maximum.");
    if (rolls_exceptional)
    {
        text += " " + i18n::utf8(krynn_game(game)
                                     ? N_("Only a knight, fighter, paladin or ranger rolls a Strength above 18.")
                                     : N_("Only a fighter, paladin or ranger rolls a Strength above 18."));
    }
    return text + "\n";
}

std::string level_limit(const original::ClassLevelLimit &limit)
{
    if (limit.sword_knight && limit.rose_knight && !limit.steps.empty() && limit.steps[0].level)
    {
        return i18n::formatted("Crown {crown}, Sword {sword}, Rose {rose}",
                               {{"crown", *limit.steps[0].level},
                                {"sword", *limit.sword_knight},
                                {"rose", *limit.rose_knight}});
    }
    if (limit.steps.empty())
    {
        return i18n::utf8("No limit");
    }
    std::string text;
    for (std::size_t at = 0; at < limit.steps.size(); ++at)
    {
        const auto &step = limit.steps[at];
        const std::string level = step.level ? std::to_string(*step.level) : i18n::utf8("No limit");
        if (at == 0)
        {
            text = level;
            continue;
        }
        text += "; " + i18n::formatted("{level} with {ability} {score}",
                                       {{"level", presentation::gs(level)},
                                        {"ability", presentation::gs(ability_name(*limit.ability))},
                                        {"score", step.from_score}});
    }
    return text;
}

std::string classes(const RaceFacts &facts)
{
    std::string text = title(N_("Classes")) +
                       headings({i18n::utf8("Class"), i18n::utf8("Race's level limit")});
    for (const auto &limit : facts.level_limits)
    {
        text += cell(profession_name(limit.profession)) + cell(level_limit(limit));
    }
    text += "[/table]\n";
    std::string choices;
    for (const auto profession : facts.professions)
    {
        choices += (choices.empty() ? "" : ", ") + profession_name(profession);
    }
    text += i18n::formatted("This race may be: {classes}.", {{"classes", presentation::gs(choices)}}) +
            "\n";
    if (facts.serves_reorx_alone)
    {
        text += i18n::utf8("A cleric of this race may serve only Reorx.") + "\n";
    }
    return text;
}

// What Constitution adds against each kind of saving throw, less what the
// Krynn games add to the number needed.
std::array<int, 5> net_bonus(const original::ConstitutionSaves &saves)
{
    auto net = saves.roll_bonus;
    net[0] -= saves.needed_raise;
    return net;
}

std::string constitution_saves(const RaceFacts &facts)
{
    static constexpr std::array<const char *, 5> saves{
        N_("Paralysis, poison or death magic"), N_("Petrification or polymorph"),
        N_("Rod, staff or wand"), N_("Breath weapon"), N_("Spell")};
    std::array<bool, 5> shown{};
    bool raised = false;
    for (const auto &range : facts.constitution_saves)
    {
        raised = raised || range.needed_raise != 0;
        for (std::size_t save = 0; save < shown.size(); ++save)
        {
            shown[save] = shown[save] || range.roll_bonus[save] != 0 || net_bonus(range)[save] != 0;
        }
    }
    if (std::ranges::none_of(shown, std::identity{}))
    {
        return {};
    }
    std::vector<std::string> names{i18n::utf8("Constitution")};
    for (std::size_t save = 0; save < shown.size(); ++save)
    {
        if (shown[save])
        {
            names.push_back(i18n::utf8(saves[save]));
        }
    }
    std::string text = i18n::utf8("Constitution adds to these saving throws:") + "\n" +
                       headings(names);
    for (const auto &range : facts.constitution_saves)
    {
        text += cell(range.from == range.to
                         ? std::to_string(range.from)
                         : i18n::formatted("{from} to {to}",
                                           {{"from", range.from}, {"to", range.to}}));
        for (std::size_t save = 0; save < shown.size(); ++save)
        {
            if (shown[save])
            {
                text += cell(modifier(net_bonus(range)[save]));
            }
        }
    }
    text += "[/table]\n";
    if (raised)
    {
        text += i18n::utf8(
                    "This game also raises the number needed against paralysis, poison and death magic by what Constitution adds to the roll, so the table shows what is left.") +
                "\n";
        if (facts.needed_raise_for_each_class)
        {
            text += i18n::utf8(
                        "It raises that number once for each class, so a character of two or three classes saves worse against them than the table shows.") +
                    "\n";
        }
    }
    return text;
}

std::string saves_and_resistances(const RaceFacts &facts)
{
    std::string text = constitution_saves(facts);
    if (facts.sleep_charm_resistance > 0)
    {
        text += line(i18n::formatted("Sleep and charm magic fails against this race {percent} times in 100.",
                                     {{"percent", facts.sleep_charm_resistance}}));
    }
    if (facts.fearless)
    {
        text += line(i18n::utf8("This race is immune to fear."));
    }
    if (facts.mummy_fear_save_bonus > 0)
    {
        text += line(i18n::formatted("{bonus} on the saving throw against a mummy's fear.",
                                     {{"bonus", presentation::gs(modifier(facts.mummy_fear_save_bonus))}}));
    }
    if (facts.spared_by_ghouls)
    {
        text += line(i18n::utf8("A ghoul's touch does not paralyze this race."));
    }
    switch (facts.raising)
    {
    case original::Raising::any:
        break;
    case original::Raising::temple_only:
        text += line(i18n::utf8(
            "The Raise Dead and Resurrection spells do not bring this race back from death; a temple does."));
        break;
    case original::Raising::not_by_temple:
        text += line(i18n::utf8("A temple does not bring this race back from death."));
        break;
    case original::Raising::never:
        text += line(i18n::utf8(
            "Neither a temple nor a spell brings this race back from death."));
        break;
    }
    if (text.empty())
    {
        text = i18n::utf8("This race has no saving throw bonus and no resistance.") + "\n";
    }
    return title(N_("Saving throws and resistances")) + text;
}

std::string combat(const RaceFacts &facts, GoldBoxGame game)
{
    const bool named = names_racial_foes(game);
    const auto better = modifier(1);
    std::string text;
    if (facts.strikes_dwarf_foes)
    {
        text += line(i18n::formatted(
            named ? N_("{bonus} to hit orcs, goblins and hobgoblins.")
                  : N_("{bonus} to hit the monsters this game marks as the foes of dwarves."),
            {{"bonus", presentation::gs(better)}}));
    }
    if (facts.strikes_gnome_foes)
    {
        text += line(i18n::formatted(
            named ? N_("{bonus} to hit kobolds and goblins.")
                  : N_("{bonus} to hit the monsters this game marks as the foes of gnomes."),
            {{"bonus", presentation::gs(better)}}));
    }
    if (facts.giants_miss)
    {
        text += line(i18n::utf8(
            named ? N_("Ogres, trolls and giants hit this race 4 worse.")
                  : N_("The monsters this game marks as giants hit this race 4 worse.")));
    }
    if (facts.bugbears_miss)
    {
        text += line(i18n::utf8(
            named ? N_("Bugbears and gnolls hit this race 4 worse.")
                  : N_("The monsters this game marks as bugbears and gnolls hit this race 4 worse.")));
    }
    if (facts.sword_and_bow_bonus > 0)
    {
        text += line(i18n::formatted("{bonus} to hit with a long sword, a short sword or a bow.",
                                     {{"bonus", presentation::gs(modifier(facts.sword_and_bow_bonus))}}));
    }
    if (facts.hoopak_bonus > 0)
    {
        text += line(i18n::formatted("{bonus} to hit with a hoopak, which only a kender readies.",
                                     {{"bonus", presentation::gs(modifier(facts.hoopak_bonus))}}));
    }
    if (facts.taunts)
    {
        text += line(i18n::utf8(
            "Once in a fight a kender may taunt: enemies with an Intelligence above 3 that fail a saving throw against spells turn on the kender."));
    }
    if (facts.favored_by_reorx)
    {
        text += line(i18n::formatted("A dwarf cleric of Reorx has {bonus} to hit.",
                                     {{"bonus", presentation::gs(better)}}));
    }
    if (facts.large_in_fights)
    {
        text += line(i18n::utf8(
            "Stands two squares tall in a fight, so weapons strike this race with their damage for large creatures."));
    }
    if (facts.too_large_for_charm_and_hold)
    {
        text += line(i18n::utf8("At that size Charm Person and Hold Person do not work on this race."));
    }
    if (facts.armor_bars_magic)
    {
        text += line(i18n::utf8(
            "In body armor a human casts no magic-user spell in a fight, unless a ranger above level 8."));
    }
    if (facts.changes_class)
    {
        text += line(i18n::utf8("A human may change to another class once."));
    }
    text += line(i18n::utf8(
        "Movement is 12 for every race; only the weight carried lowers it."));
    text += line(i18n::utf8("No race sees in the dark: this game has no infravision."));
    return title(N_("Combat and movement")) + text;
}

std::string thief_skills(const RaceFacts &facts)
{
    if (!facts.thief)
    {
        return {};
    }
    static constexpr std::array<const char *, 8> skills{
        N_("Pick pockets"),  N_("Open locks"),      N_("Find and remove traps"),
        N_("Move silently"), N_("Hide in shadows"), N_("Hear noise"),
        N_("Climb walls"),   N_("Read languages")};
    std::string text = title(N_("Thief skills")) +
                       headings({i18n::utf8("Skill"), i18n::utf8("Modifier")});
    for (std::size_t at = 0; at < skills.size(); ++at)
    {
        text += cell(i18n::utf8(skills[at])) + cell(modifier(facts.thief_adjustments[at], "%"));
    }
    return text + "[/table]\n";
}

std::string age_range(int from, int to)
{
    return from == to ? std::to_string(from)
                      : i18n::formatted("{from} to {to}", {{"from", from}, {"to", to}});
}

std::string age(const RaceFacts &facts)
{
    std::string text = title(N_("Age")) +
                       headings({i18n::utf8("Class"), i18n::utf8("Starting age")});
    for (const auto &[profession, dice] : facts.starting_ages)
    {
        text += cell(profession_name(profession)) + cell(age_range(dice.youngest(), dice.oldest()));
    }
    text += "[/table]\n";
    if (facts.aging == Aging::off)
    {
        text += i18n::utf8("Age has no effect in this game: its aging rule is Off.") + "\n";
    }
    else
    {
        text += i18n::utf8(
                    facts.aging == Aging::original
                        ? N_("As in the original, the starting age changes the scores once, when the character is made. Growing older after that changes nothing.")
                        : N_("AD&D aging: the starting age changes the scores when the character is made, and they change again each time the character reaches a later age group, never above the race's maximum or below 3.")) +
                "\n";
        std::vector<std::string> names{i18n::utf8("Age")};
        for (const auto *name : i18n::ability_short)
        {
            names.push_back(i18n::utf8(name));
        }
        text += headings(names);
        for (std::size_t at = 0; at < facts.age_stages.size(); ++at)
        {
            const auto &stage = facts.age_stages[at];
            text += cell(at + 1 < facts.age_stages.size()
                             ? age_range(stage.from_age, facts.age_stages[at + 1].from_age - 1)
                             : i18n::formatted("{age} and older", {{"age", stage.from_age}}));
            for (const auto ability : rules::all_abilities)
            {
                text += cell(modifier(stage.changes[ability]));
            }
        }
        text += "[/table]\n";
    }
    text += line(i18n::utf8(
        "Each Haste spell or Potion of Speed used on the character adds a year to its age."));
    text += line(i18n::utf8(facts.aging == Aging::add
                                ? N_("A year is also added for every 360 days of the adventure.")
                                : N_("The days of the adventure do not age the character.")));
    text += line(i18n::utf8("No character dies of old age."));
    return text;
}
} // namespace

namespace presentation
{
godot::String original_race_page(std::string_view description, original::Race race,
                                 GoldBoxGame game, Aging aging)
{
    const auto facts = original::race_facts(race, game, aging);
    const auto text = i18n::utf8(description) + "\n" + ability_scores(facts, game) + classes(facts) +
                      saves_and_resistances(facts) + combat(facts, game) + thief_skills(facts) +
                      age(facts);
    return godot::String::utf8(text.c_str());
}

godot::String srd_species_page(std::string_view description, std::string_view species)
{
    const auto facts = srd5::species_facts(species);
    std::string text = i18n::utf8(description) + "\n" + title(N_("Size, Speed and age")) +
                       headings({i18n::utf8("Trait"), i18n::utf8("Value")});
    text += cell(i18n::utf8("Size")) +
            cell(i18n::utf8(facts.chooses_size ? N_("Medium or Small, your choice")
                            : facts.small      ? N_("Small")
                                               : N_("Medium")));
    text += cell(i18n::utf8("Speed")) +
            cell(facts.wood_elf_speed_feet
                     ? i18n::formatted("{feet} feet; {wood} feet for a Wood Elf",
                                       {{"feet", facts.speed_feet},
                                        {"wood", *facts.wood_elf_speed_feet}})
                     : i18n::formatted("{feet} feet", {{"feet", facts.speed_feet}}));
    text += "[/table]\n";
    text += line(i18n::utf8(
        "A species changes no ability score: your background raises them, on the Attributes page."));
    text += line(i18n::utf8("Age has no effect in this game: a character has no age."));
    text += line(i18n::utf8("No species has Darkvision: this game has no dark places."));
    return godot::String::utf8(text.c_str());
}
} // namespace presentation
