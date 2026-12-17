#include "town_sheet_dialog.h"
#include "application_settings.h"
#include "game_lifecycle.h"
#include "character_sheet_data.h"
#include "character_sheet_model.h"
#include "character_sheet_text.h"
#include "godot_nodes.h"
#include "guarded_handlers.h"
#include "localization.h"
#include "portrait_dialog.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_upkeep.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <algorithm>
#include <stdexcept>
#include <utility>
using namespace godot;
using presentation::required_node;

void TownSheetDialog::_ready()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  connect_controls();
                              });
}

void TownSheetDialog::connect_controls()
{
    required_node<Button>(*this, "CrewGear")
        .connect("pressed",
                 presentation::guarded(this, &TownSheetDialog::open_crew_menu).bind(false));
    required_node<Button>(*this, "TradeCredits")
        .connect("pressed",
                 presentation::guarded(this, &TownSheetDialog::open_crew_menu).bind(true));
    required_node<Button>(*this, "MakeLeader")
        .connect("pressed", presentation::guarded(this, &TownSheetDialog::make_leader));
    required_node<Button>(*this, "ChangePortrait")
        .connect("pressed", presentation::guarded(this, &TownSheetDialog::change_portrait));
    presentation::attach_child(*this, presentation::instantiate_control<PortraitDialog>(
                                          "res://scenes/portrait_dialog.tscn"));
    required_node<Button>(*this, "Close")
        .connect("pressed", presentation::guarded(this, &TownSheetDialog::close));
    // In the order of opengold::GearPreference.
    auto &preference = required_node<OptionButton>(*this, "GearPreference");
    preference.add_item(i18n::text(N_("Maximize defense")));
    preference.add_item(i18n::text(N_("Maximize damage")));
    preference.connect("item_selected",
                       presentation::guarded(this, &TownSheetDialog::gear_preference_selected));
    connect("close_requested", presentation::guarded(this, &TownSheetDialog::close));
    auto &sheet = required_node<Control>(*this, "Sheet");
    sheet.connect("item_activated", presentation::guarded(this, &TownSheetDialog::toggle_item));
    sheet.connect("portrait_activated",
                  presentation::guarded(this, &TownSheetDialog::change_portrait));
    sheet.connect("strategy_chosen",
                  presentation::guarded(this, &TownSheetDialog::gear_preference_selected));
}

void TownSheetDialog::connect_host(CampaignAccess campaign, std::function<void()> party_changed,
                                   FailureReport report, CrewMenu crew_menu,
                                   CombatIcon combat_icon)
{
    if (!campaign || !party_changed || !report || !crew_menu || !combat_icon)
    {
        throw std::logic_error("The town sheet needs its campaign, a follow-up and a report");
    }
    crew_menu_ = std::move(crew_menu);
    combat_icon_ = std::move(combat_icon);
    campaign_ = std::move(campaign);
    party_changed_ = std::move(party_changed);
    report_ = std::move(report);
}

void TownSheetDialog::forget_portraits()
{
    portraits_.reset();
}

void TownSheetDialog::report_failure(const std::exception &failure)
{
    report_(failure);
}

void TownSheetDialog::fit(Vector2 view_size)
{
    view_size_ = view_size;
    required_node<Node>(*this, "WindowLayout").call("fit", Vector2i(view_size));
}

bool TownSheetDialog::has_character_sheet(const opengold::CampaignParty &campaign) const
{
    return campaign.rule_module().sheet_display() != nullptr &&
           campaign.member(member_).character.sheet().original.has_value() &&
           !opengold::original::buck_rogers_record_of(campaign.game_record(member_));
}

void TownSheetDialog::_unhandled_input(const Ref<InputEvent> &event)
{
    if (!event->is_action_pressed("ui_cancel"))
    {
        return;
    }
    presentation::run_guarded(*this,
                              [&]
                              {
                                  if (required_node<Control>(*this, "Sheet").is_visible())
                                  {
                                      set_input_as_handled();
                                      close();
                                  }
                              });
}

void TownSheetDialog::show_member(std::int64_t slot)
{
    const auto &campaign = campaign_();
    if (slot < 0 || slot >= 8 || !campaign.state().slots[slot])
    {
        return;
    }
    member_ = campaign.state().slots[slot];
    if (const auto *parent = get_parent())
    {
        const auto *focused = parent->get_viewport()->gui_get_focus_owner();
        opener_ = focused ? ObjectID(focused->get_instance_id()) : ObjectID();
    }
    show_sheet();
    // The character sheet is a page over the whole view, Close under it with
    // the keyboard; the text sheets stay dialogs.
    if (has_character_sheet(campaign) && view_size_ != Vector2())
    {
        // Godot clamps popup(rect) to the physical screen, which can be narrower
        // than the stretched view; place and size the page first instead.
        set_position(Vector2i());
        set_size(Vector2i(view_size_));
        popup();
        required_node<Button>(*this, "Close").grab_focus();
        return;
    }
    popup_centered();
}

void TownSheetDialog::show_sheet(const presentation::ItemNotice &notice)
{
    const auto &campaign = campaign_();
    const auto &m = campaign.member(member_);
    if (!portraits_)
    {
        portraits_ = PortraitCatalog::load(application_settings(*this));
    }
    const auto portrait =
        portraits_->texture(m.character.appearance(), m.character.creation_data());
    const bool character_sheet = has_character_sheet(campaign);
    auto &text = required_node<RichTextLabel>(*this, "Text");
    auto &sheet = required_node<Control>(*this, "Sheet");
    text.set_visible(!character_sheet);
    sheet.set_visible(character_sheet);
    auto &layout = required_node<Node>(*this, "WindowLayout");
    layout.set("layout_kind", character_sheet ? "full_view" : "sheet");
    set_flag(FLAG_BORDERLESS, character_sheet);
    if (view_size_ != Vector2())
    {
        layout.call("fit", Vector2i(view_size_));
    }
    if (character_sheet)
    {
        auto data = presentation::character_sheet_data(
            presentation::character_sheet::member_sheet(campaign, m), portrait,
            combat_icon_(member_));
        data["portrait_action"] = i18n::text(N_("Change portrait"));
        // Settings switch auto-equip on; each member keeps its own strategy.
        if (settings::auto_equip())
        {
            presentation::offer_auto_equip(data, m.gear_preference);
        }
        presentation::show_item_notice(data, notice);
        // The same member again keeps the sheet's place and the keyboard's.
        const bool again = is_visible() && shown_ == member_;
        sheet.call(again ? "refresh" : "present", data);
        shown_ = member_;
    }
    else
    {
        const auto sections =
            presentation::sheet_sections(application_settings(*this), campaign, m);
        text.call("render_with_portrait", portrait, sections.beside_portrait,
                  sections.below_portrait);
    }
    // The character sheet has Close alone under it: its portrait is the way
    // to another, and the town's party list makes a leader.
    auto &make_leader = required_node<Button>(*this, "MakeLeader");
    make_leader.set_visible(!character_sheet);
    make_leader.set_disabled(m.id == campaign.leader());
    required_node<Button>(*this, "ChangePortrait").set_visible(!character_sheet);
    const auto native = opengold::original::buck_rogers_record_of(campaign.game_record(member_));
    auto &gear = required_node<Button>(*this, "CrewGear");
    gear.set_visible(native && !native->items.empty());
    gear.set_disabled(!native || !crew_menu_(member_, CrewAction::gear_available));
    auto &trade = required_node<Button>(*this, "TradeCredits");
    trade.set_visible(native && opengold::original::may_trade_gear(native->creature));
    trade.set_disabled(!native || !crew_menu_(member_, CrewAction::trade_available));
    const bool auto_equip = !native && !character_sheet && settings::auto_equip();
    required_node<Label>(*this, "GearPreferenceLabel").set_visible(auto_equip);
    auto &preference = required_node<OptionButton>(*this, "GearPreference");
    preference.set_visible(auto_equip);
    preference.select(static_cast<int>(m.gear_preference));
    required_node<Node>(*this, "SheetFooter").call("arrange", character_sheet);
}

void TownSheetDialog::open_crew_menu(bool trade_credits)
{
    if (crew_menu_(member_, trade_credits ? CrewAction::trade : CrewAction::gear))
    {
        hide();
    }
}
void TownSheetDialog::make_leader()
{
    if (!member_)
    {
        return;
    }
    campaign_().make_leader(member_);
    required_node<Button>(*this, "MakeLeader").set_disabled(true);
    party_changed_();
}

// Opens the member's portrait to change; each change redraws the sheet and
// the party.
void TownSheetDialog::change_portrait()
{
    if (!member_ || !portraits_)
    {
        return;
    }
    required_node<PortraitDialog>(*this, "PortraitDialog")
        .open(campaign_, member_, *portraits_,
              [this]
              {
                  show_sheet();
                  party_changed_();
              });
}

void TownSheetDialog::toggle_item(std::int64_t item)
{
    if (!member_)
    {
        return;
    }
    const auto notice = presentation::toggle_readied(campaign_(), member_,
                                                     static_cast<std::uint64_t>(item));
    show_sheet(notice);
    party_changed_();
}

void TownSheetDialog::gear_preference_selected(std::int64_t index)
{
    if (member_)
    {
        campaign_().set_gear_preference(member_, static_cast<opengold::GearPreference>(index));
    }
}

void TownSheetDialog::close()
{
    hide();
    if (auto *opener = Object::cast_to<Control>(ObjectDB::get_instance(opener_));
        opener && opener->is_visible_in_tree())
    {
        opener->grab_focus();
    }
}
