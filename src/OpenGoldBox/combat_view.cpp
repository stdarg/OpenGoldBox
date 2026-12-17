#include "godot_text.h"
#include "class_text.h"
#include "game_rules.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "opengold/original.h"
#include "opengold/diagnostic_log.h"
#include "opengold/path_text.h"
#include "initiative_controls.h"
#include "optional_effect_controls.h"
#include "ally_attack_controls.h"
#include "continue_battle_controls.h"
#include "combat_weapon_controls.h"
#include "nick_controls.h"
#include "godot_images.h"
#include "hp_presentation.h"
#include "status_effect_text.h"
#include "application_settings.h"
#include "game_lifecycle.h"
#include "localization.h"
#include "godot_nodes.h"
#include <godot_cpp/classes/popup_menu.hpp>
#include "game_resources.h"
#include "game_combat_looks.h"
#include "game_monsters.h"
#include "portrait_catalog.h"
#include "opengold/creature_art.h"
#include "combat_view.h"
#include "combat_sprite_layout.h"
#include "godot_sound_output.h"
#include "opengold/srd5.h"
#include "opengold/character_art.h"
#include "opengold/combat_body_catalog.h"
#include "opengold/item_key.h"
#include "opengold/formats.h"
#include "opengold/save_file.h"
#include "godot_path.h"
#include "godot_keys.h"
#include "guarded_handlers.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/scroll_container.hpp>
#include <godot_cpp/classes/scroll_bar.hpp>
#include <godot_cpp/classes/v_scroll_bar.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <algorithm>
#include <set>
#include <array>
#include <cmath>
#include <fstream>
#include <limits>
#include <numbers>
#include <optional>
#include <utility>
using namespace godot;
using namespace opengold;
using namespace opengold::rules;
using presentation::required_node;

namespace
{
using presentation::gs;

constexpr std::array<std::pair<const char *, const char *>, 10> action_buttons{
    {{"Melee", "melee"},
     {"Ranged", "ranged"},
     {"MagicMissile", "magic_missile"},
     {"CureWounds", "cure_wounds"},
     {"HealingWord", "healing_word"},
     {"ScorchingRay", "scorching_ray"},
     {"Blindness", "blindness"},
     {"%ActionChoices/Dash", "dash"},
     {"Dodge", "dodge"},
     {"Disengage", "disengage"}}};

// The original rules' actions the Items list offers, by a key of their verb
// and item (a spell's number, a choice's), and their names.
constexpr std::string_view original_action_prefix = "original:";

std::string original_action_key(const Command &command)
{
    return std::string(original_action_prefix) + command.verb + "#" + std::to_string(command.item);
}

String original_action_label(const Command &command)
{
    if (command.verb == "cast")
    {
        return i18n::format(N_("Cast {spell}"), {{"spell", i18n::text(command.label)}});
    }
    if (command.verb == "use" || command.verb == "flames" || command.verb == "blast_delay")
    {
        return i18n::text(command.label);
    }
    // Readying an item, or putting one away, by its name as the inventory shows it.
    if (command.verb == "ready" || command.verb == "unready")
    {
        return i18n::format(command.verb == "ready" ? N_("Ready {item}") : N_("Put away {item}"),
                            {{"item", String::utf8(command.label.c_str())}});
    }
    const char *label = command.verb == "undo_move"  ? N_("Undo move")
                        : command.verb == "guard"    ? N_("Guard")
                        : command.verb == "delay"    ? N_("Delay")
                        : command.verb == "turn"     ? N_("Turn undead")
                        : command.verb == "yell"     ? N_("Yell")
                        : command.verb == "bandage"  ? N_("Bandage")
                        : command.verb == "aim_done" ? N_("Done aiming")
                        : command.verb == "abort"    ? N_("Abort the spell")
                                                     : nullptr;
    return label ? i18n::text(label) : String();
}

// The Buck Rogers combat menu's own commands (ground_commands), which the
// Items list offers in those games' fights only: other rules have a Dodge of
// their own.
String buck_rogers_action_label(const Command &command)
{
    const char *label = command.verb == "launch"       ? N_("Launch or throw")
                        : command.verb == "land"       ? N_("Land")
                        : command.verb == "intimidate" ? N_("Intimidate")
                        : command.verb == "aid"        ? N_("Aid")
                        : command.verb == "sprint"     ? N_("Sprint")
                        : command.verb == "dodge"      ? N_("Dodge")
                        : command.verb == "jetpack"    ? N_("Jetpack")
                                                       : nullptr;
    return label ? i18n::text(label) : String();
}

// The Buck Rogers commands aimed at a square of the field: a launch or
// throw, and a landing from a jetpack's flight.
bool aims_square(std::string_view verb)
{
    return verb == "launch" || verb == "land";
}

std::string spell_verb(std::string verb, unsigned slot)
{
    if (slot == 2 && (verb == "magic_missile" || verb == "cure_wounds" || verb == "healing_word"))
    {
        verb += "_2";
    }
    return verb;
}

// What the Goliath's boon would add to the hit, named by its React label.
const char *giant_boon_prompt(const std::vector<Command> &offered)
{
    for (const auto &c : offered)
    {
        if (c.verb == "giant_boon" && c.label == "Frost's Chill")
        {
            return N_(
                "Your attack hit. Add Frost's Chill (1d6 Cold damage, Speed 10 feet lower), or decline.");
        }
        else if (c.verb == "giant_boon" && c.label == "Hill's Tumble")
        {
            return N_("Your attack hit. Knock the target Prone with Hill's Tumble, or decline.");
        }
    }
    return N_("Your attack hit. Add Fire's Burn (1d10 Fire damage), or decline.");
}

std::optional<Cell> movement_direction(Key key, bool shift)
{
    switch (key)
    {
    case Key::KEY_UP:
        return shift ? Cell{1, -1} : Cell{0, -1};
    case Key::KEY_RIGHT:
        return shift ? Cell{1, 1} : Cell{1, 0};
    case Key::KEY_DOWN:
        return shift ? Cell{-1, 1} : Cell{0, 1};
    case Key::KEY_LEFT:
        return shift ? Cell{-1, -1} : Cell{-1, 0};
    case Key::KEY_INSERT:
    case Key::KEY_KP_7:
        return Cell{-1, -1};
    case Key::KEY_KP_8:
        return Cell{0, -1};
    case Key::KEY_PAGEUP:
    case Key::KEY_KP_9:
        return Cell{1, -1};
    case Key::KEY_KP_4:
        return Cell{-1, 0};
    case Key::KEY_KP_6:
        return Cell{1, 0};
    case Key::KEY_DELETE:
    case Key::KEY_KP_1:
        return Cell{-1, 1};
    case Key::KEY_KP_2:
        return Cell{0, 1};
    case Key::KEY_PAGEDOWN:
    case Key::KEY_KP_3:
        return Cell{1, 1};
    default:
        return std::nullopt;
    }
}
} // namespace

void CombatView::_bind_methods()
{
    ClassDB::bind_method(D_METHOD("selected_character_id"), &CombatView::selected_character_id);
    ClassDB::bind_method(D_METHOD("selected_character_cell"), &CombatView::selected_character_cell);
    ClassDB::bind_method(D_METHOD("cell_pixels"), &CombatView::cell_pixels);
    ClassDB::bind_method(D_METHOD("enemy_cells"), &CombatView::enemy_cells);
    ClassDB::bind_method(D_METHOD("enemy_sprite_widths"), &CombatView::enemy_sprite_widths);
    ClassDB::bind_method(D_METHOD("weapon_sets_shown"), &CombatView::weapon_sets_shown);
    ClassDB::bind_method(D_METHOD("missiles_in_flight"), &CombatView::missiles_in_flight);
    ClassDB::bind_method(D_METHOD("spell_effects_in_play"), &CombatView::spell_effects_in_play);
    ClassDB::bind_method(D_METHOD("spell_effect_rows"), &CombatView::spell_effect_rows);
    ClassDB::bind_method(D_METHOD("attack_pose_active", "id"), &CombatView::attack_pose_active);
    ClassDB::bind_method(D_METHOD("sprite_facing_left", "id"), &CombatView::sprite_facing_left);
    ClassDB::bind_method(D_METHOD("battlefield_visuals"), &CombatView::battlefield_visuals);
    ClassDB::bind_method(D_METHOD("load_original_check", "save_path", "game"),
                         &CombatView::load_original_check);
    ClassDB::bind_method(D_METHOD("ally_controls"), &CombatView::ally_controls);
}

void CombatView::play_effect(opengold::por::SoundPlayer &player, unsigned sound)
{
    get_tree()->call_group("game_music", "stop");
    player.play(sound);
}

double CombatView::cell_pixels()
{
    return required_node<Node>(*this, "CombatLayout").call("cell_pixels", combat_zoom_);
}

Array CombatView::enemy_cells() const
{
    Array cells;
    if (!demo_ || !demo_->has_combat())
    {
        return cells;
    }
    for (const auto &a : demo_.snapshot().combatants)
    {
        if (a.side != rules::Side::party && a.hit_points > 0)
        {
            cells.push_back(Vector2i(a.cell.x, a.cell.y));
        }
    }
    return cells;
}

Array CombatView::enemy_sprite_widths() const
{
    Array widths;
    if (!demo_ || !demo_->has_combat())
    {
        return widths;
    }
    for (const auto &a : demo_.snapshot().combatants)
    {
        if (a.side != rules::Side::party && a.hit_points > 0)
        {
            const auto *art = combatant_art(a);
            widths.push_back(art && art->texture.is_valid() ? art->texture->get_width() : 0);
        }
    }
    return widths;
}

// Which art each living creature is drawn with, by id: "melee" or "ranged" once
// it attacked with a weapon set of its art, else "staged" (#274).
namespace
{
std::string in_hand_key(std::string_view weapon, bool shield_off)
{
    return std::string(weapon) + (shield_off ? " without shield" : "");
}
} // namespace

Dictionary CombatView::weapon_sets_shown() const
{
    Dictionary sets;
    if (!demo_ || !demo_->has_combat())
    {
        return sets;
    }
    for (const auto &a : demo_.snapshot().combatants)
    {
        if (a.hit_points <= 0)
        {
            continue;
        }
        const auto *art = combatant_art(a);
        if (const auto held =
                in_hand_art_.find({a.id, in_hand_key(a.weapon_in_hand, a.shield_off)});
            held != in_hand_art_.end() && art == &held->second)
        {
            sets[static_cast<std::int64_t>(a.id)] =
                String::utf8(in_hand_key(a.weapon_in_hand, a.shield_off).c_str());
            continue;
        }
        const auto shows = [&](const std::map<EntityId, SpriteArt> &weapon_sets)
        {
            const auto set = weapon_sets.find(a.id);
            return set != weapon_sets.end() && art == &set->second;
        };
        sets[static_cast<std::int64_t>(a.id)] = shows(ranged_art_)  ? "ranged"
                                                : shows(melee_art_) ? "melee"
                                                : shows(melee_without_shield_art_)
                                                    ? "melee_without_shield"
                                                    : "staged";
    }
    return sets;
}

Vector2i CombatView::selected_character_cell() const
{
    if (!demo_ || !demo_->has_combat())
    {
        return {-1, -1};
    }
    const auto &state = demo_.snapshot();
    const auto selected = std::find_if(state.combatants.begin(), state.combatants.end(),
                                       [&](const auto &a)
                                       {
                                           return a.id == selected_;
                                       });
    return selected == state.combatants.end() ? Vector2i(-1, -1)
                                              : Vector2i(selected->cell.x, selected->cell.y);
}

bool CombatView::sprite_facing_left(std::int64_t id) const
{
    if (!demo_ || !demo_->has_combat())
    {
        return false;
    }
    const auto &state = demo_.snapshot();
    const auto actor = std::find_if(state.combatants.begin(), state.combatants.end(),
                                    [&](const auto &a)
                                    {
                                        return a.id == static_cast<EntityId>(id);
                                    });
    return actor != state.combatants.end() && actor->facing_left;
}

const CombatView::SpriteArt *CombatView::combatant_art(const CombatantView &a) const
{
    // A Druid in Wild Shape shows its Beast form, as does a creature in a
    // Polymorph form; summoned creatures have their own art, and Mislead's
    // double wears its caster's.
    if (a.form.starts_with("copy:"))
    {
        const auto copied = art_.find(static_cast<EntityId>(std::stoull(a.form.substr(5))));
        return copied == art_.end() ? nullptr : &copied->second;
    }
    if (const auto form = form_art_.find(a.form); !a.form.empty() && form != form_art_.end())
    {
        return &form->second;
    }
    // A party member shows what the rules say it has in hand. A weapon the catalog
    // does not draw looks like empty hands.
    if (const auto held = in_hand_art_.find({a.id, in_hand_key(a.weapon_in_hand, a.shield_off)});
        held != in_hand_art_.end())
    {
        return &held->second;
    }
    if (const auto bare = in_hand_art_.find({a.id, in_hand_key({}, a.shield_off)});
        bare != in_hand_art_.end())
    {
        return &bare->second;
    }
    // A monster shows the weapon set it last attacked with, without its shield once
    // that is off, where the art has that set.
    if (a.weapon_set_shown == rules::WeaponSetShown::melee && a.shield_off)
    {
        if (const auto set = melee_without_shield_art_.find(a.id);
            set != melee_without_shield_art_.end())
        {
            return &set->second;
        }
    }
    if (a.weapon_set_shown != rules::WeaponSetShown::staged)
    {
        const auto &sets =
            a.weapon_set_shown == rules::WeaponSetShown::ranged ? ranged_art_ : melee_art_;
        if (const auto set = sets.find(a.id); set != sets.end())
        {
            return &set->second;
        }
    }
    const auto found = art_.find(a.id);
    return found == art_.end() ? nullptr : &found->second;
}

Ref<Texture2D> CombatView::sprite_texture(EntityId id, por::IconPose pose) const
{
    CombatantView combatant;
    combatant.id = id;
    if (demo_ && demo_->has_combat())
    {
        for (const auto &a : demo_.snapshot().combatants)
        {
            if (a.id == id)
            {
                combatant = a;
            }
        }
    }
    const auto *art = combatant_art(combatant);
    if (!art)
    {
        return {};
    }
    return pose == por::IconPose::action ? art->action : art->texture;
}

bool CombatView::is_quick(EntityId id) const
{
    // The rules may take a member out of the player's hands (a Treasures
    // lover in a frenzy).
    if (demo_ && demo_->has_combat())
    {
        const auto &combatants = demo_.snapshot().combatants;
        const auto found = std::ranges::find(combatants, id, &rules::CombatantView::id);
        if (found != combatants.end() && found->computer_plays)
        {
            return true;
        }
        if (found != combatants.end() && found->player_controls_ally && opengold::is_ally(id))
        {
            return quick_.contains(id);
        }
    }
    if (!campaign_)
    {
        return quick_.contains(id);
    }
    // The computer fights a monster on the party's side, as the original did.
    if (opengold::is_ally(id))
    {
        return true;
    }
    const auto &slots = campaign_->state().slots;
    return id && std::find(slots.begin(), slots.end(), id) != slots.end() &&
           campaign_->member(id).quick;
}

// For the checks: each creature fighting beside the party, whether the rules
// give the player its control (Leadership) and whether the computer plays it.
Array CombatView::ally_controls() const
{
    Array allies;
    if (!demo_ || !demo_->has_combat())
    {
        return allies;
    }
    const auto &state = demo_.snapshot();
    for (const auto &a : state.combatants)
    {
        if (a.side != rules::Side::party || !opengold::is_ally(a.id))
        {
            continue;
        }
        Dictionary ally;
        ally["id"] = static_cast<std::int64_t>(a.id);
        ally["name"] = gs(a.name);
        ally["led"] = a.player_controls_ally;
        ally["quick"] = is_quick(a.id);
        ally["acting"] = a.id == state.actor;
        allies.push_back(ally);
    }
    return allies;
}

bool CombatView::any_quick() const
{
    if (!campaign_ || !quick_.empty())
    {
        return !quick_.empty();
    }
    const auto &slots = campaign_->state().slots;
    return std::any_of(slots.begin(), slots.end(),
                       [&](auto id)
                       {
                           return is_quick(id);
                       });
}

bool CombatView::quick_magic() const
{
    return campaign_ ? campaign_->state().quick_magic : quick_magic_;
}

// The active party member goes under computer control (Quick) until the
// player takes control or the fight ends (unless Keep Quick is on).
void CombatView::quick()
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    const auto actor = demo_.snapshot().actor;
    if (campaign_ && !opengold::is_ally(actor))
    {
        campaign_->set_quick(actor);
    }
    else
    {
        quick_.insert(actor);
    }
    error_.clear();
    refresh();
}

// Every party member back under the player's control.
void CombatView::take_control()
{
    if (campaign_)
    {
        campaign_->take_control();
    }
    quick_.clear();
    ai_delay_ = 0;
    error_.clear();
    // The player goes on with the member whose turn it is.
    select_acting_character();
    refresh();
}

void CombatView::toggle_quick_magic()
{
    if (campaign_)
    {
        campaign_->set_quick_magic(!campaign_->state().quick_magic);
    }
    else
    {
        quick_magic_ = !quick_magic_;
    }
    refresh();
}

bool CombatView::quick_turn(const Snapshot &state) const
{
    return state.outcome == Outcome::ongoing && !flee_mode_ && is_quick(state.actor);
}

// Q puts the whole party on Quick, M switches Quick magic, and Space while
// the computer plays a member takes the party back, as the original's keys.
bool CombatView::quick_key(Key key)
{
    const auto &state = demo_.snapshot();
    if (state.outcome != Outcome::ongoing)
    {
        return false;
    }
    if (key == Key::KEY_Q)
    {
        for (const auto &a : state.combatants)
        {
            if (a.side == rules::Side::party && !a.dead && !a.fled)
            {
                if (campaign_ &&
                    std::find(campaign_->state().slots.begin(), campaign_->state().slots.end(),
                              a.id) != campaign_->state().slots.end())
                {
                    campaign_->set_quick(a.id);
                }
                else if (!campaign_ || a.player_controls_ally)
                {
                    quick_.insert(a.id);
                }
            }
        }
        error_.clear();
        refresh();
        return true;
    }
    if (key == Key::KEY_M)
    {
        toggle_quick_magic();
        return true;
    }
    if (key == Key::KEY_SPACE && quick_turn(state))
    {
        take_control();
        return true;
    }
    return false;
}

void CombatView::flee()
{
    flee_mode_ = true;
    error_.clear();
    refresh();
}

namespace
{
// The game's rules for a fight, without the monster abilities the options and
// the difficulty switch off (MONSTER-2), moving as the game's Original
// movement option says and weighing the party's area spells by the player's
// limits (Party area spells).
std::unique_ptr<rules::RulesModule> fight_rules(const settings::Settings &settings,
                                                const GameRules &rules)
{
    auto module = make_rules_module(rules, game_rules_files(settings));
    module->switch_off_abilities(settings::monster_abilities_off());
    module->play_unplayed_gazes(settings::darkness_gazes());
    module->move_as_the_original(settings::original_movement(settings.chosen_game()));
    module->spare_elves_from_ghouls(settings::gateway_ghouls_spare_elves());
    module->harm_stone_golem_only_by_plus_two(settings::gateway_stone_golem_needs_plus_two());
    module->limit_party_area_spells(settings::party_spell_limits());
    return module;
}
} // namespace

void CombatView::prepare_combat(const settings::Settings &settings)
{
    flee_mode_ = false;
    if (demo_)
    {
        return;
    }
    auto next = std::make_unique<CombatDemo>(
        fight_rules(settings, campaign_ ? game_rules_of(*campaign_) : GameRules{}));
    const bool demo_mode = settings::flag("--combat-demo");
    if (demo_mode)
    {
        const auto directory = presentation::path_from_godot(settings.game_path());
        auto characters = srd5::character_rules();
        // Play-testing: --combat-demo-party=druid,warlock,... and --combat-demo-level=4.
        std::vector<std::string> classes, enemies, gear;
        unsigned level = 1;
        for (const auto &arg : OS::get_singleton()->get_cmdline_user_args())
        {
            if (arg.begins_with("--combat-demo-party="))
            {
                for (const auto &klass : arg.trim_prefix("--combat-demo-party=").split(","))
                {
                    classes.emplace_back(klass.utf8().get_data());
                }
            }
            if (arg.begins_with("--combat-demo-enemies="))
            {
                for (const auto &enemy : arg.trim_prefix("--combat-demo-enemies=").split(","))
                {
                    enemies.emplace_back(enemy.utf8().get_data());
                }
            }
            if (arg.begins_with("--combat-demo-gear="))
            {
                for (const auto &item : arg.trim_prefix("--combat-demo-gear=").split(","))
                {
                    gear.emplace_back(item.utf8().get_data());
                }
            }
            if (arg.begins_with("--combat-demo-level="))
            {
                level = static_cast<unsigned>(std::clamp<std::int64_t>(
                    arg.trim_prefix("--combat-demo-level=").to_int(), 1, 4));
            }
        }
        // The demo's parties are made under the SRD rules.
        auto showcase = make_combat_demo(
            fight_rules(settings, GameRules{}), *characters, directory,
            {.body_catalog_file = presentation::path_from_godot(game_combat_body_file()),
             .classes = std::move(classes),
             .level = level,
             .enemies = std::move(enemies),
             .gear = std::move(gear),
             .monsters = game_monsters(),
             .difficulty = settings::difficulty()});
        campaign_ = std::move(showcase.party);
        encounter_ = std::move(showcase.encounter);
    }
    if (campaign_)
    {
        next->campaign_party(campaign_);
        next->keep_quick(settings::keep_quick());
        next->ask_to_continue(true);
    }
    if (encounter_)
    {
        next->encounter(*encounter_, 42);
    }
    else if (OS::get_singleton()->get_cmdline_user_args().has("--slums"))
    {
        next->slums(presentation::path_from_godot(settings.game_path()), 42, game_monsters(),
                    settings::difficulty());
    }
    else
    {
        next->training(settings::flag("--conditions") ? 3 : 42, settings::flag("--conditions"));
    }
    demo_ = std::move(next);
    sync_art(settings);
}

void CombatView::_notification(int what)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  respond_to_notification(what);
                              });
}

void CombatView::respond_to_notification(int what)
{
    if (what == NOTIFICATION_RESIZED && ready_)
    {
        layout();
        queue_redraw();
        update_hover(get_viewport()->get_mouse_position());
    }
    if (what == NOTIFICATION_MOUSE_EXIT && ready_)
    {
        required_node<PanelContainer>(*this, "HoverInfo").hide();
    }
}

std::filesystem::path CombatView::local_path(const char *path) const
{
    return presentation::path_from_godot(ProjectSettings::get_singleton()->globalize_path(path));
}

void CombatView::_ready()
{
    combat_zoom_ = settings::combat_zoom_percent() / 100.0;
    ai_pause_seconds_ = settings::combat_speed() * settings::seconds_per_combat_speed_step;
    i18n::prepare_ui(*this);
    presentation::setup_nick(*this, presentation::guarded(this, &CombatView::begin_nick),
                             presentation::guarded(this, &CombatView::nick_selected),
                             presentation::guarded(this, &CombatView::confirm_nick),
                             presentation::guarded(this, &CombatView::cancel_nick),
                             presentation::guarded(this, &CombatView::nick_input));
    presentation::setup_initiative(
        *this, presentation::guarded(this, &CombatView::immediate).bind("initiative_swap"),
        presentation::guarded(this, &CombatView::immediate).bind("initiative_keep"),
        presentation::guarded(this, &CombatView::immediate).bind("uncanny_metabolism"),
        presentation::guarded(this, &CombatView::initiative_input),
        presentation::guarded(this, &CombatView::refresh).unbind(1));
    presentation::setup_optional_effect(
        *this, presentation::guarded(this, &CombatView::immediate).bind("effect_use"),
        presentation::guarded(this, &CombatView::immediate).bind("effect_skip"),
        presentation::guarded(this, &CombatView::optional_effect_input),
        presentation::guarded(this, &CombatView::refresh).unbind(1));
    presentation::setup_weapon_controls(*this,
                                        presentation::guarded(this, &CombatView::weapon_selected));
    presentation::setup_ally_attack(*this, presentation::guarded(this, &CombatView::attack_ally),
                                    presentation::guarded(this, &CombatView::spare_ally),
                                    presentation::guarded(this, &CombatView::ally_attack_input));
    presentation::setup_continue_battle(
        *this, presentation::guarded(this, &CombatView::continue_battle),
        presentation::guarded(this, &CombatView::end_battle),
        presentation::guarded(this, &CombatView::continue_battle_input));
    ready_ = true;
    layout();
    if (Engine::get_singleton()->is_editor_hint())
    {
        return;
    }
    required_node<Control>(*this, "PartyRowsBounds")
        .connect("member_selected", presentation::guarded(this, &CombatView::select_party_slot));
    for (const auto &[node, verb] : action_buttons)
    {
        required_node<Button>(*this, node)
            .connect("pressed",
                     presentation::guarded(this, &CombatView::select_mode).bind(String(verb)));
    }
    required_node<OptionButton>(*this, "%ActionChoices/Spells/Cantrip")
        .connect("item_selected", presentation::guarded(this, &CombatView::cantrip_selected));
    required_node<Button>(*this, "%ActionChoices/Spells/CastCantrip")
        .connect("pressed", presentation::guarded(this, &CombatView::cast_cantrip));
    required_node<Button>(*this, "%Stabilize")
        .connect("pressed",
                 presentation::guarded(this, &CombatView::select_mode).bind("stabilize"));
    required_node<Button>(*this, "TacticalMind/Use")
        .connect("pressed", presentation::guarded(this, &CombatView::immediate).bind("mind_use"));
    required_node<Button>(*this, "TacticalMind/Skip")
        .connect("pressed", presentation::guarded(this, &CombatView::immediate).bind("mind_skip"));
    required_node<Button>(*this, "%StandUp")
        .connect("pressed", presentation::guarded(this, &CombatView::immediate).bind("stand_up"));
    required_node<OptionButton>(*this, "%ThrownWeapon")
        .connect("item_selected", presentation::guarded(this, &CombatView::thrown_selected));
    required_node<Button>(*this, "%Throw")
        .connect("pressed", presentation::guarded(this, &CombatView::begin_throw));
    required_node<OptionButton>(*this, "%ItemAction")
        .connect("item_selected", presentation::guarded(this, &CombatView::item_selected));
    required_node<Button>(*this, "%UseItemAction")
        .connect("pressed", presentation::guarded(this, &CombatView::use_item));
    required_node<Button>(*this, "%UseCunningAction")
        .connect("pressed", presentation::guarded(this, &CombatView::use_cunning_action));
    required_node<OptionButton>(*this, "%CunningAction")
        .connect("item_selected", presentation::guarded(this, &CombatView::cunning_selected));
    required_node<Button>(*this, "%ActionChoices/ActionSurge")
        .connect("pressed",
                 presentation::guarded(this, &CombatView::immediate).bind(String("action_surge")));
    required_node<Button>(*this, "%ActionChoices/AdrenalineRush")
        .connect(
            "pressed",
            presentation::guarded(this, &CombatView::immediate).bind(String("adrenaline_rush")));
    required_node<Button>(*this, "TemporaryHP/Keep")
        .connect("pressed",
                 presentation::guarded(this, &CombatView::immediate).bind(String("temp_hp_keep")));
    required_node<Button>(*this, "TemporaryHP/Use")
        .connect("pressed",
                 presentation::guarded(this, &CombatView::immediate).bind(String("temp_hp_use")));
    required_node<Button>(*this, "Move")
        .connect("pressed",
                 presentation::guarded(this, &CombatView::select_mode).bind(String("move")));
    required_node<Button>(*this, "SpellSlot")
        .connect("pressed", presentation::guarded(this, &CombatView::spell_slot));
    required_node<Button>(*this, "SecondWind")
        .connect("pressed",
                 presentation::guarded(this, &CombatView::immediate).bind(String("second_wind")));
    required_node<Button>(*this, "%End")
        .connect("pressed",
                 presentation::guarded(this, &CombatView::immediate).bind(String("end")));
    required_node<Button>(*this, "%Flee")
        .connect("pressed", presentation::guarded(this, &CombatView::flee));
    required_node<Button>(*this, "%Quick")
        .connect("pressed", presentation::guarded(this, &CombatView::quick));
    required_node<Button>(*this, "%TakeControl")
        .connect("pressed", presentation::guarded(this, &CombatView::take_control));
    required_node<Button>(*this, "%QuickMagic")
        .connect("pressed", presentation::guarded(this, &CombatView::toggle_quick_magic));
    required_node<Button>(*this, "%React")
        .connect("pressed",
                 presentation::guarded(this, &CombatView::immediate).bind(String("opportunity")));
    required_node<Button>(*this, "%Decline")
        .connect("pressed",
                 presentation::guarded(this, &CombatView::immediate).bind(String("decline")));
    required_node<Button>(*this, "Training")
        .connect("pressed", presentation::guarded(this, &CombatView::training));
    required_node<Button>(*this, "Slums")
        .connect("pressed", presentation::guarded(this, &CombatView::slums));
    required_node<Button>(*this, "Replay")
        .connect("pressed", presentation::guarded(this, &CombatView::replay));
    required_node<Button>(*this, "Continue")
        .connect("pressed", presentation::guarded(this, &CombatView::next));
    required_node<Button>(*this, "Revisit")
        .connect("pressed", presentation::guarded(this, &CombatView::revisit));
    required_node<Button>(*this, "Save")
        .connect("pressed", presentation::guarded(this, &CombatView::save_game));
    required_node<Button>(*this, "Load")
        .connect("pressed", presentation::guarded(this, &CombatView::load_game));
    required_node<Button>(*this, "%ZoomOut100")
        .connect("pressed", presentation::guarded(this, &CombatView::adjust_zoom).bind(-100));
    required_node<Button>(*this, "%ZoomOut10")
        .connect("pressed", presentation::guarded(this, &CombatView::adjust_zoom).bind(-10));
    required_node<Button>(*this, "%ZoomIn10")
        .connect("pressed", presentation::guarded(this, &CombatView::adjust_zoom).bind(10));
    required_node<Button>(*this, "%ZoomIn100")
        .connect("pressed", presentation::guarded(this, &CombatView::adjust_zoom).bind(100));
    const auto args = OS::get_singleton()->get_cmdline_user_args();
    checking_ = args.has("--combat-check");
    capture_ = args.has("--capture");
    check_slums_ = args.has("--slums");
    party_check_ = campaign_ && args.has("--party-check");
    expedition_check_ = campaign_ && args.has("--expedition-check");
    party_check_ |= expedition_check_;
    defeat_check_ = campaign_ && args.has("--defeat-check");
    try
    {
        prepare_combat(application_settings(*this));
        layout();
        refresh();
        // The fight's sounds are the chosen game's own; one whose sounds
        // are not decoded yet fights to Pool of Radiance's, as before.
        const auto game = application_settings(*this).chosen_game();
        auto directory =
            presentation::path_from_godot(application_settings(*this).game_folder(game));
        auto sound_game = game;
        if (game != GoldBoxGame::pools_of_darkness &&
            game != GoldBoxGame::treasures_of_the_savage_frontier &&
            game != GoldBoxGame::pool_of_radiance &&
            game != GoldBoxGame::curse_of_the_azure_bonds &&
            game != GoldBoxGame::secret_of_the_silver_blades)
        {
            directory = presentation::path_from_godot(application_settings(*this).game_path());
            sound_game = GoldBoxGame::pool_of_radiance;
        }
        if (std::filesystem::is_directory(directory))
        {
            try
            {
                const auto player = [&](const char *node)
                {
                    return std::make_unique<por::SoundPlayer>(
                        por::SoundBank::load(directory, sound_game),
                        std::make_unique<GodotSoundOutput>(
                            required_node<AudioStreamPlayer>(*this, node)));
                };
                attack_sound_ = player("AttackAudio");
                effect_sound_ = player("EffectAudio");
                death_sound_ = player("DeathAudio");
                apply_sound_volume();
            }
            catch (const std::runtime_error &failure)
            {
                // A game whose sounds cannot be read fights silent.
                opengold::log_diagnostic(opengold::LogPriority::warning, "combat", failure.what());
                attack_sound_.reset();
                effect_sound_.reset();
                death_sound_.reset();
            }
        }
        required_node<Label>(*this, "Help")
            .set_text(i18n::text(N_(
                "Teal: party | Orange: enemies\nWheel: scroll | Shift+wheel: sideways\nMiddle-drag: pan | Scrollbars: navigate")));
        if (campaign_)
        {
            for (const char *name : {"Training", "Slums", "Replay", "Save", "Load", "Revisit"})
            {
                required_node<Control>(*this, name).hide();
            }
        }
        required_node<Label>(*this, "%Footer")
            .set_text(i18n::text(N_(
                "Arrows/Numpad: move | Shift+arrow: diagonal | A: action | Space: use | Z: slot | Enter: end")));
        for (const char *name : {"StatusStack", "Prompt", "Help"})
        {
            required_node<Control>(*this, name).hide();
        }
        for (const char *name :
             {"Training", "Slums", "Replay", "Move", "Melee", "Ranged", "MagicMissile",
              "CureWounds", "HealingWord", "ScorchingRay", "Blindness", "SpellSlot", "SecondWind",
              "Dodge", "Disengage", "Continue", "Save", "Load", "Revisit"})
        {
            required_node<Control>(*this, name).hide();
        }
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
    }
}

void CombatView::layout()
{
    static const Battlefield empty_board{12, 9, {}};
    const auto &board = demo_ && demo_->has_combat() ? demo_.snapshot().battlefield : empty_board;
    required_node<Node>(*this, "CombatLayout")
        .call("apply_layout", Vector2i(board.width, board.height), combat_zoom_);
    auto &scroll = required_node<ScrollContainer>(*this, "BattlefieldScroll");
    required_node<Control>(*this, "CombatBackdrop").queue_redraw();
    for (int i = 0; i < scroll.get_child_count(true); ++i)
    {
        if (auto *bar = Object::cast_to<ScrollBar>(scroll.get_child(i, true)))
        {
            bar->set_focus_mode(FOCUS_ALL);
        }
    }
    auto &canvas = required_node<Control>(*this, "BattlefieldScroll/Canvas");
    canvas.queue_redraw();
    const int zoom_percent = static_cast<int>(std::lround(combat_zoom_ * 100));
    required_node<Label>(*this, "%ZoomLevel").set_text(String::num_int64(zoom_percent) + "%");
    required_node<Button>(*this, "%ZoomOut100").set_disabled(zoom_percent <= 10);
    required_node<Button>(*this, "%ZoomOut10").set_disabled(zoom_percent <= 10);
    required_node<Button>(*this, "%ZoomIn10").set_disabled(zoom_percent >= 1000);
    required_node<Button>(*this, "%ZoomIn100").set_disabled(zoom_percent >= 1000);
}

// A newly opened fight has its own board and acting creature. Ordinary
// refreshes and window resizes preserve the player's pan.
void CombatView::refresh_encounter()
{
    followed_.reset();
    layout();
    refresh();
    if (demo_ && demo_->has_combat())
    {
        const auto &state = demo_.snapshot();
        const auto actor = std::find_if(state.combatants.begin(), state.combatants.end(),
                                        [&](const auto &entry) { return entry.id == state.actor; });
        if (actor != state.combatants.end())
        {
            required_node<Node>(*this, "CombatLayout")
                .call_deferred("center_on", Vector2i(actor->cell.x, actor->cell.y), combat_zoom_);
        }
    }
}

void CombatView::training()
{
    try
    {
        error_.clear();
        demo_.change().training(settings::flag("--conditions") ? 3 : 42,
                                settings::flag("--conditions"));
        sync_art(application_settings(*this));
        mode_ = "move";
        refresh_encounter();
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
    }
}

void CombatView::slums()
{
    try
    {
        error_.clear();
        const auto directory = application_settings(*this).game_path();
        demo_.change().slums(presentation::path_from_godot(directory), 42, game_monsters(),
                             settings::difficulty());
        mode_ = "move";
        sync_art(application_settings(*this));
        refresh_encounter();
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
    }
}

void CombatView::replay()
{
    if (demo_ && demo_->is_slums())
    {
        slums();
    }
    else if (demo_)
    {
        training();
    }
}

void CombatView::next()
{
    try
    {
        if (demo_)
        {
            demo_.change().continue_script();
            sync_art(application_settings(*this));
            refresh_encounter();
        }
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
    }
}

void CombatView::revisit()
{
    try
    {
        demo_.change().revisit();
        refresh_encounter();
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
    }
}

void CombatView::apply_sound_volume()
{
    const auto volume = settings::sound_volume(settings::SoundKind::effects);
    for (const auto *sound : {&attack_sound_, &effect_sound_, &death_sound_})
    {
        if (*sound)
        {
            (*sound)->set_volume(volume);
        }
    }
}

// The note comes translated; showing it looks it up again, which leaves text
// with no catalog entry of its own as it is.
void CombatView::show_note(const String &note)
{
    error_ = note.utf8().get_data();
    refresh();
}

void CombatView::refresh_art()
{
    sync_art(application_settings(*this), true);
    refresh();
}

void CombatView::sync_art(const settings::Settings &settings, bool preserve_effects)
{
    // The art is built off to the side and moved in at the end, so a missing
    // or corrupt art file leaves the previous art in place rather than an
    // empty or half-built battlefield (Effective C++ Item 29).
    auto built = demo_ ? build_art(settings) : ArtSet{};
    missing_art_ = std::move(built.missing);
    art_ = std::move(built.sprites);
    form_art_ = std::move(built.forms);
    melee_art_ = std::move(built.melee);
    ranged_art_ = std::move(built.ranged);
    melee_without_shield_art_ = std::move(built.melee_without_shield);
    in_hand_art_ = std::move(built.in_hand);
    portraits_ = std::move(built.portraits);
    terrain_art_ = std::move(built.terrain);
    skull_art_ = std::move(built.skull);
    missile_art_ = std::move(built.missiles);
    // Without a combat the campaign's art stays as it is.
    if (demo_)
    {
        campaign_art_ = std::move(built.campaign);
    }
    if (!preserve_effects)
    {
        known_dead_.clear();
        skull_seconds_.clear();
        action_seconds_.clear();
        missile_flights_.clear();
        spell_casts_.clear();
    }
}

namespace
{
// The hill giant's own rock, cut from its ready pose and drawn twice the size
// it is in the giant's hand, so it reads in flight; it tumbles a quarter turn
// between frames. Without the new art, or when the file cannot be read, the
// original's boulder flies.
std::optional<std::array<Ref<ImageTexture>, 2>> new_boulder_art()
{
    const auto path = new_art_path("missiles/boulder.png");
    if (path.is_empty() || !FileAccess::file_exists(path))
    {
        return std::nullopt;
    }
    const auto upright = godot::Image::load_from_file(path);
    if (upright.is_null())
    {
        log_unloadable_art(std::string(("Cannot load missile art " + path).utf8().get_data()));
        return std::nullopt;
    }
    const Ref<godot::Image> turned = upright->duplicate();
    turned->rotate_90(CLOCKWISE);
    return std::array{ImageTexture::create_from_image(upright),
                      ImageTexture::create_from_image(turned)};
}
} // namespace

CombatView::ArtSet CombatView::build_art(const settings::Settings &settings) const
{
    ArtSet result;
    // A campaign builds its members' art below; otherwise the art stays.
    if (!campaign_)
    {
        result.campaign = campaign_art_;
    }
    auto &missing_art = result.missing;
    auto &art = result.sprites;
    auto &form_art = result.forms;
    auto &portraits = result.portraits;
    auto &terrain_art = result.terrain;
    auto &skull_art = result.skull;
    auto &campaign_art = result.campaign;
    const auto directory = presentation::path_from_godot(settings.game_path());
    if (std::filesystem::is_directory(directory))
    {
        for (const auto &file : std::filesystem::directory_iterator(directory))
        {
            auto name = opengold::path_text(file.path().filename());
            for (auto &c : name)
            {
                if (c >= 'a' && c <= 'z')
                {
                    c -= 32;
                }
            }
            if (name != "COMSPR.DAX")
            {
                continue;
            }
            if (std::filesystem::file_size(file.path()) > 32 * 1024 * 1024)
            {
                throw std::runtime_error("Combat effect archive exceeds limit");
            }
            std::ifstream input(file.path(), std::ios::binary);
            std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), {}};
            if (input.bad())
            {
                throw std::runtime_error("Cannot read combat effect art");
            }
            auto decoded = decode_ega_combat_icon(bytes, 11, 0);
            if (!decoded)
            {
                throw std::runtime_error("Cannot decode original skull combat effect");
            }
            skull_art = ImageTexture::create_from_image(presentation::rgba_image(decoded.image));
            const auto missile_image = [&](std::uint8_t record)
            {
                const auto missile = decode_ega_combat_icon(bytes, record, 0);
                if (!missile)
                {
                    throw std::runtime_error("Cannot decode original missile art");
                }
                return presentation::rgba_image(missile.image);
            };
            const auto mirrored_missile = [&](std::uint8_t record)
            {
                const auto image = missile_image(record);
                image->flip_x();
                return ImageTexture::create_from_image(image);
            };
            const auto missile_art = [&](std::uint8_t record)
            {
                return ImageTexture::create_from_image(missile_image(record));
            };
            // The art holds six facings; north-west and south-west are mirrors.
            result.missiles.arrow = {missile_art(0),   missile_art(1),     missile_art(2),
                                     missile_art(129), missile_art(128),   mirrored_missile(129),
                                     missile_art(130), mirrored_missile(1)};
            result.missiles.tumbling[rules::Missile::axe] = {missile_art(3), missile_art(131)};
            result.missiles.tumbling[rules::Missile::flask] = {missile_art(4), missile_art(132)};
            result.missiles.tumbling[rules::Missile::boulder] =
                new_boulder_art().value_or(std::array{missile_art(7), missile_art(135)});
            result.missiles.tumbling[rules::Missile::stone] = {missile_art(8), missile_art(136)};
            break;
        }
        if (skull_art.is_null())
        {
            throw std::runtime_error("Original skull combat effect is missing");
        }
    }
    for (const auto &source : demo_->terrain_art())
    {
        terrain_art.push_back(presentation::image_texture(source));
    }
    const auto build = [](const CombatArt &source, bool goliath)
    {
        const auto image = presentation::rgba_image(source.image);
        const auto visible = image->get_used_rect();
        const auto mirrored =
            godot::Image::create_from_data(image->get_width(), image->get_height(), false,
                                           godot::Image::FORMAT_RGBA8, image->get_data());
        mirrored->flip_x();
        const auto lying =
            godot::Image::create_from_data(image->get_width(), image->get_height(), false,
                                           godot::Image::FORMAT_RGBA8, image->get_data());
        lying->rotate_90(COUNTERCLOCKWISE);
        Ref<ImageTexture> action, left_action;
        if (source.action)
        {
            const auto action_image = presentation::rgba_image(*source.action);
            action = ImageTexture::create_from_image(action_image);
            const auto mirrored_action = godot::Image::create_from_data(
                action_image->get_width(), action_image->get_height(), false,
                godot::Image::FORMAT_RGBA8, action_image->get_data());
            mirrored_action->flip_x();
            left_action = ImageTexture::create_from_image(mirrored_action);
        }
        return SpriteArt{ImageTexture::create_from_image(image),
                         action,
                         ImageTexture::create_from_image(mirrored),
                         left_action,
                         ImageTexture::create_from_image(lying),
                         visible,
                         Rect2(static_cast<godot::real_t>(image->get_width() - visible.get_end().x),
                               static_cast<godot::real_t>(visible.position.y),
                               static_cast<godot::real_t>(visible.size.x),
                               static_cast<godot::real_t>(visible.size.y)),
                         lying->get_used_rect(),
                         goliath,
                         source.planted ? source.planted->scale : 0.0,
                         source.planted ? static_cast<double>(source.planted->ground) : 0.0};
    };
    const auto install = [&](const CombatArt &source, bool goliath)
    {
        missing_art.erase(source.entity);
        if (!source.missing_combination.empty())
        {
            missing_art[source.entity] = source.missing_combination;
        }
        art[source.entity] = build(source, goliath);
    };
    // The Combat art setting shows the original icons new art replaced (#274).
    const bool original_art = settings::original_combat_art();
    const auto original_of = [](const CombatArt &source) -> CombatArt
    {
        return {source.entity,
                source.original->image,
                source.original->action,
                source.missing_combination,
                {},
                {}};
    };
    const auto install_weapon_sets = [&](const CombatArt &source, bool large)
    {
        const auto weapon_set = [&](const WeaponSetArt &set)
        {
            return build({source.entity, set.image, set.action, {}, set.planted, {}}, large);
        };
        if (source.melee)
        {
            result.melee[source.entity] = weapon_set(*source.melee);
        }
        if (source.ranged)
        {
            result.ranged[source.entity] = weapon_set(*source.ranged);
        }
        if (source.melee_without_shield)
        {
            result.melee_without_shield[source.entity] = weapon_set(*source.melee_without_shield);
        }
        for (const auto &[key, set] : source.in_hand)
        {
            result.in_hand[{source.entity, key}] = weapon_set(set);
        }
    };
    for (const auto &source : demo_->art())
    {
        if (original_art && source.original)
        {
            install(original_of(source), false);
            continue;
        }
        install(source, false);
        install_weapon_sets(source, false);
    }
    if (campaign_)
    {
        const auto originals = por::CharacterArt::load(directory);
        const auto looks = game_combat_looks();
        campaign_art.clear();
        for (const auto id : campaign_->state().slots)
        {
            if (id)
            {
                auto icons =
                    por::party_combat_icons(campaign_->member(id), originals, looks_or_none(looks));
                campaign_art.push_back({id, std::move(icons.ready), std::move(icons.action),
                                        std::move(icons.missing_combination)});
                if (!looks)
                {
                    continue;
                }
                const auto &catalog = *looks;
                // Every look the fight can give it: each weapon it carries that
                // the catalog draws, or empty hands, with its shield and without.
                auto &in_hand = campaign_art.back().in_hand;
                const auto &member = campaign_->member(id);
                for (const bool shield_on : {true, false})
                {
                    const auto add_look =
                        [&](const std::string &weapon, const por::ResolvedCombatAppearance &look)
                    {
                        in_hand[in_hand_key(weapon, !shield_on)] =
                            WeaponSetArt{look.icon(originals, por::IconPose::ready),
                                         look.icon(originals, por::IconPose::action),
                                         {}};
                    };
                    const auto bare =
                        por::resolve_wielded_appearance(member, catalog, {}, shield_on);
                    add_look({}, bare);
                    for (const auto &item : member.character.inventory().items())
                    {
                        if (item.definition_id.empty() ||
                            in_hand.contains(in_hand_key(item.definition_id, !shield_on)))
                        {
                            continue;
                        }
                        const auto look = por::resolve_wielded_appearance(
                            member, catalog, item.definition_id, shield_on);
                        if (look.selection.combination != bare.selection.combination)
                        {
                            add_look(item.definition_id, look);
                        }
                    }
                }
            }
        }
    }
    for (const auto &source : campaign_art)
    {
        // A Large figure (a Goliath's) gets the Goliath treatment.
        bool large = false;
        if (campaign_)
        {
            for (const auto &member : campaign_->state().roster)
            {
                if (member.id == source.entity)
                {
                    large = member.character.appearance().icon_size == por::IconSize::large;
                    break;
                }
            }
        }
        install(source, large);
        install_weapon_sets(source, large);
    }

    // Wild Shape's Beast forms and summoned creatures wear the art of the
    // creature that shares their original icon, as it stands on the battlefield
    // (#274).
    const auto monsters = game_monsters();
    if (std::filesystem::is_directory(directory))
    {
        for (const auto &file : std::filesystem::directory_iterator(directory))
        {
            auto name = opengold::path_text(file.path().filename());
            for (auto &c : name)
            {
                if (c >= 'a' && c <= 'z')
                {
                    c -= 32;
                }
            }
            for (const auto &entry : por::form_icons)
            {
                if (name != "CPIC" + std::to_string(entry.bank) + ".DAX")
                {
                    continue;
                }
                if (std::filesystem::file_size(file.path()) > 32 * 1024 * 1024)
                {
                    throw std::runtime_error("Combat art archive exceeds limit");
                }
                std::ifstream input(file.path(), std::ios::binary);
                std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), {}};
                if (input.bad())
                {
                    throw std::runtime_error("Cannot read combat art");
                }
                const auto source = por::creature_art(
                    bytes, entry.icon, monsters->creature(entry.bank, entry.icon), false);
                if (source)
                {
                    form_art[std::string(entry.form)] = build(
                        original_art && source->original ? original_of(*source) : *source, false);
                }
            }
        }
    }
    if (campaign_)
    {
        // As every screen shows them: new, or the original head and body.
        auto catalog = PortraitCatalog::load(settings);
        for (const auto id : campaign_->state().slots)
        {
            if (id)
            {
                const auto &member = campaign_->member(id);
                portraits.emplace(id, catalog.texture(member.character.appearance(),
                                                      member.character.creation_data()));
            }
        }
    }
    return result;
}

void CombatView::save_game()
{
    try
    {
        write_save_file(local_path("user://checks/combat.save"), demo_->save_combat(),
                        4 * 1024 * 1024);
        error_.clear();
        required_node<Label>(*this, "Prompt").set_text(i18n::text(N_("Training combat saved.")));
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
    }
}

void CombatView::load_game()
{
    try
    {
        const auto bytes = read_save_file(local_path("user://checks/combat.save"), 4 * 1024 * 1024);
        // A fight saved under the original rules is played on under them: its
        // checkpoint opens with its format's name.
        if (std::string_view(bytes).substr(0, 32).find("OGORIGINALCOMBAT") !=
            std::string_view::npos)
        {
            restore_original(bytes, {});
            return;
        }
        demo_.change().restore_combat(bytes);
        sync_art(application_settings(*this));
        error_.clear();
        refresh_encounter();
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
    }
}

// Its checkpoint carries every creature's numbers, so the fight needs none of
// the game's files; but not its game, whose rules it is played on under.
void CombatView::restore_original(std::string_view checkpoint, opengold::original::Content content)
{
    auto original =
        std::make_unique<CombatDemo>(opengold::original::rules_module(std::move(content)));
    original->restore_combat(checkpoint);
    demo_ = std::move(original);
    sync_art(application_settings(*this));
    error_.clear();
    refresh_encounter();
}

// For the checks: a fight saved under a game's original rules, such as a Buck
// Rogers ground fight, which the training Load opens under Pool of Radiance's.
// It is played with the game's content (a Buck Rogers game's item names) when
// the game's folder is known.
bool CombatView::load_original_check(const String &save_path, std::int64_t game)
{
    bool loaded = false;
    presentation::run_guarded(*this,
                              [&]
                              {
                                  const auto bytes = read_save_file(
                                      presentation::path_from_godot(save_path), 4 * 1024 * 1024);
                                  const auto played = static_cast<opengold::GoldBoxGame>(game);
                                  const auto folder =
                                      application_settings(*this).game_folder(played);
                                  opengold::original::Content content;
                                  content.game = played;
                                  if (!folder.is_empty())
                                  {
                                      content = opengold::load_original_content(
                                          presentation::path_from_godot(folder), played);
                                  }
                                  restore_original(bytes, std::move(content));
                                  loaded = true;
                              });
    return loaded;
}

// Only the acting character can take an action, so choosing one stops showing
// another party member; otherwise a click on the target would be ignored.
void CombatView::select_acting_character()
{
    if (demo_ && demo_->has_combat())
    {
        selected_ = demo_.snapshot().actor;
    }
}

void CombatView::select_mode(const String &verb)
{
    error_.clear();
    select_acting_character();
    mode_ = spell_verb(verb.utf8().get_data(), spell_slot_);
    if (mode_ == "dash" || mode_ == "dodge" || mode_ == "disengage")
    {
        immediate(verb);
        return;
    }
    required_node<ScrollContainer>(*this, "BattlefieldScroll").grab_focus();
    refresh();
}

void CombatView::cantrip_selected(std::int64_t index)
{
    auto *choices = &required_node<OptionButton>(*this, "%ActionChoices/Spells/Cantrip");
    if (index < 0 || index >= choices->get_item_count())
    {
        return;
    }
    cantrip_ =
        String(choices->get_item_metadata(static_cast<std::int32_t>(index))).utf8().get_data();
    mode_ = "move";
    refresh();
}

bool CombatView::matches_item(const Command &command) const
{
    return (command.verb != "throw" || command.item == thrown_item_) &&
           ((!command.verb.starts_with("light_") && !command.verb.starts_with("nick_")) ||
            command.item == light_item_);
}

void CombatView::weapon_selected(std::int64_t index)
{
    auto *choices = &required_node<OptionButton>(*this, "%Weapons");
    if (!demo_ || !demo_->has_combat() || index < 0 || index >= choices->get_item_count())
    {
        return;
    }
    for (const auto &c : demo_.legal_commands())
    {
        if (c.verb == "weapon_select" &&
            c.item == static_cast<unsigned>(choices->get_item_id(static_cast<std::int32_t>(index))))
        {
            act(c);
            return;
        }
    }
}

void CombatView::use_cunning_action()
{
    auto *choices = &required_node<OptionButton>(*this, "%CunningAction");
    if (choices->get_selected() < 0 ||
        required_node<Button>(*this, "%UseCunningAction").is_disabled())
    {
        return;
    }
    const String key = choices->get_item_metadata(choices->get_selected());
    const String verb = key.get_slice("#", 0);
    if (verb.begins_with("light_"))
    {
        light_item_ = static_cast<unsigned>(key.get_slice("#", 1).to_int());
        required_node<Button>(*this, "%UseCunningAction").release_focus();
        select_mode(verb);
    }
    else if (verb == "lay_on_hands" || verb == "lay_on_hands_cure" ||
             verb == "lay_on_hands_restore" || verb == "martial_arts" ||
             verb.begins_with("flurry_") || verb == "bardic_inspiration")
    {
        // A touched ally is chosen on the battlefield, like a spell target.
        required_node<Button>(*this, "%UseCunningAction").release_focus();
        select_mode(verb);
    }
    else
    {
        immediate(verb);
    }
}

void CombatView::cunning_selected(std::int64_t)
{
    refresh();
}

void CombatView::cast_cantrip()
{
    if (!cantrip_.empty())
    {
        select_mode(gs(cantrip_));
    }
}

void CombatView::thrown_selected(std::int64_t index)
{
    auto *choices = &required_node<OptionButton>(*this, "%ThrownWeapon");
    if (index < 0 || index >= choices->get_item_count())
    {
        return;
    }
    thrown_item_ = choices->get_item_id(static_cast<std::int32_t>(index));
    mode_ = "move";
    refresh();
}

void CombatView::item_selected(std::int64_t index)
{
    if (index < 0 || index >= static_cast<std::int64_t>(item_verbs_.size()))
    {
        return;
    }
    item_verb_ = item_verbs_[static_cast<std::size_t>(index)];
    mode_ = "move";
    refresh();
}

// A gear action aimed at a creature is selected for a click on its target; one
// with no target (Take off shield) is used at once.
void CombatView::use_item()
{
    if (item_verb_.empty() || !demo_ || !demo_->has_combat())
    {
        return;
    }
    required_node<Button>(*this, "%UseItemAction").release_focus();
    const auto &offered = demo_.legal_commands();
    if (item_verb_.starts_with(original_action_prefix))
    {
        const auto chosen = std::find_if(offered.begin(), offered.end(),
                                         [&](const auto &c)
                                         {
                                             return original_action_key(c) == item_verb_;
                                         });
        if (chosen == offered.end())
        {
            return;
        }
        if (aims_square(chosen->verb))
        {
            // Each launch begins aimed at the nearest enemy, a landing below.
            mode_ = chosen->verb;
            square_cell_ = first_square_cell(square_cells());
        }
        if (chosen->verb == "bandage" || aims_square(chosen->verb))
        {
            // The dying member, or the square to launch at, is chosen on the
            // battlefield.
            select_mode(gs(chosen->verb));
            return;
        }
        act(*chosen);
        return;
    }
    const bool targeted =
        std::any_of(offered.begin(), offered.end(),
                    [&](const auto &c)
                    {
                        return c.verb == item_verb_ && c.target && c.target != c.actor;
                    });
    if (targeted)
    {
        select_mode(gs(item_verb_));
    }
    else
    {
        immediate(gs(item_verb_));
    }
}

void CombatView::begin_throw()
{
    if (required_node<Button>(*this, "%Throw").is_disabled())
    {
        return;
    }
    required_node<Button>(*this, "%Throw").release_focus();
    select_mode("throw");
}

void CombatView::spell_slot()
{
    spell_slot_ = spell_slot_ == 1 ? 2 : 1;
    mode_ = "move";
    refresh();
}

void CombatView::adjust_zoom(int percentage_points)
{
    const int current = static_cast<int>(std::lround(combat_zoom_ * 100));
    const int next = std::clamp(current + percentage_points, 10, 1000);
    if (next == current)
    {
        return;
    }
    followed_.reset();
    combat_zoom_ = next / 100.0;
    // The next fight opens at this zoom, as the Options menu's would.
    settings::save_combat_zoom(next);
    layout();
    refresh();
    // ScrollContainer applies its new child bounds during the layout pass.
    zoom_center_frames_ = 2;
}

void CombatView::select_party_slot(int slot)
{
    if (campaign_ && !flee_mode_ && slot >= 0 &&
        static_cast<unsigned>(slot) < campaign_->state().slots.size())
    {
        select_party(campaign_->state().slots[static_cast<unsigned>(slot)]);
    }
}

void CombatView::select_party(EntityId id)
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    const auto &state = demo_.snapshot();
    if (state.free_movement)
    {
        return;
    }
    const auto selected = std::find_if(state.combatants.begin(), state.combatants.end(),
                                       [&](const auto &a)
                                       {
                                           return a.id == id && a.side == rules::Side::party;
                                       });
    if (selected == state.combatants.end())
    {
        return;
    }
    selected_ = id;
    error_.clear();
    followed_.reset();
    center_on(selected->cell);
    refresh();
}

void CombatView::move_selected(Cell direction)
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    const auto &state = demo_.snapshot();
    const auto explain = [&](const char *message)
    {
        error_ = message;
        refresh();
    };
    if (state.outcome != Outcome::ongoing)
    {
        return;
    }
    if (state.reaction_pending)
    {
        explain("Resolve the opportunity attack or decline the reaction before moving.");
        return;
    }
    if (state.actor != selected_)
    {
        explain("It is not the selected character's turn.");
        return;
    }
    const auto selected = std::find_if(state.combatants.begin(), state.combatants.end(),
                                       [&](const auto &a)
                                       {
                                           return a.id == selected_ && a.side == rules::Side::party;
                                       });
    if (selected == state.combatants.end())
    {
        return;
    }
    const Cell destination{selected->cell.x + direction.x, selected->cell.y + direction.y};
    const auto &offered = demo_.legal_commands();
    if (!state.battlefield.contains(destination))
    {
        // Moving off the edge flees the fight, as in the original.
        const auto flee = std::find_if(offered.begin(), offered.end(),
                                       [&](const auto &c)
                                       {
                                           return c.verb == "flee" && c.destination == destination;
                                       });
        if (flee != offered.end())
        {
            act(*flee);
        }
        else
        {
            explain(N_(
                "You cannot run off the battlefield now: an enemy is faster, you have no movement left, or you must stay."));
        }
        return;
    }
    const auto enemy = std::find_if(state.combatants.begin(), state.combatants.end(),
                                    [&](const auto &a)
                                    {
                                        return a.side != selected->side && !a.dead &&
                                               rules::covers(a.cell, a.footprint, destination);
                                    });
    if (enemy != state.combatants.end())
    {
        const auto attack = std::find_if(offered.begin(), offered.end(),
                                         [&](const auto &c)
                                         {
                                             return c.verb == "melee" && c.actor == selected_ &&
                                                    c.target == enemy->id;
                                         });
        if (attack != offered.end())
        {
            act(*attack);
        }
        else
        {
            explain(selected->action ? "That enemy cannot be attacked from this square."
                                     : "This character has already used their action.");
        }
        return;
    }
    const auto move = std::find_if(offered.begin(), offered.end(),
                                   [&](const auto &c)
                                   {
                                       return c.verb == "move" && c.actor == selected_ &&
                                              c.destination == destination;
                                   });
    if (move != offered.end())
    {
        act(*move);
    }
    else if (std::any_of(state.combatants.begin(), state.combatants.end(),
                         [&](const auto &a)
                         {
                             return !a.dead && rules::covers(a.cell, a.footprint, destination);
                         }))
    {
        explain("That square is occupied.");
    }
    else if (blocks_movement(state.battlefield.at(destination)))
    {
        explain("That square is blocked by terrain.");
    }
    else
    {
        explain("That square is out of movement range. End the turn or use Dash if available.");
    }
}

bool CombatView::aims_area(std::string_view verb) const
{
    if (!demo_ || !demo_->has_combat())
    {
        return false;
    }
    const auto &offered = demo_.legal_commands();
    return std::any_of(offered.begin(), offered.end(),
                       [&](const auto &c)
                       {
                           return c.verb == verb && c.aims_area;
                       });
}

void CombatView::aim_area_at(Cell cell)
{
    for (const auto &c : demo_.legal_commands())
    {
        if (c.verb == "area_move" && c.destination == cell)
        {
            act(c);
            return;
        }
    }
}

// The squares the selected Buck Rogers command is offered at
// (ground_commands): those the readied launcher or grenade reaches, or those
// a flyer can land on.
std::vector<Cell> CombatView::square_cells() const
{
    std::vector<Cell> cells;
    if (!demo_ || !demo_->has_combat())
    {
        return cells;
    }
    for (const auto &command : demo_.legal_commands())
    {
        if (command.verb == mode_ && aims_square(mode_))
        {
            cells.push_back(command.destination);
        }
    }
    return cells;
}

// The keyboard's square starts on the nearest enemy one can launch at, else
// on the square offered nearest the actor (a flyer lands where it is).
Cell CombatView::first_square_cell(const std::vector<Cell> &cells) const
{
    const auto &state = demo_.snapshot();
    const auto actor = std::ranges::find(state.combatants, state.actor, &rules::CombatantView::id);
    if (actor == state.combatants.end())
    {
        return cells.front();
    }
    const auto distance_from_actor = [&](Cell cell)
    {
        return std::max(std::abs(cell.x - actor->cell.x), std::abs(cell.y - actor->cell.y));
    };
    std::optional<Cell> nearest;
    int nearest_distance = std::numeric_limits<int>::max();
    for (const auto &enemy : state.combatants)
    {
        if (mode_ != "launch" || enemy.side == actor->side || enemy.dead || enemy.fled ||
            std::ranges::find(cells, enemy.cell) == cells.end())
        {
            continue;
        }
        if (const int distance = distance_from_actor(enemy.cell); distance < nearest_distance)
        {
            nearest = enemy.cell;
            nearest_distance = distance;
        }
    }
    return nearest.value_or(*std::ranges::min_element(cells, {}, distance_from_actor));
}

// An arrow moves the chosen square to the next square offered that way.
void CombatView::step_square_cell(Cell direction)
{
    const auto cells = square_cells();
    const auto &board = demo_.snapshot().battlefield;
    for (Cell at{square_cell_.x + direction.x, square_cell_.y + direction.y}; board.contains(at);
         at = {at.x + direction.x, at.y + direction.y})
    {
        if (std::ranges::find(cells, at) != cells.end())
        {
            square_cell_ = at;
            break;
        }
    }
    refresh();
}

void CombatView::act_at_square(Cell cell)
{
    for (const auto &c : demo_.legal_commands())
    {
        if (c.verb == mode_ && aims_square(mode_) && c.destination == cell)
        {
            act(c);
            return;
        }
    }
}

void CombatView::immediate(const String &verb)
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    auto wanted = std::string(verb.utf8().get_data());
    const auto &state = demo_.snapshot();
    if (state.effect_targeting && wanted == "end")
    {
        wanted = "effect_skip";
    }
    // While choosing a spell's creatures, End casts on those chosen.
    if (state.spell_targeting && wanted == "end")
    {
        wanted = "spell_cast";
    }
    if (state.area_targeting && wanted == "end")
    {
        wanted = "area_cast";
    }
    // React answers whichever reaction is asked: an opportunity attack, Shield,
    // Deflect Attacks or its redirect, Hellish Rebuke or a Giant Ancestry boon.
    const auto &legal = demo_.legal_commands();
    for (const char *reaction :
         {"shield", "deflect", "redirect", "rebuke", "giant_boon", "stones_endurance",
          "storms_thunder", "retaliate", "uncanny_dodge", "superior_defense"})
    {
        if (wanted == "opportunity" && std::any_of(legal.begin(), legal.end(),
                                                   [&](const auto &c)
                                                   {
                                                       return c.verb == reaction;
                                                   }))
        {
            wanted = reaction;
        }
    }
    // The Initiative dialog's feature button uses the feature its owner has.
    if (wanted == "uncanny_metabolism" &&
        std::any_of(legal.begin(), legal.end(),
                    [&](const auto &c)
                    {
                        return c.verb == "persistent_rage" &&
                               presentation::initiative_command(*this, c);
                    }))
    {
        wanted = "persistent_rage";
    }
    if (std::none_of(state.combatants.begin(), state.combatants.end(),
                     [&](const auto &a)
                     {
                         return a.id == state.actor && a.side == rules::Side::party;
                     }))
    {
        return;
    }
    for (const auto &c : demo_.legal_commands())
    {
        if (c.verb == wanted && presentation::initiative_command(*this, c) &&
            ((wanted != "effect_use" && wanted != "effect_skip") ||
             c.item == presentation::optional_effect_item(*this, state)))
        {
            act(c);
            return;
        }
    }
    if (state.reaction_pending && wanted == "end")
    {
        error_ = "Resolve the opportunity attack or decline the reaction before ending the turn.";
        refresh();
    }
}

namespace
{
// Slow enough to follow at 100% zoom, where a shot is a small mark on the field.
constexpr double missile_squares_per_second = 8.0;
constexpr double missile_shortest_seconds = 0.3;
constexpr double missile_tumble_seconds = 0.08;
// How far a miss flies on beyond its target.
constexpr float missile_miss_squares = 4.0F;

Missile missile_of(const std::string &verb, const CombatantView &shooter)
{
    if (verb.starts_with("throw_"))
    {
        return Missile::flask;
    }
    if (verb == "throw" || verb == "light_throw" || verb == "nick_throw")
    {
        return Missile::axe;
    }
    if (verb == "light_ranged" || verb == "nick_ranged")
    {
        return Missile::arrow;
    }
    return verb == "shoot" || verb == "ranged" || verb.starts_with("ranged_")
               ? shooter.ranged_missile
               : Missile::none;
}

Vector2 combatant_center(const CombatantView &combatant)
{
    return Vector2(static_cast<real_t>(combatant.cell.x), static_cast<real_t>(combatant.cell.y)) +
           Vector2(static_cast<real_t>(combatant.footprint.width),
                   static_cast<real_t>(combatant.footprint.height)) *
               0.5F;
}

const CombatantView *combatant_of(const Snapshot &snapshot, EntityId id)
{
    const auto found = std::find_if(snapshot.combatants.begin(), snapshot.combatants.end(),
                                    [&](const auto &combatant)
                                    {
                                        return combatant.id == id;
                                    });
    return found == snapshot.combatants.end() ? nullptr : &*found;
}

const char *missile_name(Missile missile)
{
    switch (missile)
    {
    case Missile::arrow:
        return "arrow";
    case Missile::axe:
        return "axe";
    case Missile::flask:
        return "flask";
    case Missile::stone:
        return "stone";
    case Missile::boulder:
        return "boulder";
    case Missile::none:
        break;
    }
    return "none";
}
} // namespace

void CombatView::launch_missile(const Command &command, const Snapshot &before,
                                const Snapshot &after)
{
    const auto *shooter = combatant_of(after, command.actor);
    const auto *target = combatant_of(after, command.target);
    const auto *target_before = combatant_of(before, command.target);
    if (!shooter || !target || !target_before || missile_art_.arrow[0].is_null())
    {
        return;
    }
    const auto missile = missile_of(command.verb, *shooter);
    if (missile == Missile::none)
    {
        return;
    }
    const auto from = combatant_center(*shooter), aim = combatant_center(*target);
    const auto line = aim - from;
    if (line.length() <= 0.0F)
    {
        return;
    }
    // A reaction is offered only against a roll that hit, and waits for the
    // player; the hit shows as the shot arrives.
    const bool hit = after.reaction_pending ||
                     target->hit_points + target->temporary_hp.amount <
                         target_before->hit_points + target_before->temporary_hp.amount;
    const auto to = hit ? aim : aim + line.normalized() * missile_miss_squares;
    missile_flights_.push_back(
        {command.actor, missile, from, to, aim, 0.0,
         std::max(missile_shortest_seconds,
                  static_cast<double>(from.distance_to(to)) / missile_squares_per_second)});
    if (shooter->side != rules::Side::party)
    {
        // So a shot from art that shows no such weapon can be traced afterwards.
        log_diagnostic(LogPriority::info, "combat",
                       shooter->name + " fires (" + command.verb + ") showing its " +
                           (shooter->weapon_set_shown == rules::WeaponSetShown::ranged
                                ? "ranged"
                                : "staged or melee") +
                           " weapon set");
    }
}

Ref<ImageTexture> CombatView::missile_texture(const MissileFlight &flight) const
{
    if (flight.missile == Missile::arrow)
    {
        // The nearest of eight facings, clockwise from north; +y is south.
        const auto line = flight.to - flight.from;
        const auto octant =
            static_cast<int>(std::lround(std::atan2(line.x, -line.y) / (std::numbers::pi / 4.0)));
        return missile_art_.arrow[static_cast<std::size_t>((octant + 8) % 8)];
    }
    const auto frame = static_cast<std::size_t>(flight.elapsed / missile_tumble_seconds) % 2;
    return missile_art_.tumbling.at(flight.missile)[frame];
}

// What is in the air, for the checks.
Array CombatView::missiles_in_flight() const
{
    Array flights;
    for (const auto &flight : missile_flights_)
    {
        Dictionary entry;
        entry["actor"] = static_cast<std::int64_t>(flight.actor);
        entry["missile"] = missile_name(flight.missile);
        entry["from"] = flight.from;
        entry["to"] = flight.to;
        entry["target"] = flight.target;
        entry["texture"] = missile_texture(flight);
        flights.push_back(entry);
    }
    return flights;
}

namespace
{
constexpr double spell_squares_per_second = 12.0;
constexpr double spell_shortest_travel_seconds = 0.3;
// Darts and blessings land one after another, not as a single flash.
constexpr double spell_target_delay_seconds = 0.14;
// An area spreads out from its center or its caster.
constexpr double spell_spread_seconds_per_square = 0.04;
constexpr double spell_longest_spread_seconds = 0.7;
// How far a spell attack that misses flies on beyond its target.
constexpr float spell_miss_squares = 3.0F;
// Huge areas show this many arrivals, each drawn larger, to keep drawing cheap.
constexpr std::size_t spell_most_arrivals = 40;

Color effect_color(std::uint32_t rgb)
{
    return Color(static_cast<float>((rgb >> 16) & 0xFF) / 255.0F,
                 static_cast<float>((rgb >> 8) & 0xFF) / 255.0F,
                 static_cast<float>(rgb & 0xFF) / 255.0F);
}

String effect_text(std::string_view text)
{
    return String::utf8(text.data(), static_cast<int64_t>(text.size()));
}

// The squares of an aimed area, spreading out from where it starts.
PackedVector3Array area_arrivals(const AreaTargeting &area, Vector2 origin, float &size)
{
    const std::size_t stride = (area.cells.size() + spell_most_arrivals - 1) / spell_most_arrivals;
    size = std::sqrt(static_cast<float>(std::max<std::size_t>(stride, 1)));
    PackedVector3Array arrivals;
    for (std::size_t index = 0; index < area.cells.size();
         index += std::max<std::size_t>(stride, 1))
    {
        const Vector2 square(static_cast<float>(area.cells[index].x) + 0.5F,
                             static_cast<float>(area.cells[index].y) + 0.5F);
        const auto delay = std::min(static_cast<double>(square.distance_to(origin)) *
                                        spell_spread_seconds_per_square,
                                    spell_longest_spread_seconds);
        arrivals.push_back(Vector3(square.x, square.y, static_cast<float>(delay)));
    }
    return arrivals;
}
} // namespace

// Starts what a cast spell looks like, once it has really been cast: choosing its
// creatures or aiming its area shows nothing yet.
void CombatView::launch_spell_effects(const Command &command, const Snapshot &before,
                                      const Snapshot &after)
{
    if (command.verb == "spell_cancel" || after.spell_targeting || after.area_targeting)
    {
        return;
    }
    std::string verb = command.verb;
    std::vector<EntityId> targets{command.target};
    const AreaTargeting *area = nullptr;
    if (before.area_targeting)
    {
        area = &*before.area_targeting;
        verb = area->verb;
    }
    else if (before.spell_targeting)
    {
        verb = before.spell_targeting->verb;
        targets = before.spell_targeting->chosen;
        if (command.verb != "spell_cast")
        {
            targets.push_back(command.target);
        }
    }
    const auto *effect = presentation::spell_effect_for_verb(verb);
    const auto *caster = combatant_of(before, command.actor);
    if (!effect || !caster)
    {
        return;
    }
    const auto from = combatant_center(*caster);
    const auto start = [&](Vector2 to, PackedVector3Array arrivals, double delay, bool missed)
    {
        SpellCast cast{effect, from, to, std::move(arrivals), missed, -delay};
        if (!effect->travel.empty())
        {
            cast.travel_seconds =
                std::max(spell_shortest_travel_seconds,
                         static_cast<double>(from.distance_to(to)) / spell_squares_per_second);
        }
        cast.seconds = cast.travel_seconds;
        if (!missed)
        {
            double latest = 0.0;
            for (const auto &arrival : cast.arrivals)
            {
                latest = std::max(latest, static_cast<double>(arrival.z));
            }
            cast.seconds += latest + static_cast<double>(effect->seconds);
        }
        spell_casts_.push_back(std::move(cast));
    };
    if (area)
    {
        const Vector2 center(static_cast<float>(area->center.x) + 0.5F,
                             static_cast<float>(area->center.y) + 0.5F);
        float size = 1.0F;
        auto arrivals = area_arrivals(*area, area->spell.from_caster ? from : center, size);
        start(center, std::move(arrivals), 0.0, false);
        spell_casts_.back().size_scale = size;
        return;
    }
    double delay = 0.0;
    for (const auto target : targets)
    {
        // A creature can leave the fight by the spell, so look where it stood.
        const auto *target_before = combatant_of(before, target);
        const auto *target_after = combatant_of(after, target);
        const auto &aimed_at = target_before ? *target_before : *caster;
        const auto to = combatant_center(aimed_at);
        const bool struck = after.reaction_pending || !target_before || !target_after ||
                            target_after->hit_points + target_after->temporary_hp.amount <
                                target_before->hit_points + target_before->temporary_hp.amount;
        const bool missed = effect->flies_past && !struck && to != from;
        const auto line = to - from;
        PackedVector3Array arrivals;
        arrivals.push_back(Vector3(to.x, to.y, 0.0F));
        start(missed ? to + line.normalized() * spell_miss_squares : to, std::move(arrivals), delay,
              missed);
        delay += spell_target_delay_seconds;
    }
}

// The spells being shown, for the checks.
PackedStringArray CombatView::spell_effects_in_play() const
{
    PackedStringArray names;
    for (const auto &cast : spell_casts_)
    {
        names.push_back(effect_text(cast.effect->spell));
    }
    return names;
}

// Every spell's look, for the checks and the contact sheet.
Array CombatView::spell_effect_rows() const
{
    Array rows;
    for (const auto &effect : presentation::spell_effects)
    {
        Dictionary row;
        row["spell"] = effect_text(effect.spell);
        row["travel"] = effect_text(effect.travel);
        row["arrive"] = effect_text(effect.arrive);
        row["color"] = effect_color(effect.color);
        row["accent"] = effect_color(effect.accent);
        row["seconds"] = effect.seconds;
        row["size"] = effect.size;
        row["amount"] = effect.amount;
        rows.push_back(row);
    }
    return rows;
}

bool CombatView::attacks_own_side(const Command &command) const
{
    if (!campaign_ || ally_attack_confirmed_ || command.intent != rules::Intent::hostile ||
        !command.target || command.target == command.actor || is_quick(command.actor))
    {
        return false;
    }
    const auto state = demo_.snapshot();
    const auto side_of = [&](EntityId id) -> std::optional<rules::Side>
    {
        const auto unit = std::ranges::find(state.combatants, id, &rules::CombatantView::id);
        return unit == state.combatants.end() ? std::nullopt : std::optional{unit->side};
    };
    return side_of(command.actor) == rules::Side::party &&
           side_of(command.target) == rules::Side::party;
}

void CombatView::attack_ally()
{
    auto &window = required_node<Window>(*this, "AttackAlly");
    window.hide();
    if (!ally_attack_)
    {
        return;
    }
    const auto chosen = *std::exchange(ally_attack_, std::nullopt);
    demo_.change().attack_allies(chosen.actor);
    // Turning the companions renewed the commands: the same attack, anew.
    for (const auto &c : demo_.legal_commands())
    {
        if (c.actor == chosen.actor && c.target == chosen.target && c.verb == chosen.verb &&
            c.item == chosen.item && c.destination == chosen.destination)
        {
            ally_attack_confirmed_ = true;
            act(c);
            ally_attack_confirmed_ = false;
            return;
        }
    }
    refresh();
}

void CombatView::spare_ally()
{
    required_node<Window>(*this, "AttackAlly").hide();
    ally_attack_.reset();
    refresh();
}

void CombatView::ally_attack_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        required_node<Window>(*this, "AttackAlly").set_input_as_handled();
        spare_ally();
    }
}

void CombatView::continue_battle()
{
    required_node<Window>(*this, "ContinueBattle").hide();
    demo_.change().answer_continue(true);
    refresh();
}

void CombatView::end_battle()
{
    required_node<Window>(*this, "ContinueBattle").hide();
    demo_.change().answer_continue(false);
    refresh();
}

void CombatView::continue_battle_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        required_node<Window>(*this, "ContinueBattle").set_input_as_handled();
        end_battle();
    }
}

// Asks "Continue Battle" while the won fight waits for the answer.
void CombatView::show_continue_question()
{
    auto &question = required_node<Window>(*this, "ContinueBattle");
    const bool asking = demo_ && demo_->has_combat() && demo_->asking_to_continue();
    if (!asking)
    {
        if (question.is_visible())
        {
            question.hide();
        }
        return;
    }
    if (!question.is_visible())
    {
        question.popup_centered();
        required_node<Button>(question, "End").grab_focus();
    }
}

void CombatView::act(Command command)
{
    if (attacks_own_side(command))
    {
        const auto state = demo_.snapshot();
        const auto target =
            std::ranges::find(state.combatants, command.target, &rules::CombatantView::id);
        ally_attack_ = command;
        required_node<Label>(*this, "AttackAlly/Text")
            .set_text(i18n::format(N_("Attack {name}, an ally? Your allies will turn on you."),
                                   {{"name", String::utf8(target->name.c_str())}}));
        required_node<Window>(*this, "AttackAlly").popup_centered();
        required_node<Button>(*this, "AttackAlly/Spare").grab_focus();
        return;
    }
    try
    {
        const auto before = demo_.snapshot();
        if (demo_.change().submit(command))
        {
            const auto after = demo_.snapshot();
            unsigned sound = 0;
            if (command.verb == "melee" || command.verb == "opportunity")
            {
                const auto previous =
                    std::find_if(before.combatants.begin(), before.combatants.end(),
                                 [&](const auto &actor)
                                 {
                                     return actor.id == command.target;
                                 });
                const auto current = std::find_if(after.combatants.begin(), after.combatants.end(),
                                                  [&](const auto &actor)
                                                  {
                                                      return actor.id == command.target;
                                                  });
                sound = (previous != before.combatants.end() && current != after.combatants.end() &&
                         current->hit_points < previous->hit_points)
                            ? 7
                            : 9;
            }
            else if (command.verb == "shoot" || command.verb == "ranged" || command.verb == "throw")
            {
                sound = 6;
            }
            else if (command.verb == "chill_touch" || command.verb == "shocking_grasp" ||
                     command.verb == "eldritch_blast" || command.verb == "ray_of_frost" ||
                     command.verb == "fire_bolt" || command.verb == "poison_spray" ||
                     command.verb == "sacred_flame" || command.verb == "magic_missile" ||
                     command.verb == "magic_missile_2" || command.verb == "scorching_ray" ||
                     command.verb == "blindness" || command.verb == "inflict_wounds" ||
                     command.verb == "inflict_wounds_2")
            {
                sound = 2;
            }
            // Under the original rules a spell sounds as it goes off: Fireball
            // its own, Lightning Bolt its own, any other the casting's
            // (magic.pas, CastSpell).
            for (auto entry = after.log_entries.begin() +
                              static_cast<std::ptrdiff_t>(
                                  std::min(before.log_entries.size(), after.log_entries.size()));
                 entry != after.log_entries.end(); ++entry)
            {
                if (entry->message.source != "{name} casts {spell}.")
                {
                    continue;
                }
                const auto spell = std::ranges::find(entry->message.arguments, std::string("spell"),
                                                     &MessageArgument::name);
                const std::string name =
                    spell == entry->message.arguments.end() ? "" : spell->value;
                sound = name == "Fireball" ? 11 : name == "Lightning Bolt" ? 8 : 2;
            }
            launch_missile(command, before, after);
            launch_spell_effects(command, before, after);
            if (sound)
            {
                action_seconds_[command.actor] = 1.0;
                if (attack_sound_)
                {
                    play_effect(*attack_sound_, sound);
                }
            }
            bool moved = false, dead = false;
            for (const auto &actor : after.combatants)
            {
                const auto previous =
                    std::find_if(before.combatants.begin(), before.combatants.end(),
                                 [&](const auto &old)
                                 {
                                     return old.id == actor.id;
                                 });
                if (previous == before.combatants.end())
                {
                    continue;
                }
                moved = moved || actor.cell != previous->cell;
                dead = dead || (actor.dead && !previous->dead);
            }
            if (dead && death_sound_)
            {
                play_effect(*death_sound_, 5);
            }
            if (moved && effect_sound_)
            {
                play_effect(*effect_sound_, 10);
            }
            mode_ = "move";
            effect_target_index_ = 0;
            ai_delay_ = 0;
            error_.clear();
            refresh();
        }
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
    }
}

void CombatView::initiative_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        required_node<Window>(*this, "InitiativeChoice").set_input_as_handled();
        immediate("initiative_keep");
    }
}

void CombatView::optional_effect_input(const Ref<InputEvent> &event)
{
    if (presentation::escape_pressed(event))
    {
        required_node<Window>(*this, "OptionalEffect").set_input_as_handled();
        immediate("effect_skip");
    }
}

void CombatView::_input(const Ref<InputEvent> &event)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  respond_to_input(event);
                              });
}

void CombatView::respond_to_input(const Ref<InputEvent> &event)
{
    if (required_node<Window>(*this, "InitiativeChoice").is_visible())
    {
        return;
    }
    if (required_node<Window>(*this, "OptionalEffect").is_visible())
    {
        return;
    }
    if (required_node<Window>(*this, "NickAttack").is_visible())
    {
        return;
    }
    if (required_node<Window>(*this, "TemporaryHP").is_visible() ||
        required_node<Window>(*this, "TacticalMind").is_visible())
    {
        return;
    }
    if (!is_visible_in_tree() || !demo_ || Engine::get_singleton()->is_editor_hint())
    {
        return;
    }
    const Ref<InputEventKey> key = event;
    const bool activates_control = key.is_valid() && (key->get_keycode() == Key::KEY_ENTER ||
                                                      key->get_keycode() == Key::KEY_KP_ENTER ||
                                                      key->get_keycode() == Key::KEY_SPACE);
    if (activates_control &&
        bool(required_node<Control>(*this, "PartyRowsBounds").call("member_has_focus")))
    {
        return;
    }
    // While fleeing, the AI acts for the party; keys and clicks do not.
    if (const Ref<InputEventMouseButton> click = event;
        flee_mode_ &&
        (key.is_valid() || (click.is_valid() && click->get_button_index() == MOUSE_BUTTON_LEFT)))
    {
        return;
    }
    // Copies, only while choosing an effect's target: act() changes the
    // combat, which drops the cached snapshot and commands.
    if (demo_->has_combat() && demo_.snapshot().effect_targeting &&
        presentation::effect_target_input(
            event, Snapshot(demo_.snapshot()), std::vector<Command>(demo_.legal_commands()),
            effect_target_index_,
            [&](const Command &c)
            {
                act(c);
            },
            [&]
            {
                refresh();
            }))
    {
        get_viewport()->set_input_as_handled();
        return;
    }
    if (key.is_valid() && key->is_pressed() && !key->is_echo() && demo_->has_combat() &&
        demo_.snapshot().free_movement)
    {
        if (key->get_keycode() == Key::KEY_ESCAPE ||
            (key->get_keycode() == Key::KEY_SPACE &&
             required_node<Button>(*this, "%End").has_focus()))
        {
            immediate("end");
            get_viewport()->set_input_as_handled();
            return;
        }
    }
    // Let Items choose an action and Use activate it with the keyboard.
    // These guards precede square targeting so Enter cannot launch while
    // either control is focused.
    if (key.is_valid() &&
        (required_node<OptionButton>(*this, "%ItemAction").has_focus() ||
         required_node<OptionButton>(*this, "%ItemAction").get_popup()->is_visible() ||
         (required_node<Button>(*this, "%UseItemAction").has_focus() &&
          (key->get_keycode() == Key::KEY_ENTER || key->get_keycode() == Key::KEY_KP_ENTER ||
           key->get_keycode() == Key::KEY_SPACE))))
    {
        return;
    }
    if (key.is_valid() &&
        (required_node<OptionButton>(*this, "%ThrownWeapon").has_focus() ||
         required_node<OptionButton>(*this, "%ThrownWeapon").get_popup()->is_visible()))
    {
        return;
    }
    if (key.is_valid() && key->is_pressed() && !key->is_echo() &&
        (mode_ == "stabilize" || mode_ == "throw" ||
         (mode_.starts_with("light_") || mode_.starts_with("nick_"))) &&
        demo_->has_combat())
    {
        const auto &state = demo_.snapshot();
        const auto active =
            std::find_if(state.combatants.begin(), state.combatants.end(),
                         [&](const auto &a)
                         {
                             return a.id == state.actor && a.side == rules::Side::party;
                         });
        std::vector<Command> targets;
        for (const auto &command : demo_.legal_commands())
        {
            if (command.verb == mode_ && matches_item(command))
            {
                targets.push_back(command);
            }
        }
        if (active != state.combatants.end() && !targets.empty())
        {
            const auto found = std::find_if(targets.begin(), targets.end(),
                                            [&](const auto &c)
                                            {
                                                return c.target == aid_target_;
                                            });
            const auto index = found == targets.end()
                                   ? std::size_t{0}
                                   : static_cast<std::size_t>(found - targets.begin());
            const auto code = key->get_keycode();
            if (code == Key::KEY_LEFT || code == Key::KEY_RIGHT)
            {
                aid_target_ = targets[(index + (code == Key::KEY_RIGHT ? 1 : targets.size() - 1)) %
                                      targets.size()]
                                  .target;
                refresh();
                get_viewport()->set_input_as_handled();
                return;
            }
            if (code == Key::KEY_SPACE)
            {
                act(targets[index]);
                get_viewport()->set_input_as_handled();
                return;
            }
        }
    }
    // Launching or landing (Buck Rogers): arrows choose the square, Space or
    // Enter acts on it and Escape cancels.
    if (key.is_valid() && key->is_pressed() && !key->is_echo() && aims_square(mode_) &&
        demo_->has_combat())
    {
        const auto code = key->get_keycode();
        if (code == Key::KEY_ESCAPE)
        {
            mode_ = "move";
            refresh();
            get_viewport()->set_input_as_handled();
            return;
        }
        if (code == Key::KEY_SPACE || code == Key::KEY_ENTER || code == Key::KEY_KP_ENTER)
        {
            act_at_square(square_cell_);
            get_viewport()->set_input_as_handled();
            return;
        }
        if (const auto step = movement_direction(code, key->is_shift_pressed()))
        {
            step_square_cell(*step);
            get_viewport()->set_input_as_handled();
            return;
        }
    }
    if (auto *focus = get_viewport()->gui_get_focus_owner();
        activates_control && focus &&
        required_node<Control>(*this, "CommandScroll").is_ancestor_of(focus))
    {
        return;
    }
    if (key.is_valid() && (required_node<OptionButton>(*this, "%Weapons").has_focus() ||
                           required_node<OptionButton>(*this, "%Weapons").get_popup()->is_visible()))
    {
        return;
    }
    if (key.is_valid() &&
        (required_node<OptionButton>(*this, "%CunningAction").has_focus() ||
         required_node<OptionButton>(*this, "%CunningAction").get_popup()->is_visible() ||
         required_node<OptionButton>(*this, "%ActionChoices/Spells/Cantrip").has_focus() ||
         required_node<OptionButton>(*this, "%ActionChoices/Spells/Cantrip")
             .get_popup()
             ->is_visible()))
    {
        return;
    }
    if (key.is_valid() && key->is_pressed() && !key->is_echo() && !key->is_ctrl_pressed() &&
        demo_->has_combat())
    {
        // Pool of Radiance's STING (combat.pas, ManualControl): launched with
        // --sting, Alt+X on a member's turn under the player wins the fight.
        if (key->get_keycode() == Key::KEY_X && key->is_alt_pressed() &&
            settings::flag("--sting") && !quick_turn(demo_.snapshot()) &&
            demo_.change().sting_victory())
        {
            mode_ = "move";
            refresh();
            get_viewport()->set_input_as_handled();
            return;
        }
        if (quick_key(key->get_keycode()))
        {
            get_viewport()->set_input_as_handled();
            return;
        }
        // Aiming an area spell (CLASS-5): arrows move the preview, Space or Enter
        // casts and Escape cancels. With an area spell selected, Space or Enter
        // starts aiming.
        if (demo_.snapshot().area_targeting)
        {
            const auto code = key->get_keycode();
            if (code == Key::KEY_SPACE || code == Key::KEY_ENTER || code == Key::KEY_KP_ENTER)
            {
                immediate("area_cast");
            }
            else if (code == Key::KEY_ESCAPE)
            {
                immediate("spell_cancel");
            }
            else if (const auto step = movement_direction(code, key->is_shift_pressed()))
            {
                const auto aim = *demo_.snapshot().area_targeting;
                aim_area_at({aim.center.x + step->x * aim.step, aim.center.y + step->y * aim.step});
            }
            get_viewport()->set_input_as_handled();
            return;
        }
        if (aims_area(mode_) &&
            (key->get_keycode() == Key::KEY_SPACE || key->get_keycode() == Key::KEY_ENTER ||
             key->get_keycode() == Key::KEY_KP_ENTER))
        {
            immediate(gs(mode_));
            get_viewport()->set_input_as_handled();
            return;
        }
        // While choosing a spell's creatures, Space casts and Escape cancels.
        if (demo_.snapshot().spell_targeting &&
            (key->get_keycode() == Key::KEY_SPACE || key->get_keycode() == Key::KEY_ESCAPE))
        {
            immediate(key->get_keycode() == Key::KEY_SPACE ? "spell_cast" : "spell_cancel");
            get_viewport()->set_input_as_handled();
            return;
        }
        if (key->get_keycode() == Key::KEY_ESCAPE &&
            (mode_ == "stabilize" || mode_ == "throw" ||
             (mode_.starts_with("light_") || mode_.starts_with("nick_"))))
        {
            mode_ = "move";
            refresh();
            get_viewport()->set_input_as_handled();
            return;
        }
        if (key->get_keycode() == Key::KEY_ESCAPE && mode_ == "move" &&
            std::ranges::any_of(demo_.legal_commands(),
                                [](const auto &command)
                                {
                                    return command.verb == "undo_move";
                                }))
        {
            immediate("undo_move");
            get_viewport()->set_input_as_handled();
            return;
        }
        if (const auto direction = movement_direction(key->get_keycode(), key->is_shift_pressed()))
        {
            move_selected(*direction);
            get_viewport()->set_input_as_handled();
            return;
        }
        if (key->get_keycode() == Key::KEY_A)
        {
            std::vector<std::string> actions;
            for (const auto &command : demo_.legal_commands())
            {
                if (command.verb != "end" && command.verb != "weapon_select" &&
                    std::find(actions.begin(), actions.end(), command.verb) == actions.end())
                {
                    actions.push_back(command.verb);
                }
            }
            if (!actions.empty())
            {
                select_acting_character();
                // A new choice replaces an error about the last one, so the
                // prompt shows the action now selected.
                error_.clear();
                const auto current = std::find(actions.begin(), actions.end(), mode_);
                mode_ = actions[current == actions.end()
                                    ? 0
                                    : (static_cast<std::size_t>(current - actions.begin()) + 1) %
                                          actions.size()];
                if ((mode_.starts_with("light_") || mode_.starts_with("nick_")))
                {
                    for (const auto &c : demo_.legal_commands())
                    {
                        if (c.verb == mode_)
                        {
                            light_item_ = c.item;
                            break;
                        }
                    }
                }
                refresh();
            }
            get_viewport()->set_input_as_handled();
            return;
        }
        if (key->get_keycode() == Key::KEY_Z)
        {
            spell_slot();
            get_viewport()->set_input_as_handled();
            return;
        }
        if (key->get_keycode() == Key::KEY_SPACE)
        {
            const auto &offered = demo_.legal_commands();
            // An action without a target, such as Rage or Wild Shape, is used at once.
            const auto untargeted =
                std::find_if(offered.begin(), offered.end(),
                             [&](const auto &c)
                             {
                                 return c.verb == mode_ && mode_ != "move" && !aims_square(mode_) &&
                                        !c.target && !c.aims_area && c.destination == Cell{} &&
                                        matches_item(c);
                             });
            if (untargeted != offered.end())
            {
                immediate(gs(mode_));
                get_viewport()->set_input_as_handled();
                return;
            }
            const auto target =
                std::find_if(offered.begin(), offered.end(),
                             [&](const auto &c)
                             {
                                 return c.verb == mode_ && matches_item(c) && c.target == selected_;
                             });
            if (target != offered.end())
            {
                act(*target);
            }
            get_viewport()->set_input_as_handled();
            return;
        }
    }
    if (!defeated() && key.is_valid() && key->is_pressed() && !key->is_echo() &&
        key->get_keycode() == Key::KEY_ENTER)
    {
        if (demo_->waiting())
        {
            next();
        }
        else
        {
            immediate("end");
        }
        get_viewport()->set_input_as_handled();
        return;
    }
    if (!demo_->has_combat())
    {
        return;
    }
    auto *scroll = &required_node<ScrollContainer>(*this, "BattlefieldScroll");
    const Ref<InputEventMouseMotion> motion = event;
    if (motion.is_valid())
    {
        update_hover(motion->get_position());
    }
    if (motion.is_valid() && panning_)
    {
        if (!motion->get_button_mask().has_flag(MouseButtonMask::MOUSE_BUTTON_MASK_MIDDLE))
        {
            panning_ = false;
            return;
        }
        const auto inverse = get_global_transform_with_canvas().affine_inverse();
        const auto delta = inverse.basis_xform(motion->get_relative());
        required_node<Node>(*this, "CombatLayout").call("pan_by", delta);
        get_viewport()->set_input_as_handled();
        return;
    }
    const Ref<InputEventMouseButton> mouse = event;
    if (mouse.is_null())
    {
        return;
    }
    if (mouse->get_button_index() == MouseButton::MOUSE_BUTTON_MIDDLE && !mouse->is_pressed())
    {
        panning_ = false;
        return;
    }
    const auto local =
        get_global_transform_with_canvas().affine_inverse().xform(mouse->get_position());
    // Keep clicks on the scrollbars out of combat targeting.
    if (!scroll->get_rect().has_point(local))
    {
        return;
    }
    if (bool(required_node<Node>(*this, "CombatLayout")
                 .call("is_on_scrollbar", mouse->get_position())))
    {
        return;
    }
    if (mouse->get_button_index() == MouseButton::MOUSE_BUTTON_MIDDLE && mouse->is_pressed())
    {
        panning_ = true;
        scroll->grab_focus();
        get_viewport()->set_input_as_handled();
        return;
    }
    if (defeated() || !mouse->is_pressed())
    {
        return;
    }
    const auto canvas = required_node<Control>(*this, "BattlefieldScroll/Canvas")
                            .get_global_transform_with_canvas()
                            .affine_inverse()
                            .xform(mouse->get_position());
    const Vector2i chosen =
        required_node<Node>(*this, "CombatLayout").call("cell_at_canvas", canvas, combat_zoom_);
    const Cell cell{chosen.x, chosen.y};
    // Area spells (CLASS-5): a left click aims (starting the aim when the spell
    // is selected), a right click casts at the preview.
    const bool aiming = demo_.snapshot().area_targeting.has_value();
    if (aiming && mouse->get_button_index() == MouseButton::MOUSE_BUTTON_RIGHT)
    {
        immediate("area_cast");
        get_viewport()->set_input_as_handled();
        return;
    }
    if (mouse->get_button_index() != MouseButton::MOUSE_BUTTON_LEFT)
    {
        return;
    }
    scroll->grab_focus();
    if (aiming || aims_area(mode_))
    {
        if (!aiming)
        {
            immediate(gs(mode_));
        }
        aim_area_at(cell);
        get_viewport()->set_input_as_handled();
        return;
    }
    const auto &s = demo_.snapshot();
    // A click on an ally that the selected action can target casts on it
    // instead of selecting it; these modes always target.
    const auto &offered_here = demo_.legal_commands();
    const bool targets_clicked =
        std::any_of(offered_here.begin(), offered_here.end(),
                    [&](const auto &c)
                    {
                        if (c.verb != mode_ || !c.target)
                        {
                            return false;
                        }
                        const auto target = std::find_if(s.combatants.begin(), s.combatants.end(),
                                                         [&](const auto &a)
                                                         {
                                                             return a.id == c.target;
                                                         });
                        return target != s.combatants.end() && target->cell == cell;
                    });
    if (!s.free_movement && !s.effect_targeting && !targets_clicked && mode_ != "stabilize" &&
        mode_ != "aim" && !aims_square(mode_) && mode_ != "bandage" && mode_ != "lay_on_hands" &&
        mode_ != "lay_on_hands_cure" && mode_ != "lay_on_hands_restore" && mode_ != "chill_touch" &&
        mode_ != "poison_spray" && mode_ != "sacred_flame" && mode_ != "shocking_grasp" &&
        mode_ != "eldritch_blast" && mode_ != "ray_of_frost")
    {
        for (const auto &a : s.combatants)
        {
            if (a.side == rules::Side::party && !a.dead && !a.fled &&
                rules::covers(a.cell, a.footprint, cell))
            {
                select_party(a.id);
                get_viewport()->set_input_as_handled();
                return;
            }
        }
    }
    const auto current = std::find_if(s.combatants.begin(), s.combatants.end(),
                                      [&](const auto &a)
                                      {
                                          return a.id == s.actor;
                                      });
    if (current == s.combatants.end() || current->side != rules::Side::party ||
        selected_ != s.actor)
    {
        return;
    }
    for (const auto &c : demo_.legal_commands())
    {
        if (c.verb == mode_ && matches_item(c))
        {
            if ((c.verb == "move" || c.verb == "effect_push" || aims_square(c.verb) ||
                 (c.verb == "aim" && !c.target)) &&
                c.destination == cell)
            {
                act(c);
                get_viewport()->set_input_as_handled();
                return;
            }
            if (c.target && c.verb != "effect_push")
            {
                const auto target = std::find_if(s.combatants.begin(), s.combatants.end(),
                                                 [&](const auto &a)
                                                 {
                                                     return a.id == c.target;
                                                 });
                if (target != s.combatants.end() && target->cell == cell)
                {
                    act(c);
                    get_viewport()->set_input_as_handled();
                    return;
                }
            }
        }
    }
    if (mode_ == "move" &&
        std::max(std::abs(cell.x - current->cell.x), std::abs(cell.y - current->cell.y)) == 1)
    {
        move_selected({cell.x - current->cell.x, cell.y - current->cell.y});
    }
    else
    {
        error_ = "That square is not a legal destination or target for the selected action.";
        refresh();
    }
    get_viewport()->set_input_as_handled();
}

void CombatView::update_hover(const Vector2 &pointer)
{
    auto *panel = &required_node<PanelContainer>(*this, "HoverInfo");
    panel->hide();
    if (!demo_ || !demo_->has_combat() || panning_)
    {
        return;
    }
    const auto local = get_global_transform_with_canvas().affine_inverse().xform(pointer);
    if (!required_node<ScrollContainer>(*this, "BattlefieldScroll").get_rect().has_point(local))
    {
        return;
    }
    const auto canvas = required_node<Control>(*this, "BattlefieldScroll/Canvas")
                            .get_global_transform_with_canvas()
                            .affine_inverse()
                            .xform(pointer);
    const Vector2i chosen =
        required_node<Node>(*this, "CombatLayout").call("cell_at_canvas", canvas, combat_zoom_);
    const Cell cell{chosen.x, chosen.y};
    const auto &state = demo_.snapshot();
    if (!state.battlefield.contains(cell))
    {
        return;
    }
    const auto npc = [&](EntityId id) -> std::optional<std::reference_wrapper<const PartyMember>>
    {
        if (!campaign_)
        {
            return {};
        }
        const auto &roster = campaign_->state().roster;
        const auto member =
            std::find_if(roster.begin(), roster.end(),
                         [&](const auto &candidate)
                         {
                             return candidate.id == id && !candidate.npc_source.empty();
                         });
        return member == roster.end() ? std::nullopt : std::optional{std::cref(*member)};
    };
    const auto found = std::find_if(state.combatants.begin(), state.combatants.end(),
                                    [&](const auto &actor)
                                    {
                                        return !actor.dead && !actor.fled && !actor.surrendered &&
                                               rules::covers(actor.cell, actor.footprint, cell) &&
                                               (actor.side == rules::Side::opposition ||
                                                npc(actor.id).has_value());
                                    });
    if (found == state.combatants.end())
    {
        return;
    }
    const auto npc_member = npc(found->id);
    const auto closest = std::min_element(
        state.combatants.begin(), state.combatants.end(),
        [&](const auto &a, const auto &b)
        {
            const auto distance = [&](const CombatantView &target)
            {
                if (target.side != rules::Side::party || !target.conscious)
                {
                    return std::numeric_limits<int>::max();
                }
                return std::max(std::abs(target.cell.x - cell.x), std::abs(target.cell.y - cell.y));
            };
            return distance(a) < distance(b);
        });
    const bool adjacent =
        closest != state.combatants.end() && closest->side == rules::Side::party &&
        closest->conscious &&
        std::max(std::abs(closest->cell.x - cell.x), std::abs(closest->cell.y - cell.y)) <= 1;
    const auto &weapon =
        adjacent || !found->ranged_attack_available ? found->melee_weapon : found->ranged_weapon;
    String type = found->type_name.empty() ? gs(found->name) : i18n::text(found->type_name);
    String weapon_name = weapon.empty() ? i18n::text("Unspecified") : i18n::text(weapon);
    if (npc_member)
    {
        type = gs(found->name) + " (" + i18n::text("NPC") + ")";
        weapon_name = i18n::text("Unarmed");
        for (const auto id : npc_member->get().equipped)
        {
            if (const auto item = npc_member->get().character.inventory().find(id))
            {
                const auto key = opengold::rules::base_item_key(item->get().definition_id);
                if (key == "longsword" || key == "shortsword" || key == "short_sword" ||
                    key == "dagger" || key == "mace" || key == "quarterstaff" ||
                    key == "scimitar" || key == "shortbow" || key == "longbow")
                {
                    weapon_name = gs(item->get().name);
                    break;
                }
            }
        }
    }
    auto details = i18n::format("{type}\nAC {ac}  HP {hp}/{maximum}\nWeapon: {weapon}",
                                {{"type", type},
                                 {"ac", found->armor_class},
                                 {"hp", found->hit_points},
                                 {"maximum", found->max_hit_points},
                                 {"weapon", weapon_name}});
    // Every status effect, such as Burning or Hold Person, and what it does,
    // so a player can see them on an enemy.
    if (!found->status_effects.empty())
    {
        details += "\n" + presentation::status_effect_lines(found->status_effects, true);
    }
    required_node<Label>(*this, "HoverInfo/Details").set_text(details);
    required_node<Node>(*this, "CombatLayout").call("place_hover", local);
    panel->show();
}

void CombatView::refresh()
{
    if (!ready_)
    {
        return;
    }
    const bool loaded = demo_ && demo_->has_combat();
    static const Snapshot none;
    const auto &s = loaded ? demo_.snapshot() : none;
    if (loaded)
    {
        for (const auto &actor : s.combatants)
        {
            const auto [entry, first_seen] = known_dead_.emplace(actor.id, actor.dead);
            if (!first_seen)
            {
                if (actor.dead && !entry->second)
                {
                    skull_seconds_[actor.id] = 1.0;
                }
                entry->second = actor.dead;
            }
        }
    }
    show_continue_question();
    bool player = false;
    // A Quick member's turn is the computer's: none of its controls show.
    const bool computer = loaded && quick_turn(s);
    String turn = !demo_                    ? i18n::text(N_("Unable to load rules"))
                  : demo_->status().empty() ? String()
                                            : i18n::text(demo_->status());
    if (loaded && s.outcome == Outcome::ongoing)
    {
        for (const auto &a : s.combatants)
        {
            if (a.id == s.actor)
            {
                player = a.side == rules::Side::party && !computer;
                turn = i18n::format(
                    s.reaction_pending
                        ? N_("Round {round} / {name} reaction\nMove {feet} ft | {action}")
                        : N_("Round {round} / {name} turn\nMove {feet} ft | {action}"),
                    {{"round", s.round},
                     {"name", gs(a.name)},
                     {"feet", a.movement_feet},
                     {"action", i18n::text(a.action ? N_("Action ready") : N_("Action spent"))}});
                turn += "\n" + (a.status_messages.empty()
                                    ? i18n::text(a.status)
                                    : i18n::render(a.status_messages).replace("\n", " | "));
            }
        }
    }
    if (loaded && s.outcome != Outcome::ongoing)
    {
        turn = i18n::text(s.outcome == Outcome::victory ? N_("Victory")
                          : s.outcome == Outcome::fled  ? N_("Your party flees the battle.")
                                                        : N_("Party incapacitated / defeat"));
    }
    if (player && last_actor_ && last_actor_ != s.actor)
    {
        selected_ = s.actor;
    }
    if ((!selected_ || s.free_movement || s.effect_targeting) && player)
    {
        selected_ = s.actor;
    }
    // The highlight follows a member the computer plays, so the player sees who acts.
    if (computer)
    {
        selected_ = s.actor;
    }
    if (loaded)
    {
        last_actor_ = s.actor;
    }
    required_node<Label>(*this, "StatusStack/Turn").set_text(turn);
    String roster;
    for (const auto &a : s.combatants)
    {
        roster += String(a.id == s.actor ? "> " : "  ") + String::num_int64(a.id) + " " +
                  presentation::bbcode_literal(gs(a.name)) + "  " +
                  presentation::hp_text(a.hit_points, a.max_hit_points, a.dead, a.temporary_hp,
                                        a.hp_messages) +
                  "  " + i18n::format("AC {ac}", {{"ac", a.armor_class}}) + "\n";
        if (!a.status_effects.empty())
        {
            roster += "    " +
                      presentation::bbcode_literal(
                          presentation::status_effect_lines(a.status_effects, false))
                          .replace("\n", "\n    ") +
                      "\n";
        }
    }
    required_node<RichTextLabel>(*this, "StatusStack/Roster").call("render", roster);
    for (unsigned slot = 0; slot < 8; ++slot)
    {
        auto *label = &required_node<RichTextLabel>(*this, gs("%PartyHP" + std::to_string(slot)));
        const auto id = campaign_ ? campaign_->state().slots[slot] : 0;
        label->set_visible(static_cast<bool>(id));
        if (!id)
        {
            continue;
        }
        const auto found = std::find_if(s.combatants.begin(), s.combatants.end(),
                                        [&](const auto &a)
                                        {
                                            return a.id == id;
                                        });
        if (found == s.combatants.end())
        {
            label->hide();
            continue;
        }
        const auto &a = *found;
        auto stats = presentation::hp_text(a.hit_points, a.max_hit_points, a.dead, a.temporary_hp,
                                           a.hp_messages) +
                     "  " + i18n::format("AC {ac}", {{"ac", a.armor_class}});
        PackedStringArray conditions;
        const auto add_condition = [&conditions](const rules::Message &message)
        {
            const auto name = i18n::render(message);
            if (!name.is_empty() && !conditions.has(name))
            {
                conditions.append(name);
            }
        };
        for (const auto &condition : a.conditions)
        {
            add_condition(condition);
        }
        for (const auto &effect : a.status_effects)
        {
            add_condition(effect.name);
        }
        if (!conditions.is_empty())
        {
            stats += "\n" + presentation::bbcode_literal(String::utf8(" · ").join(conditions));
        }
        label->call("render", stats);
    }
    const auto active = std::find_if(s.combatants.begin(), s.combatants.end(),
                                     [&](const auto &a)
                                     {
                                         return a.id == s.actor;
                                     });
    auto *cantrips = &required_node<OptionButton>(*this, "%ActionChoices/Spells/Cantrip");
    static const std::vector<std::string> no_cantrips;
    const auto &known = player && s.outcome == Outcome::ongoing && active != s.combatants.end()
                            ? active->known_cantrips
                            : no_cantrips;
    if (std::find(known.begin(), known.end(), mode_) != known.end())
    {
        cantrip_ = mode_;
    }
    if (std::find(known.begin(), known.end(), cantrip_) == known.end())
    {
        cantrip_ = known.empty() ? "" : known.front();
    }
    // Preserve the live popup and keyboard selection during unrelated refreshes.
    bool changed = cantrips->get_item_count() != static_cast<int>(known.size());
    for (int i = 0; !changed && i < cantrips->get_item_count(); ++i)
    {
        changed = String(cantrips->get_item_metadata(i)) != gs(known[i]);
    }
    if (changed)
    {
        cantrips->clear();
        for (const auto &id : known)
        {
            const char *label = id == "fire_bolt"        ? N_("Fire Bolt")
                                : id == "poison_spray"   ? N_("Poison Spray")
                                : id == "sacred_flame"   ? N_("Sacred Flame")
                                : id == "chill_touch"    ? N_("Chill Touch")
                                : id == "shocking_grasp" ? N_("Shocking Grasp")
                                : id == "eldritch_blast" ? N_("Eldritch Blast")
                                : id == "ray_of_frost"   ? N_("Ray of Frost")
                                                         : nullptr;
            cantrips->add_item(label ? i18n::text(label) : gs(id));
            cantrips->set_item_metadata(cantrips->get_item_count() - 1, gs(id));
        }
    }
    if (!known.empty())
    {
        cantrips->select(
            static_cast<int>(std::find(known.begin(), known.end(), cantrip_) - known.begin()));
    }
    // The group goes too, so a row without spells has no empty slot to wrap.
    for (const char *name : {"%ActionChoices/Spells", "%ActionChoices/Spells/CantripLabel",
                             "%ActionChoices/Spells/Cantrip", "%ActionChoices/Spells/CastCantrip"})
    {
        required_node<Control>(*this, name).set_visible(!known.empty());
    }
    unsigned rushes = 0, capacity = 0;
    if (active != s.combatants.end())
    {
        for (const auto &pool : active->resources)
        {
            if (pool.id == "adrenaline_rush")
            {
                rushes = pool.remaining;
                capacity = pool.capacity;
            }
        }
    }
    const bool show_rush = player && capacity && s.outcome == Outcome::ongoing;
    required_node<Button>(*this, "%ActionChoices/AdrenalineRush").set_visible(show_rush);
    required_node<Button>(*this, "%ActionChoices/Dash").set_visible(show_rush);
    required_node<Button>(*this, "%ActionChoices/AdrenalineRush")
        .set_text(i18n::format("Adrenaline Rush ({remaining}/{maximum})",
                               {{"remaining", rushes}, {"maximum", capacity}}));
    unsigned surges = 0, surge_capacity = 0;
    if (active != s.combatants.end())
    {
        for (const auto &pool : active->resources)
        {
            if (pool.id == "action_surge")
            {
                surges = pool.remaining;
                surge_capacity = pool.capacity;
            }
        }
    }
    required_node<Button>(*this, "%ActionChoices/ActionSurge")
        .set_visible(player && surge_capacity && s.outcome == Outcome::ongoing);
    required_node<Button>(*this, "%ActionChoices/ActionSurge")
        .set_text(i18n::format("Action Surge ({remaining}/{maximum})",
                               {{"remaining", surges}, {"maximum", surge_capacity}}));
    auto *modal = &required_node<Window>(*this, "TemporaryHP");
    if (player && s.temporary_hp_offer)
    {
        const auto &offer = *s.temporary_hp_offer;
        required_node<Label>(*this, "TemporaryHP/Text")
            .set_text(i18n::format(
                "Choose Temporary HP\n\nCurrent: {current} — {current_source}\nNew: {offered} — {offered_source}\n\nThe amounts do not add. The Bonus Action and use are already spent.",
                {{"current", offer.current.amount},
                 {"current_source", presentation::temporary_hp_source(offer.current)},
                 {"offered", offer.offered.amount},
                 {"offered_source", presentation::temporary_hp_source(offer.offered)}}));
        if (!modal->is_visible())
        {
            modal->popup_centered();
            required_node<Button>(*this, "TemporaryHP/Keep").grab_focus();
        }
    }
    else if (modal->is_visible())
    {
        modal->hide();
        if (show_rush)
        {
            required_node<Button>(*this, "%ActionChoices/AdrenalineRush").grab_focus();
        }
    }
    auto *mind = &required_node<Window>(*this, "TacticalMind");
    if (player && s.ability_check_choice)
    {
        const auto &check = *s.ability_check_choice;
        const bool mind_was_hidden = !mind->is_visible();
        required_node<Label>(*this, "TacticalMind/Text")
            .set_text(i18n::format(
                "Failed Medicine check: d20 {roll} + {modifier} = {total} vs DC {dc}.\nSecond Wind uses: {uses}\n\nAdd 1d10. Spend one use only if the check succeeds.\nThe original Action is already spent.",
                {{"roll", check.natural},
                 {"modifier", check.modifier},
                 {"total", check.total},
                 {"dc", check.difficulty},
                 {"uses", check.resource_uses}}));
        if (mind_was_hidden)
        {
            mind->popup_centered();
            required_node<Button>(*this, "TacticalMind/Use").grab_focus();
        }
    }
    else if (mind->is_visible())
    {
        mind->hide();
        required_node<Button>(*this, "%End").grab_focus();
    }
    required_node<Button>(*this, "Continue")
        .set_visible(demo_ && (demo_->waiting() || (loaded && s.outcome != Outcome::ongoing)));
    required_node<Button>(*this, "%End")
        .set_visible(!required_node<Button>(*this, "Continue").is_visible());
    required_node<Button>(*this, "%End")
        .set_text(i18n::text(s.effect_targeting                      ? N_("Skip effect")
                             : s.spell_targeting || s.area_targeting ? N_("Cast spell")
                             : s.free_movement                       ? "Finish free move"
                                                                     : "End turn"));
    if (s.free_movement)
    {
        mode_ = "move";
    }
    if (s.effect_targeting)
    {
        mode_ = s.effect_targeting->verb;
    }
    if (s.spell_targeting)
    {
        mode_ = s.spell_targeting->verb;
    }
    if (s.area_targeting)
    {
        mode_ = s.area_targeting->verb;
    }
    static const std::vector<Command> no_commands;
    const auto &offered = loaded ? demo_.legal_commands() : no_commands;
    // The original rules aim a spell as it goes off: its creatures or square
    // are clicked on the battlefield (docs/CAMPAIGN-GUIDE.md, step 8a).
    if (std::any_of(offered.begin(), offered.end(),
                    [](const auto &c)
                    {
                        return c.verb == "aim";
                    }))
    {
        mode_ = "aim";
    }
    else if (mode_ == "aim")
    {
        mode_ = "move";
    }
    // A flyer can only land: its squares are shown at once, the chosen one
    // by it.
    if (player && mode_ != "land" &&
        std::ranges::any_of(offered,
                            [](const auto &c)
                            {
                                return c.verb == "land";
                            }))
    {
        mode_ = "land";
        square_cell_ = first_square_cell(square_cells());
    }
    if (aims_square(mode_))
    {
        const auto cells = square_cells();
        if (!player || cells.empty())
        {
            mode_ = "move";
        }
        else if (std::ranges::find(cells, square_cell_) == cells.end())
        {
            square_cell_ = first_square_cell(cells);
        }
    }
    const auto enabled = [&](std::string_view verb)
    {
        return player &&
               std::any_of(
                   offered.begin(), offered.end(),
                   [&](const auto &c)
                   {
                       return c.verb == verb ||
                              (verb == "end" && s.effect_targeting && c.verb == "effect_skip") ||
                              (verb == "end" && s.spell_targeting && c.verb == "spell_cast") ||
                              (verb == "end" && s.area_targeting && c.verb == "area_cast");
                   });
    };
    auto *thrown = &required_node<OptionButton>(*this, "%ThrownWeapon");
    presentation::SignalsBlocked thrown_quiet(*thrown);
    thrown->clear();
    const auto throwing = std::find_if(s.combatants.begin(), s.combatants.end(),
                                       [&](const auto &a)
                                       {
                                           return a.id == s.actor && a.side == rules::Side::party;
                                       });
    if (throwing != s.combatants.end())
    {
        for (const auto &option : throwing->thrown_weapons)
        {
            const auto label = i18n::render(option.label);
            thrown->add_item(label, option.item);
            thrown->set_item_disabled(thrown->get_item_count() - 1, !option.available);
        }
    }
    int throw_index = -1;
    for (int i = 0; i < thrown->get_item_count(); ++i)
    {
        if (thrown->get_item_id(i) == static_cast<int>(thrown_item_))
        {
            throw_index = i;
        }
    }
    if (throw_index < 0 && thrown->get_item_count())
    {
        throw_index = 0;
    }
    if (throw_index >= 0)
    {
        thrown->select(throw_index);
        thrown_item_ = thrown->get_item_id(throw_index);
    }
    else
    {
        thrown_item_ = 0;
    }
    thrown_quiet.unblock();
    thrown->set_tooltip_text(throw_index >= 0 ? thrown->get_item_text(throw_index) : String());
    const bool show_thrown = s.outcome == Outcome::ongoing && thrown->get_item_count() > 0;
    for (const char *name : {"%ThrownWeaponLabel", "%ThrownWeapon", "%Throw"})
    {
        required_node<Control>(*this, name).set_visible(show_thrown);
    }
    const bool can_throw =
        player && std::any_of(offered.begin(), offered.end(),
                              [&](const auto &c)
                              {
                                  return c.verb == "throw" && c.item == thrown_item_;
                              });
    thrown->set_disabled(!enabled("throw"));
    required_node<Button>(*this, "%Throw").set_disabled(!can_throw);
    // Items: the gear actions this character can take now (GEAR-1).
    auto *items = &required_node<OptionButton>(*this, "%ItemAction");
    presentation::SignalsBlocked items_quiet(*items);
    items->clear();
    item_verbs_.clear();
    if (player && throwing != s.combatants.end())
    {
        for (const std::string_view verb : {"torch", "throw_oil", "throw_alchemists_fire",
                                            "throw_acid", "shoot", "javelin_lightning"})
        {
            const auto command = std::find_if(offered.begin(), offered.end(),
                                              [&](const auto &c)
                                              {
                                                  return c.verb == verb;
                                              });
            if (command == offered.end())
            {
                continue;
            }
            auto label = i18n::text(command->label);
            if (verb.starts_with("throw_"))
            {
                for (const auto &[gear, left] : throwing->thrown_gear_left)
                {
                    if (gear == verb.substr(6))
                    {
                        label =
                            i18n::format("{action} ({count} left)",
                                         {{"action", label}, {"count", static_cast<int>(left)}});
                    }
                }
            }
            items->add_item(label, static_cast<int>(item_verbs_.size()));
            item_verbs_.emplace_back(verb);
        }
        // Potions, wands, the necklace and dust (MAGIC-3), by the item's name,
        // and the spells on scrolls (MAGIC-6).
        for (const auto &command : offered)
        {
            const bool from_item = command.verb.ends_with("_item") ||
                                   command.verb.find("_scroll") != std::string::npos;
            if (command.actor == throwing->id && from_item &&
                std::find(item_verbs_.begin(), item_verbs_.end(), command.verb) ==
                    item_verbs_.end())
            {
                items->add_item(i18n::text(command.label), static_cast<int>(item_verbs_.size()));
                item_verbs_.push_back(command.verb);
            }
        }
        // The original rules' own actions (docs/CAMPAIGN-GUIDE.md): a spell to
        // cast or an item's power to use, Guard, Delay, turning undead and
        // bandaging, and what a spell asks as it goes off: Fire Shield's
        // flames, a Delayed Blast Fireball's delay, Done and Abort; and the
        // Buck Rogers games' own commands.
        const bool buck_rogers = opengold::is_buck_rogers(opengold::original::game_of(s.identity));
        for (const auto &command : offered)
        {
            auto label = original_action_label(command);
            if (label.is_empty() && buck_rogers)
            {
                label = buck_rogers_action_label(command);
            }
            const auto key = original_action_key(command);
            if (command.actor != throwing->id || label.is_empty() ||
                std::find(item_verbs_.begin(), item_verbs_.end(), key) != item_verbs_.end())
            {
                continue;
            }
            items->add_item(label, static_cast<int>(item_verbs_.size()));
            item_verbs_.push_back(key);
        }
        // Last, so that it is never what the list offers ahead of an item.
        const auto doff = std::find_if(offered.begin(), offered.end(),
                                       [](const auto &c)
                                       {
                                           return c.verb == "doff_shield";
                                       });
        if (doff != offered.end())
        {
            items->add_item(i18n::text(doff->label), static_cast<int>(item_verbs_.size()));
            item_verbs_.emplace_back(doff->verb);
        }
    }
    const auto chosen = std::find(item_verbs_.begin(), item_verbs_.end(), item_verb_);
    item_verb_ = chosen != item_verbs_.end() ? *chosen
                 : item_verbs_.empty()       ? std::string{}
                                             : item_verbs_.front();
    if (!item_verbs_.empty())
    {
        items->select(static_cast<int>(
            std::find(item_verbs_.begin(), item_verbs_.end(), item_verb_) - item_verbs_.begin()));
    }
    items_quiet.unblock();
    const bool show_items = s.outcome == Outcome::ongoing && !item_verbs_.empty();
    for (const char *name : {"%ItemActionLabel", "%ItemAction", "%UseItemAction"})
    {
        required_node<Control>(*this, name).set_visible(show_items);
    }
    for (const auto &[node, verb] : action_buttons)
    {
        required_node<Button>(*this, node).set_disabled(!enabled(spell_verb(verb, spell_slot_)));
    }
    const auto cunning_actor = std::find_if(s.combatants.begin(), s.combatants.end(),
                                            [&](const auto &a)
                                            {
                                                return a.id == (player ? s.actor : selected_);
                                            });
    const bool ongoing = s.outcome == Outcome::ongoing;
    const bool show_stabilize =
        s.outcome == Outcome::ongoing && std::any_of(s.combatants.begin(), s.combatants.end(),
                                                     [](const auto &a)
                                                     {
                                                         return !a.dead && a.hit_points == 0;
                                                     });
    required_node<Button>(*this, "%Stabilize").set_visible(show_stabilize);
    required_node<Button>(*this, "%Stabilize").set_disabled(!enabled("stabilize"));
    const bool show_standing =
        ongoing && cunning_actor != s.combatants.end() && cunning_actor->prone;
    required_node<Button>(*this, "%StandUp").set_visible(show_standing);
    required_node<Button>(*this, "%StandUp").set_disabled(!enabled("stand_up"));
    const auto *choice_actor = cunning_actor != s.combatants.end() && s.outcome == Outcome::ongoing
                                   ? &*cunning_actor
                                   : nullptr;
    presentation::refresh_weapons(*this, choice_actor, player);
    presentation::refresh_bonus_attacks(*this, choice_actor, offered, player);
    presentation::refresh_nick(*this, choice_actor, player && !s.reaction_pending);
    presentation::refresh_initiative(*this, s, offered);
    presentation::refresh_optional_effect(*this, s.optional_effect_choice, player);
    if (s.reaction_pending)
    {
        required_node<Button>(*this, "%Nick").hide();
    }
    required_node<Button>(*this, "%ActionChoices/Spells/CastCantrip")
        .set_disabled(cantrip_.empty() || !enabled(cantrip_));
    required_node<Button>(*this, "%ActionChoices/ActionSurge")
        .set_disabled(!enabled("action_surge"));
    required_node<Button>(*this, "%ActionChoices/AdrenalineRush")
        .set_disabled(!enabled("adrenaline_rush"));
    required_node<Button>(*this, "SpellSlot")
        .set_text(i18n::format("Slot level {level}", {{"level", spell_slot_}}));
    required_node<Button>(*this, "SpellSlot")
        .set_disabled(!enabled("magic_missile") && !enabled("magic_missile_2") &&
                      !enabled("cure_wounds") && !enabled("cure_wounds_2") &&
                      !enabled("healing_word") && !enabled("healing_word_2"));
    for (const auto &[node, verb] :
         std::array<std::pair<const char *, const char *>, 5>{{{"Move", "move"},
                                                               {"%End", "end"},
                                                               {"SecondWind", "second_wind"},
                                                               {"%React", "opportunity"},
                                                               {"%Decline", "decline"}}})
    {
        required_node<Button>(*this, node).set_disabled(!enabled(verb));
    }
    if (enabled("shield") || enabled("deflect") || enabled("redirect") || enabled("rebuke") ||
        enabled("giant_boon") || enabled("stones_endurance") || enabled("storms_thunder") ||
        enabled("retaliate") || enabled("uncanny_dodge") || enabled("superior_defense"))
    {
        required_node<Button>(*this, "%React").set_disabled(false);
    }
    {
        const bool party_turn = loaded && s.outcome == Outcome::ongoing && player;
        const bool reaction =
            loaded && s.outcome == Outcome::ongoing && s.reaction_pending && player;
        required_node<Button>(*this, "%End").set_visible(party_turn && !reaction && !flee_mode_);
        required_node<Button>(*this, "%Quick").set_visible(party_turn && !reaction && !flee_mode_);
        required_node<Button>(*this, "%TakeControl").set_visible(computer);
        // M switches it on any turn; the button shows while the computer plays.
        required_node<Button>(*this, "%QuickMagic").set_visible(computer);
        required_node<Button>(*this, "%QuickMagic")
            .set_text(quick_magic() ? i18n::text(N_("Quick magic: On"))
                                    : i18n::text(N_("Quick magic: Off")));
        // Flee is offered while any party member could still run off the field.
        required_node<Button>(*this, "%Flee")
            .set_visible(party_turn && !reaction && !flee_mode_ &&
                         std::any_of(s.combatants.begin(), s.combatants.end(),
                                     [](const auto &a)
                                     {
                                         return a.can_flee;
                                     }));
        required_node<Button>(*this, "%React").set_visible(reaction);
        required_node<Button>(*this, "%Decline").set_visible(reaction);
        // React names the reaction asked about: Shield, Hellish Rebuke and so on.
        String react = i18n::text("Opportunity attack");
        for (const auto &c : offered)
        {
            if (c.verb == "shield" || c.verb == "deflect" || c.verb == "redirect" ||
                c.verb == "rebuke" || c.verb == "giant_boon" || c.verb == "stones_endurance" ||
                c.verb == "storms_thunder" || c.verb == "retaliate" || c.verb == "uncanny_dodge" ||
                c.verb == "superior_defense")
            {
                react = i18n::text(c.label);
                break;
            }
        }
        required_node<Button>(*this, "%React").set_text(react);
    }
    required_node<Button>(*this, "Continue").set_disabled(!demo_ || !demo_->waiting());
    required_node<Button>(*this, "Save").set_disabled(!loaded || demo_->is_slums());
    required_node<Button>(*this, "Load").set_disabled(!loaded || demo_->is_slums());
    required_node<Button>(*this, "Revisit")
        .set_disabled(!loaded || !demo_->script_complete() || s.outcome != Outcome::victory);
    const bool missile_shield =
        std::any_of(offered.begin(), offered.end(),
                    [](const auto &c)
                    {
                        return c.verb == "shield" && c.label == "Cast Shield against Magic Missile";
                    });
    String action = i18n::text("Move");
    for (const auto &command : offered)
    {
        if (command.verb == mode_ && matches_item(command))
        {
            action = i18n::text(command.label);
            break;
        }
    }
    // What the player does with the selected action: click a square to move, a
    // creature it aims at, or Space for one without a target or only on oneself
    // (Action Surge).
    const auto selected_prompt = [&](const std::vector<Command> &commands, const String &name)
    {
        if (mode_ == "move")
        {
            return i18n::format("Selected: {action}. Click a highlighted square.",
                                {{"action", name}});
        }
        const bool targeted =
            std::any_of(commands.begin(), commands.end(),
                        [&](const auto &c)
                        {
                            return c.verb == mode_ && c.target && c.target != c.actor;
                        });
        return targeted
                   ? i18n::format("Selected: {action}. Click a highlighted creature.",
                                  {{"action", name}})
                   : i18n::format("Selected: {action}. Press Space to use it.", {{"action", name}});
    };
    required_node<Label>(*this, "Prompt")
        .set_text(
            !error_.empty()             ? i18n::text(error_)
            : demo_ && demo_->waiting() ? i18n::text("Read the encounter text, then Continue.")
            : loaded && s.outcome != Outcome::ongoing
                ? (demo_->status().empty() ? String() : i18n::text(demo_->status()))
            : computer
                ? i18n::format(
                      N_("{name} fights under computer control (Quick). Space or Take control: play the party yourself."),
                      {{"name", gs(active->name)}})
            : s.reaction_pending && enabled("shield")
                ? (missile_shield
                       ? i18n::text("Magic Missile is aimed at you. Cast Shield or decline.")
                   : s.reaction_attack
                       ? i18n::format(
                             "You are hit: {total} against AC {ac}. Cast Shield (+5 AC) or decline.",
                             {{"total", s.reaction_attack->total},
                              {"ac", s.reaction_attack->armor_class}})
                       : i18n::text("You are hit. Cast Shield (+5 AC) or decline."))
            : s.reaction_pending && enabled("deflect")
                ? i18n::text(
                      "You are hit. Deflect the attack (1d10 + Dexterity + Monk level less damage) or decline.")
            : s.reaction_pending && enabled("redirect")
                ? i18n::text(
                      "The attack is fully deflected. Redirect it at the attacker for 1 Focus Point, or decline.")
            : s.reaction_pending && enabled("rebuke")
                ? i18n::text("You are hurt. Cast Hellish Rebuke at the attacker, or decline.")
            : s.reaction_pending && enabled("giant_boon") ? i18n::text(giant_boon_prompt(offered))
            : s.reaction_pending && enabled("stones_endurance")
                ? i18n::text(
                      "You are hit. Use Stone's Endurance (1d12 + Constitution modifier less damage), or decline.")
            : s.reaction_pending && enabled("storms_thunder")
                ? i18n::text(
                      "You are hurt. Strike the attacker with Storm's Thunder (1d8 Thunder damage), or decline.")
            : s.reaction_pending && enabled("uncanny_dodge")
                ? i18n::text("You are hit. Halve the damage with Uncanny Dodge, or decline.")
            : s.reaction_pending && enabled("superior_defense")
                ? i18n::text(
                      "You are hit. Resist this damage type for the rest of the turn with Superior Hunter's Defense, or decline.")
            : s.reaction_pending && enabled("retaliate")
                ? i18n::text(
                      "You are hurt. Strike back at the attacker with a melee attack (Retaliation), or decline.")
            : s.reaction_pending   ? i18n::text("Use or decline the opportunity attack.")
            : player && flee_mode_ ? i18n::text("Your party is fleeing.")
            : player               ? selected_prompt(offered, action)
                                   : i18n::text("Enemy turn"));
    // On a party member's turn only: during an enemy's turn the prompt says so.
    if (error_.empty() && loaded && s.outcome == Outcome::ongoing && !s.reaction_pending &&
        player && selected_ && selected_ != s.actor)
    {
        const auto selected =
            std::find_if(s.combatants.begin(), s.combatants.end(),
                         [&](const auto &a)
                         {
                             return a.id == selected_ && a.side == rules::Side::party;
                         });
        if (selected != s.combatants.end())
        {
            required_node<Label>(*this, "Prompt")
                .set_text(i18n::format("It is not {name}'s turn.", {{"name", gs(selected->name)}}));
        }
    }
    if (error_.empty() && player && !s.reaction_pending && selected_ == s.actor &&
        mode_ == "move" &&
        std::none_of(offered.begin(), offered.end(),
                     [](const auto &c)
                     {
                         return c.verb == "move";
                     }))
    {
        required_node<Label>(*this, "Prompt")
            .set_text(i18n::text(
                std::any_of(offered.begin(), offered.end(),
                            [](const auto &c)
                            {
                                return c.verb == "melee";
                            })
                    ? "No movement squares available. Attack an adjacent enemy or end the turn."
                    : "No move or melee attack available. End the turn or use another action."));
    }
    if (player && (mode_ == "stabilize" || mode_ == "throw" ||
                   (mode_.starts_with("light_") || mode_.starts_with("nick_"))))
    {
        std::vector<Command> targets;
        for (const auto &command : offered)
        {
            if (command.verb == mode_ && matches_item(command))
            {
                targets.push_back(command);
            }
        }
        if (!targets.empty())
        {
            if (std::none_of(targets.begin(), targets.end(),
                             [&](const auto &c)
                             {
                                 return c.target == aid_target_;
                             }))
            {
                aid_target_ = targets.front().target;
            }
            const auto target = std::find_if(s.combatants.begin(), s.combatants.end(),
                                             [&](const auto &a)
                                             {
                                                 return a.id == aid_target_;
                                             });
            if (target != s.combatants.end())
            {
                required_node<Label>(*this, "Prompt")
                    .set_text(i18n::format(
                        mode_.starts_with("nick_")
                            ? N_("Selected: Nick attack on {name}. Left/Right: target | Space: use | Escape: cancel")
                        : mode_ == "throw"
                            ? N_("Selected: Throw at {name}. Left/Right: target | Space: use | Escape: cancel")
                            : N_("Selected: Stabilize on {name}. Left/Right: target | Space: use | Escape: cancel"),
                        {{"name", gs(target->name)}}));
            }
        }
    }
    if (player && aims_square(mode_))
    {
        required_node<Label>(*this, "Prompt")
            .set_text(i18n::text(
                mode_ == "land"
                    ? N_("Flying: Land. Click a highlighted square, or Arrows: square | Space: land")
                    : N_("Selected: Launch or throw. Click a highlighted square, or Arrows: square | Space: launch | Escape: cancel")));
    }
    required_node<Label>(*this, "%Footer")
        .set_text(i18n::text(
            "Arrows/Numpad: move | Shift+arrow: diagonal | A: action | Space: use | Z: slot | Enter: end | Q: party Quick | M: Quick magic"));
    if (player && s.free_movement)
    {
        required_node<Label>(*this, "%Footer")
            .set_text(i18n::format(
                "Free move: {feet} ft | Arrows/click: move | Escape or Finish free move: finish",
                {{"feet", s.free_movement->remaining_feet}}));
    }
    if (player && s.effect_targeting)
    {
        required_node<Label>(*this, "Prompt")
            .set_text(i18n::render(s.effect_targeting->prompt) + "\n" +
                      i18n::text("Arrows: choose | Space: use | Escape: skip"));
    }
    if (player && s.area_targeting)
    {
        required_node<Label>(*this, "Prompt")
            .set_text(
                i18n::text("Aim the spell.") + "\n" +
                i18n::text(
                    "Left click or arrows: move | Right click, Space or Enter: cast | Escape: cancel"));
    }
    if (player && s.spell_targeting)
    {
        String chosen_names;
        for (const auto id : s.spell_targeting->chosen)
        {
            for (const auto &a : s.combatants)
            {
                if (a.id == id)
                {
                    chosen_names += (chosen_names.is_empty() ? "" : ", ") + gs(a.name);
                }
            }
        }
        const auto &targeting = *s.spell_targeting;
        String spell;
        for (const auto &c : demo_.legal_commands())
        {
            if (c.verb == targeting.verb)
            {
                spell = i18n::text(c.label);
            }
        }
        if (targeting.repeats)
        {
            required_node<Label>(*this, "Prompt")
                .set_text(i18n::format("{spell}: aim {left} more of {maximum}. Aimed at: {chosen}",
                                       {{"spell", spell},
                                        {"left", static_cast<int64_t>(targeting.maximum -
                                                                      targeting.chosen.size())},
                                        {"maximum", static_cast<int64_t>(targeting.maximum)},
                                        {"chosen", chosen_names}}) +
                          "\n" + i18n::text("Click a foe: aim the next at it | Escape: cancel"));
        }
        else
        {
            required_node<Label>(*this, "Prompt")
                .set_text(
                    i18n::format("Choose up to {maximum} creatures. Chosen: {chosen}",
                                 {{"maximum", static_cast<int64_t>(s.spell_targeting->maximum)},
                                  {"chosen", chosen_names}}) +
                    "\n" +
                    i18n::text(
                        "Click: choose or remove | Space or Cast spell: cast | Escape: cancel"));
        }
    }
    // The header stays above the log: what the player must do now (aim, react,
    // choose) and whose turn it is stay in view while the log follows the
    // newest lines. The turn's status shares one line to leave the log room;
    // the footer already lists the keys.
    required_node<Label>(*this, "%LogHeader")
        .set_text(required_node<Label>(*this, "Prompt").get_text() + "\n" +
                  turn.replace("\n", " | "));
    String log;
    if (demo_)
    {
        const auto &dialogue = demo_->dialogue();
        if (!dialogue.empty())
        {
            log += i18n::campaign("por/combat/dialogue", dialogue) + "\n\n";
        }
    }
    // Rebuild one startup notice per missing combination; refreshes never append duplicates.
    std::set<std::string> missing_combinations;
    for (const auto &[entity, combination] : missing_art_)
    {
        missing_combinations.insert(combination);
    }
    for (const auto &combination : missing_combinations)
    {
        log += i18n::text("No combat artwork assigned") + ": " + gs(combination) + ". " +
               i18n::text("Showing unarmed with the saved body.") + "\n";
    }
    for (const auto &entry : s.log_entries)
    {
        log += i18n::render(entry.message) + "\n";
    }
    if (!error_.empty())
    {
        log += "\n" + i18n::text(error_);
    }
    // The log follows its newest lines (scroll_following in the scene) unless
    // the player has scrolled back, who keeps that place. Asking the content
    // height lays out the text first, so the scroll bar is current.
    auto *log_view = &required_node<RichTextLabel>(*this, "%Log");
    auto *log_scroll = log_view->get_v_scroll_bar();
    (void)log_view->get_content_height();
    const double previous_scroll = log_scroll->get_value();
    const bool scrolled_back = previous_scroll < log_scroll->get_max() - log_scroll->get_page() - 2;
    log_view->set_text(log);
    if (scrolled_back)
    {
        (void)log_view->get_content_height();
        log_scroll->set_value(previous_scroll);
    }
    required_node<Button>(*this, "Continue").hide();
    if (!campaign_ && !s.free_movement && !s.effect_targeting)
    {
        required_node<Button>(*this, "%End").hide();
    }
    required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
    required_node<Node>(*this, "CombatLayout").call_deferred("fit_decision_area");
    queue_redraw();
    update_hover(get_viewport()->get_mouse_position());
}

void CombatView::center_on(Cell cell)
{
    required_node<Node>(*this, "CombatLayout")
        .call("center_on", Vector2i(cell.x, cell.y), combat_zoom_);
}

void CombatView::_draw()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  draw_view();
                              });
}

void CombatView::report_failure(const std::exception &failure)
{
    error_ = failure.what();
    refresh();
}

void CombatView::draw_view()
{
    Array rows;
    if (campaign_ && demo_ && demo_->has_combat())
    {
        rows.resize(8);
        const auto &snapshot = demo_.snapshot();
        for (unsigned slot = 0; slot < 8; ++slot)
        {
            Dictionary entry;
            const auto id = campaign_->state().slots[slot];
            if (id)
            {
                const auto &member = campaign_->member(id);
                const auto found =
                    std::find_if(snapshot.combatants.begin(), snapshot.combatants.end(),
                                 [&](const auto &combatant)
                                 {
                                     return combatant.id == id;
                                 });
                const int hp = found == snapshot.combatants.end() ? member.vitals.hit_points
                                                                  : found->hit_points;
                const int maximum = found == snapshot.combatants.end()
                                        ? campaign_->hit_point_maximum(id)
                                        : found->max_hit_points;
                const auto &sheet = member.character.sheet();
                entry["selected"] = id == selected_;
                if (id == snapshot.actor && snapshot.outcome == Outcome::ongoing)
                {
                    entry["acting"] =
                        i18n::text(snapshot.reaction_pending ? N_("Reaction") : N_("Acting"));
                }
                entry["name"] = gs(sheet.name);
                entry["detail"] = i18n::class_summary(sheet) + " / " + i18n::text(sheet.race) +
                                  " / " + i18n::text(sheet.gender);
                entry["hp"] = hp;
                entry["maximum"] = maximum;
                entry["hp_color"] = presentation::hp_color_name(hp, maximum);
                entry["quick"] = is_quick(id);
                entry["quick_text"] = i18n::text(N_("QUICK"));
                if (const auto portrait = portraits_.find(id); portrait != portraits_.end())
                {
                    entry["portrait"] = portrait->second;
                }
                else if (const auto sprite = art_.find(id); sprite != art_.end())
                {
                    entry["portrait"] = sprite->second.texture;
                }
            }
            rows[slot] = entry;
        }
    }
    required_node<Control>(*this, "PartyRowsBounds").call("set_rows", rows);
}

Dictionary CombatView::battlefield_visuals()
{
    Dictionary data;
    if (!demo_ || !demo_->has_combat())
    {
        return data;
    }
    const auto &s = demo_.snapshot();
    data["width"] = s.battlefield.width;
    data["height"] = s.battlefield.height;
    data["zoom"] = combat_zoom_;
    Array terrain, terrain_textures, overlays, actors;
    const auto tiles = demo_->battlefield_tiles(s.battlefield);
    for (int y = 0; y < s.battlefield.height; ++y)
    {
        for (int x = 0; x < s.battlefield.width; ++x)
        {
            const auto kind = s.battlefield.at({x, y});
            terrain.push_back(blocks_movement(kind)        ? 2
                              : kind == Terrain::difficult ? 1
                              : kind == Terrain::overgrown ? 3
                                                           : 0);
            const auto index = y * s.battlefield.width + x;
            if (std::cmp_less(index, tiles.size()) && tiles[index] < terrain_art_.size())
            {
                terrain_textures.push_back(terrain_art_[tiles[index]]);
            }
            else
            {
                terrain_textures.push_back(Variant());
            }
        }
    }
    const auto add_overlay = [&](Cell cell, const char *kind)
    {
        Dictionary entry;
        entry["cell"] = Vector2i(cell.x, cell.y);
        entry["kind"] = kind;
        overlays.push_back(entry);
    };
    // Every square a combatant fills (FOOT-1).
    const auto add_squares = [&](const rules::CombatantView &a, const char *kind)
    {
        for (int dy = 0; dy < a.footprint.height; ++dy)
        {
            for (int dx = 0; dx < a.footprint.width; ++dx)
            {
                add_overlay({a.cell.x + dx, a.cell.y + dy}, kind);
            }
        }
    };
    const auto active = std::find_if(s.combatants.begin(), s.combatants.end(),
                                     [&](const auto &a)
                                     {
                                         return a.id == s.actor;
                                     });
    const auto selected = std::find_if(s.combatants.begin(), s.combatants.end(),
                                       [&](const auto &a)
                                       {
                                           return a.id == selected_ && a.side == rules::Side::party;
                                       });
    if (selected != s.combatants.end() && !selected->dead)
    {
        if (selected_ == s.actor && !aims_square(mode_))
        {
            for (const auto cell : demo_->combat().movement_reach(selected_))
            {
                add_overlay(cell, "reachable");
            }
        }
        add_squares(*selected, "selected");
    }
    if (active != s.combatants.end() && active->side == rules::Side::party && mode_ != "move")
    {
        for (const auto &command : demo_.legal_commands())
        {
            if (command.verb == mode_ && matches_item(command) && command.target &&
                !s.effect_targeting)
            {
                const auto target = std::find_if(s.combatants.begin(), s.combatants.end(),
                                                 [&](const auto &a)
                                                 {
                                                     return a.id == command.target;
                                                 });
                if (target != s.combatants.end())
                {
                    add_squares(*target,
                                (mode_ == "stabilize" || mode_ == "throw" ||
                                 mode_.starts_with("light_") || mode_.starts_with("nick_")) &&
                                        command.target == aid_target_
                                    ? "target_focus"
                                    : "target");
                }
            }
        }
    }
    if (active != s.combatants.end() && active->side == rules::Side::party && aims_square(mode_))
    {
        for (const auto cell : square_cells())
        {
            add_overlay(cell, cell == square_cell_ ? "target_focus" : "target");
        }
    }
    for (const auto cell : s.silenced)
    {
        add_overlay(cell, "silence");
    }
    for (const auto cell : s.spiritual_weapons)
    {
        add_overlay(cell, "spiritual");
    }
    for (const auto cell : s.flaming_spheres)
    {
        add_overlay(cell, "flame");
    }
    for (const auto cell : s.guardians)
    {
        add_overlay(cell, "guardian");
    }
    for (const auto cell : s.circles)
    {
        add_overlay(cell, "circle");
    }
    for (const auto cell : s.spirits)
    {
        add_overlay(cell, "spirits");
    }
    for (const auto cell : s.walls)
    {
        add_overlay(cell, "wall");
    }
    for (const auto cell : s.moonbeams)
    {
        add_overlay(cell, "moonbeam");
    }
    for (const auto cell : s.obscured)
    {
        add_overlay(cell, "obscured");
    }
    if (s.area_targeting)
    {
        for (const auto cell : s.area_targeting->cells)
        {
            add_overlay(cell, "area");
        }
    }
    if (s.effect_targeting && active != s.combatants.end() && active->side == rules::Side::party)
    {
        unsigned index = 0;
        for (const auto &command : demo_.legal_commands())
        {
            if (command.verb == s.effect_targeting->verb)
            {
                if (s.effect_targeting->destination)
                {
                    add_overlay(command.destination,
                                index++ == effect_target_index_ ? "effect_focus" : "target");
                    continue;
                }
                const auto target = std::find_if(s.combatants.begin(), s.combatants.end(),
                                                 [&](const auto &a)
                                                 {
                                                     return a.id == command.target;
                                                 });
                if (target != s.combatants.end())
                {
                    add_squares(*target,
                                index++ == effect_target_index_ ? "effect_focus" : "target");
                }
            }
        }
    }
    for (const auto index : presentation::combat_sprite_draw_order(s.combatants))
    {
        const auto &actor = s.combatants[index];
        if (actor.fled || actor.surrendered || actor.banished)
        {
            continue;
        }
        Dictionary entry;
        entry["cell"] = Vector2i(actor.cell.x, actor.cell.y);
        entry["footprint"] = Vector2i(actor.footprint.width, actor.footprint.height);
        entry["party"] = actor.side == rules::Side::party;
        if (actor.dead)
        {
            if (skull_art_.is_valid() && skull_seconds_.contains(actor.id))
            {
                entry["skull"] = skull_art_;
            }
        }
        else if (const auto *found = combatant_art(actor))
        {
            const bool left = actor.facing_left;
            const bool acting = action_seconds_.contains(actor.id) && found->action.is_valid();
            const bool unconscious = actor.prone || !actor.conscious;
            entry["texture"] = unconscious ? found->unconscious
                               : left      ? (acting ? found->left_action : found->left_texture)
                                           : (acting ? found->action : found->texture);
            entry["visible"] = unconscious ? found->unconscious_visible
                               : left      ? found->left_visible
                                           : found->visible;
            entry["goliath"] = found->goliath && !unconscious;
            entry["planted_scale"] = unconscious ? 0.0 : found->planted_scale;
            entry["ground"] = found->ground;
            entry["conscious"] = actor.conscious;
        }
        else
        {
            entry["number"] = String::num_uint64(actor.id);
        }
        actors.push_back(entry);
    }
    data["terrain"] = terrain;
    data["terrain_textures"] = terrain_textures;
    data["overlays"] = overlays;
    data["actors"] = actors;
    Array missiles;
    for (const auto &flight : missile_flights_)
    {
        Dictionary entry;
        entry["center"] = flight.from.lerp(
            flight.to, static_cast<float>(std::min(flight.elapsed / flight.seconds, 1.0)));
        entry["texture"] = missile_texture(flight);
        missiles.push_back(entry);
    }
    data["missiles"] = missiles;
    Array effects;
    for (const auto &cast : spell_casts_)
    {
        Dictionary entry;
        entry["travel"] = effect_text(cast.effect->travel);
        entry["arrive"] = effect_text(cast.effect->arrive);
        entry["color"] = effect_color(cast.effect->color);
        entry["accent"] = effect_color(cast.effect->accent);
        entry["amount"] = cast.effect->amount;
        entry["size"] = cast.effect->size * cast.size_scale;
        entry["seed"] = static_cast<double>(cast.effect->color % 97);
        entry["seconds"] = cast.effect->seconds;
        entry["time"] = cast.elapsed;
        entry["travel_seconds"] = cast.travel_seconds;
        entry["from"] = cast.from;
        entry["to"] = cast.to;
        entry["arrivals"] = cast.arrivals;
        entry["missed"] = cast.missed;
        effects.push_back(entry);
    }
    data["spell_effects"] = effects;
    return data;
}

void CombatView::_process(double delta)
{
    if (Engine::get_singleton()->is_editor_hint())
    {
        return;
    }
    try
    {
        for (auto it = action_seconds_.begin(); it != action_seconds_.end();)
        {
            it->second -= delta;
            if (it->second <= 0)
            {
                it = action_seconds_.erase(it);
            }
            else
            {
                ++it;
            }
            required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
        }
        for (auto it = skull_seconds_.begin(); it != skull_seconds_.end();)
        {
            it->second -= delta;
            if (it->second <= 0)
            {
                it = skull_seconds_.erase(it);
            }
            else
            {
                ++it;
            }
            required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
        }
        for (auto &flight : missile_flights_)
        {
            flight.elapsed += delta;
        }
        if (!missile_flights_.empty())
        {
            std::erase_if(missile_flights_,
                          [](const auto &flight)
                          {
                              return flight.elapsed >= flight.seconds;
                          });
            required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
        }
        for (auto &cast : spell_casts_)
        {
            cast.elapsed += delta;
        }
        if (!spell_casts_.empty())
        {
            std::erase_if(spell_casts_,
                          [](const auto &cast)
                          {
                              return cast.elapsed >= cast.seconds;
                          });
            required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
        }
        if ((checking_ || expedition_check_) && !error_.empty())
        {
            throw std::runtime_error(error_);
        }
        if (!demo_)
        {
            return;
        }
        if (checking_ && demo_->waiting())
        {
            next();
            return;
        }
        if (!demo_->has_combat())
        {
            return;
        }
        // The checks below act and then compare with the snapshot from before,
        // so only they pay for a copy; play reads the cached one each frame.
        std::optional<Snapshot> kept;
        if (checking_ || party_check_ || defeat_check_ || expedition_check_)
        {
            kept = demo_.snapshot();
        }
        const auto &s = kept ? *kept : demo_.snapshot();
        if (zoom_center_frames_)
        {
            --zoom_center_frames_;
        }
        else
        {
            for (const auto &a : s.combatants)
            {
                if (a.id == (selected_ ? selected_ : s.actor))
                {
                    const auto current = std::pair{a.id, a.cell};
                    if (followed_ != current)
                    {
                        center_on(a.cell);
                        followed_ = current;
                    }
                }
            }
        }
        if ((checking_ || expedition_check_) && capture_ && !captured_)
        {
            if (++completion_frames_ < 3)
            {
                return;
            }
            completion_frames_ = 0;
            const auto file = local_path(expedition_check_ ? "user://checks/slums-battlefield.png"
                                         : check_slums_    ? "user://checks/slums-combat.png"
                                                           : "user://checks/training-combat.png");
            std::filesystem::create_directories(file.parent_path());
            const auto image = get_viewport()->get_texture()->get_image();
            if (image.is_null() || image->save_png(gs(opengold::path_text(file))) != OK)
            {
                throw std::runtime_error("Combat capture failed");
            }
            captured_ = true;
        }
        // A check, with no player to answer "Continue Battle", lets the win
        // stand.
        if ((checking_ || party_check_ || defeat_check_ || expedition_check_) &&
            demo_->asking_to_continue())
        {
            end_battle();
            return;
        }
        if (s.outcome != Outcome::ongoing)
        {
            if (checking_ && ++completion_frames_ > 2)
            {
                if (check_slums_)
                {
                    if (!demo_->script_complete())
                    {
                        throw std::runtime_error("Original ECL did not finish");
                    }
                    if (s.outcome == Outcome::victory)
                    {
                        demo_.change().revisit();
                    }
                }
                UtilityFunctions::print(
                    "Godot C++ combat check passed: ", check_slums_ ? "Slums" : "training",
                    ", commands ", check_steps_, ", outcome ",
                    s.outcome == Outcome::victory ? "victory"
                    : s.outcome == Outcome::fled  ? "fled"
                                                  : "defeat");
                checking_ = false;
                get_tree()->quit(0);
            }
            return;
        }
        const auto active = std::find_if(s.combatants.begin(), s.combatants.end(),
                                         [&](const auto &a)
                                         {
                                             return a.id == s.actor;
                                         });
        if (checking_ && active->side == rules::Side::opposition)
        {
            Ref<InputEventKey> key;
            key.instantiate();
            key->set_keycode(Key::KEY_ENTER);
            key->set_pressed(true);
            _input(key);
            if (demo_.snapshot().revision != s.revision)
            {
                throw std::runtime_error("Keyboard skipped enemy turn");
            }
        }
        if (checking_ && !checked_input_ && active->side == rules::Side::party &&
            !s.reaction_pending)
        {
            const auto command = choose_demo_command(demo_->combat(), Searching::everyone);
            if (command.target)
            {
                for (const auto &[node, verb] : action_buttons)
                {
                    if (command.verb == verb)
                    {
                        required_node<Button>(*this, node).emit_signal("pressed");
                        const auto target = std::find_if(s.combatants.begin(), s.combatants.end(),
                                                         [&](const auto &a)
                                                         {
                                                             return a.id == command.target;
                                                         });
                        Ref<InputEventMouseButton> mouse;
                        mouse.instantiate();
                        mouse->set_button_index(MouseButton::MOUSE_BUTTON_LEFT);
                        mouse->set_pressed(true);
                        if (!check_target_centered_)
                        {
                            center_on(target->cell);
                            check_target_centered_ = true;
                            return; // ScrollContainer applies the canvas offset during its layout
                            // pass.
                        }
                        mouse->set_position(
                            required_node<Control>(*this, "BattlefieldScroll/Canvas")
                                .get_global_transform_with_canvas()
                                .xform(Vector2(required_node<Node>(*this, "CombatLayout")
                                                   .call("canvas_center_of",
                                                         Vector2i(target->cell.x, target->cell.y),
                                                         combat_zoom_))));
                        get_viewport()->push_input(mouse, true);
                        if (demo_.snapshot().revision != s.revision + 1)
                        {
                            throw std::runtime_error(
                                "Action button/target click did not submit command");
                        }
                        checked_input_ = true;
                        ++check_steps_;
                        return;
                    }
                }
            }
        }
        if (party_check_ && settings::flag("--adrenaline-check") &&
            active->side == rules::Side::party)
        {
            if (s.temporary_hp_offer)
            {
                required_node<Button>(*this, "TemporaryHP/Keep").emit_signal("pressed");
                return;
            }
            if (!required_node<Button>(*this, "%ActionChoices/AdrenalineRush").is_disabled())
            {
                const auto before = active->hit_points;
                required_node<Button>(*this, "%ActionChoices/AdrenalineRush").emit_signal("pressed");
                const auto after = demo_.snapshot();
                const auto current = std::find_if(after.combatants.begin(), after.combatants.end(),
                                                  [&](const auto &a)
                                                  {
                                                      return a.id == active->id;
                                                  });
                if (current == after.combatants.end() || current->bonus_action ||
                    current->hit_points != before ||
                    (!after.temporary_hp_offer && current->temporary_hp.amount != 2))
                {
                    throw std::runtime_error("Ordinary Orc Adrenaline Rush control failed");
                }
                UtilityFunctions::print("Orc campaign Adrenaline Rush button passed");
                return;
            }
        }
        // Flee lasts while someone can still run off the field; once nobody
        // can, the player takes the party back.
        if (flee_mode_ && s.outcome == Outcome::ongoing &&
            std::none_of(s.combatants.begin(), s.combatants.end(),
                         [](const auto &a)
                         {
                             return a.can_flee;
                         }))
        {
            flee_mode_ = false;
            error_ = N_("No one else can get away. Your party fights on.");
            refresh();
            return;
        }
        if (checking_ || party_check_ || defeat_check_ || active->side == rules::Side::opposition ||
            flee_mode_ || quick_turn(s))
        {
            ai_delay_ += delta;
            // The next creature acts only once what was shot or cast has landed.
            if (!checking_ && !party_check_ && !defeat_check_ &&
                (ai_delay_ < ai_pause_seconds_ || !missile_flights_.empty() ||
                 !spell_casts_.empty()))
            {
                return;
            }
            ai_delay_ = 0;
            if (defeat_check_)
            {
                if (++check_steps_ > 2000)
                {
                    throw std::runtime_error("Defeat check command limit exceeded");
                }
                if (active->side == rules::Side::party)
                {
                    const auto &offered = demo_.legal_commands();
                    const auto pass =
                        std::find_if(offered.begin(), offered.end(),
                                     [&](const auto &c)
                                     {
                                         return c.verb == (s.reaction_pending ? "decline" : "end");
                                     });
                    if (pass == offered.end())
                    {
                        throw std::runtime_error("Defeat check cannot pass party turn");
                    }
                    act(*pass);
                    return;
                }
            }
            if (checking_ && ++check_steps_ > 1000)
            {
                std::string details = "Combat check command limit exceeded";
                for (const auto &entry : s.log_entries)
                {
                    details += "\n" + entry.english;
                }
                throw std::runtime_error(details);
            }
            // A check plays every fight to its end with no player to break a
            // standoff, so every creature goes looking for the enemy.
            const auto searching = checking_ || party_check_ || defeat_check_ || expedition_check_
                                       ? Searching::everyone
                                       : Searching::by_sight;
            // The creatures the computer plays target by the difficulty
            // (CLOSE-1); a party member on Quick always plays at the highest, a
            // monster on the party's side by the difficulty.
            const auto difficulty = settings::difficulty();
            act(flee_mode_
                    ? choose_flee_command(demo_->combat(), quick_magic(), searching, difficulty)
                : quick_turn(s) && !opengold::is_ally(s.actor)
                    ? choose_quick_command(demo_->combat(), quick_magic(), searching)
                    : choose_demo_command(demo_->combat(), searching, difficulty));
        }
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
        if (checking_ || defeat_check_ || expedition_check_)
        {
            UtilityFunctions::push_error(gs(error_));
            checking_ = false;
            get_tree()->quit(1);
        }
    }
}
