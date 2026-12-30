// The creation scene's in-game menu: Escape that nothing else used opens it
// over the party screen, the exploration screen or a fight.
#include "character_creation_view.h"
#include "game_rules.h"
#include "application_settings.h"
#include "combat_view.h"
#include "game_lifecycle.h"
#include "game_menu_view.h"
#include "godot_nodes.h"
#include "godot_text.h"
#include "guarded_handlers.h"
#include "rolf_tour_view.h"
#include "town_sheet_dialog.h"
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/window.hpp>

using namespace godot;
using namespace opengold;
using presentation::required_node;

void CharacterCreationView::attach_game_menu()
{
    refresh_autosave_settings();
    auto owned = presentation::instantiate_control<GameMenuView>("res://scenes/game_menu.tscn");
    auto *menu = owned.get();
    menu->set_name("GameMenu");
    menu->connect("save_requested",
                  presentation::guarded(this, &CharacterCreationView::open_saves));
    menu->connect("quick_save_requested",
                  presentation::guarded(this, &CharacterCreationView::quick_save));
    menu->connect("quick_load_requested",
                  presentation::guarded(this, &CharacterCreationView::quick_load));
    menu->connect("main_menu_requested",
                  presentation::guarded(this, &CharacterCreationView::party_button_pressed)
                      .bind(static_cast<int>(PartyAction::return_to_party)));
    menu->connect("closed", presentation::guarded(this, &CharacterCreationView::game_menu_closed));
    menu->connect("units_changed",
                  presentation::guarded(this, &CharacterCreationView::display_options_changed));
    menu->connect("adventure_clock_changed",
                  presentation::guarded(this, &CharacterCreationView::display_options_changed));
    menu->connect(
        "dialogue_history_size_changed",
        presentation::guarded(this, &CharacterCreationView::dialogue_history_size_changed));
    menu->connect("art_changed", presentation::guarded(this, &CharacterCreationView::art_changed));
    menu->connect("new_art_changed",
                  presentation::guarded(this, &CharacterCreationView::new_art_changed));
    menu->connect("volume_changed",
                  presentation::guarded(this, &CharacterCreationView::volume_changed));
    presentation::attach_child(*this, std::move(owned));
}

void CharacterCreationView::_unhandled_input(const Ref<InputEvent> &event)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  respond_to_unhandled_key(event);
                              });
}

// Escape opens the in-game menu, F5 quick saves and F9 quick loads, unless a
// dialog window open over the screen keeps the key for itself.
void CharacterCreationView::respond_to_unhandled_key(const Ref<InputEvent> &event)
{
    const Ref<InputEventKey> key = event;
    if (key.is_null() || !key->is_pressed() || key->is_echo())
    {
        return;
    }
    const auto keycode = key->get_keycode();
    if (keycode != Key::KEY_ESCAPE && keycode != Key::KEY_F5 && keycode != Key::KEY_F9)
    {
        return;
    }
    for (int i = 0; i < get_child_count(); ++i)
    {
        if (const auto *window = Object::cast_to<Window>(get_child(i));
            window && window->is_visible())
        {
            return;
        }
    }
    // The menu, open, has Quick save and Quick load of its own.
    if (keycode != Key::KEY_ESCAPE && required_node<GameMenuView>(*this, "GameMenu").is_open())
    {
        return;
    }
    get_viewport()->set_input_as_handled();
    switch (keycode)
    {
    case Key::KEY_F5:
        quick_save();
        break;
    case Key::KEY_F9:
        quick_load();
        break;
    default:
        open_game_menu();
        break;
    }
}

CharacterCreationView::PlayState CharacterCreationView::play_state() const
{
    const auto *combat = Object::cast_to<Control>(get_node_or_null("CampaignCombat"));
    // A ship fight's screen is a fight too.
    const auto *ship_fight = Object::cast_to<Control>(get_node_or_null("CampaignShipCombat"));
    const auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    const bool exploring = town && town->is_visible();
    return {.fighting = (combat && combat->is_visible()) || ship_fight ||
                        (campaign_ && campaign_->in_combat()),
            .exploring = exploring,
            .idle = !exploring || town->can_leave(),
            .checkpoint = !exploring || town->can_save()};
}

bool CharacterCreationView::can_save_campaign(bool require_member) const
{
    const auto play = play_state();
    return campaign_ && (!require_member || campaign_->selected()) && !play.fighting &&
           play.checkpoint && !campaign_defeated_ && !training_open_;
}

bool CharacterCreationView::may_load() const
{
    const auto play = play_state();
    // Defeat keeps its last frame visible after the fight has ended. During
    // exploration the same checkpoint rule covers the street and post-battle Loot.
    const bool defeated = campaign_defeated_ && campaign_ && !campaign_->in_combat();
    return !training_open_ && (defeated || (!play.fighting && play.checkpoint));
}

void CharacterCreationView::open_game_menu()
{
    auto &menu = required_node<GameMenuView>(*this, "GameMenu");
    if (menu.is_open())
    {
        return;
    }
    const auto play = play_state();
    menu.open({.save = can_save_campaign(),
               .load = may_load(),
               .main_menu = play.exploring && !play.fighting && play.idle,
               .srd_rules = !campaign_ || game_rules_of(*campaign_).set == GameRules::Set::srd});
    // Nothing beneath moves or hears keys while the menu is open.
    paused_.clear();
    for (const char *name : {"CampaignTown", "CampaignCombat", "CampaignShipCombat"})
    {
        if (auto *node = get_node_or_null(name))
        {
            paused_.push_back({name, node->is_processing(), node->is_processing_input()});
            node->set_process(false);
            node->set_process_input(false);
        }
    }
    move_child(&menu, get_child_count() - 1);
}

void CharacterCreationView::open_game_options()
{
    open_game_menu();
    required_node<GameMenuView>(*this, "GameMenu").show_options();
}

void CharacterCreationView::art_changed()
{
    if (auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown")))
    {
        town->show_original_walls(settings::original_wall_art());
    }
    // The party's portraits, new or original.
    show_leader_change();
    if (auto *combat = Object::cast_to<CombatView>(get_node_or_null("CampaignCombat")))
    {
        combat->refresh_art();
    }
}

// Another new art folder: every screen reads its portraits again, and the game
// in progress is built again from itself with the new walls, close-ups and
// monsters, so what the player sees changes at once.
void CharacterCreationView::new_art_changed()
{
    reload_portraits();
    required_node<TownSheetDialog>(*this, "TownSheet").forget_portraits();
    auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    if (town)
    {
        town->forget_portraits();
    }
    // A design, which cannot be saved yet, keeps its session and its walls.
    if (campaign_ && !campaign_defeated_ && !campaign_->in_combat() && town && town->can_leave() &&
        town->saved_session())
    {
        const bool exploring = town->is_visible();
        reload_in_memory();
        error_ = String();
        if (exploring)
        {
            party_action(PartyAction::explore);
        }
    }
    art_changed();
}

// An installation that finished in the background enabled a pack for this
// game: the installer waits until may_load() allows the art to change.
void CharacterCreationView::asset_pack_enabled(const String &game_folder)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  const auto chosen = opengold::game_folder(
                                      application_settings(*this).chosen_game());
                                  if (game_folder == presentation::gs(chosen))
                                  {
                                      new_art_changed();
                                  }
                              });
}

void CharacterCreationView::display_options_changed()
{
    if (auto *combat = Object::cast_to<CombatView>(get_node_or_null("CampaignCombat"));
        combat && combat->is_visible())
    {
        combat->refresh_units();
    }
    else if (auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
             town && town->is_visible())
    {
        town->refresh();
    }
    else if (campaign_ && required_node<Control>(*this, "PartyPanel").is_visible())
    {
        refresh_party();
    }
    else
    {
        refresh();
    }
}

void CharacterCreationView::volume_changed()
{
    if (auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown")))
    {
        town->apply_sound_volume();
    }
    if (auto *combat = Object::cast_to<CombatView>(get_node_or_null("CampaignCombat")))
    {
        combat->apply_sound_volume();
    }
}

void CharacterCreationView::game_menu_closed()
{
    refresh_autosave_settings();
    for (const auto &paused : paused_)
    {
        if (auto *node = get_node_or_null(paused.node))
        {
            node->set_process(paused.process);
            node->set_process_input(paused.input);
        }
    }
    paused_.clear();
    if (auto *combat = Object::cast_to<CombatView>(get_node_or_null("CampaignCombat")))
    {
        combat->refresh_display_settings();
    }
    if (auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown")))
    {
        town->apply_settings();
        refresh_exploration_save_buttons();
    }
}

void CharacterCreationView::dialogue_history_size_changed()
{
    if (auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown")))
    {
        required_node<Node>(*town, "%Dialogue")
            .call("set_history_limit", GameLifecycle::dialogue_history_limit_bytes());
    }
}
