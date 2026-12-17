#include "application_settings.h"
#include "character_creation_view.h"
#include "character_text.h"
#include "game_lifecycle.h"
#include "godot_nodes.h"
#include "godot_text.h"
#include "monster_ability_options.h"
#include "opengold/ecl_party_host.h"
#include "opengold/original.h"
#include "opengold/original_rules.h"
#include <godot_cpp/classes/label.hpp>
#include <algorithm>
#include <numeric>

using namespace godot;
using namespace opengold;
using namespace opengold::rules;
using presentation::required_node;

namespace
{
using i18n::text;

String number(int value)
{
    return String::num_int64(value);
}

String delta(int value)
{
    return (value > 0 ? String("+") : String()) + number(value);
}


int spell_slot_total(const original::SpellSlots &slots)
{
    return std::accumulate(slots.begin(), slots.end(), 0);
}

// Each ability's effects on this character in its game, grouped by ability
// in the attribute order: the ability, the effect, the signed modifier and
// whether it helps (1) or hurts (-1) the character, since a lower Armor
// Class is better. A modifier of 0 is left out, and so is an ability with no
// effect.
Array original_effect_rows(const CharacterSheet &sheet)
{
    using namespace opengold::original;
    const auto &o = *sheet.original;
    const auto game = game_of(sheet.identity);
    const auto profession = static_cast<Profession>(o.profession);
    const auto score = [&](Ability a)
    {
        return sheet.scores[a];
    };
    const int strength = score(Ability::strength), dex = score(Ability::dexterity);
    const int percentile = o.exceptional_strength;
    // Wisdom 12 and Charisma 8 to 12 are the scores with no bonus.
    constexpr int plain_wisdom = 12;
    constexpr int plain_charisma = 10;

    Array rows;
    for (const auto a : all_abilities)
    {
        const int index = static_cast<int>(ability_index(a));
        const auto add = [&](const char *label, int modifier, bool lower_is_better = false)
        {
            const int benefit = lower_is_better ? -modifier : modifier;
            if (modifier != 0)
                rows.push_back(
                    Array::make(index, text(label), delta(modifier), benefit > 0 ? 1 : -1));
        };
        switch (a)
        {
        case Ability::strength:
            add(N_("Melee attack roll"), strength_to_hit_bonus(strength, percentile));
            add(N_("Melee damage"), strength_damage_bonus(strength, percentile));
            // The allowance is in coins; ten weigh a pound.
            add(N_("Load before slowing (lb)"),
                weight_allowance(strength, percentile) / 10);
            break;
        case Ability::dexterity:
            add(N_("Missile attack roll"), dexterity_missile_bonus(dex));
            add(N_("Armor Class (lower is better)"), -dexterity_armor_class_bonus(dex), true);
            add(N_("Initiative"), dexterity_missile_bonus(dex));
            break;
        case Ability::constitution:
            add(N_("Hit point bonus"), sheet.hit_points - o.rolled_hit_points);
            break;
        case Ability::wisdom:
            if (const int level = level_in(o.class_levels, ClassSlot::cleric))
            {
                const int intelligence = score(Ability::intelligence);
                add(N_("Bonus cleric spells"),
                    spell_slot_total(spell_slots(ClassSlot::cleric, level, score(a), intelligence,
                                                 game)) -
                        spell_slot_total(spell_slots(ClassSlot::cleric, level, plain_wisdom,
                                                     intelligence, game)));
            }
            break;
        case Ability::charisma:
            // Only these games' parley scripts read the leader's reaction.
            if (game == GoldBoxGame::pool_of_radiance ||
                game == GoldBoxGame::curse_of_the_azure_bonds ||
                game == GoldBoxGame::secret_of_the_silver_blades ||
                game == GoldBoxGame::gateway_to_the_savage_frontier ||
                game == GoldBoxGame::champions_of_krynn)
                add(N_("Parley reaction as leader"),
                    static_cast<int>(por::reaction_score(score(a))) -
                        static_cast<int>(por::reaction_score(plain_charisma)));
            break;
        default:
            break;
        }
        if (experience_bonus_ability(profession, a, game))
        {
            const int award = 100;
            add(N_("Experience earned (%)"),
                experience_share(profession, sheet.scores, award, game) - award);
        }
    }
    return rows;
}

void original_effects(Dictionary &data, const CharacterSheet &sheet,
                      const CharacterCreator &creator)
{
    using namespace opengold::original;
    const auto &o = *sheet.original;
    const auto game = game_of(sheet.identity);
    const auto strength = sheet.scores[Ability::strength], dex = sheet.scores[Ability::dexterity];
    const auto percentile = o.exceptional_strength;
    const auto race = static_cast<Race>(o.race);
    data["effects"] = original_effect_rows(sheet);

    Array comparisons;
    const auto preview = [&](const String &label, const CharacterSheet &result, int left)
    {
        const int score = result.scores[Ability::strength],
                  exceptional = result.original->exceptional_strength;
        comparisons.push_back(Array::make(label, number(std::abs(left)),
                                          i18n::original_score(result, Ability::strength),
                                          delta(strength_to_hit_bonus(score, exceptional)),
                                          delta(strength_damage_bonus(score, exceptional))));
    };
    const auto projected = [&](ModifyStep direction) -> std::optional<CharacterSheet>
    {
        if (const auto next = creator.preview_point(Ability::strength, direction))
            return creator.rules().evaluate(*next, NameRequirement::optional);
        return std::nullopt;
    };
    const auto higher = strength == 18 ? projected(ModifyStep::raise) : std::nullopt;
    if (percentile || (higher && higher->original->exceptional_strength))
    {
        const bool deducting = creator.point_budget() < 0;
        const int raise_cost = creator.step_cost(Ability::strength, ModifyStep::raise);
        const int lower_cost = creator.step_cost(Ability::strength, ModifyStep::lower);
        data["compare_header"] = Array::make(
            text(N_("Exceptional Strength")),
            text(deducting ? N_("Points to deduct") : N_("Points left")),
            text(N_("Strength")), text(N_("Melee attack roll")), text(N_("Melee damage")));
        // Under a deduction budget, raising a score only restores a deduction.
        if (higher)
            preview(text(deducting ? (raise_cost == 2 ? N_("After restoring 2 points")
                                                      : N_("After restoring 1 point"))
                                   : (raise_cost == 2 ? N_("After spending 2 points")
                                                      : N_("After spending 1 point"))),
                    *higher, creator.points_left() - raise_cost);
        preview(text(N_("Current")), sheet, creator.points_left());
        if (const auto lower = projected(ModifyStep::lower))
            preview(text(deducting ? (lower_cost == 2 ? N_("After deducting 2 points")
                                                      : N_("After deducting 1 point"))
                                   : (lower_cost == 2 ? N_("After reclaiming 2 points")
                                                      : N_("After reclaiming 1 point"))),
                    *lower, creator.points_left() + lower_cost);
        // The race's highest Strength, written as the scores are.
        auto strongest = sheet;
        strongest.scores[Ability::strength] = 18;
        strongest.original->exceptional_strength =
            ability_limits(race, Gender::male, game).exceptional_strength_maximum;
        data["note"] =
            deducting
                ? text(N_(
                      "Each step removes up to 20 percentile ranks. A step down from above 18/70 counts as 2 points. Strength counts as 18 in the attribute total."))
                : i18n::format(
                      "Each step raises the percentile by 20, up to this character's maximum of {maximum}. A step to above 18/70 costs 2 points, and lowering it gives 2 back. Strength still counts as 18 toward the attribute total.",
                      {{"maximum", i18n::original_score(strongest, Ability::strength)}});
    }
    data["compare"] = comparisons;
    const int thief = level_in(o.class_levels, ClassSlot::thief);
    if (thief)
    {
        const auto base = thief_skills(Race::human, thief, 15, game);
        const auto racial = thief_skills(race, thief, 15, game);
        static constexpr std::array names{N_("Pick pockets"), N_("Open locks"),
                                          N_("Find and remove traps"), N_("Move silently"),
                                          N_("Hide in shadows")};
        Array skills;
        for (std::size_t i = 0; i < names.size(); ++i)
            skills.push_back(
                Array::make(text(names[i]), number(base[i]) + "%", delta(racial[i] - base[i]),
                            delta(o.thief_skills[i] - racial[i]), number(o.thief_skills[i]) + "%"));
        data["skill_header"] =
            Array::make(text(N_("Thief skills")), text(N_("Base")), text(sheet.race),
                        text(N_("Dexterity")) + " " + number(dex), text(N_("Total")));
        data["skills"] = skills;
    }
}
// Where the points left come from, beside their number: the difficulty's
// budget, and any points freed by lowering a score below its roll. With
// nothing to spend yet, it says how to free a point.
String budget_source(const CharacterCreator &creator)
{
    if (!creator.uses_attribute_points())
        return String();
    const int budget = creator.point_budget();
    if (budget < 0)
        return i18n::format("of {budget}", {{"budget", -budget}});
    int reclaimed = 0;
    for (const auto a : all_abilities)
        reclaimed += std::max(0, -creator.points_on(a));
    if (reclaimed == 0)
        return budget > 0 ? i18n::format("of {budget}", {{"budget", budget}})
                          : text(N_("(lower a score to free a point)"));
    if (budget == 0)
        return i18n::plural("of {count} reclaimed", "of {count} reclaimed", reclaimed);
    return i18n::plural("of {budget} + {count} reclaimed", "of {budget} + {count} reclaimed",
                        reclaimed, {{"budget", budget}});
}

// What an arrow's tooltip says its step does to the budget. Only an
// exceptional Strength step above 18/70 moves two points.
String step_label(const CharacterCreator &creator, Ability ability, ModifyStep step)
{
    const bool two_points = creator.step_cost(ability, step) == 2;
    const bool deducting = creator.draft().rolled && creator.point_budget() < 0;
    if (step == ModifyStep::raise)
    {
        if (deducting)
            return text(two_points ? N_("Restore 2 points") : N_("Restore 1 point"));
        return text(two_points ? N_("Spend 2 points") : N_("Spend 1 point"));
    }
    if (deducting)
        return text(two_points ? N_("Deduct 2 points") : N_("Deduct 1 point"));
    return text(two_points ? N_("Reclaim 2 points") : N_("Reclaim 1 point"));
}

// The line under an ability's name when the step the budget is for moves two
// points, so the cost shows before the arrow is used and explains an arrow
// the points left cannot pay for.
String step_cost_notice(const CharacterCreator &creator, Ability ability)
{
    if (creator.point_budget() < 0)
        return creator.step_cost(ability, ModifyStep::lower) == 2
                   ? text(N_("Next deduction counts as 2 points"))
                   : String();
    return creator.step_cost(ability, ModifyStep::raise) == 2
               ? text(N_("Next raise costs 2 points"))
               : String();
}
} // namespace

void CharacterCreationView::store_attributes()
{
    if (!original_dnd() || !required_node<Control>(*this, "Attributes").is_visible() ||
        party_open_)
        return;
    perform(
        [&]
        {
            creator_->store_roll();
        });
}

void CharacterCreationView::restore_attributes()
{
    if (!original_dnd() || !required_node<Control>(*this, "Attributes").is_visible() ||
        party_open_)
        return;
    perform(
        [&]
        {
            creator_->restore_roll();
        });
}

void CharacterCreationView::adjust_attribute(std::int64_t index, bool raise)
{
    if (index < 0 || index >= 6 || !required_node<Control>(*this, "Attributes").is_visible() ||
        party_open_)
        return;
    perform(
        [&]
        {
            creator_->adjust_point(static_cast<Ability>(index),
                                   raise ? ModifyStep::raise : ModifyStep::lower);
        });
}

String CharacterCreationView::steps_title() const
{
    return text(game_title(application_settings(*this).chosen_game()));
}

String CharacterCreationView::steps_rules() const
{
    // A rolled character keeps the difficulty it was rolled under.
    const auto difficulty = creator_->draft().rolled ? creation_difficulty_ : settings::difficulty();
    return (rolls_in_place() ? text(N_("Original rules")) : String("SRD")) +
           String::utf8(" · ") + text(i18n::ability_from_names[static_cast<std::size_t>(difficulty)]);
}

void CharacterCreationView::show_attributes(const CharacterSheet *sheet)
{
    const bool original = rolls_in_place();
    const auto &creator = *creator_;
    Dictionary data;
    data["original"] = original;
    data["title"] = steps_title();
    data["rules"] = steps_rules();
    data["steps"] = required_node<Label>(*this, "Steps").get_text();
    data["name"] = presentation::gs(creator.draft().name);
    data["identity"] = String();
    data["deduct"] = creator.point_budget() < 0;
    // Only the Original rules roll hit points with the scores; they show
    // beside the attribute total and change with Constitution.
    data["hp"] = original ? String::utf8("—") : String();
    data["header"] =
        Array::make(text(N_("Attribute")), text(original ? N_("Rolled") : N_("Assigned")),
                    text(N_("Points")), text(N_("Final score")));
    data["effect_header"] =
        Array::make(text(N_("Source")), text(original ? N_("Effect") : N_("Background")),
                    text(original ? N_("Modifier") : N_("Ability modifier")));
    data["total_label"] = text(N_("Attribute total"));
    data["hp_label"] = text(N_("Hit points"));
    data["total"] = String::utf8("—");
    data["remaining"] = String::utf8("—");
    data["remaining_of"] = String();
    data["complete"] = creator.allocation_complete();
    data["rolled"] = sheet != nullptr;
    data["prompt"] = String();
    data["effects"] = Array();
    // The effects table is there before the roll too, so the scores table
    // keeps its width and its columns stay put when the first roll arrives.
    data["no_effects"] = sheet ? text(N_("No ability score modifies this character."))
                               : text(N_("Roll to see what each score changes."));
    data["compare"] = Array();
    data["skills"] = Array();
    data["roll"] = text(sheet ? N_("Roll again") : N_("Roll"));
    // Only the Original rules roll a whole character in place, so only they
    // have a roll to store; there Roll leads the budget row, then Store and
    // Restore.
    data["store"] = original ? text(N_("Store")) : String();
    data["restore"] = original ? text(N_("Restore")) : String();
    data["can_store"] = original && sheet != nullptr;
    data["can_restore"] = creator.has_stored_roll();
    data["roll_note"] =
        !sheet ? String()
        : original
            ? text(N_(
                  "Rerolls all six scores, hit points, age and starting money. Resets your point budget."))
            : text(N_("Rolls new scores and starting gold to assign again. Resets your point budget."));
    const int left = creator.points_left();
    data["budget_label"] = text(left < 0 || creator.point_budget() < 0 ? N_("Points to deduct")
                                                                       : N_("Points to spend"));
    std::optional<CharacterSheet> before;
    if (sheet)
    {
        before = creator.rules().evaluate(creator.unadjusted_roll(), NameRequirement::optional);
        data["total"] = number(std::accumulate(sheet->scores.begin(), sheet->scores.end(), 0));
        data["remaining"] = number(std::abs(left));
        data["remaining_of"] = budget_source(creator);
        data["identity"] = text(sheet->race) + String::utf8(" · ") + text(sheet->gender);
        // Unspent points are forfeit; a deduction must be made.
        if (!creator.allocation_complete())
            data["prompt"] = i18n::plural("Deduct the remaining point to continue.",
                                          "Deduct the remaining {count} points to continue.",
                                          -left);
        else if (left > 0)
            data["prompt"] = i18n::plural("{count} unspent point will be lost.",
                                          "{count} unspent points will be lost.", left);
        if (original)
        {
            String levels;
            for (const int level : sheet->original->class_levels)
                if (level > 0)
                    levels += (levels.is_empty() ? String() : String("/")) + number(level);
            data["identity"] = text(sheet->race) + String::utf8(" · ") + text(sheet->gender) +
                               String::utf8(" · ") + text(sheet->character_class) + " " + levels;
            data["hp"] = number(sheet->hit_points);
            original_effects(data, *sheet, creator);
        }
        else
        {
            // The background is named only beside the scores it raises.
            Array effects;
            for (const auto a : all_abilities)
            {
                const int modifier = sheet->modifiers[a];
                const int bonus = sheet->bonuses[a];
                effects.push_back(Array::make(
                    static_cast<int>(a),
                    bonus ? text(sheet->background) + " " + delta(bonus) : String(),
                    delta(modifier), modifier > 0 ? 1 : modifier < 0 ? -1 : 0));
            }
            data["effects"] = effects;
        }
    }
    Array rows;
    for (const auto a : all_abilities)
    {
        const auto idx = ability_index(a);
        const auto value = sheet ? i18n::original_score(*sheet, a) : String::utf8("—");
        const auto raw = before ? i18n::original_score(*before, a) : String::utf8("—");
        Array row =
            Array::make(text(i18n::ability_names[idx]), raw, delta(creator.points_on(a)), value,
                        creator.preview_point(a, ModifyStep::raise).has_value(),
                        creator.preview_point(a, ModifyStep::lower).has_value());
        row.push_back(step_label(creator, a, ModifyStep::raise));
        row.push_back(step_label(creator, a, ModifyStep::lower));
        row.push_back(sheet ? step_cost_notice(creator, a) : String());
        rows.push_back(row);
    }
    data["rows"] = rows;
    required_node<Control>(*this, "Attributes").call("present", data);
}
