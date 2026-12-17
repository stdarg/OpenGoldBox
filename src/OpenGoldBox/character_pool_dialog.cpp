#include "godot_text.h"
#include "game_lifecycle.h"
#include "class_text.h"
#include "character_pool_dialog.h"
#include "character_sheet_data.h"
#include "party_room_text.h"
#include "character_sheet_model.h"
#include "character_sheet_text.h"
#include "godot_images.h"
#include "godot_nodes.h"
#include "guarded_handlers.h"
#include "localization.h"
#include "opengold/character_pool.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>
using namespace godot;
using namespace opengold;
using presentation::required_node;

namespace
{
using presentation::gs;
} // namespace

void CharacterPoolDialog::_ready()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  connect_controls();
                              });
}

void CharacterPoolDialog::connect_controls()
{
    required_node<ItemList>(*this, "List")
        .connect("item_selected", presentation::guarded(this, &CharacterPoolDialog::select));
    required_node<Button>(*this, "Add")
        .connect("pressed", presentation::guarded(this, &CharacterPoolDialog::add));
    required_node<Button>(*this, "Close")
        .connect("pressed", presentation::guarded(this, &CharacterPoolDialog::close));
    connect("close_requested", presentation::guarded(this, &CharacterPoolDialog::close));
}

void CharacterPoolDialog::connect_host(const por::CharacterArt &art, PortraitCatalog &portraits,
                                       CampaignAccess campaign, std::function<void()> member_added,
                                       FailureReport report)
{
    if (!campaign || !member_added || !report)
    {
        throw std::logic_error("The character pool needs its campaign, a follow-up and a report");
    }
    art_ = &art;
    portraits_ = &portraits;
    campaign_ = std::move(campaign);
    member_added_ = std::move(member_added);
    report_ = std::move(report);
}

void CharacterPoolDialog::report_failure(const std::exception &failure)
{
    report_(failure);
}

void CharacterPoolDialog::fit(Vector2 view_size)
{
    view_size_ = view_size;
    required_node<Node>(*this, "WindowLayout").call("fit", Vector2i(view_size));
}

void CharacterPoolDialog::_unhandled_input(const Ref<InputEvent> &event)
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

void CharacterPoolDialog::open()
{
    const auto &rules = campaign_().character_rules();
    // A loaded game brings its own copy of the rules: only other rules, or
    // another setting of them, make another pool.
    if (pool_.empty() || pool_rules_->identity() != rules->identity() ||
        pool_rules_->game_setting() != rules->game_setting())
    {
        pool_ = character_pool(*rules, *art_);
        pool_rules_ = rules;
        pool_index_ = 0;
        for (auto &c : pool_)
        {
            auto a = c.appearance();
            a.portrait = portraits_->recommended(c.creation_data());
            c.appearance(a);
        }
    }
    auto *list = &required_node<ItemList>(*this, "List");
    list->clear();
    for (const auto &character : pool_)
    {
        list->add_item(i18n::class_summary(character.sheet()) + " / " +
                       gs(character.sheet().name));
    }
    if (const auto *parent = get_parent())
    {
        const auto *focused = parent->get_viewport()->gui_get_focus_owner();
        opener_ = focused ? ObjectID(focused->get_instance_id()) : ObjectID();
    }
    list->select(pool_index_);
    select(pool_index_);
    // Not popup_centered: Godot clamps that to the physical screen, which can
    // be narrower than the stretched view the wide sheet is fitted to.
    move_to_center();
    popup();
    list->grab_focus();
}

void CharacterPoolDialog::mark_added(const CampaignParty &campaign)
{
    pool_added_.clear();
    for (unsigned i = 0; i < 48; ++i)
    {
        for (const auto &m : campaign.state().roster)
        {
            if (m.creation_source == "pool:v1:" + std::to_string(i))
            {
                pool_added_.push_back(i);
            }
        }
    }
}

void CharacterPoolDialog::select(std::int64_t index)
{
    if (index < 0 || static_cast<std::size_t>(index) >= pool_.size())
    {
        return;
    }
    pool_index_ = static_cast<unsigned>(index);
    const auto &character = pool_[pool_index_];
    for (unsigned i = 1; i < 3; ++i)
    {
        const auto source = art_->icon(character.appearance(),
                                       i == 2 ? por::IconPose::action : por::IconPose::ready);
        required_node<TextureRect>(*this, i == 1 ? "Ready" : "Action")
            .set_texture(presentation::image_texture(source));
    }
    show_character(character);
    const bool added =
        std::find(pool_added_.begin(), pool_added_.end(), pool_index_) != pool_added_.end();
    const bool full = !campaign_().has_room_for_player_character();
    required_node<Button>(*this, "Add").set_disabled(added || full);
    required_node<Label>(*this, "Status")
        .set_text(i18n::text(
            added ? N_("Already added. Use Rejoin party for a reserved member.")
            : full
                ? i18n::party_full_reason(campaign_())
                : N_("Starts with 3d6 x 10 gp to buy its gear. Preview portraits and both combat poses before adding.")));
}

void CharacterPoolDialog::show_character(const Character &character)
{
    const auto &rules = campaign_().rule_module();
    const bool character_sheet = presentation::has_character_sheet(
        rules, character, character.creation_data().rules_data);
    const auto portrait = portraits_->texture(character.appearance(), character.creation_data());
    auto &text = required_node<RichTextLabel>(*this, "Text");
    auto &portrait_beside_text = required_node<TextureRect>(*this, "Portrait");
    auto &sheet = required_node<Control>(*this, "Sheet");
    text.set_visible(!character_sheet);
    portrait_beside_text.set_visible(!character_sheet);
    sheet.set_visible(character_sheet);
    // The character sheet takes the view's width, as a party member's does.
    auto &layout = required_node<Node>(*this, "WindowLayout");
    const String kind = character_sheet ? "wide_sheet" : "sheet";
    if (String(layout.get("layout_kind")) != kind)
    {
        layout.set("layout_kind", kind);
        if (view_size_ != Vector2())
        {
            layout.call("fit", Vector2i(view_size_));
            if (is_visible())
            {
                move_to_center();
            }
        }
    }
    if (character_sheet)
    {
        sheet.call("present",
                   presentation::character_sheet_data(
                       presentation::character_sheet::character_sheet(rules, character), portrait,
                       required_node<TextureRect>(*this, "Ready").get_texture()));
    }
    else
    {
        text.call("render",
                  presentation::sheet_text(application_settings(*this), rules, character));
        portrait_beside_text.set_texture(portrait);
    }
    required_node<Node>(*this, "SheetLayout").call("arrange", character_sheet);
}

void CharacterPoolDialog::add()
{
    try
    {
        if (std::find(pool_added_.begin(), pool_added_.end(), pool_index_) != pool_added_.end())
        {
            return;
        }
        (void)add_pool_member(campaign_(), pool_.at(pool_index_), pool_index_);
        pool_added_.push_back(pool_index_);
        member_added_();
        select(pool_index_);
    }
    catch (const std::exception &e)
    {
        required_node<Label>(*this, "Status").set_text(i18n::text(e.what()));
    }
}

void CharacterPoolDialog::close()
{
    hide();
    if (auto *opener = Object::cast_to<Control>(ObjectDB::get_instance(opener_));
        opener && opener->is_visible_in_tree())
    {
        opener->grab_focus();
    }
}
