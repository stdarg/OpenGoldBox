// The Rest dialog: a short or long rest, or under the original rules a camp
// rest of a set time, with the spell and training choices a rest allows.
#include "rolf_tour_view.h"
#include "application_settings.h"
#include "game_resources.h"
#include "game_rules.h"
#include "godot_keys.h"
#include "godot_nodes.h"
#include "guarded_handlers.h"
#include "localization.h"
#include "spell_choice_controls.h"
#include "training_replacement_controls.h"
#include "vital_fixtures.h"
#include "opengold/campaign_save.h"
#include "opengold/srd5.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/check_box.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/popup_menu.hpp>
#include <godot_cpp/classes/range.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/classes/window.hpp>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <tuple>
#include <utility>

using namespace godot;
using namespace opengold::por;

namespace
{

// The lines Gateway's camp opens with: the mission done, else the quest items
// the party holds; none while it holds none.
String gateway_quest_lines(const GatewayCampQuest &quest)
{
    if (quest.mission_complete)
    {
        return i18n::text(N_("The party's mission is accomplished.")) + "\n\n";
    }
    if (!quest.ring_of_reversal && quest.statuettes == 0)
    {
        return {};
    }
    String lines = i18n::text(N_("The party has acquired the...")) + "\n";
    if (quest.ring_of_reversal)
    {
        lines += "    " + i18n::text(N_("Ring of Reversal")) + "\n";
    }
    for (const auto &[bit, name] :
         {std::pair{1U, N_("Eastern statuette")}, std::pair{2U, N_("Western statuette")},
          std::pair{4U, N_("Northern statuette")}, std::pair{8U, N_("Southern statuette")}})
    {
        if ((quest.statuettes & bit) != 0)
        {
            lines += "    " + i18n::text(name) + "\n";
        }
    }
    return lines + "\n";
}

} // namespace

void RolfTourView::setup_inn_rest()
{
    using presentation::required_node;
    auto &window = *presentation::attach_modal_dialog(*this, "InnRestDialog");
    window.set_title(i18n::text(N_("Rest at the inn")));
    window.connect("close_requested", presentation::guarded(this, &RolfTourView::close_inn_rest));
    window.connect("window_input", presentation::guarded(this, &RolfTourView::inn_rest_input));
    auto &content = required_node<Control>(window, "Content");
    const auto update = presentation::guarded(this, &RolfTourView::update_inn_rest).unbind(1);
    auto &mode = required_node<OptionButton>(content, "Mode");
    mode.add_item(i18n::text(N_("Rest time")));
    mode.add_item(i18n::text(N_("Rest until fully healed")));
    mode.connect("item_selected", update);
    for (const auto &[path, label] : {std::pair{"Duration/DaysLabel", N_("Days")},
                                      {"Duration/HoursLabel", N_("Hours")},
                                      {"Duration/MinutesLabel", N_("Minutes")}})
    {
        required_node<Label>(content, path).set_text(i18n::text(label));
    }
    for (const auto *path :
         {"Duration/Days", "Duration/Hours", "Duration/Minutes", "WakeTime/Minute"})
    {
        required_node<Range>(content, path).connect("value_changed", update);
    }
    for (const auto &[path, label] : {std::pair{"Heal", N_("Use spells for healing")},
                                      {"Memorize", N_("Rest until spells are memorized")},
                                      {"WakeTime/Wake", N_("Wake at")}})
    {
        auto &check = required_node<CheckBox>(content, path);
        check.set_text(i18n::text(label));
        check.connect("toggled", update);
    }
    required_node<OptionButton>(content, "WakeTime/Hour").connect("item_selected", update);
    auto &cancel = required_node<Button>(content, "Actions/Cancel");
    cancel.set_text(i18n::text(N_("Cancel")));
    cancel.connect("pressed", presentation::guarded(this, &RolfTourView::close_inn_rest));
    auto &confirm = required_node<Button>(content, "Actions/Confirm");
    confirm.set_text(i18n::text(N_("Rest")));
    confirm.connect("pressed", presentation::guarded(this, &RolfTourView::confirm_inn_rest));
    auto &camp_actions = required_node<Button>(content, "Actions/CampActions");
    camp_actions.connect("pressed", presentation::guarded(this, &RolfTourView::show_camp_actions));
}

void RolfTourView::show_inn_rest()
{
    show_rest_options(false);
}

void RolfTourView::show_rest_options(bool camp)
{
    using presentation::required_node;
    auto &window = required_node<Window>(*this, "InnRestDialog");
    rest_options_in_camp_ = camp;
    window.set_title(i18n::text(camp ? N_("Rest at camp") : N_("Rest at the inn")));
    auto &content = required_node<Control>(window, "Content");
    required_node<Button>(content, "Actions/CampActions").set_visible(camp);
    auto &mode = required_node<OptionButton>(content, "Mode");
    mode.select(1);
    const auto set_number = [&](const char *name, std::int64_t value)
    {
        auto &field = required_node<Range>(content, name);
        field.set_value_no_signal(static_cast<double>(value));
        // SpinBox formats its LineEdit on a later frame. A confirmation
        // before then must still apply the new default instead of stale text.
        Object *editor = field.call("get_line_edit");
        if (auto *line = Object::cast_to<LineEdit>(editor))
        {
            line->set_text(String::num_int64(value));
        }
    };
    constexpr std::int64_t day = 24 * 60;
    const auto native_rest =
        std::clamp<std::int64_t>(campaign_->proposed_rest().count(), 5, 100 * day - 5);
    const auto duration =
        campaign_->rule_module().rests_any_length() ? (native_rest + 4) / 5 * 5 : 8 * 60;
    set_number("Duration/Days", duration / day);
    set_number("Duration/Hours", duration % day / 60);
    set_number("Duration/Minutes", duration % 60);
    required_node<CheckBox>(content, "Heal").set_pressed_no_signal(true);
    required_node<CheckBox>(content, "Memorize").set_pressed_no_signal(true);
    required_node<CheckBox>(content, "WakeTime/Wake").set_pressed_no_signal(false);
    auto &hours = required_node<OptionButton>(content, "WakeTime/Hour");
    hours.clear();
    const auto format = settings::adventure_clock_format();
    const auto game = campaign_->game();
    for (unsigned hour = 0; hour < 24; ++hour)
    {
        const auto time = format_adventure_clock(hour, 0, format, game);
        hours.add_item(String(time.c_str()));
    }
    const auto opening = camp ? std::nullopt : session_->snapshot().inn_shop_open_minute;
    const auto morning = opening.value_or(8U * 60);
    hours.select(static_cast<int>(morning / 60));
    set_number("WakeTime/Minute", morning % 60);
    const auto time = format_adventure_clock(morning / 60, morning % 60, format, game);
    auto &notice = required_node<Label>(content, "Opening");
    notice.set_visible(!camp);
    notice.set_text(i18n::format(opening ? N_("Shops open at {time}.")
                                         : N_("Default wake time: {time} (no shop schedule)."),
                                 {{"time", String(time.c_str())}}));
    update_inn_rest();
    window.popup_centered();
    required_node<Button>(content, "Actions/Confirm").grab_focus();
}

opengold::InnRestRequest RolfTourView::inn_rest_request() const
{
    using presentation::required_node;
    const NodePath path{"InnRestDialog/Content"};
    const auto &content = required_node<Control>(*this, path);
    const auto value = [&](const char *range_path)
    {
        return static_cast<unsigned>(required_node<Range>(content, range_path).get_value());
    };
    opengold::InnRestRequest request{
        .duration = std::chrono::minutes{24 * 60 * value("Duration/Days") +
                                         60 * value("Duration/Hours") + value("Duration/Minutes")},
        .until_healed = required_node<OptionButton>(content, "Mode").get_selected() == 1,
        .use_healing_spells = required_node<CheckBox>(content, "Heal").is_pressed(),
        .until_memorized = required_node<CheckBox>(content, "Memorize").is_pressed()};
    if (required_node<CheckBox>(content, "WakeTime/Wake").is_pressed())
    {
        const auto hour = required_node<OptionButton>(content, "WakeTime/Hour").get_selected();
        request.wake_minute = 60 * static_cast<unsigned>(hour) + value("WakeTime/Minute");
    }
    return request;
}

void RolfTourView::update_inn_rest()
{
    if (!session_ || !campaign_ ||
        (!rest_options_in_camp_ && !session_->snapshot().inn_rest_offered))
    {
        return;
    }
    using presentation::required_node;
    auto &content = required_node<Control>(*this, "InnRestDialog/Content");
    const auto request = inn_rest_request();
    required_node<Control>(content, "Duration").set_visible(!request.until_healed);
    required_node<OptionButton>(content, "WakeTime/Hour").set_disabled(!request.wake_minute);
    required_node<Range>(content, "WakeTime/Minute")
        .call("set_editable", request.wake_minute.has_value());
    auto &confirm = required_node<Button>(content, "Actions/Confirm");
    auto &preview = required_node<Label>(content, "Projected");
    const auto now = session_->inn_clock_minute();
    const auto formatted = [&](unsigned minute)
    {
        const auto time = format_adventure_clock(
            minute / 60 % 24, minute % 60, settings::adventure_clock_format(), campaign_->game());
        return String(time.c_str());
    };
    required_node<Label>(content, "Current")
        .set_text(i18n::format(N_("Current time: {time}"), {{"time", formatted(now)}}));
    if (!request.until_healed && request.duration < std::chrono::minutes{5})
    {
        confirm.set_disabled(true);
        preview.set_text(i18n::text(N_("Choose at least five minutes of rest.")));
        return;
    }
    const auto plan = rest_options_in_camp_ ? campaign_->preview_camp_rest(request, now)
                                            : campaign_->preview_inn_rest(request, now);
    const auto finish = now + static_cast<unsigned>(plan.duration.count());
    const auto days = finish / (24 * 60);
    confirm.set_disabled(false);
    const auto waking =
        i18n::format(days == 0   ? N_("Wake at {time} today")
                     : days == 1 ? N_("Wake at {time} tomorrow")
                                 : N_("Wake at {time} in {days} days"),
                     {{"time", formatted(finish)}, {"days", String::num_uint64(days)}});
    const auto elapsed = static_cast<int>(plan.duration.count());
    preview.set_text(waking + String(" · ") +
                     i18n::plural("{count} minute", "{count} minutes", elapsed));
}

void RolfTourView::confirm_inn_rest()
{
    using presentation::required_node;
    auto &window = required_node<Window>(*this, "InnRestDialog");
    for (const auto *path : {"Content/Duration/Days", "Content/Duration/Hours",
                             "Content/Duration/Minutes", "Content/WakeTime/Minute"})
    {
        required_node<Range>(window, path).call("apply");
    }
    const auto request = inn_rest_request();
    if ((request.until_healed || request.duration >= std::chrono::minutes{5}) && session_ &&
        (rest_options_in_camp_ ? session_->camp_with_options(request)
                               : session_->start_inn_rest(request)))
    {
        window.hide();
        refresh();
    }
}

void RolfTourView::close_inn_rest()
{
    presentation::required_node<Window>(*this, "InnRestDialog").hide();
    if (session_)
    {
        if (rest_options_in_camp_)
        {
            session_->decline_camp();
        }
        else
        {
            session_->decline_inn_rest();
        }
        refresh();
    }
}

void RolfTourView::inn_rest_input(const Ref<InputEvent> &event)
{
    if (event->is_action_pressed("ui_cancel"))
    {
        presentation::required_node<Window>(*this, "InnRestDialog").set_input_as_handled();
        get_viewport()->set_input_as_handled();
        close_inn_rest();
    }
}

void RolfTourView::setup_rest()
{
    auto *spells = presentation::setup_spell_dialog(
        *this, "RestSpells", presentation::guarded(this, &RolfTourView::rest_spell_keep),
        presentation::guarded(this, &RolfTourView::rest_spell_apply));
    presentation::required_node<Button>(*spells, "Cancel").set_text(i18n::text(N_("Keep current")));
    presentation::required_node<OptionButton>(*spells, "Replace")
        .connect("item_selected", presentation::guarded(this, &RolfTourView::rest_spell_replaced));
    presentation::required_node<OptionButton>(*spells, "With")
        .connect("item_selected", presentation::guarded(this, &RolfTourView::rest_spell_replaced));
    spells->connect("window_input", presentation::guarded(this, &RolfTourView::rest_spell_input));
    auto *training = presentation::setup_training_replacement(
        *this, presentation::guarded(this, &RolfTourView::rest_training_keep),
        presentation::guarded(this, &RolfTourView::rest_training_apply));
    training->connect("window_input",
                      presentation::guarded(this, &RolfTourView::rest_training_input));
    auto *training_save = presentation::dialog_control<Button>(*training, "Save");
    training_save->set_text(i18n::text(N_("Save game")));
    training_save->connect("pressed", presentation::guarded(this, &RolfTourView::rest_save));
    auto *w = presentation::attach_modal_dialog(*this, "RestDialog");
    w->set_title(i18n::text(N_("Rest")));
    w->connect("close_requested", presentation::guarded(this, &RolfTourView::rest_finish));
    w->connect("window_input", presentation::guarded(this, &RolfTourView::rest_input));
    auto *label = presentation::dialog_control<Label>(*w, "KindLabel");
    label->set_text(i18n::text(N_("Rest type")));
    auto *kind = presentation::dialog_control<OptionButton>(*w, "Kind");
    kind->add_item(i18n::text(N_("Short Rest")), 0);
    kind->add_item(i18n::text(N_("Long Rest")), 1);
    kind->select(1);
    kind->connect("item_selected", presentation::guarded(this, &RolfTourView::rest_selected));
    // Under the original rules the camp rests for a time the player sets in
    // days, hours and five minutes (gametime.pas, CampRestMenu) instead.
    auto *length = presentation::dialog_control<OptionButton>(*w, "LengthLabel");
    length->add_item(i18n::text(N_("Rest time")));
    length->add_item(i18n::text(N_("Until fully healed")));
    length->set_fit_to_longest_item(false);
    length->connect("item_selected", presentation::guarded(this, &RolfTourView::rest_selected));
    for (const auto &[name, unit, count, step] :
         {std::tuple{"Days", N_("{count} days"), 100, 1},
          std::tuple{"Hours", N_("{count} hours"), 24, 1},
          std::tuple{"Minutes", N_("{count} minutes"), 12, 5}})
    {
        auto *choice = presentation::dialog_control<OptionButton>(*w, name);
        for (int n = 0; n < count; ++n)
        {
            choice->add_item(i18n::format(unit, {{"count", String::num_int64(n * step)}}), n);
        }
    }
    auto *list = presentation::dialog_control<ItemList>(*w, "Members");
    list->connect("item_selected", presentation::guarded(this, &RolfTourView::rest_selected));
    auto *info = presentation::dialog_control<RichTextLabel>(*w, "Info");
    info->set_scroll_active(true);
    presentation::dialog_control<Label>(*w, "Result");
    auto button = [&](const char *name, const char *text, const Callable &callback)
    {
        auto *b = presentation::dialog_control<Button>(*w, name);
        b->set_text(i18n::text(text));
        b->connect("pressed", callback);
        return b;
    };
    button("Start", N_("Start"), presentation::guarded(this, &RolfTourView::rest_start));
    button("Fix", N_("Fix"), presentation::guarded(this, &RolfTourView::rest_fix))
        ->set_tooltip_text(i18n::text(N_("The casters heal and cure the party as it rests")));
    button("Crown", N_("Crown"), presentation::guarded(this, &RolfTourView::rest_crown))
        ->set_tooltip_text(i18n::text(N_("Ask Amanitas, through his crown, for the luck")));
    button("Heal", N_("Heal with Hit Dice"), presentation::guarded(this, &RolfTourView::rest_heal));
    button("Save", N_("Save game"), presentation::guarded(this, &RolfTourView::rest_save));
    button("Finish", N_("Cancel"), presentation::guarded(this, &RolfTourView::rest_finish));
    auto *recovery_label = presentation::dialog_control<Label>(*w, "RecoveryLabel");
    recovery_label->set_text(i18n::text(N_("Arcane Recovery")));
    presentation::dialog_control<OptionButton>(*w, "RecoveryChoice");
    button("Recover", N_("Recover slots"),
           presentation::guarded(this, &RolfTourView::rest_recover));
    // Cast / Use (CLASS-3) shares the Arcane Recovery row: that row appears only
    // during a Short Rest, this one only before resting. The selected member acts.
    auto *use_label = presentation::dialog_control<Label>(*w, "UseLabel");
    use_label->set_text(i18n::text(N_("Cast / Use")));
    presentation::dialog_control<OptionButton>(*w, "UseAction")
        ->connect("item_selected", presentation::guarded(this, &RolfTourView::rest_selected));
    presentation::dialog_control<OptionButton>(*w, "UseTarget");
    button("Use", N_("Use"), presentation::guarded(this, &RolfTourView::rest_use));
}

void RolfTourView::camp()
{
    if (!campaign_ || !session_ || !session_->can_leave() || campaign_->in_combat())
    {
        return;
    }
    // A design's camp is the kit's own menu, in the dialogue's choices.
    if (session_->camp_menu())
    {
        refresh();
        return;
    }
    // Treasures' camp runs its map's camp entry and tells the romance's scene
    // as its menu opens (eclvm.pas, EnterCamp; camp.pas, CampMainMenu): the
    // dialog shows once they are done (TourSnapshot::camp_menu_open).
    if (auto *treasures = dax(); treasures && treasures->open_camp())
    {
        refresh();
        return;
    }
    show_camp_dialog();
}

void RolfTourView::show_camp_dialog()
{
    show_rest_options(true);
}

void RolfTourView::show_camp_actions()
{
    presentation::required_node<Window>(*this, "InnRestDialog").hide();
    rest_save_open_ = false;
    rest_result_ = String();
    auto *w = &presentation::required_node<Window>(*this, "RestDialog");
    w->set_title(i18n::text(N_("Camp actions")));
    const bool any_length = campaign_->rule_module().rests_any_length();
    if (any_length)
    {
        // The rest the camp proposes: the party's longest preparation
        // (camp.pas, RestForSpellPrep), or a day.
        constexpr std::int64_t day = 24 * 60, hour = 60, step = 5;
        const auto proposed =
            std::min<std::int64_t>(campaign_->proposed_rest().count(), 99 * day + 23 * hour + 55);
        const auto rounded = (proposed + step - 1) / step * step;
        presentation::required_node<OptionButton>(*w, "LengthLabel").select(0);
        presentation::required_node<OptionButton>(*w, "Days")
            .select(static_cast<int>(rounded / day));
        presentation::required_node<OptionButton>(*w, "Hours")
            .select(static_cast<int>(rounded % day / hour));
        presentation::required_node<OptionButton>(*w, "Minutes")
            .select(static_cast<int>(rounded % hour / step));
    }
    refresh_rest();
    w->popup_centered();
    presentation::required_node<OptionButton>(*w, any_length ? "LengthLabel" : "Kind").grab_focus();
}

std::chrono::minutes RolfTourView::rest_length() const
{
    const NodePath rest_path{"RestDialog"};
    const auto &w = presentation::required_node<Window>(*this, rest_path);
    const auto chosen = [&](const char *name)
    {
        return static_cast<std::int64_t>(
            presentation::required_node<OptionButton>(w, name).get_selected());
    };
    return std::chrono::minutes{chosen("Days") * 24 * 60 + chosen("Hours") * 60 +
                                chosen("Minutes") * 5};
}

void RolfTourView::rest_selected(std::int64_t)
{
    auto *list = &presentation::required_node<ItemList>(
        presentation::required_node<Window>(*this, "RestDialog"), "Members");
    const auto selected = list->get_selected_items();
    if (!selected.is_empty())
    {
        rest_member_ =
            static_cast<unsigned>(static_cast<int64_t>(list->get_item_metadata(selected[0])));
    }
    refresh_rest();
}

void RolfTourView::refresh_rest()
{
    refresh_rest_spells();
    refresh_rest_training();
    if (campaign_ && (campaign_->state().spell_rest || campaign_->state().training_rest))
    {
        presentation::required_node<Window>(*this, "RestDialog").hide();
        return;
    }
    auto *w = &presentation::required_node<Window>(*this, "RestDialog");
    if (!campaign_ || !session_ || campaign_->in_combat() || !session_->can_leave())
    {
        w->hide();
        return;
    }
    const auto &state = campaign_->state();
    const bool spending = state.short_rest.has_value();
    auto *kind = &presentation::required_node<OptionButton>(*w, "Kind");
    kind->set_disabled(spending);
    const bool any_length = campaign_->rule_module().rests_any_length();
    if (any_length)
    {
        kind->select(1);
    }
    for (const char *name : {"KindLabel", "Kind"})
    {
        presentation::required_node<Control>(*w, name).set_visible(!any_length);
    }
    auto &length = presentation::required_node<OptionButton>(*w, "LengthLabel");
    length.set_visible(any_length);
    const bool custom_time = any_length && length.get_selected() == 0;
    for (const char *name : {"Days", "Hours", "Minutes"})
    {
        presentation::required_node<Control>(*w, name).set_visible(custom_time);
    }
    if (spending)
    {
        kind->select(0);
    }
    const auto selected_kind = kind->get_selected_id() == 0 ? opengold::RestKind::short_rest
                                                            : opengold::RestKind::long_rest;
    const auto infos = campaign_->rest_info(selected_kind);
    auto *list = &presentation::required_node<ItemList>(*w, "Members");
    list->clear();
    if (!rest_member_ || std::none_of(infos.begin(), infos.end(),
                                      [&](const auto &i)
                                      {
                                          return i.id == rest_member_;
                                      }))
    {
        rest_member_ = infos.empty() ? 0 : infos.front().id;
    }
    String details;
    bool eligible = false, healable = false;
    auto *recovery = &presentation::required_node<OptionButton>(*w, "RecoveryChoice");
    const String previous =
        recovery->get_selected() >= 0 ? String(recovery->get_selected_metadata()) : String();
    recovery->clear();
    bool recovery_visible = false;
    for (const auto &info : infos)
    {
        const auto &m = campaign_->member(info.id);
        const auto &r = info.recovery;
        const bool earned = spending && std::find(state.short_rest->members.begin(),
                                                  state.short_rest->members.end(),
                                                  info.id) != state.short_rest->members.end();
        const bool can_start = info.denial == opengold::RestDenial::none;
        eligible |= can_start;
        auto row = String::utf8(m.character.sheet().name.c_str()) + "   " + i18n::text(N_("HP")) +
                   " " + String::num_int64(m.vitals.hit_points) + "/" +
                   String::num_int64(campaign_->hit_point_maximum(info.id)) + "   " +
                   i18n::text(N_("Hit Dice")) + " " + String::num_int64(r.hit_dice) + "/" +
                   String::num_int64(r.hit_dice_max) + "d" + String::num_int64(r.hit_die);
        const int index = list->add_item(row);
        list->set_item_metadata(index, static_cast<int64_t>(info.id));
        if (info.id != rest_member_)
        {
            continue;
        }
        list->select(index);
        details = String::utf8(m.character.sheet().name.c_str()) + "\n";
        if (spending)
        {
            details += i18n::text(
                earned
                    ? N_("Short Rest completed. Heal with Hit Dice spends dice until full HP or none remain.")
                    : N_("This member did not complete the rest."));
        }
        else if (can_start)
        {
            details += i18n::text(N_("Eligible to rest."));
        }
        else if (info.denial == opengold::RestDenial::cooldown)
        {
            details += i18n::text(N_("Long Rest cooldown remaining (minutes):")) + " " +
                       String::num_int64((info.wait_milliseconds + 59999) / 60000);
        }
        else
        {
            details += i18n::text(N_("Rest requires at least 1 HP."));
        }
        details += "\n\n" + i18n::text(N_("Resource recovery")) + "\n";
        for (const auto &pool : r.resources)
        {
            details += i18n::text(pool.label.source) + ": " + String::num_int64(pool.remaining) +
                       "/" + String::num_int64(pool.capacity) + "   ";
            details += i18n::text(N_("Short Rest")) + " +" +
                       String::num_int64(
                           std::min(pool.short_rest_recovery, pool.capacity - pool.remaining)) +
                       "; " + i18n::text(N_("Long Rest")) + " " + String::num_int64(pool.capacity) +
                       "\n";
        }
        healable = earned && r.can_rest && r.hit_dice > 0 &&
                   m.vitals.hit_points < campaign_->hit_point_maximum(info.id);
        recovery_visible = earned && std::any_of(r.resources.begin(), r.resources.end(),
                                                 [](const auto &pool)
                                                 {
                                                     return pool.id == "arcane_recovery";
                                                 });
        if (recovery_visible)
        {
            for (const auto &choice : r.choices)
            {
                const int choice_index = recovery->get_item_count();
                recovery->add_item(i18n::text(choice.label.source));
                const auto id = String::utf8(choice.id.c_str());
                recovery->set_item_metadata(choice_index, id);
                if (id == previous)
                {
                    recovery->select(choice_index);
                }
            }
        }
    }
    const bool use_visible = refresh_rest_use(infos, spending);
    // Treasures' camp names the crystals the party holds (camp.pas,
    // CampMainMenu).
    if (const auto *vga = dax(); vga && vga->camp_crystals() != 0)
    {
        const unsigned held = vga->camp_crystals();
        String crystals = i18n::text(N_("The party has acquired the...")) + "\n";
        for (const auto &[bit, name] :
             {std::pair{1U, N_("Red crystal")}, std::pair{2U, N_("Green crystal")},
              std::pair{4U, N_("Blue crystal")}})
        {
            if ((held & bit) != 0)
            {
                crystals += "    " + i18n::text(name) + "\n";
            }
        }
        details = crystals + "\n" + details;
    }
    // Gateway's camp names the Ring of Reversal and the statuettes the party
    // holds, or that its mission is done (camp.pas, CampMainMenu).
    if (const auto *gateway = dax())
    {
        details = gateway_quest_lines(gateway->gateway_camp_quest()) + details;
    }
    presentation::required_node<RichTextLabel>(*w, "Info").set_text(details);
    presentation::required_node<Label>(*w, "Result").set_text(rest_result_);
    auto &layout = presentation::required_node<Node>(*w, "Layout");
    layout.call("play", recovery_visible || use_visible ? "options" : "plain");
    layout.call("advance", 0);
    presentation::required_node<Label>(*w, "RecoveryLabel").set_visible(recovery_visible);
    recovery->set_visible(recovery_visible);
    recovery->set_disabled(recovery->get_item_count() == 0);
    presentation::required_node<Button>(*w, "Recover").set_visible(recovery_visible);
    presentation::required_node<Button>(*w, "Recover")
        .set_disabled(recovery->get_item_count() == 0);
    presentation::required_node<Button>(*w, "Start").set_visible(!spending);
    presentation::required_node<Button>(*w, "Start").set_disabled(!eligible);
    const auto *treasures = dax();
    presentation::required_node<Button>(*w, "Fix").set_visible(!spending && treasures &&
                                                               treasures->camp_offers_fix());
    presentation::required_node<Button>(*w, "Crown")
        .set_visible(!spending && treasures && treasures->camp_offers_crown());
    presentation::required_node<Button>(*w, "Heal").set_visible(spending);
    presentation::required_node<Button>(*w, "Heal").set_disabled(!healable);
    presentation::required_node<Button>(*w, "Save")
        .set_visible(embedded_party_ && session_->can_leave() && spending);
    presentation::required_node<Button>(*w, "Finish")
        .set_text(i18n::text(spending ? N_("Finish") : N_("Cancel")));
    if (spending && !w->is_visible() && !rest_save_open_ && is_visible_in_tree())
    {
        w->popup_centered();
        list->grab_focus();
    }
}

void RolfTourView::rest_start()
{
    try
    {
        auto *w = &presentation::required_node<Window>(*this, "RestDialog");
        const auto kind =
            presentation::required_node<OptionButton>(*w, "Kind").get_selected_id() == 0
                ? opengold::RestKind::short_rest
                : opengold::RestKind::long_rest;
        const bool timed = session_ && campaign_ && campaign_->rule_module().rests_any_length();
        const bool healing =
            timed &&
            presentation::required_node<OptionButton>(*w, "LengthLabel").get_selected() == 1;
        const auto length = healing ? campaign_->proposed_healing_rest() : rest_length();
        if (healing && length.count() <= 0)
        {
            throw std::runtime_error(N_("No party member can regain hit points by resting now."));
        }
        if (timed && length < std::chrono::minutes{5})
        {
            throw std::runtime_error(
                N_("A rest lasts from 5 minutes to 99 days, 23 hours and 55 minutes"));
        }
        w->hide();
        rest_result_ = String();
        if (timed)
        {
            session_->camp_for(length, healing);
        }
        else if (session_)
        {
            session_->camp(kind);
        }
        refresh();
    }
    catch (const std::exception &e)
    {
        rest_result_ = i18n::text(e.what());
        refresh_rest();
        presentation::required_node<Window>(*this, "RestDialog").popup_centered();
    }
}

void RolfTourView::rest_fix()
{
    auto *w = &presentation::required_node<Window>(*this, "RestDialog");
    w->hide();
    rest_result_ = String();
    if (auto *treasures = dax(); !treasures || !treasures->camp_fix())
    {
        rest_result_ = i18n::text(N_("The party cannot fix itself here."));
        refresh_rest();
        w->popup_centered();
        return;
    }
    refresh();
}

void RolfTourView::rest_crown()
{
    auto *w = &presentation::required_node<Window>(*this, "RestDialog");
    w->hide();
    rest_result_ = String();
    if (auto *treasures = dax())
    {
        (void)treasures->camp_crown();
    }
    refresh();
}

void RolfTourView::rest_heal()
{
    try
    {
        if (!campaign_ || !campaign_->state().short_rest)
        {
            return;
        }
        const auto rolls =
            campaign_->heal_with_hit_dice(campaign_->state().short_rest->ticket, rest_member_);
        // Every automatic roll is listed so the player sees how the HP came back.
        rest_result_ = String();
        for (const auto &roll : rolls)
        {
            rest_result_ +=
                i18n::text(N_("Roll:")) + " d" + String::num_int64(roll.die) + " " +
                String::num_int64(roll.roll) + " + (" + String::num_int64(roll.modifier) + ")   " +
                i18n::text(N_("HP restored:")) + " " + String::num_int64(roll.healing) + ";   ";
        }
        rest_result_ +=
            i18n::text(N_("Hit Dice remaining:")) + " " + String::num_int64(rolls.back().remaining);
        refresh_rest();
    }
    catch (const std::exception &e)
    {
        rest_result_ = i18n::text(e.what());
        refresh_rest();
    }
}

void RolfTourView::rest_recover()
{
    try
    {
        if (!campaign_ || !session_ || campaign_->in_combat() || !campaign_->state().short_rest)
        {
            return;
        }
        auto &dialog = presentation::required_node<Window>(*this, "RestDialog");
        auto *choice = &presentation::required_node<OptionButton>(dialog, "RecoveryChoice");
        if (choice->is_disabled() || choice->get_selected() < 0)
        {
            return;
        }
        const String id = choice->get_selected_metadata();
        const auto result = campaign_->recover_rest_choice(campaign_->state().short_rest->ticket,
                                                           rest_member_, id.utf8().get_data());
        rest_result_ = i18n::with_arguments(result);
        refresh_rest();
    }
    catch (const std::exception &e)
    {
        rest_result_ = i18n::text(e.what());
        refresh_rest();
    }
}

// Fills the Cast / Use row for the selected member; false when it has nothing
// to use. Selections survive a refresh when still offered.
bool RolfTourView::refresh_rest_use(const std::vector<opengold::MemberRestInfo> &infos,
                                    bool spending)
{
    auto *w = &presentation::required_node<Window>(*this, "RestDialog");
    auto *action = &presentation::required_node<OptionButton>(*w, "UseAction");
    auto *target = &presentation::required_node<OptionButton>(*w, "UseTarget");
    const auto keep = [](OptionButton &options)
    {
        return options.get_selected() >= 0 ? options.get_selected_metadata() : Variant();
    };
    const auto previous_action = keep(*action), previous_target = keep(*target);
    action->clear();
    target->clear();
    auto actions = spending || !rest_member_ ? std::vector<opengold::rules::CampAction>{}
                                             : campaign_->camp_actions(rest_member_);
    std::vector<String> labels;
    for (const auto &offered : actions)
    {
        labels.push_back(i18n::text(offered.label.source));
    }
    expand_teleport(actions, labels);
    // Writing a scroll (MAGIC-6) is offered in camp, not from the Cast menu.
    if (!spending && rest_member_)
    {
        for (const auto &writing : campaign_->writable_spells(rest_member_))
        {
            actions.push_back({"write:" + writing.spell, {}, true});
            labels.push_back(i18n::format(
                N_("Write a scroll of {spell} (Magic Ink of level {level} or higher, {hours} hours)"),
                {{"spell", i18n::text(opengold::srd5::spell_label(writing.spell))},
                 {"level", static_cast<int>(writing.level)},
                 {"hours", static_cast<int>(2 * writing.level)}}));
        }
    }
    for (std::size_t n = 0; n < actions.size(); ++n)
    {
        const int index = action->get_item_count();
        action->add_item(labels[n]);
        action->set_item_metadata(index, String::utf8(actions[n].id.c_str()));
        if (action->get_item_metadata(index) == previous_action)
        {
            action->select(index);
        }
    }
    for (const auto &info : infos)
    {
        const int index = target->get_item_count();
        target->add_item(member_name(info.id));
        target->set_item_metadata(index, static_cast<int64_t>(info.id));
        if (target->get_item_metadata(index) == previous_target)
        {
            target->select(index);
        }
    }
    const bool visible = !actions.empty();
    // A whole-party action chooses its own members.
    const auto selected = action->get_selected();
    const bool party = selected >= 0 && actions.at(static_cast<std::size_t>(selected)).whole_party;
    presentation::required_node<Label>(*w, "UseLabel").set_visible(visible);
    action->set_visible(visible);
    target->set_visible(visible && !party);
    presentation::required_node<Button>(*w, "Use").set_visible(visible);
    return visible;
}

// Uses a spell or feature outside combat, from the Camp dialog or the Cast
// menu, and returns the line reporting it. Word of Recall's trip and
// Reincarnate's species pages leave both dialogs, and return nothing.
std::optional<String> RolfTourView::use_outside_combat(opengold::MemberId user,
                                                       opengold::MemberId patient, const String &id,
                                                       const String &action_text,
                                                       const String &target_text)
{
    if (campaign_->camp_action_needs_confirmation(patient, id.utf8().get_data()))
    {
        auto &rest = presentation::required_node<Window>(*this, "RestDialog");
        const bool from_rest = rest.is_visible();
        auto question = presentation::instantiate_control<Window>("res://scenes/cure_anyway.tscn");
        question->set("dialog_text", i18n::format(N_("{name} is not diseased. Cure anyway?"),
                                                  {{"name", member_name(patient)}}));
        question->connect(
            "confirmed",
            presentation::guarded(this, &RolfTourView::confirm_healthy_cure)
                .bind(static_cast<int64_t>(user), static_cast<int64_t>(patient), from_rest));
        for (const char *signal : {"confirmed", "canceled"})
        {
            question->connect(signal, Callable(question.get(), "queue_free"));
        }
        Node &parent = from_rest ? static_cast<Node &>(rest) : static_cast<Node &>(*this);
        presentation::attach_child(parent, std::move(question))->popup_centered();
        return std::nullopt;
    }
    // Where a Pools of Darkness or Pool of Radiance script bars magic, the
    // Cast menu refuses (camp.pas, CanDoSpellActivity).
    if (dax() && dax()->magic_barred())
    {
        return i18n::format(N_("{name} cannot cast spells in this area."),
                            {{"name", member_name(user)}});
    }
    // HP restored across the party, so a whole-party spell reports its total.
    const auto party_hp = [&]
    {
        int total = 0;
        for (const auto member : campaign_->state().slots)
        {
            if (member)
            {
                total += campaign_->member(member).vitals.hit_points;
            }
        }
        return total;
    };
    const auto leave_dialogs = [&]
    {
        presentation::required_node<Window>(*this, "RestDialog").hide();
        presentation::required_node<Control>(*this, "CastPanel").hide();
        rest_result_ = String();
    };
    // Teleport takes the whole party to the place chosen; the camp ends with
    // the trip.
    if (const auto at = id.find("@"); at >= 0 && id.begins_with("teleport") && dax())
    {
        dax()->teleport(user, id.substr(0, at).utf8().get_data(),
                        static_cast<unsigned>(id.substr(at + 1).to_int()));
        leave_dialogs();
        refresh();
        return std::nullopt;
    }
    // Word of Recall prepares the sanctuary or takes the party to it; the
    // camp ends with the trip.
    if (id.begins_with("word_of_recall") && dax())
    {
        dax()->recall(user, id.utf8().get_data());
        leave_dialogs();
        refresh();
        return std::nullopt;
    }
    // Reincarnate forms a new body: its species' pages come first, and the
    // camp closes for them.
    if (id.begins_with("reincarnate"))
    {
        const auto &body = campaign_->member(patient);
        if (!body.vitals.dead || patient == user)
        {
            throw std::runtime_error("Reincarnate needs a Humanoid dead up to ten days");
        }
        if (campaign_->rule_module().camp_action_gold(body.character.sheet(), body.vitals,
                                                      id.utf8().get_data()) >
            campaign_->purse_gold())
        {
            throw std::runtime_error("The party purse cannot pay the offering");
        }
        leave_dialogs();
        emit_signal("reincarnation_requested", static_cast<int64_t>(user),
                    static_cast<int64_t>(patient), id);
        return std::nullopt;
    }
    // Simulacrum makes a copy of the chosen member, which joins the party.
    if (id.begins_with("simulacrum") && id != String("simulacrum_repair"))
    {
        const auto original = member_name(patient);
        const auto name = i18n::formatted(N_("{name}'s simulacrum"), {{"name", original}});
        campaign_->create_simulacrum(user, patient, id.utf8().get_data(), name);
        return i18n::format(N_("{name} joins the party."), {{"name", String::utf8(name.c_str())}});
    }
    const int before = party_hp();
    // The session hears the spell, as a script may wait for one (Treasures'
    // Cortarra); without one the party casts it alone.
    const auto casting = dax() ? dax()->cast_outside_combat(user, patient, id.utf8().get_data())
                               : campaign_->use_camp_action(user, patient, id.utf8().get_data());
    if (casting.miscast)
    {
        return i18n::format(N_("{name} miscasts a spell."), {{"name", member_name(user)}});
    }
    if (!casting.worked)
    {
        return i18n::text(N_("That has no effect underwater!"));
    }
    if (id.begins_with("detect_magic"))
    {
        return action_text + String("   ") +
               i18n::text(N_("Magic items are marked * for ten minutes."));
    }
    if (id.begins_with("adrenaline_rush"))
    {
        const auto &orc = campaign_->member(user);
        return action_text + String("   ") + i18n::text(N_("Temporary HP:")) + " " +
               String::num_int64(campaign_->rule_module()
                                     .recovery_info(orc.character.sheet(), orc.vitals)
                                     .temporary_hp.amount);
    }
    return action_text + (target_text.is_empty() ? String() : ": " + target_text) + String("   ") +
           (id == "lay_on_hands_cure"
                ? i18n::text(N_("No longer Poisoned."))
                : i18n::text(N_("HP restored:")) + " " + String::num_int64(party_hp() - before));
}

void RolfTourView::confirm_healthy_cure(std::int64_t user_id, std::int64_t patient_id,
                                        bool from_rest)
{
    if (!campaign_ || campaign_->in_combat())
    {
        return;
    }
    const auto user = static_cast<opengold::MemberId>(user_id);
    const auto patient = static_cast<opengold::MemberId>(patient_id);
    String message;
    try
    {
        campaign_->use_camp_action(user, patient, "paladin:cure_disease", true);
        message = i18n::format(N_("{name} cures the healthy."), {{"name", member_name(user)}});
    }
    catch (const std::exception &e)
    {
        message = i18n::text(e.what());
    }
    if (from_rest)
    {
        rest_result_ = std::move(message);
        refresh_rest();
    }
    else
    {
        refresh_cast();
        refresh();
        presentation::required_node<Label>(*this, "CastPanel/%Status").set_text(message);
    }
}

void RolfTourView::rest_use()
{
    try
    {
        if (!campaign_ || campaign_->in_combat() || campaign_->state().short_rest)
        {
            return;
        }
        auto *w = &presentation::required_node<Window>(*this, "RestDialog");
        auto *action = &presentation::required_node<OptionButton>(*w, "UseAction");
        auto *target = &presentation::required_node<OptionButton>(*w, "UseTarget");
        if (action->get_selected() < 0 || target->get_selected() < 0)
        {
            return;
        }
        const String id = action->get_selected_metadata();
        if (id.begins_with("write:"))
        {
            const auto spell = std::string(id.substr(6).utf8().get_data());
            campaign_->write_scroll(rest_member_, spell);
            rest_result_ =
                i18n::format(N_("{name} writes a scroll of {spell}."),
                             {{"name", member_name(rest_member_)},
                              {"spell", i18n::text(opengold::srd5::spell_label(spell))}});
            refresh_rest();
            return;
        }
        const auto patient =
            static_cast<unsigned>(static_cast<int64_t>(target->get_selected_metadata()));
        const auto result = use_outside_combat(
            rest_member_, patient, id, action->get_item_text(action->get_selected()),
            target->is_visible() ? target->get_item_text(target->get_selected()) : String());
        if (!result)
        {
            return;
        }
        rest_result_ = *result;
        refresh_rest();
    }
    catch (const std::exception &e)
    {
        rest_result_ = i18n::text(e.what());
        refresh_rest();
    }
}

void RolfTourView::check_camp_adrenaline_rush(opengold::MemberId orc)
{
    auto *w = &presentation::required_node<Window>(*this, "RestDialog");
    auto *action = &presentation::required_node<OptionButton>(*w, "UseAction");
    rest_member_ = orc;
    refresh_rest();
    int rush = -1;
    for (int n = 0; n < action->get_item_count(); ++n)
    {
        rush = action->get_item_metadata(n) == Variant("adrenaline_rush") ? n : rush;
    }
    if (rush < 0 || !action->is_visible())
    {
        throw std::runtime_error("The Camp dialog must offer an Orc's Adrenaline Rush");
    }
    action->select(rush);
    action->emit_signal("item_selected", rush);
    if (presentation::required_node<OptionButton>(*w, "UseTarget").is_visible())
    {
        throw std::runtime_error("Adrenaline Rush in camp chooses no member");
    }
    presentation::required_node<Button>(*w, "Use").emit_signal("pressed");
    const auto &member = campaign_->member(orc);
    if (campaign_->rule_module()
                .recovery_info(member.character.sheet(), member.vitals)
                .temporary_hp.amount <= 0 ||
        !presentation::required_node<Label>(*w, "Result")
             .get_text()
             .contains(i18n::text(N_("Temporary HP:"))))
    {
        throw std::runtime_error("Use gives the Orc its Temporary HP and reports them");
    }
}

void RolfTourView::rest_finish()
{
    try
    {
        if (campaign_ && campaign_->state().short_rest)
        {
            campaign_->finish_short_rest(campaign_->state().short_rest->ticket);
        }
        presentation::required_node<Window>(*this, "RestDialog").hide();
        rest_save_open_ = false;
        rest_result_ = String();
        if (session_)
        {
            session_->decline_camp();
        }
        refresh();
    }
    catch (const std::exception &e)
    {
        rest_result_ = i18n::text(e.what());
        refresh_rest();
    }
}

void RolfTourView::rest_save()
{
    if (!embedded_party_ || !session_ || !session_->can_leave() || !campaign_ ||
        campaign_->in_combat())
    {
        return;
    }
    rest_save_open_ = true;
    presentation::required_node<Window>(*this, "RestDialog").hide();
    presentation::required_node<Window>(*this, "RestTraining").hide();
    request_save(true);
}

void RolfTourView::rest_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        rest_finish();
        presentation::required_node<Window>(*this, "RestDialog").set_input_as_handled();
    }
}

// Runtime acceptance drives the same signals and controls as a player.

void RolfTourView::check_rest_controls()
{
    try
    {
        auto check = [](bool ok, const char *message)
        {
            if (!ok)
            {
                throw std::runtime_error(message);
            }
        };
        auto *w = &presentation::required_node<Window>(*this, "RestDialog");
        const auto open_actions = [&]
        {
            camp();
            auto &options = presentation::required_node<Window>(*this, "InnRestDialog");
            check(options.is_visible() && !w->is_visible() && !options.has_node("Members"),
                  "Camp opens the party rest options without asking for a character");
            check(
                presentation::required_node<OptionButton>(options, "Content/Mode").get_selected() ==
                        1 &&
                    presentation::required_node<CheckBox>(options, "Content/Heal").is_pressed() &&
                    !presentation::required_node<CheckBox>(options, "Content/WakeTime/Wake")
                         .is_pressed(),
                "Camp defaults to full healing with healing spells and no scheduled wake time");
            presentation::required_node<Button>(options, "Content/Actions/CampActions")
                .emit_signal("pressed");
        };
        if (rest_check_stage_ == 0)
        {
            check(campaign_ && campaign_->selected(),
                  "Rest check requires the real campaign party");
            const auto id = campaign_->selected();
            campaign_->award_experience(300, "rest-ui-check");
            if (campaign_->can_advance(id))
            {
                campaign_->advance(id, campaign_->default_advancement(id));
            }
            auto draft = campaign_->member(id).character.creation_data();
            draft.name = "Fallen companion";
            const auto companion =
                campaign_->add_pc(opengold::Character(*campaign_->character_rules(), draft, {}));
            auto state = campaign_->checkpoint();
            state.roster.front().vitals.hit_points = 1;
            for (auto &m : state.roster)
            {
                if (m.id == companion)
                {
                    m.vitals = {
                        0, true,
                        presentation::srd_vitals(m.character, {.failures = 3, .hit_dice = 1}),
                        "Dead"};
                }
            }
            campaign_->restore(std::move(state));
            start_camp_check_session("rest controls");
            open_actions();
            check(w->is_visible(), "Camp opens the Rest picker");
            presentation::required_node<OptionButton>(*w, "Kind").select(0);
            presentation::required_node<OptionButton>(*w, "Kind").emit_signal("item_selected", 0);
            check(!presentation::required_node<Button>(*w, "Start").is_disabled(),
                  "Eligible Short Rest enables Start");
        }
        else if (rest_check_stage_ == 12)
        {
            presentation::required_node<Button>(*w, "Start").emit_signal("pressed");
            check(campaign_->state().short_rest && w->is_visible(),
                  "Completing the hour opens the spending controls");
            check(campaign_->state().time_minutes == 60, "Picker completes exactly one hour");
            auto *members = &presentation::required_node<ItemList>(*w, "Members");
            members->select(1);
            members->emit_signal("item_selected", 1);
            check(presentation::required_node<Button>(*w, "Heal").is_disabled(),
                  "Ineligible member cannot spend Hit Dice");
            members->select(0);
            members->emit_signal("item_selected", 0);
            check(!presentation::required_node<Button>(*w, "Heal").is_disabled(),
                  "Wounded eligible character can heal with Hit Dice");
            presentation::required_node<Button>(*w, "Heal").grab_focus();
            presentation::tap_key(*w, Key::KEY_SPACE);
            const auto &healed = campaign_->member(rest_member_);
            check(presentation::required_node<Label>(*w, "Result")
                          .get_text()
                          .contains(i18n::text(N_("HP restored:"))) &&
                      healed.vitals.hit_points > 1,
                  "One action shows each die's healing result");
            check(healed.vitals.hit_points == healed.character.sheet().hit_points ||
                      campaign_->recovery_info(rest_member_).hit_dice == 0,
                  "Healing stops only at full HP or with no dice left");
            check(presentation::required_node<Button>(*w, "Heal").is_disabled(),
                  "Nothing is left to heal after one action");
            const auto saved = opengold::encode_campaign(*campaign_, nullptr, "rest-ui");
            // Decode through the same campaign codec used by the save dialog.
            campaign_->restore(decode_under_party_rules(saved, *campaign_, "rest-ui").party);
            refresh_rest();
            check(campaign_->state().short_rest.has_value(),
                  "Reload retains the completed Short Rest");
        }
        else if (rest_check_stage_ == 24)
        {
            w->emit_signal("window_input", presentation::key_event(Key::KEY_ESCAPE, true));
            check(!campaign_->state().short_rest && !w->is_visible(),
                  "Escape finishes committed spending and closes the window");
            open_actions();
            presentation::required_node<OptionButton>(*w, "Kind").select(1);
            presentation::required_node<OptionButton>(*w, "Kind").emit_signal("item_selected", 1);
            presentation::required_node<Button>(*w, "Start").emit_signal("pressed");
            check(campaign_->state().time_minutes == 540,
                  "A Long Rest completes its eight hours in one step");
        }
        else if (rest_check_stage_ == 36)
        {
            open_actions();
            presentation::required_node<OptionButton>(*w, "Kind").select(1);
            presentation::required_node<OptionButton>(*w, "Kind").emit_signal("item_selected", 1);
            check(presentation::required_node<Button>(*w, "Start").is_disabled(),
                  "Long Rest cooldown disables Start");
            presentation::required_node<Button>(*w, "Finish").emit_signal("pressed");
        }
        else if (rest_check_stage_ == 64)
        {
            opengold::rules::CharacterDraft draft;
            draft.race = "human";
            draft.gender = "female";
            draft.character_class = "wizard";
            draft.background = "sage";
            draft.alignment = "neutral_good";
            draft.name = "Arcane Recovery Wizard";
            draft.rolled = true;
            for (auto &roll : draft.rolls)
            {
                roll = {{6, 5, 4, 1}, 3};
            }
            rest_member_ =
                campaign_->add_pc(opengold::Character(*campaign_->character_rules(), draft, {}));
            campaign_->award_experience(2700, "arcane-ui");
            for (unsigned n = 0; n < 2; ++n)
            {
                campaign_->advance(rest_member_, campaign_->default_advancement(rest_member_));
            }
            auto state = campaign_->checkpoint();
            for (auto &member : state.roster)
            {
                if (member.id == rest_member_)
                {
                    member.vitals.resources = presentation::srd_vitals(
                        member.character, {.slots = 2, .slots2 = 1, .hit_dice = 3});
                }
            }
            campaign_->restore(std::move(state));
            start_camp_check_session("arcane UI camp");
            open_actions();
            auto *kind = &presentation::required_node<OptionButton>(*w, "Kind");
            kind->select(0);
            kind->emit_signal("item_selected", 0);
            check(!presentation::required_node<Button>(*w, "Recover").is_visible(),
                  "Arcane Recovery is unavailable before completing the rest");
            presentation::required_node<Button>(*w, "Start").emit_signal("pressed");
            check(w->is_visible() &&
                      presentation::required_node<OptionButton>(*w, "RecoveryChoice")
                              .get_item_count() == 3 &&
                      !presentation::required_node<Button>(*w, "Recover").is_disabled(),
                  "Completed Short Rest offers exactly the three legal Wizard allocations");
            const auto saved = opengold::encode_campaign(*campaign_, nullptr, "arcane-ui");
            campaign_->restore(decode_under_party_rules(saved, *campaign_, "arcane-ui").party);
            refresh_rest();
            check(
                presentation::required_node<OptionButton>(*w, "RecoveryChoice").get_item_count() ==
                    3,
                "Reload preserves unused recovery eligibility");
        }
        else if (rest_check_stage_ == 68)
        {
            w->emit_signal("window_input", presentation::key_event(Key::KEY_ESCAPE, true));
            check(!campaign_->state().short_rest && !w->is_visible(),
                  "Escape closes an unused recovery opportunity");
            for (const auto &pool : campaign_->recovery_info(rest_member_).resources)
            {
                if (pool.id == "arcane_recovery")
                {
                    check(pool.remaining == 1, "Declining recovery preserves its use");
                }
            }
            open_actions();
            presentation::required_node<Button>(*w, "Start").emit_signal("pressed");
            check(
                presentation::required_node<OptionButton>(*w, "RecoveryChoice").get_item_count() ==
                    3,
                "A later Short Rest can use the preserved feature");
        }
        else if (rest_check_stage_ == 72)
        {
            auto *choices = &presentation::required_node<OptionButton>(*w, "RecoveryChoice");
            choices->grab_focus();
            presentation::tap_key(*w, Key::KEY_SPACE);
        }
        else if (rest_check_stage_ == 74)
        {
            auto *popup =
                presentation::required_node<OptionButton>(*w, "RecoveryChoice").get_popup();
            check(popup->is_visible(), "Keyboard opens the recovery dropdown");
            popup->set_focused_item(0);
            for (auto code : {Key::KEY_DOWN, Key::KEY_DOWN, Key::KEY_ENTER})
            {
                presentation::tap_key(*get_viewport(), code);
            }
        }
        else if (rest_check_stage_ == 76)
        {
            auto *choices = &presentation::required_node<OptionButton>(*w, "RecoveryChoice");
            check(String(choices->get_selected_metadata()) == "arcane_recovery:0:1",
                  ("Keyboard selects a level-two slot; selected index " +
                   std::to_string(choices->get_selected()))
                      .c_str());
            presentation::required_node<Button>(*w, "Recover").grab_focus();
            presentation::tap_key(*w, Key::KEY_SPACE);
            const auto info = campaign_->recovery_info(rest_member_);
            for (const auto &pool : info.resources)
            {
                if (pool.id == "arcane_recovery")
                {
                    check(pool.remaining == 0, "Keyboard recovery consumes the feature use");
                }
                if (pool.id == "spell_slot:2")
                {
                    check(pool.remaining == 2,
                          "Keyboard recovery restores the selected spell slot");
                }
                if (pool.id == "spell_slot:1")
                {
                    check(pool.remaining == 2, "Unselected slot pool is unchanged");
                }
            }
            check(choices->is_disabled() &&
                      presentation::required_node<Button>(*w, "Recover").is_disabled() &&
                      !presentation::required_node<Label>(*w, "Result").get_text().is_empty(),
                  "Used recovery disables controls and displays the result");
            const auto saved = opengold::encode_campaign(*campaign_, nullptr, "arcane-ui");
            campaign_->restore(decode_under_party_rules(saved, *campaign_, "arcane-ui").party);
            refresh_rest();
            presentation::required_node<Button>(*w, "Recover").emit_signal("pressed");
            check(opengold::encode_campaign(*campaign_, nullptr, "arcane-ui") == saved,
                  "Reload and duplicate activation cannot refresh or spend recovery again");
        }
        else if (rest_check_stage_ == 84)
        {
            presentation::required_node<Button>(*w, "Finish").emit_signal("pressed");
            open_actions();
            presentation::required_node<Button>(*w, "Start").emit_signal("pressed");
            check(presentation::required_node<Button>(*w, "Recover").is_disabled(),
                  "A second Short Rest does not refresh Arcane Recovery");
            auto *members = &presentation::required_node<ItemList>(*w, "Members");
            members->select(0);
            members->emit_signal("item_selected", 0);
            check(!presentation::required_node<Button>(*w, "Recover").is_visible(),
                  "Non-Wizard selection hides the recovery row");
            presentation::required_node<Button>(*w, "Finish").emit_signal("pressed");
        }
        else if (rest_check_stage_ == 88)
        {
            auto draft = campaign_->member(rest_member_).character.creation_data();
            draft.name = "Second Wizard";
            // The selected non-Wizard from the previous check is not the recovery owner.
            for (const auto &member : campaign_->state().roster)
            {
                if (campaign_->rule_module()
                        .spell_access(member.character.sheet())
                        .spellbook_choices)
                {
                    draft = member.character.creation_data();
                    break;
                }
            }
            draft.name = "Second Wizard";
            campaign_->add_pc(opengold::Character(*campaign_->character_rules(), draft, {}));
            open_actions();
            presentation::required_node<OptionButton>(*w, "Kind").select(1);
            presentation::required_node<OptionButton>(*w, "Kind").emit_signal("item_selected", 1);
            presentation::required_node<Button>(*w, "Start").emit_signal("pressed");
            auto *spell = &presentation::required_node<Window>(*this, "RestSpells");
            check(spell->is_visible() && campaign_->state().spell_rest &&
                      campaign_->state().spell_rest->members.size() == 2,
                  "Completed Long Rest presents each eligible Wizard");
            const auto bytes = opengold::encode_campaign(*campaign_, nullptr, "spell-rest-ui");
            campaign_->restore(decode_under_party_rules(bytes, *campaign_, "spell-rest-ui").party);
            refresh_rest();
            auto *replace = &presentation::required_node<OptionButton>(*spell, "Replace");
            replace->select(1);
            replace->emit_signal("item_selected", 1);
            auto *with = &presentation::required_node<OptionButton>(*spell, "With");
            for (int i = 0; i < with->get_item_count(); ++i)
            {
                if (String(with->get_item_metadata(i)) == "ray_of_frost")
                {
                    with->select(i);
                    with->emit_signal("item_selected", i);
                    break;
                }
            }
            check(!presentation::required_node<Button>(*spell, "Apply").is_disabled(),
                  "Preparation and one replacement are valid after reload");
        }
        else if (rest_check_stage_ == 100)
        {
            auto *spell = &presentation::required_node<Window>(*this, "RestSpells");
            const auto id = rest_spell_member_;
            const auto expected = campaign_->preview_spell_choices(id, rest_spell_choice_);
            presentation::required_node<Button>(*spell, "Apply").grab_focus();
            presentation::tap_key(*spell, Key::KEY_SPACE);
            check(campaign_->member(id).character.sheet().grants ==
                          expected.character.sheet().grants &&
                      campaign_->member(id).vitals == expected.vitals,
                  "Keyboard commits only approved spell changes");
            check(campaign_->state().spell_rest &&
                      campaign_->state().spell_rest->members.size() == 1 &&
                      rest_spell_member_ != id && spell->is_visible(),
                  "Next Wizard receives a separate once-only choice");
        }
        else if (rest_check_stage_ == 104)
        {
            auto *spell = &presentation::required_node<Window>(*this, "RestSpells");
            const auto id = rest_spell_member_;
            const auto before = campaign_->member(id).character.sheet().grants;
            spell->emit_signal("window_input", presentation::key_event(Key::KEY_ESCAPE, true));
            check(!spell->is_visible() && !campaign_->state().spell_rest &&
                      campaign_->member(id).character.sheet().grants == before,
                  "Escape keeps current spells and releases exploration after the last Wizard");
        }
        else if (rest_check_stage_ == 108)
        {
            auto draft = campaign_->member(rest_member_).character.creation_data();
            draft.name = "Rest Cleric";
            draft.character_class = "cleric";
            draft.background = "sage";
            draft.training = {{"class:cleric", {"medicine", "persuasion"}},
                              {"class:cleric:divine_order", {"protector"}}};
            draft.cantrips = std::vector<std::string>{"sacred_flame"};
            draft.spells = opengold::rules::SpellChoices{
                {},
                std::vector<std::string>{"cure_wounds", "healing_word", "inflict_wounds",
                                         "shield_of_faith"},
                {},
                {}};
            const auto id =
                campaign_->add_pc(opengold::Character(*campaign_->character_rules(), draft, {}));
            open_actions();
            presentation::required_node<OptionButton>(*w, "Kind").select(1);
            presentation::required_node<OptionButton>(*w, "Kind").emit_signal("item_selected", 1);
            presentation::required_node<Button>(*w, "Start").emit_signal("pressed");
            auto *spell = &presentation::required_node<Window>(*this, "RestSpells");
            check(spell->is_visible() && rest_spell_member_ == id &&
                      spell->get_title() == i18n::text(N_("Prepared spells")) &&
                      !presentation::required_node<Control>(*spell, "Replace").is_visible() &&
                      !presentation::required_node<Button>(*spell, "Apply").is_disabled(),
                  "A Cleric's Long Rest window prepares from the class list without replacement");
            presentation::required_node<Button>(*spell, "Apply").emit_signal("pressed");
            check(!spell->is_visible() && !campaign_->state().spell_rest,
                  "Applying the Cleric's preparation closes the window");

            // Cast / Use: the Cleric heals a wounded member before resting.
            auto state = campaign_->checkpoint();
            const auto patient = state.slots.front();
            for (auto &m : state.roster)
            {
                if (m.id == patient)
                {
                    m.vitals.hit_points = 1;
                }
            }
            campaign_->restore(std::move(state));
            rest_member_ = id;
            open_actions();
            auto *action = &presentation::required_node<OptionButton>(*w, "UseAction");
            auto *target = &presentation::required_node<OptionButton>(*w, "UseTarget");
            check(action->is_visible() && action->get_item_count() >= 2 &&
                      action->get_item_text(0) == i18n::text(N_("Cure Wounds")) &&
                      target->get_item_count() ==
                          static_cast<int>(
                              campaign_->rest_info(opengold::RestKind::long_rest).size()) &&
                      !presentation::required_node<Control>(*w, "RecoveryLabel").is_visible(),
                  "The Cleric's Cast / Use row offers its healing spells");
            for (int n = 0; n < target->get_item_count(); ++n)
            {
                if (static_cast<int64_t>(target->get_item_metadata(n)) ==
                    static_cast<int64_t>(patient))
                {
                    target->select(n);
                }
            }
            presentation::required_node<Button>(*w, "Use").emit_signal("pressed");
            check(campaign_->member(patient).vitals.hit_points > 1 &&
                      presentation::required_node<Label>(*w, "Result")
                          .get_text()
                          .contains(i18n::text(N_("HP restored:"))),
                  "Use casts Cure Wounds on the chosen member");
            rest_member_ = patient;
            refresh_rest();
            const auto &patient_class =
                campaign_->member(patient).character.creation_data().character_class;
            check(patient_class == "cleric" || patient_class == "paladin" ||
                      !presentation::required_node<Button>(*w, "Use").is_visible(),
                  "A member with nothing to use has no Cast / Use row");

            // Writing a scroll: offered once the Cleric carries Magic Ink.
            auto inked = campaign_->checkpoint();
            for (auto &m : inked.roster)
            {
                if (m.id == id)
                {
                    (void)m.character.add_item(
                        {.definition_id = "magic_ink", .name = "Bottle of Magic Ink"});
                }
            }
            campaign_->restore(std::move(inked));
            rest_member_ = id;
            refresh_rest();
            int writing = -1;
            for (int n = 0; n < action->get_item_count(); ++n)
            {
                writing =
                    action->get_item_metadata(n) == Variant("write:cure_wounds") ? n : writing;
            }
            check(writing >= 0, "The Cast / Use row offers a scroll of Cure Wounds");
            action->select(writing);
            action->emit_signal("item_selected", writing);
            check(!target->is_visible(), "Writing a scroll chooses no member");
            presentation::required_node<Button>(*w, "Use").emit_signal("pressed");
            const auto items = campaign_->member(id).character.inventory().items();
            check(std::any_of(items.begin(), items.end(),
                              [](const auto &item)
                              {
                                  return item.definition_id == "scroll:divine:cure_wounds";
                              }) &&
                      presentation::required_node<Label>(*w, "Result")
                          .get_text()
                          .contains(i18n::text(N_("Cure Wounds"))),
                  "Use writes the scroll and reports it");
            w->hide();
            UtilityFunctions::print(
                "Godot rest controls passed: existing recovery, Arcane Recovery, Wizard preparation/replacement, sequential Wizards, Cleric preparation, Cast / Use, scroll writing, keyboard, limits and save continuation.");
            get_tree()->quit();
        }
        if (rest_check_stage_ == 10 || rest_check_stage_ == 22 || rest_check_stage_ == 34 ||
            rest_check_stage_ == 70 || rest_check_stage_ == 80 || rest_check_stage_ == 94)
        {
            for (const auto &arg : OS::get_singleton()->get_cmdline_user_args())
            {
                if (String(arg).begins_with("--rest-captures="))
                {
                    const auto directory = String(arg).trim_prefix("--rest-captures=");
                    std::filesystem::create_directories(presentation::path_from_godot(directory));
                    const auto image = get_viewport()->get_texture()->get_image();
                    check(image.is_valid() &&
                              image->save_png(directory.path_join(
                                  String::num_int64(rest_check_stage_) + ".png")) == OK,
                          "Rest screenshot saved");
                }
            }
        }
        ++rest_check_stage_;
    }
    catch (const std::exception &e)
    {
        UtilityFunctions::printerr("Rest control check failed: ", String::utf8(e.what()));
        get_tree()->quit(1);
    }
}

void RolfTourView::refresh_rest_spells()
{
    auto *w = &presentation::required_node<Window>(*this, "RestSpells");
    if (campaign_ && !campaign_->in_combat())
    {
        campaign_->apply_available_spell_plans();
    }
    if (!campaign_ || !campaign_->state().spell_rest || campaign_->in_combat())
    {
        w->hide();
        rest_spell_member_ = 0;
        return;
    }
    const auto id = campaign_->state().spell_rest->members.front();
    const auto &sheet = campaign_->member(id).character.sheet();
    const auto options = campaign_->spell_choice_options(id);
    if (rest_spell_member_ != id)
    {
        rest_spell_member_ = id;
        rest_spell_choice_ = {};
        rest_spell_choice_.prepared = sheet.prepared_spells;
    }
    presentation::required_node<Label>(*w, "Title")
        .set_text(presentation::training_string(sheet.name) + " / " +
                  i18n::text(campaign_->state().spells_after_short_rest ? N_("Short Rest")
                                                                        : N_("Long Rest")));
    // A multiclass character's sections list its classes' spells (MULTI-1).
    auto preparation = options.preparation;
    for (const auto &section : options.class_preparation)
    {
        preparation.insert(preparation.end(), section.preparation.begin(),
                           section.preparation.end());
    }
    presentation::spell_known(*w, campaign_->rule_module().spell_access(sheet), preparation);
    // Clerics replace cantrips on gaining a level, not at a Long Rest.
    for (const char *name : {"ReplaceLabel", "WithLabel", "Replace", "With"})
    {
        presentation::required_node<Control>(*w, name).set_visible(!options.replaceable.empty());
    }
    presentation::refresh_spell_groups(
        presentation::required_node<VBoxContainer>(*w, "Choices/Rows"), options, rest_spell_choice_,
        presentation::guarded(this, &RolfTourView::rest_spell_toggled));
    for (bool replacing : {true, false})
    {
        auto *dropdown =
            &presentation::required_node<OptionButton>(*w, replacing ? "Replace" : "With");
        dropdown->clear();
        dropdown->add_item(i18n::text(N_("Keep current")));
        dropdown->set_item_metadata(0, String());
        const auto &list = replacing ? options.replaceable : options.replacements;
        const auto &selected =
            replacing ? rest_spell_choice_.replace_cantrip : rest_spell_choice_.replacement;
        for (const auto &option : list)
        {
            const int index = dropdown->get_item_count();
            dropdown->add_item(i18n::text(option.label));
            dropdown->set_item_metadata(index, presentation::training_string(option.id));
            if (selected == option.id)
            {
                dropdown->select(index);
            }
        }
        dropdown->set_disabled(!options.may_replace || list.empty());
    }
    try
    {
        (void)campaign_->preview_spell_choices(id, rest_spell_choice_);
        presentation::required_node<Button>(*w, "Apply").set_disabled(false);
        presentation::required_node<Label>(*w, "Error").set_text({});
    }
    catch (const std::exception &e)
    {
        presentation::required_node<Button>(*w, "Apply").set_disabled(true);
        presentation::required_node<Label>(*w, "Error").set_text(i18n::text(e.what()));
    }
    if (!w->is_visible() && !rest_save_open_ && is_visible_in_tree())
    {
        presentation::required_node<Window>(*this, "RestDialog").hide();
        w->popup_centered();
        presentation::required_node<Button>(*w, "Cancel").grab_focus();
    }
}

void RolfTourView::rest_spell_toggled(bool selected, const String &group, const String &option)
{
    presentation::toggle_spell(rest_spell_choice_, {.group = group.utf8().get_data(),
                                                    .option = option.utf8().get_data(),
                                                    .selected = selected});
    refresh_rest_spells();
}

void RolfTourView::rest_spell_replaced(std::int64_t)
{
    auto *w = &presentation::required_node<Window>(*this, "RestSpells");
    const String old =
        presentation::required_node<OptionButton>(*w, "Replace").get_selected_metadata();
    const String next =
        presentation::required_node<OptionButton>(*w, "With").get_selected_metadata();
    rest_spell_choice_.replace_cantrip = old.utf8().get_data();
    rest_spell_choice_.replacement = next.utf8().get_data();
    refresh_rest_spells();
}

void RolfTourView::rest_spell_apply()
{
    try
    {
        campaign_->choose_spells(rest_spell_member_, rest_spell_choice_);
        rest_spell_member_ = 0;
        refresh();
    }
    catch (const std::exception &e)
    {
        presentation::required_node<Label>(*this, "RestSpells/Error")
            .set_text(i18n::text(e.what()));
    }
}

void RolfTourView::rest_spell_keep()
{
    try
    {
        if (rest_spell_member_)
        {
            campaign_->keep_rest_spells(rest_spell_member_);
        }
        rest_spell_member_ = 0;
        refresh();
    }
    catch (const std::exception &e)
    {
        presentation::required_node<Label>(*this, "RestSpells/Error")
            .set_text(i18n::text(e.what()));
    }
}

void RolfTourView::rest_spell_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        presentation::required_node<Window>(*this, "RestSpells").set_input_as_handled();
        rest_spell_keep();
    }
}

void RolfTourView::refresh_rest_training()
{
    auto *w = &presentation::required_node<Window>(*this, "RestTraining");
    if (!campaign_ || campaign_->in_combat() || campaign_->state().spell_rest ||
        !campaign_->state().training_rest)
    {
        w->hide();
        rest_training_member_ = 0;
        return;
    }
    const auto &rest = *campaign_->state().training_rest;
    const auto id = rest.members.front();
    const auto &sheet = campaign_->member(id).character.sheet();
    const auto options = rest_training_choices(id);
    if (options.empty())
    {
        throw std::runtime_error("Missing rest training options");
    }
    if (rest_training_member_ != id || rest_training_ticket_ != rest.ticket)
    {
        rest_training_member_ = id;
        rest_training_ticket_ = rest.ticket;
        rest_training_choice_.clear();
        for (const auto &choice : options)
        {
            rest_training_choice_.insert(rest_training_choice_.end(), choice.selected.begin(),
                                         choice.selected.end());
        }
    }
    String labels;
    for (const auto &choice : options)
    {
        labels += (labels.is_empty() ? String() : String(", ")) + i18n::text(choice.group.label);
    }
    w->set_title(labels);
    presentation::required_node<Label>(*w, "Title")
        .set_text(presentation::training_string(sheet.name) + " / " + labels);
    presentation::refresh_training_replacement(
        *w, std::span<const opengold::rules::TrainingReplacementOptions>(options),
        rest_training_choice_, presentation::guarded(this, &RolfTourView::rest_training_toggled));
    try
    {
        (void)campaign_->preview_rest_training(rest.ticket, id, rest_training_choice_);
        presentation::required_node<Button>(*w, "Apply").set_disabled(false);
        presentation::required_node<Label>(*w, "Error").set_text({});
    }
    catch (const std::exception &e)
    {
        presentation::required_node<Button>(*w, "Apply").set_disabled(true);
        presentation::required_node<Label>(*w, "Error").set_text(i18n::text(e.what()));
    }
    presentation::required_node<Button>(*w, "Save").set_visible(embedded_party_ && session_);
    presentation::required_node<Button>(*w, "Save")
        .set_disabled(!session_ || !session_->can_leave());
    if (!w->is_visible() && !rest_save_open_ && is_visible_in_tree())
    {
        presentation::required_node<Window>(*this, "RestDialog").hide();
        w->popup_centered();
        presentation::required_node<Button>(*w, "Cancel").grab_focus();
    }
}

std::vector<opengold::rules::TrainingReplacementOptions>
RolfTourView::rest_training_choices(opengold::MemberId id) const
{
    return campaign_->rule_module().rest_training_options(
        campaign_->member(id).character.sheet(), campaign_->state().training_after_short_rest
                                                     ? opengold::RestKind::short_rest
                                                     : opengold::RestKind::long_rest);
}

void RolfTourView::rest_training_toggled(bool selected, const String &option)
{
    const std::string id = option.utf8().get_data();
    // A single pick works like radio buttons: choosing one drops the other, and
    // the chosen one cannot be cleared.
    for (const auto &choice : rest_training_choices(rest_training_member_))
    {
        const auto &options = choice.group.options;
        if (choice.group.count != 1 || std::none_of(options.begin(), options.end(),
                                                    [&](const auto &o)
                                                    {
                                                        return o.id == id;
                                                    }))
        {
            continue;
        }
        if (selected)
        {
            std::erase_if(rest_training_choice_,
                          [&](const auto &picked)
                          {
                              return std::any_of(options.begin(), options.end(),
                                                 [&](const auto &o)
                                                 {
                                                     return o.id == picked;
                                                 });
                          });
        }
        else
        {
            refresh_rest_training();
            return;
        }
    }
    if (selected)
    {
        if (std::find(rest_training_choice_.begin(), rest_training_choice_.end(), id) ==
            rest_training_choice_.end())
        {
            rest_training_choice_.push_back(id);
        }
    }
    else
    {
        std::erase(rest_training_choice_, id);
    }
    refresh_rest_training();
}

void RolfTourView::rest_training_apply()
{
    try
    {
        campaign_->replace_rest_training(rest_training_ticket_, rest_training_member_,
                                         rest_training_choice_);
        rest_training_member_ = 0;
        refresh();
    }
    catch (const std::exception &e)
    {
        presentation::required_node<Label>(*this, "RestTraining/Error")
            .set_text(i18n::text(e.what()));
    }
}

void RolfTourView::rest_training_keep()
{
    try
    {
        if (rest_training_member_)
        {
            campaign_->keep_rest_training(rest_training_ticket_, rest_training_member_);
        }
        rest_training_member_ = 0;
        refresh();
    }
    catch (const std::exception &e)
    {
        presentation::required_node<Label>(*this, "RestTraining/Error")
            .set_text(i18n::text(e.what()));
    }
}

void RolfTourView::rest_training_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        presentation::required_node<Window>(*this, "RestTraining").set_input_as_handled();
        rest_training_keep();
    }
}
