#include "sheet_format.h"
#include "class_text.h"
#include "godot_text.h"
#include "godot_nodes.h"
#include "game_resources.h"
#include "character_text.h"
#include "character_creation_view.h"
#include "opengold/srd5.h"
#include "godot_path.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <algorithm>

using namespace godot;
using namespace opengold;
using presentation::required_node;

namespace
{
using presentation::gs;
using presentation::rich_text_literal;
using presentation::signed_number;

} // namespace

Variant CharacterCreationView::drag_roll(Vector2, int index)
{
    if (!creator_ || party_open_ || creator_->step() != CreationStep::attributes ||
        !creator_->draft().rolled || rolls_in_place() || index < 0 || index >= 12)
    {
        return {};
    }
    const auto &d = creator_->draft();
    // Indices 0-5 are the dice boxes, 6-11 the score boxes of each ability.
    const unsigned roll = index < 6 ? index : d.assignment[static_cast<rules::Ability>(index - 6)];
    if (roll >= 6 || (index < 6 && std::find(d.assignment.begin(), d.assignment.end(), roll) !=
                                       d.assignment.end()))
    {
        return {};
    }
    auto preview = presentation::make_node<Label>();
    preview->set_text(gs(std::to_string(d.rolls[roll].total())));
    required_node<Control>(
        *this, gs(std::string(index < 6 ? "Dice" : "Score") + std::to_string(index % 6)))
        .set_drag_preview(preview.get());
    // Godot adopts the preview only while a drag can show it; one it refused
    // stays with NodeOwner and is freed (Effective C++ Item 13).
    if (preview->get_parent())
    {
        (void)preview.release();
    }
    Dictionary data;
    data["opengold_ability_roll"] = roll;
    return data;
}

bool CharacterCreationView::can_drop_roll(Vector2, const Variant &data, int index)
{
    if (!creator_ || party_open_ || creator_->step() != CreationStep::attributes ||
        !creator_->draft().rolled || rolls_in_place() || index < 0 || index >= 6 ||
        data.get_type() != Variant::DICTIONARY)
    {
        return false;
    }
    const Dictionary payload = data;
    const Variant roll = payload.get("opengold_ability_roll", Variant());
    return roll.get_type() == Variant::INT && static_cast<int>(roll) >= 0 &&
           static_cast<int>(roll) < 6;
}

void CharacterCreationView::drop_roll(Vector2 position, const Variant &data, int index)
{
    if (!can_drop_roll(position, data, index))
    {
        return;
    }
    const Dictionary payload = data;
    const unsigned roll = static_cast<int>(payload["opengold_ability_roll"]);
    perform(
        [&]
        {
            creator_->assign_roll(roll, static_cast<rules::Ability>(index));
            selected_score_ = -1;
            selected_roll_ = -1;
        });
}

void CharacterCreationView::show_modifiers()
{
    const PartyMember *member = nullptr; // Borrowed only for this synchronous rendering.
    if (party_open_ && !campaign_->state().roster.empty())
    {
        member = &campaign_->state().roster.at(roster_index_);
    }
    if (!member && !completed_)
    {
        return;
    }
    const auto &s = member ? member->character.sheet() : completed_->sheet();
    std::string text =
        "[theme_emphasis]" + i18n::utf8("Ability score adjustments") + "[/theme_emphasis]\n";
    for (unsigned i = 0; i < 6; ++i)
    {
        const auto ability = rules::all_abilities[i];
        if (s.bonuses[ability] == 0)
        {
            continue;
        }
        text += "[theme_emphasis]" + i18n::utf8(i18n::ability_names[i]) + "[/theme_emphasis]\n" +
                i18n::formatted("Rolled score: {score}", {{"score", s.base[ability]}}) + "\n";
        for (const auto &source : s.ability_adjustments)
        {
            if (source.bonuses[ability])
            {
                text += i18n::formatted("{source} ({bonus})",
                                        {{"source", i18n::render(source.label_message)},
                                         {"bonus", gs(signed_number(source.bonuses[ability]))}}) +
                        "\n";
            }
        }
        text += i18n::formatted("Final score: {score}", {{"score", s.scores[ability]}}) + "\n\n";
    }
    text += "\n[theme_emphasis]" +
            i18n::formatted("Race / {race}", {{"race", i18n::text(s.race)}}) +
            "[/theme_emphasis]\n" + i18n::render(s.racial_messages).utf8().get_data();
    text += "\n\n[theme_emphasis]" +
            i18n::formatted("Class / {class}", {{"class", i18n::class_summary(s)}}) +
            "[/theme_emphasis]\n" + i18n::render(s.class_messages).utf8().get_data();
    text +=
        "\n\n[theme_emphasis]" +
        i18n::formatted("Background / {background}", {{"background", i18n::text(s.background)}}) +
        "[/theme_emphasis]\n" + i18n::render(s.background_messages).utf8().get_data();
    try
    {
        const auto profile = member ? campaign_->profile(member->id)
                                    : campaign_->rule_module().character_profile(s, {});
        text += "\n\n[theme_emphasis]" + i18n::utf8("Items") + "[/theme_emphasis]\n" +
                i18n::render(profile.item_messages).utf8().get_data();
        text += "\n\n[theme_emphasis]" + i18n::utf8("Spells") + "[/theme_emphasis]\n" +
                i18n::render(profile.spell_messages).utf8().get_data();
        text += "\n\n" + i18n::utf8(profile.description);
    }
    catch (const std::exception &e)
    {
        text += i18n::utf8(
            "\n\n[theme_emphasis]Items[/theme_emphasis]\nNo equipped item modifiers.\n\n[theme_emphasis]Spells[/theme_emphasis]\nNo active spell modifiers.");
        text += "\n\n" + rich_text_literal(e.what());
    }
    required_node<RichTextLabel>(*this, "ModifiersModal/Text").call("render", gs(text));
    required_node<Label>(*this, "ModifiersModal/Title")
        .set_text(i18n::format("{name} / Modifiers", {{"name", gs(s.name)}}));
    auto *modal = &required_node<Window>(*this, "ModifiersModal");
    modal->popup_centered();
    required_node<Button>(*this, "ModifiersModal/Close").grab_focus();
}

void CharacterCreationView::close_modifiers()
{
    required_node<Window>(*this, "ModifiersModal").hide();
}

void CharacterCreationView::show_saving_throws()
{
    update_saving_throws(required_node<LineEdit>(*this, "SavingThrowsModal/DC").get_text());
    required_node<Window>(*this, "SavingThrowsModal").popup_centered();
    required_node<LineEdit>(*this, "SavingThrowsModal/DC").grab_focus();
}

void CharacterCreationView::close_saving_throws()
{
    required_node<Window>(*this, "SavingThrowsModal").hide();
}

void CharacterCreationView::update_saving_throws(const String &value)
{
    const PartyMember *member = nullptr; // Borrowed for synchronous rendering.
    if (party_open_ && !campaign_->state().roster.empty())
    {
        member = &campaign_->state().roster.at(roster_index_);
    }
    if (!member && !completed_)
    {
        return;
    }
    const auto &s = member ? member->character.sheet() : completed_->sheet();
    required_node<Label>(*this, "SavingThrowsModal/Title")
        .set_text(i18n::format("{name} / Saving Throws", {{"name", gs(s.name)}}));
    auto *label = &required_node<RichTextLabel>(*this, "SavingThrowsModal/Text");
    if (!value.is_valid_int() || value.to_int() < 1 || value.to_int() > 999)
    {
        label->set_text(i18n::text(N_("Enter a whole-number target DC from 1 to 999.")));
        return;
    }
    const int dc = static_cast<int>(value.to_int());
    const bool disadvantage =
        member && campaign_->profile(member->id).strength_dexterity_disadvantage;
    const int item_saves = member ? campaign_->profile(member->id).item_save_bonus : 0;
    std::string text = i18n::formatted(
        "Roll a d20 and add the saving throw bonus. Meet or exceed DC {dc} to save.\n\n",
        {{"dc", dc}});
    for (unsigned i = 0; i < 6; ++i)
    {
        const auto ability = rules::all_abilities[i];
        const int needed = srd5::minimum_save_roll(dc, s.saving_throws[ability] + item_saves);
        const auto target = needed > 20 ? i18n::text("Cannot reach this DC on a d20")
                            : needed == 1
                                ? i18n::text("Any d20 roll saves")
                                : i18n::format("Roll {needed} or higher", {{"needed", needed}});
        text += i18n::formatted(
            "[theme_emphasis]{ability} save: {bonus} | {target}[/theme_emphasis]\n{modifier} from {ability} score {score} (score minus 10, divided by 2, rounded down).\n",
            {{"ability", i18n::text(i18n::ability_names[i])},
             {"bonus", gs(signed_number(s.saving_throws[ability] + item_saves))},
             {"target", target},
             {"modifier", gs(signed_number(s.modifiers[ability]))},
             {"score", s.scores[ability]}});
        text += s.save_proficiencies[ability]
                    ? i18n::formatted("{bonus} from {class} saving throw proficiency.",
                                      {{"bonus", gs(signed_number(s.saving_throws[ability] -
                                                                  s.modifiers[ability]))},
                                       {"class", i18n::text(s.character_class)}})
                    : i18n::formatted(
                          "+0 proficiency: {class} does not grant proficiency in this save.",
                          {{"class", i18n::text(s.character_class)}});
        if (item_saves)
        {
            text += "\n" + i18n::formatted("{bonus} from worn items.",
                                           {{"bonus", gs(signed_number(item_saves))}});
        }
        if (disadvantage && i < 2)
        {
            text += "\n" +
                    i18n::utf8(
                        "Disadvantage from untrained armor: roll two d20s and use the lower roll.");
        }
        text += "\n\n";
    }
    text += i18n::utf8(
        "Bonuses that hold only for some saves, such as a species' Advantage against being Charmed or a spell's bonus, apply when the save is rolled and are not in these totals.\n\nOrdinary saving throws: a natural 1 or 20 does not automatically fail or succeed. Death saves use separate rules.");
    label->call("render", gs(text));
}
