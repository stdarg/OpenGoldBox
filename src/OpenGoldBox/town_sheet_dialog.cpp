#include "town_sheet_dialog.h"
#include "application_settings.h"
#include "combat_view.h"
#include "game_lifecycle.h"
#include "game_resources.h"
#include "character_sheet_data.h"
#include "character_sheet_model.h"
#include "character_sheet_text.h"
#include "godot_nodes.h"
#include "guarded_handlers.h"
#include "inventory_label.h"
#include "localization.h"
#include "portrait_dialog.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/buck_rogers_upkeep.h"
#include "opengold/original_game.h"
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
    required_node<Button>(*this, "Inventory")
        .connect("pressed", presentation::guarded(this, &TownSheetDialog::open_inventory));
    required_node<Button>(*this, "ChangePortrait")
        .connect("pressed", presentation::guarded(this, &TownSheetDialog::change_portrait));
    required_node<Button>(*this, "LevelUp")
        .connect("pressed", presentation::guarded(this, &TownSheetDialog::level_up));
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

void TownSheetDialog::connect_advancement(AdvancementAllowed allowed, OpenAdvancement open)
{
    if (!allowed || !open)
    {
        throw std::logic_error("The town sheet's Level up needs a rule and a way to open");
    }
    advancement_allowed_ = std::move(allowed);
    open_advancement_ = std::move(open);
}

void TownSheetDialog::connect_inventory(OpenInventory open)
{
    open_inventory_ = std::move(open);
}

void TownSheetDialog::open_inventory()
{
    if (!member_)
    {
        return;
    }
    if (read_only_)
    {
        if (auto *combat =
                Object::cast_to<CombatView>(get_parent()->get_node_or_null("CampaignCombat")))
        {
            show_combat_inventory(*this, *combat, member_);
        }
        return;
    }
    if (open_inventory_ && open_inventory_(member_))
    {
        hide();
    }
}

Window *TownSheetDialog::view_inventory(CombatView &combat, std::int64_t slot)
{
    const auto &slots = campaign_().state().slots;
    if (slot < 0 || static_cast<std::size_t>(slot) >= slots.size() || !slots[slot])
    {
        return nullptr;
    }
    return &show_combat_inventory(combat, combat, slots[slot]);
}

Window &TownSheetDialog::show_combat_inventory(Node &parent, CombatView &combat,
                                               opengold::MemberId member)
{
    if (!parent.has_node("CombatInventory"))
    {
        auto inventory = presentation::instantiate_scene("res://scenes/party_inventory.tscn");
        inventory->set_name("CombatInventory");
        presentation::attach_child(parent, std::move(inventory));
        required_node<Window>(parent, "CombatInventory")
            .connect("combat_action_requested",
                     presentation::guarded(this, &TownSheetDialog::combat_inventory_action)
                         .bind(&parent == this));
    }
    auto &inventory = required_node<Window>(parent, "CombatInventory");
    refresh_combat_inventory(inventory, combat, member);
    inventory.call("open_inventory");
    return inventory;
}

void TownSheetDialog::refresh_combat_inventory(Window &inventory, const CombatView &combat,
                                               opengold::MemberId member_id)
{
    const auto &campaign = campaign_();
    const auto &member = campaign.member(member_id);
    const auto state = combat.inventory_state(member_id);
    const auto commands = combat.inventory_commands(member_id);
    Array items;
    const auto append_item = [&](std::int64_t id, const String &label, bool readied)
    {
        Dictionary line;
        line["id"] = id;
        line["name"] = label;
        line["status"] = i18n::text(readied ? N_("Equipped") : N_("Carried"));
        line["readied"] = readied;
        line["reason"] = String();
        Array uses;
        for (std::size_t index = 0; index < commands.size(); ++index)
        {
            const auto &command = commands[index];
            if (command.inventory_id != static_cast<std::uint64_t>(id))
            {
                continue;
            }
            if (command.verb == "ready" || command.verb == "unready" ||
                command.verb == "weapon_select" || command.verb == "doff_shield")
            {
                line["ready_command"] = static_cast<std::int64_t>(index);
                if (command.verb == "weapon_select")
                {
                    line["equip_label"] = i18n::text(N_("Equip selected"));
                }
                else if (command.verb == "doff_shield")
                {
                    line["equip_label"] = i18n::text(N_("Unequip selected"));
                }
            }
            else
            {
                Dictionary use;
                use["index"] = static_cast<std::int64_t>(index);
                use["label"] = i18n::text(command.label);
                uses.push_back(use);
            }
        }
        line["uses"] = uses;
        items.push_back(line);
    };
    if (const auto record = opengold::original::buck_rogers_record_of(
            state ? std::string_view(state->persistent.resources)
                  : campaign.game_record(member_id)))
    {
        const auto files = game_rules_files(application_settings(*this));
        const auto &stock = buck_rogers_stock(files);
        for (std::size_t index = 0; index < record->items.size(); ++index)
        {
            const auto &item = record->items[index];
            auto label = i18n::text(opengold::buck_rogers_item_name(item, stock.item_words));
            if (item.quantity > 1)
            {
                label += " ×" + String::num_int64(item.quantity);
            }
            append_item(static_cast<std::int64_t>(index + 1), label,
                        (item.flags & opengold::buck_rogers::Item::readied) != 0);
        }
    }
    else if (!state || !state->equipment_destroyed)
    {
        const auto &readied =
            state && state->readied_items ? *state->readied_items : member.equipped;
        for (const auto &item : member.character.inventory().items())
        {
            const bool spent =
                state && std::ranges::any_of(state->item_uses_left,
                                             [&](const auto &use)
                                             {
                                                 return use.first == item.id && use.second == 0;
                                             });
            if (!spent)
            {
                append_item(static_cast<std::int64_t>(item.id), inventory_label(member, item),
                            std::ranges::find(readied, item.id) != readied.end());
            }
        }
    }
    inventory.call("show_inventory", static_cast<std::int64_t>(member_id),
                   i18n::format(N_("{name} · Inventory"),
                                {{"name", String::utf8(member.character.sheet().name.c_str())}}),
                   items, Dictionary(), true);
}

void TownSheetDialog::combat_inventory_action(std::int64_t member, std::int64_t item,
                                              std::int64_t index, bool from_record)
{
    auto *combat = Object::cast_to<CombatView>(get_parent()->get_node_or_null("CampaignCombat"));
    if (!combat || member <= 0 || index < 0)
    {
        return;
    }
    const auto id = static_cast<opengold::MemberId>(member);
    const auto commands = combat->inventory_commands(id);
    if (static_cast<std::size_t>(index) >= commands.size() ||
        commands[index].inventory_id != static_cast<std::uint64_t>(item))
    {
        return;
    }
    auto &inventory = required_node<Window>(from_record ? static_cast<Node &>(*this) : *combat,
                                            "CombatInventory");
    const auto &command = commands[index];
    if (command.verb == "ready" || command.verb == "unready" || command.verb == "weapon_select" ||
        command.verb == "doff_shield")
    {
        combat->use_inventory_command(command);
        refresh_combat_inventory(inventory, *combat, id);
    }
    else
    {
        inventory.call("close");
        if (from_record)
        {
            close();
        }
        combat->use_inventory_command(command);
    }
}

void TownSheetDialog::forget_portraits()
{
    if (!portraits_)
    {
        return;
    }

    // Read again in place: the portrait dialog keeps a pointer to them.
    portraits_ = PortraitCatalog::load(application_settings(*this));
    required_node<PortraitDialog>(*this, "PortraitDialog").catalog_reloaded();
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
                                  set_input_as_handled();
                                  close();
                              });
}

void TownSheetDialog::show_member(std::int64_t slot)
{
    open_member(slot, false);
}

void TownSheetDialog::view_member(std::int64_t slot)
{
    open_member(slot, true);
}

void TownSheetDialog::open_member(std::int64_t slot, bool read_only)
{
    const auto &campaign = campaign_();
    if (slot < 0 || slot >= 8 || !campaign.state().slots[slot])
    {
        return;
    }
    member_ = campaign.state().slots[slot];
    read_only_ = read_only;
    if (const auto *parent = get_parent())
    {
        const auto *focused = parent->get_viewport()->gui_get_focus_owner();
        opener_ = focused ? ObjectID(focused->get_instance_id()) : ObjectID();
    }
    show_sheet();
    present();
}

void TownSheetDialog::present()
{
    // The character sheet is a page over the whole view, Close under it with
    // the keyboard; the text sheets stay dialogs.
    if (has_character_sheet(campaign_()) && view_size_ != Vector2())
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

// The level-up window and this sheet are both exclusive over the view, so the
// sheet steps aside while the window is open.
void TownSheetDialog::level_up()
{
    if (!member_ || read_only_ || !advancement_allowed_ || !advancement_allowed_(member_))
    {
        return;
    }
    hide();
    open_advancement_(member_,
                      [this]
                      {
                          return_from_level_up();
                      });
}

void TownSheetDialog::return_from_level_up()
{
    show_sheet();
    present();
    auto &level_up = required_node<Button>(*this, "LevelUp");
    if (level_up.is_visible())
    {
        level_up.grab_focus();
        return;
    }
    required_node<Button>(*this, "Close").grab_focus();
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
    const auto native =
        opengold::is_buck_rogers(opengold::original::game_of(campaign.identity()))
            ? opengold::original::buck_rogers_record_of(campaign.game_record(member_))
            : std::nullopt;
    const bool inventory_dialog = read_only_ || (!native && static_cast<bool>(open_inventory_));
    auto &text = required_node<RichTextLabel>(*this, "Text");
    auto &sheet = required_node<Control>(*this, "Sheet");
    text.set_visible(!character_sheet);
    sheet.set_visible(character_sheet);
    sheet.set("show_inventory", !inventory_dialog);
    auto &layout = required_node<Node>(*this, "WindowLayout");
    layout.set("layout_kind", character_sheet ? "full_view" : "sheet");
    set_flag(FLAG_BORDERLESS, character_sheet);
    if (view_size_ != Vector2())
    {
        layout.call("fit", Vector2i(view_size_));
    }
    if (character_sheet)
    {
        auto contents = presentation::character_sheet::member_sheet(campaign, m);
        if (read_only_)
        {
            // Nothing on this sheet changes, so no item says why it cannot.
            contents.inventory.changeable = false;
            for (auto &line : contents.inventory.lines)
            {
                line.refusal = {};
            }
        }
        auto data = presentation::character_sheet_data(contents, portrait, combat_icon_(member_));
        if (!read_only_)
        {
            data["portrait_action"] = i18n::text(N_("Change portrait"));
        }
        // Settings switch auto-equip on; each member keeps its own strategy.
        if (settings::auto_equip() && !read_only_)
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
        const auto sections = presentation::sheet_sections(application_settings(*this), campaign, m,
                                                           !inventory_dialog);
        text.call("render_with_portrait", portrait, sections.beside_portrait,
                  sections.below_portrait);
    }
    auto &make_leader = required_node<Button>(*this, "MakeLeader");
    make_leader.set_visible(!read_only_);
    make_leader.set_disabled(m.id == campaign.leader());
    required_node<Button>(*this, "ChangePortrait").set_visible(!character_sheet && !read_only_);
    // The character sheet's members, under the original rules, gain levels
    // only at a training hall.
    required_node<Button>(*this, "LevelUp")
        .set_visible(!character_sheet && !read_only_ && advancement_allowed_ &&
                     advancement_allowed_(m.id));
    required_node<Button>(*this, "Inventory").set_visible(inventory_dialog);
    auto &gear = required_node<Button>(*this, "CrewGear");
    gear.set_visible(native && !native->items.empty() && !read_only_);
    gear.set_disabled(!native || !crew_menu_(member_, CrewAction::gear_available));
    auto &trade = required_node<Button>(*this, "TradeCredits");
    trade.set_visible(native && opengold::original::may_trade_gear(native->creature) &&
                      !read_only_);
    trade.set_disabled(!native || !crew_menu_(member_, CrewAction::trade_available));
    const bool auto_equip =
        !native && !inventory_dialog && !character_sheet && settings::auto_equip() && !read_only_;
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
