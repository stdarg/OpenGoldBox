#include "modify_character_dialog.h"
#include "application_settings.h"
#include "character_text.h"
#include "opengold/buck_rogers_characters.h"
#include "godot_nodes.h"
#include "godot_text.h"
#include "guarded_handlers.h"
#include "localization.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/check_box.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/scroll_container.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

using namespace godot;
using namespace opengold;
using presentation::gs;
using presentation::required_node;

namespace
{
// The scene's rows, one for each rules::ModifyRow, by its number.
constexpr int row_count = 8;
constexpr const char *spell_list = "Margin/Rows/Spells/List";
// The hint, name and rows, which scroll when large text needs more room than
// the window has.
constexpr const char *fields_body = "Margin/Rows/Body";
constexpr const char *name_field = "Margin/Rows/Body/Fields/NameRow/Name";

String row_path(const char *part, int row)
{
    return gs(std::string("Margin/Rows/Body/Fields/Grid/") + part + std::to_string(row));
}

String row_name(rules::ModifyRow row)
{
    switch (row)
    {
    case rules::ModifyRow::tech:
        return i18n::text(N_("Tech"));
    case rules::ModifyRow::hit_points:
        return i18n::text(N_("Hit Points"));
    default:
        return i18n::text(i18n::ability_names.at(static_cast<std::size_t>(row)));
    }
}

// The sheet has the six abilities only; a Buck Rogers draft's record holds
// its Tech.
String tech_value(const rules::CharacterDraft &draft)
{
    const auto record = original::buck_rogers_record_of(draft.rules_data).value();
    return String::num_int64(record.creature.current_abilities.at(
        static_cast<std::size_t>(original::BuckRogersAbility::tech)));
}

String row_value(const rules::CharacterDraft &draft, const rules::CharacterSheet &sheet,
                 rules::ModifyRow row)
{
    switch (row)
    {
    case rules::ModifyRow::tech:
        return tech_value(draft);
    case rules::ModifyRow::hit_points:
        return String::num_int64(sheet.hit_points);
    default:
        return i18n::original_score(sheet, rules::all_abilities.at(static_cast<std::size_t>(row)));
    }
}

// The spell list's nodes, by the group's and option's places: their ids
// hold characters a node's name may not.
String heading_name(std::size_t group)
{
    return gs("Heading" + std::to_string(group));
}

String option_name(std::size_t group, std::size_t option)
{
    return gs("Option" + std::to_string(group) + "_" + std::to_string(option));
}

// How many of a group's options the draft has chosen.
std::size_t chosen_count(const rules::CharacterDraft &draft, const std::string &group)
{
    const auto found = draft.training.find(group);
    return found == draft.training.end() ? 0 : found->second.size();
}
} // namespace

void ModifyCharacterDialog::_ready()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  connect_controls();
                              });
}

void ModifyCharacterDialog::connect_controls()
{
    for (int row = 0; row < row_count; ++row)
    {
        required_node<Button>(*this, row_path("Row", row))
            .connect("pressed",
                     presentation::guarded(this, &ModifyCharacterDialog::select_row).bind(row));
        required_node<Button>(*this, row_path("Lower", row))
            .connect("pressed",
                     presentation::guarded(this, &ModifyCharacterDialog::step).bind(row, false));
        required_node<Button>(*this, row_path("Raise", row))
            .connect("pressed",
                     presentation::guarded(this, &ModifyCharacterDialog::step).bind(row, true));
    }
    required_node<LineEdit>(*this, name_field)
        .connect("text_changed", presentation::guarded(this, &ModifyCharacterDialog::name_changed));
    required_node<Control>(*this, "Margin/Rows/Body/Fields")
        .connect("resized", presentation::guarded(this, &ModifyCharacterDialog::fit_fields));
    // Deferred, once the fields inside have their places.
    required_node<Control>(*this, fields_body)
        .connect("resized", presentation::guarded(this, &ModifyCharacterDialog::show_fields_top),
                 CONNECT_DEFERRED);
    required_node<Button>(*this, "Margin/Rows/Buttons/Keep")
        .connect("pressed", presentation::guarded(this, &ModifyCharacterDialog::keep));
    required_node<Button>(*this, "Margin/Rows/Buttons/Exit")
        .connect("pressed", presentation::guarded(this, &ModifyCharacterDialog::close));
    connect("close_requested", presentation::guarded(this, &ModifyCharacterDialog::close));
    connect("window_input", presentation::guarded(this, &ModifyCharacterDialog::window_input));
}

void ModifyCharacterDialog::report_failure(const std::exception &failure)
{
    required_node<Label>(*this, "Margin/Rows/Status").set_text(i18n::text(failure.what()));
}

void ModifyCharacterDialog::open(Request request)
{
    if (!request.rules || !request.keep)
    {
        throw std::logic_error("Modify Character needs its rules and what follows Keep");
    }
    request_ = std::move(request);
    rows_ = request_.rules->modify_rows(request_.draft);
    for (int row = 0; row < row_count; ++row)
    {
        const bool shown =
            std::ranges::find(rows_, static_cast<rules::ModifyRow>(row)) != rows_.end();
        for (const char *part : {"Row", "Lower", "Value", "Raise"})
        {
            required_node<Control>(*this, row_path(part, row)).set_visible(shown);
        }
    }
    row_ = static_cast<int>(rows_.front());
    auto &name = required_node<LineEdit>(*this, name_field);
    name.set_text(gs(request_.draft.name));
    required_node<Control>(*this, "Margin/Rows/Body/Fields/NameRow").set_visible(request_.renames);
    required_node<Label>(*this, "Margin/Rows/Status").set_text(String());
    fill_spells();
    refresh();
    const bool spells = required_node<Control>(*this, "Margin/Rows/Spells").is_visible();
    // The spell book's lists take the room left and scroll; without them the
    // fields take it, and the status line sits above the buttons.
    auto &body = required_node<ScrollContainer>(*this, fields_body);
    body.set_vertical_scroll_mode(spells ? ScrollContainer::SCROLL_MODE_DISABLED
                                         : ScrollContainer::SCROLL_MODE_AUTO);
    body.set_v_size_flags(spells ? Control::SIZE_FILL : Control::SIZE_EXPAND_FILL);
    popup(placed(Vector2i(width(), spells ? 900 : 610)));
    required_node<Button>(*this, row_path("Raise", row_)).grab_focus();
    fit_fields();
    show_fields_top();
}

Rect2i ModifyCharacterDialog::room() const
{
    constexpr int edge = 16;
    const auto *host = Object::cast_to<Control>(get_parent());
    const Rect2i host_area = host ? Rect2i(host->get_global_rect()) : Rect2i(0, 0, 1120, 800);
    // The title bar is above the window's area. Its text grows with the text
    // size past the bar's own height, centred on it, and stays on screen too.
    const int bar = get_theme_constant("title_height");
    const int title_text = static_cast<int>(
        get_theme_font("title_font")->get_height(get_theme_font_size("title_font_size")));
    const int above = std::max(bar, (bar + title_text + 1) / 2) + edge;
    return {host_area.position + Vector2i(edge, above),
            host_area.size - Vector2i(2 * edge, above + edge)};
}

int ModifyCharacterDialog::width() const
{
    // As wide at a larger text size as at 100%, for its words; at most the
    // room there is.
    return std::min(760 * settings::text_size_percent() / 100, room().size.x);
}

Rect2i ModifyCharacterDialog::placed(Vector2i size) const
{
    const auto area = room();
    size = Vector2i(std::min(size.x, area.size.x), std::min(size.y, area.size.y));
    return {area.position + (area.size - size) / 2, size};
}

void ModifyCharacterDialog::fit_fields()
{
    // The fields' height is known once they are laid out at the window's
    // width, where the hint wraps; they call this when resized. Without the
    // spell book the window grows to show them all (a Buck Rogers
    // character's Tech too, or large text), up to the room it has, past which
    // they scroll.
    if (!is_visible() || required_node<Control>(*this, "Margin/Rows/Spells").is_visible())
    {
        return;
    }
    const auto &margin = required_node<Control>(*this, "Margin");
    const auto &fields = required_node<Control>(*this, "Margin/Rows/Body/Fields");
    const int wanted = static_cast<int>(margin.get_combined_minimum_size().y +
                                        fields.get_combined_minimum_size().y);
    const auto area = placed(Vector2i(width(), std::max(wanted, 610)));
    set_position(area.position);
    set_size(area.size);
    // The hint wraps anew at another width, moving the rows.
    presentation::guarded(this, &ModifyCharacterDialog::show_fields_top).call_deferred();
}

void ModifyCharacterDialog::show_fields_top()
{
    // The fields from their top, the hint whole, unless the focused control
    // lies below what the window shows; Up and Down then keep it in view
    // (the container follows the focus).
    auto &body = required_node<ScrollContainer>(*this, fields_body);
    const auto &fields = required_node<Control>(*this, "Margin/Rows/Body/Fields");
    auto *focused = gui_get_focus_owner();
    int scroll = 0;
    if (focused && fields.is_ancestor_of(focused))
    {
        const float bottom =
            focused->get_global_rect().get_end().y - fields.get_global_position().y;
        scroll = std::max(0, static_cast<int>(std::ceil(bottom - body.get_size().y)));
    }
    body.set_v_scroll(scroll);
}

void ModifyCharacterDialog::fill_spells()
{
    auto &list = required_node<VBoxContainer>(*this, spell_list);
    while (list.get_child_count() > 0)
    {
        presentation::detach_child(list, *list.get_child(0)).reset();
    }
    const auto groups = request_.rules->training_options(request_.draft);
    required_node<Control>(*this, "Margin/Rows/Spells").set_visible(!groups.empty());
    for (std::size_t g = 0; g < groups.size(); ++g)
    {
        const auto &group = groups[g];
        auto heading = presentation::make_node<Label>();
        heading->set_name(heading_name(g));
        heading->set_theme_type_variation("LabelText16");
        presentation::attach_child(list, std::move(heading));
        for (std::size_t o = 0; o < group.options.size(); ++o)
        {
            const auto &option = group.options[o];
            auto box = presentation::make_node<CheckBox>();
            box->set_name(option_name(g, o));
            box->set_text(i18n::text(option.label));
            box->connect("toggled",
                         presentation::guarded(this, &ModifyCharacterDialog::spell_toggled)
                             .bind(gs(group.id), gs(option.id)));
            presentation::attach_child(list, std::move(box));
        }
    }
}

void ModifyCharacterDialog::refresh()
{
    const auto &rules = *request_.rules;
    const auto &draft = request_.draft;
    const auto sheet = rules.evaluate(draft, rules::NameRequirement::optional);
    required_node<Label>(*this, "Margin/Rows/Title")
        .set_text(i18n::format("Modify {name}", {{"name", gs(sheet.name)}}));
    for (const auto modify_row : rows_)
    {
        const auto row = static_cast<int>(modify_row);
        const auto moves = [&](rules::ModifyStep direction)
        {
            return rules.modified(draft, modify_row, direction).rules_data != draft.rules_data;
        };
        required_node<Button>(*this, row_path("Row", row))
            .set_text((row == row_ ? String("> ") : String()) + row_name(modify_row));
        required_node<Label>(*this, row_path("Value", row))
            .set_text(row_value(draft, sheet, modify_row));
        required_node<Button>(*this, row_path("Lower", row))
            .set_disabled(!moves(rules::ModifyStep::lower));
        required_node<Button>(*this, row_path("Raise", row))
            .set_disabled(!moves(rules::ModifyStep::raise));
    }
    auto &list = required_node<VBoxContainer>(*this, spell_list);
    const auto groups = rules.training_options(draft);
    for (std::size_t g = 0; g < groups.size(); ++g)
    {
        const auto &group = groups[g];
        const auto chosen = chosen_count(draft, group.id);
        auto &heading = required_node<Label>(list, heading_name(g));
        heading.set_text(i18n::text(group.label) + " (" + String::num_int64(chosen) + " / " +
                         String::num_int64(group.count) + ")");
        const auto found = draft.training.find(group.id);
        for (std::size_t o = 0; o < group.options.size(); ++o)
        {
            const auto &option = group.options[o];
            auto &box = required_node<CheckBox>(list, option_name(g, o));
            const bool picked = found != draft.training.end() &&
                                std::ranges::find(found->second, option.id) != found->second.end();
            box.set_pressed_no_signal(picked);
            box.set_disabled(!picked && chosen >= group.count);
        }
    }
    const auto refusal = keep_refusal();
    required_node<Button>(*this, "Margin/Rows/Buttons/Keep").set_disabled(!refusal.is_empty());
    required_node<Label>(*this, "Margin/Rows/Status").set_text(refusal);
}

String ModifyCharacterDialog::keep_refusal() const
{
    const auto &draft = request_.draft;
    if (request_.renames)
    {
        if (draft.name.empty())
        {
            return i18n::text(N_("Enter a name for your character."));
        }
        if (std::ranges::find(request_.taken_names, draft.name) != request_.taken_names.end())
        {
            return i18n::format("There is already a {name} in the party.",
                                {{"name", gs(draft.name)}});
        }
    }
    for (const auto &group : request_.rules->training_options(draft))
    {
        if (chosen_count(draft, group.id) < group.count)
        {
            return i18n::text(N_("Choose the spell book's spells to keep the changes."));
        }
    }
    return {};
}

void ModifyCharacterDialog::select_row(std::int64_t row)
{
    row_ = static_cast<int>(std::clamp<std::int64_t>(row, 0, row_count - 1));
    refresh();
}

int ModifyCharacterDialog::next_row(bool up) const
{
    const auto at = std::ranges::find(rows_, static_cast<rules::ModifyRow>(row_)) - rows_.begin();
    const auto count = static_cast<std::ptrdiff_t>(rows_.size());
    return static_cast<int>(
        rows_.at(static_cast<std::size_t>((at + (up ? count - 1 : 1)) % count)));
}

void ModifyCharacterDialog::step(std::int64_t row, bool raise)
{
    row_ = static_cast<int>(std::clamp<std::int64_t>(row, 0, row_count - 1));
    request_.draft =
        request_.rules->modified(request_.draft, static_cast<rules::ModifyRow>(row_),
                                 raise ? rules::ModifyStep::raise : rules::ModifyStep::lower);
    refresh();
}

void ModifyCharacterDialog::name_changed(const String &name)
{
    request_.draft.name = name.strip_edges().utf8().get_data();
    refresh();
}

void ModifyCharacterDialog::spell_toggled(bool selected, const String &group, const String &option)
{
    auto &chosen = request_.draft.training[group.utf8().get_data()];
    const std::string id = option.utf8().get_data();
    std::erase(chosen, id);
    if (selected)
    {
        chosen.push_back(id);
    }
    refresh();
}

void ModifyCharacterDialog::keep()
{
    if (!keep_refusal().is_empty())
    {
        return;
    }
    // Keep may refuse (a character that gained experience meanwhile); the
    // dialog stays open with the reason.
    request_.keep(request_.draft);
    close();
}

void ModifyCharacterDialog::close()
{
    hide();
}

void ModifyCharacterDialog::window_input(const Ref<InputEvent> &event)
{
    const Ref<InputEventKey> key = event;
    if (key.is_null() || !key->is_pressed())
    {
        return;
    }
    const bool naming = required_node<LineEdit>(*this, name_field).has_focus();
    switch (key->get_keycode())
    {
    case Key::KEY_UP:
    case Key::KEY_DOWN:
        select_row(next_row(key->get_keycode() == Key::KEY_UP));
        // Off the name, so Left and Right change the row again.
        required_node<Button>(*this, row_path("Row", row_)).grab_focus();
        break;
    case Key::KEY_LEFT:
    case Key::KEY_RIGHT:
        if (naming)
        {
            return;
        }
        step(row_, key->get_keycode() == Key::KEY_RIGHT);
        break;
    case Key::KEY_ENTER:
    case Key::KEY_KP_ENTER:
        if (key->is_echo())
        {
            return;
        }
        keep();
        break;
    case Key::KEY_ESCAPE:
        if (key->is_echo())
        {
            return;
        }
        close();
        break;
    default:
        return;
    }
    set_input_as_handled();
}
