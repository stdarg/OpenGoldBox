#include "godot_text.h"
#include "class_text.h"
#include "game_rules.h"
#include "opengold/original_combat.h"
#include "opengold/original_content.h"
#include "opengold/original_game.h"
#include "opengold/original_spells.h"
#include "opengold/original.h"
#include "opengold/diagnostic_log.h"
#include "opengold/encounter_formation.h"
#include "opengold/path_text.h"
#include "initiative_controls.h"
#include "optional_effect_controls.h"
#include "ally_attack_controls.h"
#include "continue_battle_controls.h"
#include "combat_weapon_controls.h"
#include "nick_controls.h"
#include "godot_images.h"
#include "hp_presentation.h"
#include "compass_keys.h"
#include "status_effect_text.h"
#include "application_settings.h"
#include "game_lifecycle.h"
#include "localization.h"
#include "display_units.h"
#include "godot_nodes.h"
#include "inventory_label.h"
#include "spell_preparation.h"
#include <godot_cpp/classes/popup_menu.hpp>
#include "game_resources.h"
#include "game_combat_looks.h"
#include "game_monsters.h"
#include "portrait_catalog.h"
#include "opengold/creature_art.h"
#include "party_card.h"
#include "combat_view.h"
#ifndef PRODUCTION_BUILD
#include "character_creation_view.h"
#endif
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
#include "scoped_flag.h"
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
#include <tuple>
#include <optional>
#include <string_view>
#include <utility>
using namespace godot;
using namespace opengold;
using namespace opengold::rules;
using presentation::required_node;

// The battlefield screen: it shows a combat session and sends it commands. The
// rules decide everything else; nothing here changes a number of the fight.
// Map of this file, top to bottom:
//   starting       prepare_combat, _ready, layout, the demo's fights
//   art            sync_art, build_art
//   controls       the item, spell and cunning lists, select_party, move_selected
//   aiming         aims_area, preview_spell, target_area, step_square_cell
//   effects drawn  queue_projectile, launch_spell_effects
//   acting         act, the one way a command reaches the session
//   keys and mouse respond_to_input, update_hover
//   refresh        every control's text and state, from the session's snapshot
//   drawing        draw_view, _process
//   checks         battlefield_visuals, what the Godot tests read
namespace
{
std::string upper_file_name(const std::filesystem::path &path)
{
    auto name = opengold::path_text(path.filename());
    for (auto &c : name)
    {
        if (c >= 'a' && c <= 'z')
        {
            c = static_cast<char>(c - 'a' + 'A');
        }
    }
    return name;
}

std::vector<std::uint8_t> read_art_archive(const std::filesystem::path &path)
{
    if (std::filesystem::file_size(path) > 32 * 1024 * 1024)
    {
        throw std::runtime_error("Combat art archive exceeds limit");
    }
    std::ifstream input(path, std::ios::binary);
    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), {}};
    if (input.bad())
    {
        throw std::runtime_error("Cannot read combat art");
    }
    return bytes;
}

using presentation::gs;

bool pool_of_radiance_downed_enemy(const Snapshot &state, const CombatantView &actor)
{
    return actor.side == rules::Side::opposition && !actor.conscious && actor.hit_points <= 0 &&
           state.identity.module == original::identity().module &&
           original::game_of(state.identity) == GoldBoxGame::pool_of_radiance;
}

// A party member brought down under the original rules, alive or not: the
// original flashes its skull over whoever falls (cbtmap.pas, CreatureDowned).
bool original_downed_member(const Snapshot &state, const CombatantView &actor)
{
    return actor.side == rules::Side::party && !actor.conscious && actor.hit_points <= 0 &&
           state.identity.module == original::identity().module;
}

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

// Gear verbs from older profiles can lack a persistent inventory ID.
bool is_inventory_action(const Command &command)
{
    const auto &verb = command.verb;
    return command.inventory_id || verb == "ready" || verb == "unready" ||
           verb == "weapon_select" || verb == "use" || verb == "torch" || verb == "shoot" ||
           verb == "throw_oil" || verb == "throw_acid" || verb == "throw_alchemists_fire" ||
           verb == "javelin_lightning" || verb == "doff_shield" || verb.ends_with("_item") ||
           verb.find("_item_") != std::string::npos || verb.find("_scroll") != std::string::npos;
}

bool spell_follow_up(const Command &command)
{
    return command.verb == "flames" || command.verb == "blast_delay" ||
           command.verb == "aim_done" || command.verb == "abort" || command.verb == "cast_later" ||
           command.verb == "cast_cancel";
}

// A spell's sound as it goes off (magic.pas, CastSpell).
unsigned spell_sound(std::string_view name)
{
    return name == "Fireball" ? 11 : name == "Lightning Bolt" ? 8 : 2;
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
    const char *label = command.verb == "undo_move"     ? N_("Undo move")
                        : command.verb == "turn"        ? N_("Turn undead")
                        : command.verb == "detect_evil" ? N_("Detect Evil")
                        : command.verb == "yell"        ? N_("Yell")
                        : command.verb == "bandage"     ? N_("Bandage")
                        : command.verb == "aim_done"    ? N_("Done aiming")
                        : command.verb == "abort"       ? N_("Abort the spell")
                        : command.verb == "cast_later"
                            ? N_("Choose the target when the spell goes off")
                        : command.verb == "cast_cancel" ? N_("Do not cast")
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

String combat_action_label(const Command &command, bool buck_rogers)
{
    if (is_inventory_action(command) || spell_follow_up(command) || command.verb == "cast" ||
        command.verb == "cast_at")
    {
        return {};
    }
    auto label = original_action_label(command);
    if (label.is_empty() && buck_rogers)
    {
        label = buck_rogers_action_label(command);
    }
    return label;
}

bool aim_shot_target(const Snapshot &state, const Command &command)
{
    if (command.verb != "ranged" || !command.equipped_attack || command.actor != state.actor)
    {
        return false;
    }
    const auto target = std::ranges::find(state.combatants, command.target, &CombatantView::id);
    return target != state.combatants.end() && target->side == rules::Side::opposition;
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

// The reactions React answers besides an opportunity attack.
constexpr std::array<std::string_view, 11> prompted_reactions{
    "shield",        "deflect",          "redirect",       "rebuke",
    "giant_boon",    "stones_endurance", "storms_thunder", "retaliate",
    "uncanny_dodge", "superior_defense", "counterspell"};

bool is_prompted_reaction(const Command &command)
{
    return std::find(prompted_reactions.begin(), prompted_reactions.end(), command.verb) !=
           prompted_reactions.end();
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
    const auto direction = presentation::combat_direction(key, shift);

    if (!direction)
    {
        return std::nullopt;
    }

    return presentation::compass_step(*direction);
}

// The turn's heading. The Gold Box games count movement in squares, as their
// manuals and the original's "Move Left" do; a square is 5 of the rules'
// feet (CombatantView::movement_feet), so the squares are rounded down as the
// original halves its half-moves. The SRD rules count feet. The original
// rules have no reactions.
String turn_heading(const Snapshot &state, const CombatantView &actor)
{
    const auto action = i18n::text(actor.action ? N_("Action ready") : N_("Action spent"));
    const auto original = state.identity.module == opengold::original::identity().module;
    if (original)
    {
        return i18n::plural("Round {round} / {name} turn\nMove {count} square | {action}",
                            "Round {round} / {name} turn\nMove {count} squares | {action}",
                            display_units::original_movement_squares(actor.movement_feet),
                            {{"round", state.round}, {"name", gs(actor.name)}, {"action", action}});
    }
    return i18n::format(state.reaction_pending
                            ? N_("Round {round} / {name} reaction\nMove {feet} ft | {action}")
                            : N_("Round {round} / {name} turn\nMove {feet} ft | {action}"),
                        {{"round", state.round},
                         {"name", gs(actor.name)},
                         {"feet", display_units::distance(actor.movement_feet)},
                         {"action", action}});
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
    ClassDB::bind_method(D_METHOD("can_leave"), &CombatView::can_leave);
    ClassDB::bind_method(D_METHOD("missiles_in_flight"), &CombatView::missiles_in_flight);
    ClassDB::bind_method(D_METHOD("spell_effects_in_play"), &CombatView::spell_effects_in_play);
    ClassDB::bind_method(D_METHOD("spell_effect_rows"), &CombatView::spell_effect_rows);
    ClassDB::bind_method(D_METHOD("attack_pose_active", "id"), &CombatView::attack_pose_active);
    ClassDB::bind_method(D_METHOD("sprite_facing_left", "id"), &CombatView::sprite_facing_left);
    ClassDB::bind_method(D_METHOD("battlefield_visuals"), &CombatView::battlefield_visuals);
    ClassDB::bind_method(D_METHOD("load_original_check", "save_path", "game", "ask_to_continue"),
                         &CombatView::load_original_check, DEFVAL(false));
    ClassDB::bind_method(D_METHOD("ally_controls"), &CombatView::ally_controls);
    ADD_SIGNAL(MethodInfo("sheet_requested", PropertyInfo(Variant::INT, "slot")));
    ADD_SIGNAL(MethodInfo("inventory_requested", PropertyInfo(Variant::INT, "slot")));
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

namespace
{
std::string in_hand_key(std::string_view weapon, bool shield_off)
{
    return std::string(weapon) + (shield_off ? " without shield" : "");
}
} // namespace

// Which art each living creature is drawn with, by id: its weapon in hand, with
// " without shield" once its shield is off, where that weapon has art; "melee",
// "melee_without_shield" or "ranged" once it attacked with a weapon set of its art;
// else "staged" (#274).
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

bool CombatView::can_set_quick(const CombatantView &member) const
{
    return member.side == rules::Side::party && !member.dead && !member.fled &&
           !member.computer_plays &&
           (!campaign_ || member.player_controls_ally ||
            std::ranges::find(campaign_->state().slots, member.id) !=
                campaign_->state().slots.end());
}

// No eligible members means the party command is unavailable.
std::optional<bool> CombatView::all_quick(const Snapshot &state) const
{
    std::optional<bool> all;
    for (const auto &member : state.combatants)
    {
        if (can_set_quick(member))
        {
            if (!is_quick(member.id))
            {
                return false;
            }
            all = true;
        }
    }
    return all;
}

bool CombatView::quick_magic() const
{
    return campaign_ ? campaign_->state().quick_magic : quick_magic_;
}

void CombatView::set_member_quick(EntityId id, bool on)
{
    if (campaign_ &&
        std::ranges::find(campaign_->state().slots, id) != campaign_->state().slots.end())
    {
        campaign_->set_quick(id, on);
    }
    else if (on)
    {
        quick_.insert(id);
    }
    else
    {
        quick_.erase(id);
    }
}

// Quick applies to the selected member, or the acting member if no one is selected.
void CombatView::quick()
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    const auto &state = demo_.snapshot();
    const auto id = selected_ ? selected_ : state.actor;
    const auto member = std::ranges::find(state.combatants, id, &CombatantView::id);
    if (member != state.combatants.end() && can_set_quick(*member))
    {
        set_member_quick(id, true);
    }
    error_.clear();
    refresh();
}

void CombatView::quick_all()
{
    if (!demo_ || !demo_->has_combat() || flee_mode_ ||
        demo_.snapshot().outcome != Outcome::ongoing)
    {
        return;
    }
    const auto &state = demo_.snapshot();
    const auto all = all_quick(state);
    if (!all)
    {
        return;
    }
    for (const auto &member : state.combatants)
    {
        if (can_set_quick(member))
        {
            set_member_quick(member.id, !*all);
        }
    }
    if (*all && !quick_turn(state))
    {
        ai_delay_ = 0;
        select_acting_character();
    }
    error_.clear();
    refresh();
}

void CombatView::disable_member_quick(int slot)
{
    if (!campaign_ || !demo_ || !demo_->has_combat() || flee_mode_ || slot < 0 ||
        static_cast<std::size_t>(slot) >= campaign_->state().slots.size())
    {
        return;
    }
    const auto &state = demo_.snapshot();
    const auto id = campaign_->state().slots[static_cast<std::size_t>(slot)];
    const auto member = std::ranges::find(state.combatants, id, &CombatantView::id);
    if (state.outcome != Outcome::ongoing || member == state.combatants.end() ||
        !can_set_quick(*member))
    {
        return;
    }
    set_member_quick(id, false);
    if (state.actor == id && !quick_turn(state))
    {
        ai_delay_ = 0;
        select_acting_character();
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

// Q applies to the selected member. Shift+Q, M and Space provide party-wide
// Quick toggle, Quick magic and Take control respectively.
bool CombatView::quick_key(Key key, bool shift)
{
    const auto &state = demo_.snapshot();
    if (state.outcome != Outcome::ongoing)
    {
        return false;
    }
    if (key == Key::KEY_Q)
    {
        if (shift)
        {
            quick_all();
        }
        else
        {
            quick();
        }
        return true;
    }
    if (key == Key::KEY_M && !shift && quick_turn(state))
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

bool CombatView::command_key(Key key, bool shift)
{
    const bool out = key == Key::KEY_MINUS || key == Key::KEY_KP_SUBTRACT;
    const bool in = key == Key::KEY_EQUAL || key == Key::KEY_PLUS || key == Key::KEY_KP_ADD;
    if (in || out)
    {
        adjust_zoom((in ? 1 : -1) * (shift ? 100 : 10));
        return true;
    }

    const auto &state = demo_.snapshot();
    if (state.outcome != Outcome::ongoing || state.free_movement || state.effect_targeting ||
        state.area_targeting || state.spell_targeting)
    {
        return false;
    }

    struct Binding
    {
        Key key;
        bool shift;
        const char *button;
        bool accepts_previous_shift = false;
    };

    static constexpr Binding bindings[]{
        {Key::KEY_C, false, "%Cast"},
        {Key::KEY_F, false, "%Flee"},
        {Key::KEY_T, false, "%Throw"},
        {Key::KEY_G, false, "%Guard"},
        {Key::KEY_L, false, "%Delay"},
        {Key::KEY_D, true, "%ActionChoices/Dash"},
        {Key::KEY_C, true, "%ActionChoices/Spells/CastCantrip"},
        {Key::KEY_S, false, "%ActionChoices/ActionSurge", true},
        {Key::KEY_W, false, "SecondWind", true},
        {Key::KEY_G, true, "%UseCunningAction"},
        {Key::KEY_H, false, "%StandUp", true},
        {Key::KEY_T, true, "%Stabilize"},
        {Key::KEY_R, true, "%React"},
        {Key::KEY_E, false, "%Decline", true},
        {Key::KEY_N, false, "%Nick", true},
        {Key::KEY_J, false, "%ActionChoices/AdrenalineRush", true},
    };
    const auto binding = std::ranges::find_if(bindings,
                                              [&](const auto &entry)
                                              {
                                                  return entry.key == key &&
                                                         (entry.shift == shift ||
                                                          (shift && entry.accepts_previous_shift));
                                              });
    if (binding == std::end(bindings))
    {
        return false;
    }
    auto &button = required_node<Button>(*this, binding->button);
    if (button.is_visible_in_tree() && !button.is_disabled())
    {
        button.emit_signal("pressed");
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
    block_downed_monsters_ = settings::downed_monsters_block();
    next->block_downed_monsters(block_downed_monsters_);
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
    remember_starting_rank_order();
    sync_art(settings);
}

void CombatView::remember_starting_rank_order()
{
    if (!campaign_ || !demo_->has_combat())
    {
        return;
    }
    const auto &units = demo_.snapshot().combatants;
    const auto &slots = campaign_->state().slots;
    std::vector<std::size_t> filled;
    std::vector<std::optional<Cell>> starting_cells;
    for (std::size_t slot = 0; slot < slots.size(); ++slot)
    {
        if (!slots[slot])
        {
            continue;
        }
        filled.push_back(slot);
        const auto unit = std::ranges::find(units, slots[slot], &rules::CombatantView::id);
        starting_cells.push_back(unit != units.end() && unit->cell.x >= 0 && unit->cell.y >= 0
                                     ? std::optional{unit->cell}
                                     : std::nullopt);
    }
    const auto facing = encounter_ ? encounter_->facing : por::MapDirection::north;
    const auto order = por::starting_rank_order(starting_cells, facing);
    for (std::size_t index = 0; index < order.size(); ++index)
    {
        starting_rank_order_[filled[order[index]]] = static_cast<int>(index);
    }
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
        hovered_combatant_ = {};
        required_node<PanelContainer>(*this, "HoverInfo").hide();
    }
}

std::filesystem::path CombatView::local_path(const char *path) const
{
    return presentation::path_from_godot(ProjectSettings::get_singleton()->globalize_path(path));
}

void CombatView::_ready()
{
    show_moves_ = settings::show_available_moves();
    combat_zoom_ = settings::combat_zoom_percent() / 100.0;
    ai_pause_seconds_ = settings::combat_speed() * settings::seconds_per_combat_speed_step;
    ai_movement_interval_ = settings::ai_movement_pause_ms() / 1000.0;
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
    required_node<Control>(*this, "PartyRowsBounds")
        .connect("member_opened", presentation::guarded(this, &CombatView::view_party_slot));
    required_node<Control>(*this, "PartyRowsBounds")
        .connect("member_inventory_requested",
                 presentation::guarded(this, &CombatView::open_party_inventory));
    required_node<Control>(*this, "PartyRowsBounds")
        .connect("member_quick_disabled",
                 presentation::guarded(this, &CombatView::disable_member_quick));
    for (const auto &[node, verb] : action_buttons)
    {
        required_node<Button>(*this, node)
            .connect("pressed",
                     presentation::guarded(this, &CombatView::select_mode).bind(String(verb)));
    }
    required_node<Button>(*this, "%AimShot")
        .connect("pressed", presentation::guarded(this, &CombatView::select_mode).bind("aim_shot"));
    required_node<Button>(*this, "%Cast")
        .connect("pressed", presentation::guarded(this, &CombatView::open_cast));
    required_node<Window>(*this, "CombatChoices")
        .connect("choice_confirmed",
                 presentation::guarded(this, &CombatView::confirm_combat_choice));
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
    required_node<Button>(*this, "%Inventory")
        .connect("pressed", presentation::guarded(this, &CombatView::open_inventory).bind(false));
    required_node<OptionButton>(*this, "%Loadout")
        .connect("item_selected", presentation::guarded(this, &CombatView::loadout_selected));
    required_node<Button>(*this, "%CombatActions")
        .connect("pressed", presentation::guarded(this, &CombatView::open_combat_actions));
    required_node<Window>(*this, "CombatGear")
        .connect("combat_action_requested",
                 presentation::guarded(this, &CombatView::standalone_inventory_action));
    required_node<Button>(*this, "%Guard")
        .connect("pressed", presentation::guarded(this, &CombatView::immediate).bind("guard"));
    required_node<Button>(*this, "%Delay")
        .connect("pressed", presentation::guarded(this, &CombatView::immediate).bind("delay"));
    required_node<Button>(*this, "%ConfirmMove")
        .connect("pressed", presentation::guarded(this, &CombatView::confirm_move));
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
    required_node<Button>(*this, "%QuickAll")
        .connect("pressed", presentation::guarded(this, &CombatView::quick_all));
    required_node<Button>(*this, "%TakeControl")
        .connect("pressed", presentation::guarded(this, &CombatView::take_control));
    required_node<Button>(*this, "%QuickMagic")
        .connect("pressed", presentation::guarded(this, &CombatView::toggle_quick_magic));
    required_node<Button>(*this, "%View")
        .connect("pressed", presentation::guarded(this, &CombatView::view_selected_member));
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
        // Fresh campaign encounters need the same opening frame as loaded fights.
        refresh_encounter();
        if (encounter_ && demo_->has_combat())
        {
            // Keep the canvas in layout while its scrollbars settle.
            required_node<Control>(*this, "BattlefieldScroll/Canvas")
                .set_self_modulate(Color(1, 1, 1, 0));
        }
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
                "Teal: party | Orange: enemies\nWheel: zoom | Shift+wheel: sideways\nMiddle-drag: pan | Scrollbars: navigate")));
        if (campaign_)
        {
            for (const char *name : {"Training", "Slums", "Replay", "Save", "Load", "Revisit"})
            {
                required_node<Control>(*this, name).hide();
            }
        }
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

// A newly opened fight frames both sides when they fit. From then on the
// view stays where the player leaves it, whoever acts or moves: only a zoom or
// choosing a party member centers it again.
void CombatView::refresh_encounter()
{
    combat_log_history_.clear();
    seen_combat_log_entries_ = 0;
    inventory_target_.reset();
    hovered_combatant_ = {};
    layout();
    refresh();
    frame_encounter();
    opening_frame_ = true;
    center_frames_ = layout_pass_frames;
}

void CombatView::frame_encounter()
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    Rect2 everyone, party;
    for (const auto &actor : demo_.snapshot().combatants)
    {
        if (actor.fled || actor.surrendered || actor.banished || actor.status == "waiting")
        {
            continue;
        }
        const Rect2 occupied(Vector2i(actor.cell.x, actor.cell.y),
                             Vector2i(actor.footprint.width, actor.footprint.height));
        everyone = everyone.has_area() ? everyone.merge(occupied) : occupied;
        if (actor.side == rules::Side::party)
        {
            party = party.has_area() ? party.merge(occupied) : occupied;
        }
    }
    if (everyone.has_area())
    {
        required_node<Node>(*this, "CombatLayout")
            .call("frame_formations", everyone, party.has_area() ? party : everyone, combat_zoom_);
    }
}

void CombatView::stop_camera_adjustment()
{
    center_frames_ = 0;
    if (std::exchange(opening_frame_, false))
    {
        required_node<Control>(*this, "BattlefieldScroll/Canvas")
            .set_self_modulate(Color(1, 1, 1, 1));
    }
}

// Centers the view on the chosen party member, or on whoever acts.
void CombatView::center_on_current()
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    const auto &state = demo_.snapshot();
    const auto current = std::ranges::find(state.combatants, selected_ ? selected_ : state.actor,
                                           &rules::CombatantView::id);
    if (current != state.combatants.end())
    {
        center_on(current->cell);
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

void CombatView::refresh_display_settings()
{
    ai_movement_interval_ = settings::ai_movement_pause_ms() / 1000.0;
    const bool show = settings::show_available_moves();
    const int zoom = settings::combat_zoom_percent();
    const bool markers_changed = std::exchange(show_moves_, show) != show;
    if (zoom != static_cast<int>(std::lround(combat_zoom_ * 100)))
    {
        apply_zoom(zoom);
    }
    else if (markers_changed)
    {
        refresh();
    }
}

void CombatView::refresh_units()
{
    for (const char *name : {"HealingWord", "ScorchingRay", "Blindness"})
    {
        auto &button = required_node<Button>(*this, name);
        const String source = button.get_meta("tooltip_source");
        button.set_tooltip_text(i18n::text(source.utf8().get_data()));
    }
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
    skull_art_ = built.skull;
    missile_art_ = std::move(built.missiles);
    // Without a combat the campaign's art stays as it is.
    if (demo_)
    {
        campaign_art_ = std::move(built.campaign);
    }
    if (!preserve_effects)
    {
        known_dead_.clear();
        known_downed_.clear();
        skull_seconds_.clear();
        downed_seconds_.clear();
        action_seconds_.clear();
        missile_flights_.clear();
        movement_playback_.reset();
        before_projectile_impact_.reset();
        before_fireball_impact_.reset();
        projectile_defeat_pending_ = false;
        spell_casts_.clear();
    }
}

namespace
{
// The hill giant's own rock, cut from its ready pose and drawn twice the size
// it is in the giant's hand, so it reads in flight; it tumbles a quarter turn
// between frames. Without the new art, or when the file cannot be read, the
// original's boulder flies.
std::optional<std::array<Ref<ImageTexture>, 2>> new_boulder_art(opengold::GoldBoxGame game)
{
    for (const auto &folder : settings::art_directories(game, "missiles"))
    {
        const auto path = folder.path_join("boulder.png");
        if (!FileAccess::file_exists(path))
        {
            continue;
        }
        const auto upright = godot::Image::load_from_file(path);
        if (upright.is_null())
        {
            log_unloadable_art(("Cannot load missile art " + path).utf8().get_data());
            continue;
        }
        const Ref<godot::Image> turned = upright->duplicate();
        turned->rotate_90(CLOCKWISE);
        return std::array{ImageTexture::create_from_image(upright),
                          ImageTexture::create_from_image(turned)};
    }
    return std::nullopt;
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
            const auto name = upper_file_name(file.path());
            if (name != "COMSPR.DAX")
            {
                continue;
            }
            const auto bytes = read_art_archive(file.path());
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
            result.missiles.directional = {
                missile_art(0),   missile_art(1),        missile_art(2),   missile_art(129),
                missile_art(128), mirrored_missile(129), missile_art(130), mirrored_missile(1)};
            result.missiles.tumbling[rules::Missile::axe] = {missile_art(3), missile_art(131)};
            result.missiles.tumbling[rules::Missile::flask] = {missile_art(4), missile_art(132)};
            result.missiles.tumbling[rules::Missile::boulder] =
                new_boulder_art(settings.chosen_game())
                    .value_or(std::array{missile_art(7), missile_art(135)});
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
    const auto monsters = game_monsters(settings.chosen_game());
    if (std::filesystem::is_directory(directory))
    {
        for (const auto &file : std::filesystem::directory_iterator(directory))
        {
            const auto name = upper_file_name(file.path());
            for (const auto &entry : por::form_icons)
            {
                if (name != "CPIC" + std::to_string(entry.bank) + ".DAX")
                {
                    continue;
                }
                const auto bytes = read_art_archive(file.path());
                const auto source = por::creature_art(
                    bytes, entry.icon, monsters->creature(entry.bank, entry.icon), false);
                if (source)
                {
                    form_art[std::string(entry.form)] = build(*source, false);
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
    block_downed_monsters_ = settings::downed_monsters_block();
    original->block_downed_monsters(block_downed_monsters_);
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
bool CombatView::load_original_check(const String &save_path, std::int64_t game,
                                     bool ask_to_continue)
{
    bool loaded = false;
    presentation::run_guarded(
        *this,
        [&]
        {
            const auto bytes =
                read_save_file(presentation::path_from_godot(save_path), 4 * 1024 * 1024);
            const auto played = static_cast<opengold::GoldBoxGame>(game);
            const auto folder = application_settings(*this).game_folder(played);
            opengold::original::Content content;
            content.game = played;
            if (!folder.is_empty())
            {
                content =
                    opengold::load_original_content(presentation::path_from_godot(folder), played);
            }
            restore_original(bytes, std::move(content));
            demo_.change().ask_to_continue(ask_to_continue);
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

std::optional<std::size_t> CombatView::selected_member_slot() const
{
    if (!campaign_ || !selected_)
    {
        return std::nullopt;
    }
    const auto &slots = campaign_->state().slots;
    const auto found = std::find(slots.begin(), slots.end(), selected_);
    if (found == slots.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - slots.begin());
}

void CombatView::view_selected_member()
{
    if (const auto slot = selected_member_slot())
    {
        view_party_slot(static_cast<int>(*slot));
    }
}

void CombatView::view_party_slot(int slot)
{
    if (campaign_ && slot >= 0 &&
        static_cast<std::size_t>(slot) < campaign_->state().slots.size() &&
        campaign_->state().slots[static_cast<std::size_t>(slot)])
    {
        emit_signal("sheet_requested", slot);
    }
}

std::optional<rules::CombatantView> CombatView::inventory_state(rules::EntityId member) const
{
    if (!demo_ || !demo_->has_combat())
    {
        return std::nullopt;
    }
    const auto &state = demo_.snapshot();
    const auto found = std::ranges::find(state.combatants, member, &rules::CombatantView::id);
    return found == state.combatants.end() ? std::nullopt : std::optional{*found};
}

std::vector<Command> CombatView::inventory_commands(rules::EntityId member) const
{
    if (!inventory_action_blocker(member).is_empty())
    {
        return {};
    }
    const auto &offered = demo_.legal_commands();
    std::vector<Command> commands;
    for (const auto &command : offered)
    {
        if (command.inventory_id && command.actor == member &&
            std::ranges::none_of(commands,
                                 [&](const auto &entry)
                                 {
                                     return entry.inventory_id == command.inventory_id &&
                                            entry.item == command.item &&
                                            entry.verb == command.verb;
                                 }))
        {
            commands.push_back(command);
        }
    }
    for (std::size_t index = 0; index < readable_items_.size(); ++index)
    {
        const auto &page = readable_items_[index];
        if (page.bearer == member)
        {
            Command read{demo_.snapshot().revision,   member, 0, "read_page", "Read", {},
                         static_cast<unsigned>(index)};
            read.inventory_id = page.inventory_id;
            commands.push_back(std::move(read));
        }
    }
    return commands;
}

bool CombatView::changes_gear(const Command &command)
{
    const auto &verb = command.verb;
    return verb == "ready" || verb == "unready" || verb == "weapon_select" || verb == "doff_shield";
}

String CombatView::inventory_action_blocker(rules::EntityId member) const
{
    if (!demo_ || !demo_->has_combat())
    {
        return i18n::text(N_("Equipment can be changed only on this member's own turn."));
    }
    const auto &state = demo_.snapshot();
    if (state.actor != member)
    {
        return i18n::text(N_("Equipment can be changed only on this member's own turn."));
    }
    if (quick_turn(state))
    {
        return i18n::text(N_("Take control of the party to change equipment."));
    }
    if (presenting_action() || inventory_target_ || state.reaction_pending || state.free_movement ||
        state.area_targeting || state.spell_targeting || state.effect_targeting)
    {
        return i18n::text(N_("Finish the action under way before changing equipment."));
    }
    return {};
}

String CombatView::pack_action_refusal(rules::EntityId member, std::uint64_t item,
                                       PackAction action) const
{
    if (const auto blocker = inventory_action_blocker(member); !blocker.is_empty())
    {
        return blocker;
    }
    if (!campaign_ || !demo_->combat().can_change_pack(member))
    {
        return i18n::text(N_("Equipment can be changed only on this member's own turn."));
    }
    const auto refusal = campaign_->pack_action_refusal(member, item, action);
    return refusal.empty() ? String() : i18n::text(refusal);
}

bool CombatView::change_pack(rules::EntityId member, std::uint64_t item, PackAction action,
                             std::optional<unsigned> retained)
{
    if (!pack_action_refusal(member, item, action).is_empty() ||
        !demo_.change().change_pack(member, item, action, retained))
    {
        return false;
    }
    refresh_units();
    return true;
}

String CombatView::gear_refusal(rules::EntityId member, std::uint64_t inventory_id) const
{
    if (const auto blocker = inventory_action_blocker(member); !blocker.is_empty())
    {
        return blocker;
    }
    const auto refusals = demo_->combat().gear_refusals();
    const auto refusal =
        std::ranges::find(refusals, inventory_id, &rules::GearRefusal::inventory_id);
    return refusal == refusals.end() ? String{} : i18n::render(refusal->reason);
}

void CombatView::use_inventory_command(const Command &command)
{
    if (command.verb == "read_page")
    {
        const auto &page = readable_items_.at(command.item);
        presentation::show_item_page(*this, page.page, i18n::text(page.name));
        return;
    }
    const auto &offered = demo_.legal_commands();
    const bool needs_target =
        std::ranges::any_of(offered,
                            [&](const auto &option)
                            {
                                return option.actor == command.actor &&
                                       option.verb == command.verb && option.item == command.item &&
                                       option.inventory_id == command.inventory_id &&
                                       option.target && option.target != option.actor;
                            });
    if (needs_target)
    {
        enter_command_mode(command.verb, command);
    }
    else
    {
        select_acting_character();
        act(command);
    }
}

void CombatView::select_mode(const String &verb)
{
    enter_command_mode(spell_verb(verb.utf8().get_data(), spell_slot_));
}

void CombatView::enter_command_mode(std::string verb, std::optional<Command> item_target)
{
    error_.clear();
    select_acting_character();
    mode_ = std::move(verb);
    inventory_target_ = std::move(item_target);
    if (mode_ == "dash" || mode_ == "dodge" || mode_ == "disengage")
    {
        immediate(gs(mode_));
        return;
    }
    required_node<ScrollContainer>(*this, "BattlefieldScroll").grab_focus();
    refresh();
}

void CombatView::open_cast()
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    const auto &state = demo_.snapshot();
    const auto active = std::ranges::find(state.combatants, state.actor, &CombatantView::id);
    if (state.outcome != Outcome::ongoing || active == state.combatants.end() ||
        active->side != rules::Side::party || quick_turn(state) || state.reaction_pending ||
        state.free_movement || state.area_targeting || state.spell_targeting ||
        state.effect_targeting)
    {
        return;
    }
    const auto &offered = demo_.legal_commands();
    combat_choices_.clear();
    Array entries;
    const auto append =
        [&](const String &label, std::optional<Command> command, const String &tooltip = String())
    {
        Dictionary entry;
        entry["label"] = label;
        entry["available"] = command.has_value();
        entry["tooltip"] = tooltip;
        entries.push_back(entry);
        combat_choices_.push_back(std::move(command));
    };
    const bool choosing = std::ranges::any_of(offered, spell_follow_up);
    if (choosing)
    {
        for (const auto &command : offered)
        {
            if (spell_follow_up(command))
            {
                append(original_action_label(command), command);
            }
        }
    }
    else if (state.identity.module == original::identity().module)
    {
        const auto game = original::game_of(state.identity);
        const auto numbers = original::Combatant::decode(active->persistent.resources, game);
        const int deity =
            numbers && numbers->native_progression ? numbers->native_progression->deity : 0;
        std::set<unsigned> spells;
        for (const auto &command : offered)
        {
            if (command.verb == "cast" && spells.insert(command.item).second)
            {
                // A spell with a casting time takes its target now, if one can be chosen.
                const auto aimed = std::ranges::find_if(offered,
                                                        [&](const Command &other)
                                                        {
                                                            return other.verb == "cast_at" &&
                                                                   other.item == command.item;
                                                        });
                append(i18n::text(command.label), aimed == offered.end() ? command : *aimed,
                       presentation::original_cast_description(game, static_cast<int>(command.item),
                                                               deity));
            }
        }
        if (numbers)
        {
            for (const int number : numbers->spells)
            {
                if (const auto *known = original::spell(number, game);
                    known && spells.insert(static_cast<unsigned>(number)).second)
                {
                    append(i18n::format(N_("{spell} (unavailable)"),
                                        {{"spell", i18n::text(known->name)}}),
                           std::nullopt,
                           presentation::original_cast_description(game, number, deity));
                }
            }
        }
    }
    else
    {
        std::set<std::string> spells;
        for (const auto &id : active->spells)
        {
            bool found = false;
            for (const auto &command : offered)
            {
                if (command.actor != active->id || is_inventory_action(command) ||
                    (command.verb != id && !command.verb.starts_with(id + "_")))
                {
                    continue;
                }
                found = true;
                if (spells.insert(command.verb).second)
                {
                    append(i18n::text(command.label), command,
                           presentation::srd_cast_description(id));
                }
            }
            if (!found && spells.insert(id).second)
            {
                const auto label = srd5::spell_label(id);
                append(i18n::format(N_("{spell} (unavailable)"),
                                    {{"spell", i18n::text(label.empty() ? id : label)}}),
                       std::nullopt, presentation::srd_cast_description(id));
            }
        }
    }
    required_node<Window>(*this, "CombatChoices")
        .call("open_choices",
              choosing ? i18n::text(N_("Spell options"))
                       : i18n::format(N_("Cast · {name}"), {{"name", gs(active->name)}}),
              choosing ? i18n::text(N_("Confirm")) : i18n::text(N_("Cast")),
              i18n::text(N_("This character has no spells to cast.")), entries);
}

void CombatView::confirm_combat_choice(std::int64_t index)
{
    if (index < 0 || static_cast<std::size_t>(index) >= combat_choices_.size())
    {
        return;
    }
    const auto choice = combat_choices_[static_cast<std::size_t>(index)];
    combat_choices_.clear();
    if (!choice || !demo_ || !demo_->has_combat() || choice->revision != demo_.snapshot().revision)
    {
        return;
    }
    select_acting_character();
    if (aims_square(choice->verb))
    {
        mode_ = choice->verb;
        square_cell_ = first_square_cell(square_cells());
        enter_command_mode(choice->verb);
        return;
    }
    // Original Rules start their own pending cast. SRD commands already say
    // whether they aim at a square, at a creature, or take effect immediately.
    const bool targeted = std::ranges::any_of(demo_.legal_commands(),
                                              [&](const auto &command)
                                              {
                                                  return command.actor == choice->actor &&
                                                         command.verb == choice->verb &&
                                                         command.item == choice->item &&
                                                         command.target &&
                                                         command.target != command.actor;
                                              });
    if (choice->verb != "cast" && choice->verb != "cast_at" && !choice->aims_area && targeted)
    {
        enter_command_mode(choice->verb);
    }
    else
    {
        act(*choice);
    }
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
    if (inventory_target_ && inventory_target_->verb == mode_ && command.verb == mode_)
    {
        return command.actor == inventory_target_->actor &&
               command.item == inventory_target_->item &&
               command.inventory_id == inventory_target_->inventory_id;
    }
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

void CombatView::open_combat_actions()
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    const auto &state = demo_.snapshot();
    if (state.outcome != Outcome::ongoing || quick_turn(state))
    {
        return;
    }
    const bool buck_rogers = is_buck_rogers(original::game_of(state.identity));
    Array entries;
    combat_choices_.clear();
    std::set<std::pair<std::string, unsigned>> seen;
    for (const auto &command : demo_.legal_commands())
    {
        auto label = combat_action_label(command, buck_rogers);
        if (!label.is_empty() && seen.emplace(command.verb, command.item).second)
        {
            Dictionary entry;
            entry["label"] = label;
            entry["available"] = true;
            entries.push_back(entry);
            combat_choices_.push_back(command);
        }
    }
    if (!entries.is_empty())
    {
        required_node<Window>(*this, "CombatChoices")
            .call("open_choices", i18n::text(N_("Actions")), i18n::text(N_("Confirm")), String(),
                  entries);
    }
}

void CombatView::loadout_selected(std::int64_t index)
{
    auto &loadout = required_node<OptionButton>(*this, "%Loadout");
    loadout.select(-1);
    loadout.set_text(i18n::text(N_("Loadout")));
    const auto actor = demo_.snapshot().actor;
    if (index < 0 || index > 1 || !inventory_action_blocker(actor).is_empty())
    {
        return;
    }
    try
    {
        demo_.change().load_equipment_set(static_cast<unsigned>(index));
        error_.clear();
        refresh_units();
    }
    catch (const std::exception &failure)
    {
        error_ = failure.what();
        refresh();
    }
}

void CombatView::open_inventory(bool acting)
{
    if (!demo_ || !demo_->has_combat())
    {
        return;
    }
    open_member_inventory(acting || !selected_ ? demo_.snapshot().actor : selected_);
}

void CombatView::open_party_inventory(int slot)
{
    if (campaign_ && slot >= 0 && std::cmp_less(slot, campaign_->state().slots.size()))
    {
        open_member_inventory(campaign_->state().slots[slot]);
    }
}

void CombatView::open_member_inventory(EntityId member)
{
    if (!demo_ || !demo_->has_combat() || !member)
    {
        return;
    }
    const auto &state = demo_.snapshot();
    const auto unit = std::ranges::find(state.combatants, member, &CombatantView::id);
    if (unit == state.combatants.end() || unit->side != rules::Side::party)
    {
        return;
    }
    const PartyMember *member_record = nullptr;
    if (campaign_)
    {
        const auto &slots = campaign_->state().slots;
        if (const auto slot = std::ranges::find(slots, member); slot != slots.end())
        {
            if (!get_signal_connection_list("inventory_requested").is_empty())
            {
                emit_signal("inventory_requested", static_cast<int>(slot - slots.begin()));
                return;
            }
            const auto &record = campaign_->member(member);
            if (record.character.sheet().name == unit->name)
            {
                member_record = &record;
            }
        }
    }

    // A demo or imported combat checkpoint may have no campaign member.
    // Show its carried weapons and any additional gear the rules offer.
    Array items;
    const auto blocker = inventory_action_blocker(member);
    standalone_inventory_.clear();
    const auto append = [&](Dictionary line)
    {
        line["id"] = items.size() + 1;
        line["uses"] = Array();
        line["reason"] = blocker;
        items.push_back(line);
        return line;
    };
    std::map<unsigned, std::int64_t> held_rows;
    std::map<std::uint64_t, std::int64_t> inventory_rows;
    if (member_record)
    {
        for (const auto &item : member_record->character.inventory().items())
        {
            const auto remaining = unit->remaining_item_uses(item.id);
            if (remaining == 0u)
            {
                continue;
            }
            const auto &readied =
                unit->readied_items ? *unit->readied_items : member_record->equipped;
            const bool ready = std::ranges::find(readied, item.id) != readied.end();
            inventory_rows.emplace(item.id, items.size());
            append(inventory_display_row(*campaign_, *member_record, item, ready,
                                         i18n::text(ready ? N_("Equipped") : N_("Carried")), {},
                                         remaining));
        }
    }
    else
    {
        for (const auto &held : state.held_items)
        {
            if (held.holder == member)
            {
                held_rows.emplace(held.id, items.size());
                append(inventory_display_row(
                    0, i18n::render(held.label), !held.stowed,
                    i18n::text(held.stowed ? N_("Carried") : N_("Equipped"))));
            }
        }
    }
    if (blocker.is_empty())
    {
        std::set<std::tuple<std::string, unsigned, std::uint64_t>> seen;
        for (const auto &command : demo_.legal_commands())
        {
            if (!is_inventory_action(command) || command.actor != member ||
                !seen.emplace(command.verb, command.item, command.inventory_id).second)
            {
                continue;
            }
            const auto index = static_cast<std::int64_t>(standalone_inventory_.size());
            standalone_inventory_.push_back(command);
            Dictionary line;
            if (const auto row = inventory_rows.find(command.inventory_id);
                row != inventory_rows.end())
            {
                line = items[row->second];
            }
            else if (const auto held = held_rows.find(command.item);
                     held != held_rows.end() && command.verb == "weapon_select")
            {
                line = items[held->second];
            }
            else
            {
                auto label = i18n::text(command.label);
                if (command.verb.starts_with("throw_"))
                {
                    if (const auto count =
                            std::ranges::find(unit->thrown_gear_left, command.verb.substr(6),
                                              &std::pair<std::string, unsigned>::first);
                        count != unit->thrown_gear_left.end())
                    {
                        label = i18n::format(N_("{action} ({count} left)"),
                                             {{"action", label}, {"count", count->second}});
                    }
                }
                const bool ready = command.verb == "unready" || command.verb == "doff_shield";
                line = append(inventory_display_row(
                    0, label, ready, i18n::text(ready ? N_("Equipped") : N_("Carried"))));
            }
            if (changes_gear(command))
            {
                line["ready_command"] = index;
                if (const auto taken = inventory_rows.find(command.takes_up_inventory_id);
                    taken != inventory_rows.end())
                {
                    Dictionary taken_line = items[taken->second];
                    taken_line["ready_command"] = index;
                }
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
                use["index"] = index;
                use["label"] = inventory_use_label(command, false);
                Array uses = line["uses"];
                uses.push_back(use);
            }
        }
    }
    for (const auto &[id, row] : inventory_rows)
    {
        Dictionary line = items[row];
        if (!line.has("ready_command"))
        {
            line["reason"] = gear_refusal(member, id);
        }
    }
    auto &window = required_node<Window>(*this, "CombatGear");
    window.call("show_inventory", static_cast<std::int64_t>(member),
                i18n::format(N_("{name} · Inventory"), {{"name", gs(unit->name)}}), items,
                Dictionary(), true, false,
                member_record ? inventory_load_text(*campaign_, member, &*unit) : String());
    if (!blocker.is_empty())
    {
        window.call("show_status", blocker);
    }
    window.call("open_inventory");
}

void CombatView::standalone_inventory_action(std::int64_t member, std::int64_t, std::int64_t index)
{
    if (index < 0 || static_cast<std::size_t>(index) >= standalone_inventory_.size() || !demo_ ||
        !demo_->has_combat())
    {
        return;
    }
    const auto command = standalone_inventory_[static_cast<std::size_t>(index)];
    if (command.revision != demo_.snapshot().revision ||
        static_cast<std::int64_t>(command.actor) != member)
    {
        return;
    }
    required_node<Window>(*this, "CombatGear").call("close");
    use_inventory_command(command);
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
    // The next fight opens at this zoom, as the Options menu's would.
    settings::save_combat_zoom(next);
    apply_zoom(next);
}

void CombatView::apply_zoom(int percent)
{
    combat_zoom_ = percent / 100.0;
    layout();
    refresh();
    stop_camera_adjustment();
    center_frames_ = layout_pass_frames;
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
    center_on(selected->cell);
    refresh();
}

void CombatView::preview_move(Cell destination)
{
    const auto &state = demo_.snapshot();
    const auto actor = std::ranges::find(state.combatants, state.actor, &CombatantView::id);
    movement_route_ = demo_->combat().movement_path(state.actor, destination);
    if (actor != state.combatants.end() && !movement_route_.empty())
    {
        movement_route_.insert(movement_route_.begin(), actor->cell);
        error_.clear();
    }
    required_node<Button>(*this, "%ConfirmMove").set_disabled(movement_route_.empty());
    required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
}

void CombatView::confirm_move()
{
    if (movement_route_.empty() || presenting_action())
    {
        return;
    }
    const auto &commands = demo_.legal_commands();
    const auto move = std::ranges::find_if(commands,
                                           [&](const Command &command)
                                           {
                                               return command.verb == "move" &&
                                                      command.actor == selected_ &&
                                                      command.destination == movement_route_.back();
                                           });
    if (move != commands.end())
    {
        act(*move);
    }
    else
    {
        refresh();
    }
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
    const auto enemy =
        std::find_if(state.combatants.begin(), state.combatants.end(),
                     [&](const auto &a)
                     {
                         const bool passable_body =
                             !block_downed_monsters_ && !a.conscious && a.hit_points <= 0;
                         return a.side != selected->side && !a.dead && !passable_body &&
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
                             return !a.dead && !hide_downed_monster(state, a) &&
                                    rules::covers(a.cell, a.footprint, destination);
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

void CombatView::preview_spell(std::optional<Cell> cell)
{
    if (cell == preview_cell_)
    {
        return;
    }
    preview_cell_ = cell;
    preview_cells_.clear();
    if (cell)
    {
        const auto &state = demo_.snapshot();
        for (const auto &c : demo_.legal_commands())
        {
            const bool offered =
                state.area_targeting
                    ? c.verb == "area_move" && c.destination == *cell
                    : c.verb == mode_ &&
                          (c.aims_area || (c.verb == "aim" && !c.target && c.destination == *cell));
            if (offered)
            {
                if (auto cells = demo_->combat().preview_area(c, *cell))
                {
                    preview_cells_ = std::move(*cells);
                }
                break;
            }
        }
    }
    required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
}

void CombatView::target_area(Cell cell)
{
    const auto &s = demo_.snapshot();
    const bool aiming = s.area_targeting.has_value();
    // Validate this click even when no motion preceded it. Never cast at
    // the previous preview when the clicked square is out of range.
    const auto &choices = demo_.legal_commands();
    const auto chosen_spell =
        std::ranges::find_if(choices,
                             [&](const auto &c)
                             {
                                 return aiming ? c.verb == "area_move" && c.destination == cell
                                               : c.verb == mode_ && c.aims_area;
                             });
    if (chosen_spell == choices.end() ||
        (!aiming && !demo_->combat().preview_area(*chosen_spell, cell)))
    {
        error_ = "That square is not a legal destination or target for the selected action.";
        refresh();
    }
    else
    {
        auto command = *chosen_spell;
        if (!aiming)
        {
            command.initial_aim = cell;
        }
        const auto revision = s.revision;
        act(command);
        const auto &after = demo_.snapshot();
        if (after.revision != revision && after.area_targeting && after.area_targeting->step == 1 &&
            after.area_targeting->center == cell)
        {
            immediate("area_cast");
        }
    }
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
    // Deflect Attacks or its redirect, Hellish Rebuke, a Giant Ancestry boon or
    // Counterspell.
    const auto &legal = demo_.legal_commands();
    for (const auto reaction : prompted_reactions)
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
// The original's sounds of a missile leaving and of a blow that lands
// (cbtacts.pas, AnimateMissile and RollAttacks).
constexpr unsigned release_sound = 6;
constexpr unsigned hit_sound = 7;

Vector2 footprint_center(Cell cell, Footprint footprint)
{
    return Vector2(static_cast<real_t>(cell.x), static_cast<real_t>(cell.y)) +
           Vector2(static_cast<real_t>(footprint.width), static_cast<real_t>(footprint.height)) *
               0.5F;
}

Vector2 square_center(Cell cell)
{
    return footprint_center(cell, {1, 1});
}

Vector2 combatant_center(const CombatantView &combatant)
{
    return footprint_center(combatant.cell, combatant.footprint);
}

Vector2 grid_position(GridPoint point)
{
    return {static_cast<real_t>(point.x), static_cast<real_t>(point.y)};
}

std::optional<WallImpact> projectile_wall(const Snapshot &state, Vector2 from, Vector2 to)
{
    const auto geometry = state.identity.module == original::identity().module
                              ? WallGeometry::original_heights
                              : WallGeometry::opaque_terrain;
    return first_wall(state.battlefield, {from.x, from.y}, {to.x, to.y}, geometry);
}

// Aim at an exposed square of a large creature if a wall hides its center.
std::pair<Vector2, Vector2> projectile_line(const Snapshot &state, Cell from, Footprint from_size,
                                            Cell target, Footprint target_size)
{
    const auto start = footprint_center(from, from_size);
    const auto aim = footprint_center(target, target_size);
    if (projectile_wall(state, start, aim))
    {
        for (int i = 0; i < from_size.width * from_size.height; ++i)
        {
            const Cell a{from.x + i % from_size.width, from.y + i / from_size.width};
            for (int j = 0; j < target_size.width * target_size.height; ++j)
            {
                const Cell b{target.x + j % target_size.width, target.y + j / target_size.width};
                if (!projectile_wall(state, square_center(a), square_center(b)))
                {
                    return {square_center(a), square_center(b)};
                }
            }
        }
    }
    return {start, aim};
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

bool has_fallen(const Snapshot &before, const CombatantView &previous, const Snapshot &after,
                const CombatantView &actor)
{
    if (pool_of_radiance_downed_enemy(after, actor))
    {
        return !pool_of_radiance_downed_enemy(before, previous);
    }
    return (actor.dead && !previous.dead) ||
           (original_downed_member(after, actor) && !original_downed_member(before, previous));
}

bool fell_during(const Snapshot &before, const Snapshot &after)
{
    return std::ranges::any_of(after.combatants,
                               [&](const CombatantView &actor)
                               {
                                   const auto *previous = combatant_of(before, actor.id);
                                   return previous && has_fallen(before, *previous, after, actor);
                               });
}

const char *missile_name(Missile missile)
{
    switch (missile)
    {
    case Missile::arrow:
        return "arrow";
    case Missile::dart:
        return "dart";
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

namespace
{
constexpr double sweep_contact_seconds = 0.18;
constexpr double sweep_pose_seconds = 0.32;
constexpr double sweep_strike_seconds = 0.56;
} // namespace

void CombatView::queue_projectile(const rules::ProjectileCue &cue, const Snapshot &before)
{
    const double start = missile_flights_.empty()
                             ? 0.0
                             : missile_flights_.back().elapsed - missile_flights_.back().seconds;
    if (cue.missile == Missile::none)
    {
        const auto from = footprint_center(cue.from, cue.shooter_size);
        const auto aim = footprint_center(cue.aim, cue.target_size);
        missile_flights_.push_back({cue.shooter, cue.missile, from, aim, aim, std::min(0.0, start),
                                    sweep_strike_seconds, cue, true});
        return;
    }
    const auto [from, aim] =
        projectile_line(before, cue.from, cue.shooter_size, cue.aim, cue.target_size);
    const auto line = aim - from;
    if (line.length() <= 0.0F || missile_art_.directional[0].is_null())
    {
        return;
    }
    auto to = cue.hit ? aim : aim + line.normalized() * missile_miss_squares;
    if (const auto wall = projectile_wall(before, from, to))
    {
        to = grid_position(wall->point);
    }
    if (to == from)
    {
        return;
    }
    const auto contact = from.distance_squared_to(to) < from.distance_squared_to(aim) ? to : aim;
    missile_flights_.push_back(
        {cue.shooter, cue.missile, from, to, contact, std::min(0.0, start),
         std::max(missile_shortest_seconds,
                  static_cast<double>(from.distance_to(to)) / missile_squares_per_second),
         cue, true});
}

bool CombatView::MissileFlight::reached_target() const
{
    if (missile == Missile::none)
    {
        return elapsed >= sweep_contact_seconds;
    }
    return elapsed >= seconds * from.distance_to(target) / from.distance_to(to);
}

const Snapshot &CombatView::visible_combat() const
{
    if (movement_playback_)
    {
        return movement_playback_->visible;
    }
    if (before_projectile_impact_)
    {
        return *before_projectile_impact_;
    }
    return before_fireball_impact_ ? *before_fireball_impact_ : demo_.snapshot();
}

Ref<ImageTexture> CombatView::missile_texture(const MissileFlight &flight) const
{
    if (flight.missile == Missile::arrow || flight.missile == Missile::dart)
    {
        // The nearest of eight facings, clockwise from north; +y is south.
        const auto line = flight.to - flight.from;
        const auto octant =
            static_cast<int>(std::lround(std::atan2(line.x, -line.y) / (std::numbers::pi / 4.0)));
        return missile_art_.directional[static_cast<std::size_t>((octant + 8) % 8)];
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
        if (flight.missile == Missile::none || flight.elapsed < 0 ||
            flight.elapsed >= flight.seconds)
        {
            continue;
        }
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

// The squares of an aimed area, spreading out from where it starts.
PackedVector3Array area_arrivals(std::span<const Cell> cells, Vector2 origin, float &size,
                                 std::optional<Cell> impact_square = std::nullopt)
{
    const std::size_t stride = (cells.size() + spell_most_arrivals - 1) / spell_most_arrivals;
    size = std::sqrt(static_cast<float>(std::max<std::size_t>(stride, 1)));
    PackedVector3Array arrivals;
    if (impact_square)
    {
        arrivals.push_back(Vector3(origin.x, origin.y, 0.0F));
    }
    for (std::size_t index = 0; index < cells.size(); index += std::max<std::size_t>(stride, 1))
    {
        if (cells[index] == impact_square)
        {
            continue;
        }
        const Vector2 square = square_center(cells[index]);
        const auto delay = std::min(static_cast<double>(square.distance_to(origin)) *
                                        spell_spread_seconds_per_square,
                                    spell_longest_spread_seconds);
        arrivals.push_back(Vector3(square.x, square.y, static_cast<float>(delay)));
    }
    return arrivals;
}
} // namespace

void CombatView::start_spell_effect(const presentation::SpellEffect &effect, Vector2 from,
                                    Vector2 to, PackedVector3Array arrivals, double delay,
                                    bool missed, std::string_view travel)
{
    SpellCast cast{&effect, from, to, std::move(arrivals), missed, -delay};
    cast.travel = travel.empty() ? effect.travel : travel;
    if (!cast.travel.empty())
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
        cast.seconds += latest + static_cast<double>(effect.seconds);
    }
    spell_casts_.push_back(std::move(cast));
}

void CombatView::start_area_spell_effect(const presentation::SpellEffect &effect, Vector2 from,
                                         Vector2 center, Vector2 spread,
                                         std::span<const Cell> cells, std::optional<Cell> impact,
                                         double delay)
{
    float size = 1.0F;
    auto arrivals = area_arrivals(cells, spread, size, impact);
    start_spell_effect(effect, from, center, std::move(arrivals), delay, false);
    spell_casts_.back().size_scale = size;
}

void CombatView::launch_spell_cues(double delay)
{
    for (const auto &cue : demo_->combat().spell_cues())
    {
        const auto *effect = presentation::original_spell_effect(cue.spell);
        if (!effect)
        {
            continue;
        }
        const auto first = spell_casts_.size();
        const auto &state = demo_.snapshot();
        const auto from = cue.projectile_impact ? square_center(cue.from)
                                                : footprint_center(cue.from, cue.caster_size);
        double wait = delay;
        if (!cue.beam_path.empty())
        {
            auto start = from;
            for (const auto &stop : cue.beam_path)
            {
                auto end = square_center(stop.cell);
                const auto line = end - start;
                const auto span = std::max(std::abs(line.x), std::abs(line.y));
                if (span > 0 && state.battlefield.at(stop.cell) == Terrain::obstacle)
                {
                    end -= line * (real_t{0.5} / span);
                }
                PackedVector3Array arrivals;
                if (stop.struck)
                {
                    arrivals.push_back(Vector3(end.x, end.y, 0.0F));
                }
                start_spell_effect(*effect, start, end, std::move(arrivals), wait, !stop.struck,
                                   "zigzag");
                wait += spell_casts_.back().travel_seconds;
                start = end;
            }
        }
        else if (!cue.area.empty())
        {
            const auto to = cue.projectile_impact ? grid_position(*cue.projectile_impact)
                                                  : square_center(cue.aim);
            const auto impact = cue.projectile_impact ? std::optional{cue.aim} : std::nullopt;
            start_area_spell_effect(*effect, from, to, to, cue.area, impact, delay);
        }
        else
        {
            for (const auto &target : cue.targets)
            {
                const auto [start, to] =
                    effect->travel.empty()
                        ? std::pair{from, footprint_center(target.cell, target.footprint)}
                        : projectile_line(state, cue.from, cue.caster_size, target.cell,
                                          target.footprint);
                PackedVector3Array arrivals;
                arrivals.push_back(Vector3(to.x, to.y, 0.0F));
                start_spell_effect(*effect, start, to, std::move(arrivals), wait, false);
                wait += spell_target_delay_seconds;
            }
        }
        if (first == spell_casts_.size())
        {
            continue;
        }
        spell_casts_[first].sound = spell_sound(cue.spell);
        for (auto cast = first; cast < spell_casts_.size(); ++cast)
        {
            spell_casts_[cast].caster = cue.caster;
            delay = std::max(delay, spell_casts_[cast].seconds - spell_casts_[cast].elapsed);
        }
    }
}

bool CombatView::SpellCast::is_fireball() const
{
    return effect->spell == "fireball" || effect->spell == "delayed_blast_fireball";
}

bool CombatView::showing_spell_resolution() const
{
    return std::ranges::any_of(spell_casts_,
                               [](const auto &cast)
                               {
                                   return cast.caster != 0;
                               });
}

namespace
{
bool received_spell_effect(const CombatantView &before, const CombatantView *after)
{
    if (!after || before.hit_points != after->hit_points ||
        before.max_hit_points != after->max_hit_points ||
        before.temporary_hp != after->temporary_hp || before.dead != after->dead ||
        before.conscious != after->conscious || before.cell != after->cell ||
        before.side != after->side || before.form != after->form ||
        before.armor_class != after->armor_class || before.movement_feet != after->movement_feet)
    {
        return true;
    }
    return !std::ranges::equal(
        before.status_effects, after->status_effects,
        [](const rules::StatusEffectView &a, const rules::StatusEffectView &b)
        {
            return a.name.source == b.name.source && a.source == b.source && a.end == b.end &&
                   a.remaining == b.remaining;
        });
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
    if (area && effect->field_area)
    {
        const auto from =
            area->projectile ? square_center(area->projectile->origin) : combatant_center(*caster);
        const auto *wall =
            area->projectile && area->projectile->wall ? &*area->projectile->wall : nullptr;
        const auto center = wall ? grid_position(wall->point) : square_center(area->center);
        start_area_spell_effect(*effect, from, center, area->spell.from_caster ? from : center,
                                area->cells, wall ? std::optional{wall->last_open} : std::nullopt,
                                0.0);
        if (area->projectile)
        {
            spell_casts_.back().caster = command.actor;
            spell_casts_.back().sound = spell_sound("Fireball");
        }
        return;
    }
    if (area)
    {
        targets.clear();
        for (const auto &actor : before.combatants)
        {
            if (std::ranges::any_of(area->cells,
                                    [&](Cell cell)
                                    {
                                        return rules::covers(actor.cell, actor.footprint, cell);
                                    }))
            {
                targets.push_back(actor.id);
            }
        }
    }
    double delay = 0.0;
    for (const auto target : targets)
    {
        // A creature can leave the fight by the spell, so look where it stood.
        const auto *target_before = combatant_of(before, target);
        const auto *target_after = combatant_of(after, target);
        const auto &aimed_at = target_before ? *target_before : *caster;
        const auto *result = target_before ? target_after : combatant_of(after, caster->id);
        const bool applied = received_spell_effect(aimed_at, result);
        if (!applied && !effect->flies_past && effect->travel.empty())
        {
            continue;
        }
        const auto [from, to] =
            effect->travel.empty()
                ? std::pair{combatant_center(*caster), combatant_center(aimed_at)}
                : projectile_line(before, caster->cell, caster->footprint, aimed_at.cell,
                                  aimed_at.footprint);
        const bool missed = effect->flies_past && !applied && !after.reaction_pending && to != from;
        const auto line = to - from;
        PackedVector3Array arrivals;
        if (applied)
        {
            arrivals.push_back(Vector3(to.x, to.y, 0.0F));
        }
        auto flight_end = missed ? to + line.normalized() * spell_miss_squares : to;
        if (missed)
        {
            if (const auto wall = projectile_wall(before, from, flight_end))
            {
                flight_end = grid_position(wall->point);
            }
        }
        start_spell_effect(*effect, from, flight_end, std::move(arrivals), delay,
                           missed || !applied);
        delay += spell_target_delay_seconds;
    }
}

// The spells being shown, for the checks.
PackedStringArray CombatView::spell_effects_in_play() const
{
    PackedStringArray names;
    for (const auto &cast : spell_casts_)
    {
        names.push_back(gs(cast.effect->spell));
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
        row["spell"] = gs(effect.spell);
        row["travel"] = gs(effect.travel);
        row["arrive"] = gs(effect.arrive);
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
            // Cleared however the attack ends, so the next one is asked about.
            const presentation::ScopedFlag confirmed(ally_attack_confirmed_);
            act(c);
            return;
        }
    }
    refresh();
}

void CombatView::spare_ally()
{
    required_node<Window>(*this, "AttackAlly").hide();
    const auto declined = std::exchange(ally_attack_, std::nullopt);
    if (declined && demo_ && demo_->has_combat())
    {
        const auto &commands = demo_.legal_commands();
        const auto abort = std::ranges::find_if(commands,
                                                [&](const Command &command)
                                                {
                                                    return command.actor == declined->actor &&
                                                           (command.verb == "abort" ||
                                                            command.verb == "cast_cancel" ||
                                                            command.verb == "spell_cancel");
                                                });
        if (abort != commands.end())
        {
            act(*abort);
            return;
        }
    }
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

bool CombatView::presenting_action() const
{
    return movement_playback_ || before_projectile_impact_ || showing_spell_resolution();
}

bool CombatView::battle_feedback_pending() const
{
    return movement_playback_ || !missile_flights_.empty() || !spell_casts_.empty() ||
           !skull_seconds_.empty() || !downed_seconds_.empty();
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
    if (!question.is_visible() && !battle_feedback_pending())
    {
        question.popup_centered();
        required_node<Button>(question, "End").grab_focus();
    }
}

void CombatView::act(Command command)
{
    if (presenting_action())
    {
        return;
    }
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
        auto before = demo_.snapshot();
        if (demo_.change().submit(command))
        {
            const auto steps = demo_->combat().movement_cues();
            // Answering a Reaction can resume a different actor's move.
            const auto *walker =
                steps.empty() ? nullptr : combatant_of(before, steps.front().actor);
            const bool computer = walker && (walker->side == rules::Side::opposition ||
                                             flee_mode_ || is_quick(walker->id));
            const auto interval = computer ? ai_movement_interval_ : 0.15;
            movement_route_.clear();
            required_node<Button>(*this, "%ConfirmMove").set_disabled(true);
            if (walker && (computer || steps.size() > 1) && interval > 0 &&
                !(checking_ || party_check_ || defeat_check_ || expedition_check_))
            {
                movement_playback_.emplace(MovementPlayback{std::move(command),
                                                            before,
                                                            std::move(before),
                                                            {steps.begin(), steps.end()},
                                                            0,
                                                            interval,
                                                            0});
                if (effect_sound_)
                {
                    play_effect(*effect_sound_, 10);
                }
                advance_movement(0);
                return;
            }
            present_action(command, before);
        }
    }
    catch (const std::exception &e)
    {
        error_ = e.what();
        refresh();
    }
}

void CombatView::present_action(const Command &command, const Snapshot &before,
                                const Snapshot *after_walk)
{
    const auto after = demo_.snapshot();
    unsigned sound = 0;
    if (command.verb == "melee" || command.verb == "opportunity")
    {
        const auto previous = std::find_if(before.combatants.begin(), before.combatants.end(),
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
                    ? hit_sound
                    : 9;
    }
    else if (command.verb == "shoot" || command.verb == "ranged" || command.verb == "throw")
    {
        sound = release_sound;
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
    // Original Quick can resolve several swings without a target in
    // the command. Play the miss cue when every swing missed.
    const auto first_log = std::max(before.log_entries_discarded + before.log_entries.size(),
                                    after.log_entries_discarded);
    const auto last_log = after.log_entries_discarded + after.log_entries.size();
    const auto acting_id = std::to_string(command.actor);
    bool missed = false, hit = false, cast = false;
    const auto spell_cues = demo_->combat().spell_cues();
    for (auto n = first_log; n < last_log; ++n)
    {
        const auto *entry = &after.log_entries[n - after.log_entries_discarded];
        if (std::ranges::any_of(entry->message.arguments,
                                [&](const MessageArgument &argument)
                                {
                                    return argument.name == "melee_attacker" &&
                                           argument.value == acting_id;
                                }))
        {
            missed |= entry->message.source == "{attacker} misses {name}.";
            hit |= entry->message.source == "{attacker} hits {name} for {damage}.";
        }
        // The rules' cues tell whose spell went off.
        if (!spell_cues.empty() || entry->message.source != "{name} casts {spell}.")
        {
            continue;
        }
        const auto spell = std::ranges::find(entry->message.arguments, std::string("spell"),
                                             &MessageArgument::name);
        const std::string name = spell == entry->message.arguments.end() ? "" : spell->value;
        sound = spell_sound(name);
        cast = true;
    }
    for (const auto &cue : spell_cues)
    {
        if (cue.caster == command.actor)
        {
            // Original spells sound when their queued animation begins.
            sound = 0;
            cast = true;
        }
    }
    if (!cast && (hit || missed))
    {
        sound = hit ? hit_sound : 9;
    }
    const auto flights_before = missile_flights_.size();
    for (const auto &cue : demo_->combat().projectile_cues())
    {
        queue_projectile(cue, before);
    }
    for (const auto &cue : demo_->combat().sweep_cues())
    {
        queue_projectile(cue, before);
    }
    const bool launched = missile_flights_.size() > flights_before;
    if (launched && !cast)
    {
        sound = 0; // Play each release when its projectile begins to fly.
    }
    const auto spells_before = spell_casts_.size();
    launch_spell_effects(command, before, after);
    if (spell_casts_.size() > spells_before && spell_casts_.back().sound)
    {
        sound = 0;
    }
    if (sound)
    {
        action_seconds_[command.actor] = 1.0;
        if (attack_sound_)
        {
            play_effect(*attack_sound_, sound);
        }
    }
    release_shots();
    const bool moved = std::ranges::any_of(after.combatants,
                                           [&](const CombatantView &actor)
                                           {
                                               const auto *previous =
                                                   combatant_of(before, actor.id);
                                               return previous && actor.cell != previous->cell;
                                           });
    // A spell begun earlier follows what this command did.
    constexpr double pause_before_due_spell = 0.4;
    launch_spell_cues(sound || moved ? pause_before_due_spell : 0.0);
    const std::span new_casts{spell_casts_.data(), spell_casts_.size()};
    if (std::ranges::any_of(new_casts.subspan(spells_before),
                            [](const SpellCast &cast)
                            {
                                return cast.is_fireball() && cast.elapsed < cast.travel_seconds;
                            }))
    {
        before_fireball_impact_ = after_walk ? *after_walk : before;
    }
    if (launched && !(checking_ || party_check_ || defeat_check_ || expedition_check_))
    {
        before_projectile_impact_ = after_walk ? *after_walk : before;
        const auto &first = missile_flights_[flights_before];
        const auto shooter = std::ranges::find(before_projectile_impact_->combatants, first.actor,
                                               &CombatantView::id);
        if (shooter != before_projectile_impact_->combatants.end())
        {
            if (const auto *drawn = combatant_of(after, shooter->id))
            {
                shooter->cell = drawn->cell;
                shooter->facing_left =
                    first.missile == Missile::none ? first.to.x < first.from.x : drawn->facing_left;
                shooter->weapon_set_shown = drawn->weapon_set_shown;
                shooter->weapon_in_hand = drawn->weapon_in_hand;
                shooter->weapon_in_hand_name = drawn->weapon_in_hand_name;
                shooter->ranged_weapon = drawn->ranged_weapon;
            }
        }
    }
    if (!before_projectile_impact_ && !before_fireball_impact_ && death_sound_ &&
        fell_during(before, after))
    {
        play_effect(*death_sound_, 5);
    }
    if (moved && !after_walk && effect_sound_)
    {
        play_effect(*effect_sound_, 10);
    }
    mode_ = "move";
    inventory_target_.reset();
    effect_target_index_ = 0;
    ai_delay_ = 0;
    error_.clear();
    refresh();
}

void CombatView::advance_movement(double delta)
{
    auto &walk = *movement_playback_;
    walk.remaining -= delta;
    if (walk.remaining > 0.000001)
    {
        return;
    }
    if (walk.next == walk.steps.size())
    {
        auto completed = std::move(walk);
        movement_playback_.reset();
        present_action(completed.command, completed.before, &completed.visible);
        return;
    }
    const auto &step = walk.steps[walk.next++];
    const auto mover = std::ranges::find(walk.visible.combatants, step.actor, &CombatantView::id);
    if (mover != walk.visible.combatants.end())
    {
        mover->cell = step.to;
        mover->facing_left = step.facing_left;
    }
    walk.remaining = walk.interval;
    required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
    if (hovered_combatant_)
    {
        update_hover(get_viewport()->get_mouse_position());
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
    if (required_node<Window>(*this, "CombatChoices").is_visible() ||
        required_node<Window>(*this, "CombatGear").is_visible())
    {
        return;
    }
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
#ifndef PRODUCTION_BUILD
    if (auto *host = Object::cast_to<CharacterCreationView>(get_parent());
        host && key.is_valid() && key->is_pressed() && !key->is_echo() &&
        host->admin_shortcut(*key.ptr()))
    {
        get_viewport()->set_input_as_handled();
        return;
    }
#endif
    // Inspection is available even when the selected character is not acting.
    if (key.is_valid() && key->is_pressed() && !key->is_echo() && !key->is_ctrl_pressed() &&
        !key->is_meta_pressed() && !key->is_alt_pressed() && !key->is_shift_pressed())
    {
        const auto code = key->get_keycode();
        if (code == Key::KEY_I || code == Key::KEY_U)
        {
            open_inventory(code == Key::KEY_U);
            get_viewport()->set_input_as_handled();
            return;
        }
        if (code == Key::KEY_V && selected_member_slot())
        {
            view_selected_member();
            get_viewport()->set_input_as_handled();
            return;
        }
    }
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
    if (key.is_valid() && key->is_pressed() && !key->is_echo() && !key->is_ctrl_pressed() &&
        !key->is_meta_pressed() && key->get_keycode() >= Key::KEY_1 &&
        key->get_keycode() <= Key::KEY_8)
    {
        const auto number = static_cast<int>(key->get_keycode()) - static_cast<int>(Key::KEY_1) + 1;
        if (bool(required_node<Control>(*this, "PartyRowsBounds").call("select_number", number)))
        {
            get_viewport()->set_input_as_handled();
            return;
        }
    }
    const Ref<InputEventMouseMotion> motion = event;
    if (motion.is_valid())
    {
        update_hover(motion->get_position());
    }
    // Inspection and roster selection remain available during combat effects.
    if (presenting_action())
    {
        if (key.is_valid())
        {
            get_viewport()->set_input_as_handled();
        }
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
    if (key.is_valid() &&
        (required_node<OptionButton>(*this, "%ThrownWeapon").has_focus() ||
         required_node<OptionButton>(*this, "%ThrownWeapon").get_popup()->is_visible()))
    {
        return;
    }
    if (key.is_valid() && key->is_pressed() && !key->is_echo() && !key->is_ctrl_pressed() &&
        !key->is_alt_pressed() && !key->is_meta_pressed() && !key->is_shift_pressed() &&
        key->get_keycode() == Key::KEY_D)
    {
        if (settings::save_show_available_moves(!show_moves_))
        {
            refresh_display_settings();
        }
        get_viewport()->set_input_as_handled();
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
    if (key.is_valid() &&
        (required_node<OptionButton>(*this, "%Weapons").has_focus() ||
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
        // STING owns Alt+X. Other Alt keys go to the visible buttons.
        if (key->is_alt_pressed())
        {
            return;
        }
        if (key->get_keycode() == Key::KEY_M && !key->is_meta_pressed() &&
            !key->is_shift_pressed() && !movement_route_.empty())
        {
            confirm_move();
            get_viewport()->set_input_as_handled();
            return;
        }
        if (!key->is_meta_pressed() && (quick_key(key->get_keycode(), key->is_shift_pressed()) ||
                                        command_key(key->get_keycode(), key->is_shift_pressed())))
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
                if (preview_cell_ && demo_.snapshot().area_targeting->step == 1)
                {
                    target_area(*preview_cell_);
                }
                else
                {
                    immediate("area_cast");
                }
            }
            else if (code == Key::KEY_ESCAPE)
            {
                immediate("spell_cancel");
            }
            else if (const auto step = movement_direction(code, key->is_shift_pressed()))
            {
                const auto aim = *demo_.snapshot().area_targeting;
                const auto from =
                    aim.step == 1 && !preview_cells_.empty() ? *preview_cell_ : aim.center;
                aim_area_at({from.x + step->x * aim.step, from.y + step->y * aim.step});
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
            (inventory_target_ || mode_ == "stabilize" || mode_ == "throw" || mode_ == "aim_shot" ||
             (mode_.starts_with("light_") || mode_.starts_with("nick_"))))
        {
            mode_ = "move";
            inventory_target_.reset();
            refresh();
            get_viewport()->set_input_as_handled();
            return;
        }
        if (key->get_keycode() == Key::KEY_ESCAPE && !movement_route_.empty())
        {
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
        const auto &commands = demo_.legal_commands();
        if (mode_ == "aim" && std::ranges::any_of(commands, spell_follow_up))
        {
            const bool may_cancel = std::ranges::find(commands, std::string_view("cast_cancel"),
                                                      &Command::verb) != commands.end();
            if (key->get_keycode() == Key::KEY_ESCAPE && may_cancel)
            {
                immediate("cast_cancel");
            }
            else if (key->get_keycode() == Key::KEY_ESCAPE)
            {
                open_cast();
            }
            else if (key->get_keycode() == Key::KEY_SPACE || key->get_keycode() == Key::KEY_ENTER ||
                     key->get_keycode() == Key::KEY_KP_ENTER)
            {
                if (std::ranges::find(commands, std::string_view("aim_done"), &Command::verb) !=
                    commands.end())
                {
                    immediate("aim_done");
                }
                else if (std::ranges::find(commands, std::string_view("aim"), &Command::verb) ==
                         commands.end())
                {
                    open_cast();
                }
            }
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
            inventory_target_.reset();
            std::vector<std::string> actions;
            for (const auto &command : demo_.legal_commands())
            {
                if (command.verb != "end" && command.verb != "weapon_select" &&
                    !command.verb.starts_with("quick_accurate") &&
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
    if (motion.is_valid() && panning_)
    {
        if (!motion->get_button_mask().has_flag(MouseButtonMask::MOUSE_BUTTON_MASK_MIDDLE))
        {
            panning_ = false;
            return;
        }
        const auto inverse = get_global_transform_with_canvas().affine_inverse();
        const auto delta = inverse.basis_xform(motion->get_relative());
        stop_camera_adjustment();
        required_node<Node>(*this, "CombatLayout").call("pan_by", delta);
        get_viewport()->set_input_as_handled();
        return;
    }
    const Ref<InputEventMouseButton> mouse = event;
    const auto &s = demo_.snapshot();
    const bool aiming = s.area_targeting.has_value();
    if (mouse.is_null() &&
        (motion.is_null() || mode_ == "move" || (!aiming && mode_ != "aim" && !aims_area(mode_))))
    {
        return;
    }
    if (mouse.is_valid() && mouse->get_button_index() == MouseButton::MOUSE_BUTTON_MIDDLE &&
        !mouse->is_pressed())
    {
        panning_ = false;
        return;
    }
    const auto point = motion.is_valid() ? motion->get_position() : mouse->get_position();
    const auto local = get_global_transform_with_canvas().affine_inverse().xform(point);
    // Keep clicks on the scrollbars out of combat targeting.
    const bool over_bar = required_node<Node>(*this, "CombatLayout").call("is_on_scrollbar", point);
    if (!scroll->get_rect().has_point(local) || over_bar)
    {
        if (over_bar && mouse.is_valid() && mouse->is_pressed())
        {
            stop_camera_adjustment();
        }
        preview_spell(std::nullopt);
        return;
    }
    if (mouse.is_valid() && mouse->is_pressed() &&
        (mouse->get_button_index() == MOUSE_BUTTON_WHEEL_UP ||
         mouse->get_button_index() == MOUSE_BUTTON_WHEEL_DOWN))
    {
        if (mouse->is_shift_pressed())
        {
            stop_camera_adjustment();
            return;
        }
        get_viewport()->set_input_as_handled();
        adjust_zoom(mouse->get_button_index() == MOUSE_BUTTON_WHEEL_UP ? 10 : -10);
        return;
    }
    if (mouse.is_valid() && mouse->get_button_index() == MouseButton::MOUSE_BUTTON_MIDDLE &&
        mouse->is_pressed())
    {
        preview_spell(std::nullopt);
        panning_ = true;
        scroll->grab_focus();
        get_viewport()->set_input_as_handled();
        return;
    }
    if (defeated() || (mouse.is_valid() && !mouse->is_pressed()))
    {
        return;
    }
    const auto canvas = required_node<Control>(*this, "BattlefieldScroll/Canvas")
                            .get_global_transform_with_canvas()
                            .affine_inverse()
                            .xform(point);
    const Vector2i chosen =
        required_node<Node>(*this, "CombatLayout").call("cell_at_canvas", canvas, combat_zoom_);
    const Cell cell{chosen.x, chosen.y};
    if (!s.battlefield.contains(cell))
    {
        preview_spell(std::nullopt);
        return;
    }
    const bool targeting = selected_ == s.actor && !s.reaction_pending && !s.free_movement &&
                           !s.effect_targeting && !flee_mode_ && !quick_turn(s) &&
                           s.outcome == Outcome::ongoing;
    if (motion.is_valid())
    {
        if (targeting)
        {
            preview_spell(cell);
        }
        return;
    }
    if (mouse->get_button_index() == MouseButton::MOUSE_BUTTON_RIGHT)
    {
        // Original's Abort consumes the spell. Only its explicit control may do that.
        if (targeting && (aiming || s.spell_targeting))
        {
            immediate("spell_cancel");
        }
        else if (targeting && mode_ == "aim" &&
                 std::ranges::find(demo_.legal_commands(), std::string_view("cast_cancel"),
                                   &Command::verb) != demo_.legal_commands().end())
        {
            immediate("cast_cancel");
        }
        else if (targeting && mode_ != "move" && mode_ != "aim" && mode_ != "land" &&
                 std::ranges::any_of(demo_.legal_commands(),
                                     [&](const auto &c)
                                     {
                                         return mode_ == "aim_shot"
                                                    ? aim_shot_target(s, c)
                                                    : c.verb == mode_ && (c.aims_area || c.target);
                                     }))
        {
            select_mode("move");
        }
        else
        {
            return;
        }
        get_viewport()->set_input_as_handled();
        return;
    }
    if (mouse->get_button_index() != MouseButton::MOUSE_BUTTON_LEFT)
    {
        return;
    }
    scroll->grab_focus();
    if (targeting && (aiming || aims_area(mode_)))
    {
        target_area(cell);
        get_viewport()->set_input_as_handled();
        return;
    }
    if (targeting && mode_ == "aim_shot")
    {
        aim_shot_at(cell, canvas);
        get_viewport()->set_input_as_handled();
        return;
    }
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
                        return target != s.combatants.end() &&
                               rules::covers(target->cell, target->footprint, cell);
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
    // A fallen foe can share a legal movement square. Allow walking over it.
    if (mode_ == "move" && targeting)
    {
        const auto enemy = std::ranges::find_if(s.combatants,
                                                [&](const auto &a)
                                                {
                                                    return a.side != current->side &&
                                                           a.hit_points > 0 && !a.dead && !a.fled &&
                                                           !a.surrendered && !a.banished &&
                                                           rules::covers(a.cell, a.footprint, cell);
                                                });
        if (enemy != s.combatants.end())
        {
            const auto attack = std::ranges::find_if(offered_here,
                                                     [&](const auto &c)
                                                     {
                                                         return c.equipped_attack &&
                                                                c.actor == s.actor &&
                                                                c.target == enemy->id;
                                                     });
            if (attack != offered_here.end())
            {
                act(*attack);
            }
            else
            {
                error_ = current->action
                             ? N_("Enemy out of range or blocked for the equipped weapon.")
                             : "This character has already used their action.";
                refresh();
            }
            get_viewport()->set_input_as_handled();
            return;
        }
    }
    for (const auto &c : offered_here)
    {
        if (c.verb == mode_ && matches_item(c))
        {
            if ((c.verb == "move" || c.verb == "effect_push" || aims_square(c.verb) ||
                 (c.verb == "aim" && !c.target)) &&
                c.destination == cell)
            {
                if (c.verb == "move")
                {
                    if (!quick_turn(s) && !s.reaction_pending)
                    {
                        preview_move(cell);
                    }
                }
                else
                {
                    act(c);
                }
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
                if (target != s.combatants.end() &&
                    rules::covers(target->cell, target->footprint, cell))
                {
                    act(c);
                    get_viewport()->set_input_as_handled();
                    return;
                }
            }
        }
    }
    error_ = "That square is not a legal destination or target for the selected action.";
    refresh();
    get_viewport()->set_input_as_handled();
}

const CombatantView *CombatView::battlefield_character_at(const Snapshot &state, Cell cell,
                                                          Vector2 canvas_point,
                                                          bool opposing_only) const
{
    const auto visible = [&](const CombatantView &actor)
    {
        return !actor.dead && !actor.fled && !actor.surrendered && !actor.banished &&
               actor.status != "waiting" && !hide_downed_monster(state, actor) &&
               (!opposing_only || actor.side == rules::Side::opposition);
    };
    const auto occupant = std::ranges::find_if(
        state.combatants,
        [&](const CombatantView &actor)
        {
            return visible(actor) && rules::covers(actor.cell, actor.footprint, cell);
        });
    if (occupant != state.combatants.end())
    {
        return &*occupant;
    }
    // Prefer the occupied square when two figures overlap. Otherwise accept
    // the visible part of the topmost sprite extending past its square.
    const auto sprite = static_cast<EntityId>(
        static_cast<std::int64_t>(required_node<Control>(*this, "BattlefieldScroll/Canvas")
                                      .call("sprite_at_canvas", canvas_point)));
    const auto *actor = sprite ? combatant_of(state, sprite) : nullptr;
    return actor && visible(*actor) ? actor : nullptr;
}

void CombatView::aim_shot_at(Cell cell, Vector2 canvas_point)
{
    const auto &state = demo_.snapshot();
    const auto *target = battlefield_character_at(state, cell, canvas_point, true);
    if (target)
    {
        const auto &offered = demo_.legal_commands();
        const auto shot = std::ranges::find_if(offered,
                                               [&](const Command &command)
                                               {
                                                   return command.target == target->id &&
                                                          aim_shot_target(state, command) &&
                                                          matches_item(command);
                                               });
        if (shot != offered.end())
        {
            act(*shot);
            return;
        }
        const auto refusal = demo_->combat().ranged_target_refusal(target->id);
        if (refusal)
        {
            show_note(i18n::render(*refusal));
            return;
        }
    }
    if (!target)
    {
        const auto *ally = battlefield_character_at(state, cell, canvas_point);
        if (ally && ally->side == rules::Side::party)
        {
            select_party(ally->id);
            return;
        }
    }
    show_note(i18n::text(target ? N_("There is no legal shot at this enemy from here.")
                                : N_("Choose an enemy highlighted by Aim Shot.")));
}

void CombatView::update_hover(const Vector2 &pointer)
{
    auto *panel = &required_node<PanelContainer>(*this, "HoverInfo");
    const auto previous = std::exchange(hovered_combatant_, EntityId{});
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
    const auto &state = visible_combat();
    if (!state.battlefield.contains(cell))
    {
        return;
    }
    const auto *found = battlefield_character_at(state, cell, canvas);
    if (!found)
    {
        return;
    }
    hovered_combatant_ = found->id;
    const auto now = std::chrono::steady_clock::now();
    if (hovered_combatant_ != previous)
    {
        hover_deadline_ = now + std::chrono::seconds(4);
    }
    if (now >= hover_deadline_)
    {
        return;
    }
    String weapon = i18n::text(found->weapon_in_hand_name);
    if (weapon.is_empty() && found->weapon_in_hand.empty())
    {
        // An authored monster's weapons follow the set it last used for its
        // sprite. An undecided set starts with its known melee weapon.
        const bool ranged = found->weapon_set_shown == rules::WeaponSetShown::ranged ||
                            (found->weapon_set_shown == rules::WeaponSetShown::staged &&
                             found->melee_weapon.empty());
        weapon = i18n::text(ranged ? found->ranged_weapon : found->melee_weapon);
    }
    auto details = i18n::format(
        "{type}\nAC {ac}  HP {hp}/{maximum}",
        {{"type", found->name.empty() ? i18n::text(found->type_name) : gs(found->name)},
         {"ac", found->armor_class},
         {"hp", found->hit_points},
         {"maximum", found->max_hit_points}});
    if (!weapon.is_empty())
    {
        details += "\n" + i18n::format(N_("Weapon: {weapon}"), {{"weapon", weapon}});
    }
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

namespace
{
// The rules keep the original combat event and its numeric arguments for
// replays. The panel includes the weapon used on the same line as the hit.
String combat_log_text(const Message &message)
{
    const bool has_weapon = std::ranges::find(message.arguments, "weapon_used",
                                              &MessageArgument::name) != message.arguments.end();
    const auto dealt = std::ranges::find(message.arguments, "damage_dealt", &MessageArgument::name);
    if (!has_weapon && dealt == message.arguments.end())
    {
        return i18n::render(message);
    }
    auto shown = message;
    if (has_weapon)
    {
        shown.source =
            message.source.starts_with("{actor} -> {target}: d20 ")
                ? N_("{actor} -> {target}: d20 {roll} + {bonus} vs AC {ac}{disadvantage}{savage} {hit} for {damage} damage{grip} with {weapon_used}.")
                : N_("{attacker} hits {name} with {weapon_used} for {damage} damage.");
    }
    const auto damage = std::ranges::find(shown.arguments, "damage", &MessageArgument::name);
    if (dealt != message.arguments.end() && damage != shown.arguments.end())
    {
        damage->value = dealt->value;
    }
    return i18n::render(shown);
}
} // namespace

bool CombatView::hide_downed_monster(const Snapshot &state, const CombatantView &actor) const
{
    return !block_downed_monsters_ && pool_of_radiance_downed_enemy(state, actor);
}

void CombatView::refresh()
{
    preview_cell_.reset();
    preview_cells_.clear();
    movement_route_.clear();
    if (!ready_)
    {
        return;
    }
    const bool loaded = demo_ && demo_->has_combat();
    static const Snapshot none;
    const auto &s = loaded ? visible_combat() : none;
    const bool resolving_spell = showing_spell_resolution();
    static const std::vector<Command> no_commands;
    const auto &offered = loaded && !presenting_action() ? demo_.legal_commands() : no_commands;
    const auto aimed_spell =
        std::ranges::find_if(offered,
                             [](const Command &command)
                             {
                                 return command.verb == "abort" || command.verb == "cast_cancel";
                             });
    const bool aiming_spell = aimed_spell != offered.end();
    const bool finishing_cast = aiming_spell && aimed_spell->verb == "abort";
    if (loaded)
    {
        for (const auto &actor : s.combatants)
        {
            const bool hidden = hide_downed_monster(s, actor);
            const bool down = hidden || original_downed_member(s, actor);
            const auto [downed, new_actor] = known_downed_.emplace(actor.id, down);
            if (!new_actor && down && !downed->second)
            {
                auto &cue_seconds = hidden ? downed_seconds_ : skull_seconds_;
                cue_seconds[actor.id] = hidden ? 0.3 : 1.0;
            }
            downed->second = down;
            const auto [entry, first_seen] = known_dead_.emplace(actor.id, actor.dead);
            if (!first_seen && actor.dead && !entry->second && !hidden)
            {
                skull_seconds_[actor.id] = 1.0;
            }
            entry->second = actor.dead;
        }
    }
    if (!movement_playback_ && !before_projectile_impact_)
    {
        show_continue_question();
    }
    bool player = false;
    // A Quick member's turn is the computer's: none of its controls show.
    const bool computer = loaded && !resolving_spell && quick_turn(s);
    String turn = !demo_                    ? i18n::text(N_("Unable to load rules"))
                  : demo_->status().empty() ? String()
                                            : i18n::text(demo_->status());
    if (resolving_spell)
    {
        turn = i18n::format(N_("Round {round} / Resolving spell"), {{"round", s.round}});
    }
    else if (loaded && s.outcome == Outcome::ongoing)
    {
        for (const auto &a : s.combatants)
        {
            if (a.id == s.actor)
            {
                player = a.side == rules::Side::party && !computer;
                turn = finishing_cast
                           ? i18n::format(N_("Round {round} / {name} finishes casting {spell}"),
                                          {{"round", s.round},
                                           {"name", gs(a.name)},
                                           {"spell", i18n::text(aimed_spell->label)}})
                           : turn_heading(s, a);
                turn += "\n" + (a.status_messages.empty()
                                    ? i18n::text(a.status)
                                    : i18n::render(a.status_messages).replace("\n", " | "));
            }
        }
    }
    if (loaded && !resolving_spell && s.outcome != Outcome::ongoing)
    {
        turn = i18n::text(s.outcome == Outcome::victory ? N_("Victory")
                          : s.outcome == Outcome::fled  ? N_("Your party flees the battle.")
                                                        : N_("Party incapacitated / defeat"));
    }
    const bool tracking_turn = loaded && !resolving_spell && !s.reaction_pending;
    if (tracking_turn && last_actor_ && last_actor_ != s.actor && (campaign_ || player))
    {
        selected_ = {};
    }
    // A party turn selects its actor, including a member on Quick. An enemy
    // turn starts without an inspected party member.
    if (computer || (player && (!selected_ || s.free_movement || s.effect_targeting)))
    {
        selected_ = s.actor;
    }
    else if (!selected_ && !last_actor_ && loaded && campaign_)
    {
        // The party record is reachable even before the first member acts.
        selected_ = campaign_->selected();
    }
    if (tracking_turn)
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
    auto &end_button = required_node<Button>(*this, "%End");
    end_button.set_visible(!required_node<Button>(*this, "Continue").is_visible());
    end_button.set_text(i18n::text(s.effect_targeting                      ? N_("Skip effect")
                                   : s.spell_targeting || s.area_targeting ? N_("Cast spell")
                                   : s.free_movement                       ? "Finish free move"
                                                                           : "End turn"));
    end_button.set_meta("key_hint", s.effect_targeting || s.free_movement ? "Esc"
                                    : s.area_targeting                    ? "Space / Enter"
                                    : s.spell_targeting                   ? "Space"
                                                                          : "Enter");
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
    // Original Rules gives a due cast only its spell selection, never a
    // second turn. The offered Abort command names the spell until it resolves;
    // Do not cast names one whose target is chosen before it begins.
    if (aiming_spell)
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
    for (const auto &[node, verb] : {std::pair{"%Guard", "guard"}, std::pair{"%Delay", "delay"}})
    {
        auto &button = required_node<Button>(*this, node);
        const bool available = enabled(verb);
        button.set_visible(available);
        button.set_disabled(!available);
    }
    auto &aim_shot = required_node<Button>(*this, "%AimShot");
    const bool has_launcher =
        active != s.combatants.end() &&
        (active->ranged_missile == Missile::arrow || active->ranged_missile == Missile::stone) &&
        (s.identity.module == original::identity().module || active->ranged_attack_available);
    const bool show_aim_shot =
        player && has_launcher && s.outcome == Outcome::ongoing && !flee_mode_ && !demo_->waiting();
    const bool can_aim_shot = show_aim_shot && std::ranges::any_of(offered,
                                                                   [&](const auto &c)
                                                                   {
                                                                       return aim_shot_target(s, c);
                                                                   });
    aim_shot.set_visible(show_aim_shot);
    aim_shot.set_disabled(!can_aim_shot);
    aim_shot.set_tooltip_text(i18n::text(
        can_aim_shot ? N_("Highlight enemies you can shoot with the equipped weapon.")
        : show_aim_shot && !active->action ? N_("This character has already used their action.")
                                           : N_("No enemy is in range with a clear shot.")));
    if (mode_ == "aim_shot" && !can_aim_shot)
    {
        mode_ = "move";
    }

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
    const bool buck_rogers = is_buck_rogers(original::game_of(s.identity));
    const bool has_actions =
        player && !s.reaction_pending && s.outcome == Outcome::ongoing &&
        std::ranges::any_of(offered,
                            [buck_rogers](const auto &command)
                            {
                                return !combat_action_label(command, buck_rogers).is_empty();
                            });
    required_node<Button>(*this, "%Inventory")
        .set_visible(loaded && !s.reaction_pending &&
                     std::ranges::any_of(s.combatants,
                                         [&](const auto &unit)
                                         {
                                             return unit.id == (selected_ ? selected_ : s.actor) &&
                                                    unit.side == rules::Side::party;
                                         }));
    auto &loadout = required_node<OptionButton>(*this, "%Loadout");
    const bool from_party =
        campaign_ && s.actor && s.outcome == Outcome::ongoing &&
        std::ranges::find(campaign_->state().slots, s.actor) != campaign_->state().slots.end();
    loadout.set_visible(from_party && player && !s.reaction_pending);
    loadout.set_disabled(!from_party || !inventory_action_blocker(s.actor).is_empty());
    if (loadout.is_visible())
    {
        const auto name = String::utf8(campaign_->member(s.actor).character.sheet().name.c_str());
        const auto first = i18n::format(N_("Load Set 1 for {name}"), {{"name", name}});
        const auto second = i18n::format(N_("Load Set 2 for {name}"), {{"name", name}});
        if (loadout.get_item_count() != 2 || loadout.get_item_text(0) != first)
        {
            loadout.clear();
            loadout.add_item(first);
            loadout.add_item(second);
            loadout.select(-1);
            loadout.set_text(i18n::text(N_("Loadout")));
        }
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
    if (std::any_of(prompted_reactions.begin(), prompted_reactions.end(), enabled))
    {
        required_node<Button>(*this, "%React").set_disabled(false);
    }
    {
        const bool party_turn = loaded && s.outcome == Outcome::ongoing && player;
        const bool reaction =
            loaded && s.outcome == Outcome::ongoing && s.reaction_pending && player;
        required_node<Button>(*this, "%Cast").set_visible(party_turn && !reaction && !flee_mode_);
        required_node<Button>(*this, "%Cast")
            .set_text(aiming_spell ? i18n::text(N_("Spell options")) : i18n::text(N_("Cast")));
        const bool normal_turn = party_turn && !reaction && !flee_mode_ && !aiming_spell;
        auto &actions = required_node<Button>(*this, "%CombatActions");
        actions.set_visible(normal_turn || has_actions);
        actions.set_disabled(!has_actions);
        required_node<Button>(*this, "%End").set_visible(normal_turn);
        auto &move = required_node<Button>(*this, "%ConfirmMove");
        move.set_visible(normal_turn);
        move.set_disabled(movement_route_.empty());
        required_node<Button>(*this, "%Quick").set_visible(normal_turn);
        auto &party_quick = required_node<Button>(*this, "%QuickAll");
        const auto party_quick_state = all_quick(s);
        const bool all_on_quick = party_quick_state.value_or(false);
        party_quick.set_visible(loaded && s.outcome == Outcome::ongoing && party_quick_state &&
                                !flee_mode_ && !aiming_spell && !s.reaction_pending &&
                                !resolving_spell && (normal_turn || computer || all_on_quick));
        const auto quick_label = i18n::text(all_on_quick ? N_("Quick All Off") : N_("Quick All"));
        if (party_quick.get_text() != quick_label)
        {
            party_quick.set_text(quick_label);
            party_quick.set_tooltip_text(
                i18n::text(all_on_quick ? N_("Return control of the party to the player.")
                                        : N_("Let the computer control the whole party.")));
        }
        required_node<Button>(*this, "%TakeControl").set_visible(computer);
        // M switches Quick magic while the computer plays.
        required_node<Button>(*this, "%QuickMagic").set_visible(computer);
        required_node<Button>(*this, "%View").set_visible(selected_member_slot().has_value());
        required_node<Button>(*this, "%QuickMagic")
            .set_text(quick_magic() ? i18n::text(N_("Quick magic: On"))
                                    : i18n::text(N_("Quick magic: Off")));
        // Flee is offered while any party member could still run off the field.
        required_node<Button>(*this, "%Flee")
            .set_visible(normal_turn && std::any_of(s.combatants.begin(), s.combatants.end(),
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
            if (is_prompted_reaction(c))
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
        // A led ally's commands may carry no label; it keeps the plain name.
        if (command.verb == mode_ && matches_item(command) && !command.label.empty())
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
        if (mode_ == "aim_shot")
        {
            return i18n::text(N_("Choose an enemy to shoot. Escape cancels."));
        }
        if (mode_ == "move")
        {
            if (!show_moves_)
            {
                return i18n::format(
                    "Selected: {action}. Click a destination to move or an enemy to attack.",
                    {{"action", name}});
            }
            return i18n::format(
                "Selected: {action}. Click a highlighted square to move or an enemy to attack.",
                {{"action", name}});
        }
        if (aims_area(mode_))
        {
            return i18n::format(
                "Selected: {action}. Hover to preview, left-click to target, right-click to cancel.",
                {{"action", name}});
        }
        if (aiming_spell)
        {
            const auto &spell = aimed_spell->label;
            const bool can_target = std::ranges::find(commands, std::string_view("aim"),
                                                      &Command::verb) != commands.end();
            if (!finishing_cast)
            {
                return i18n::format(
                    can_target ? N_("Cast {spell}. Click a highlighted target. Escape cancels.")
                               : N_("Cast {spell}. Open Spell options (C). Escape cancels."),
                    {{"spell", i18n::text(spell)}});
            }
            return i18n::format(
                can_target
                    ? N_("Finish casting {spell}. Click a highlighted target, or open Spell options (C).")
                    : N_("Finish casting {spell}. Open Spell options (C)."),
                {{"spell", i18n::text(spell)}});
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
            : s.reaction_pending && enabled("counterspell")
                ? i18n::text("A spell is being cast. Cast Counterspell or decline.")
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
    if (player && s.free_movement)
    {
        required_node<Label>(*this, "Prompt")
            .set_text(i18n::format(
                "Free move: {feet} ft | Arrows/click: move | Escape or Finish free move: finish",
                {{"feet", display_units::distance(s.free_movement->remaining_feet)}}));
    }
    if (player && s.effect_targeting)
    {
        required_node<Label>(*this, "Prompt")
            .set_text(i18n::render(s.effect_targeting->prompt) + "\n" +
                      i18n::text("Arrows: choose | Space: use | Escape: skip"));
    }
    if (error_.empty() && player && s.area_targeting)
    {
        required_node<Label>(*this, "Prompt")
            .set_text(
                i18n::text("Aim the spell.") + "\n" +
                i18n::text(
                    s.area_targeting->step > 1
                        ? N_("Left-click: place cube | Enter: cast | Right-click or Escape: cancel")
                        : N_("Mouse or arrows: aim | Left-click, Space or Enter: cast | Right-click or Escape: cancel")));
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
    const auto first_unseen = std::max(seen_combat_log_entries_, s.log_entries_discarded);
    const auto log_end = s.log_entries_discarded + s.log_entries.size();
    for (auto n = first_unseen; n < log_end; ++n)
    {
        combat_log_history_.push_back(s.log_entries[n - s.log_entries_discarded].message);
    }
    seen_combat_log_entries_ = log_end;
    for (const auto &message : combat_log_history_)
    {
        log += combat_log_text(message) + "\n";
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
    stop_camera_adjustment();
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
        const auto &snapshot = visible_combat();
        for (unsigned slot = 0; slot < 8; ++slot)
        {
            Dictionary entry;
            const auto id = campaign_->state().slots[slot];
            if (id)
            {
                const auto found =
                    std::ranges::find(snapshot.combatants, id, &rules::CombatantView::id);
                Ref<Texture2D> portrait;
                if (const auto photo = portraits_.find(id); photo != portraits_.end())
                {
                    portrait = photo->second;
                }
                else if (const auto sprite = art_.find(id); sprite != art_.end())
                {
                    portrait = sprite->second.texture;
                }
                entry = presentation::party_card(*campaign_, id, portrait,
                                                 found == snapshot.combatants.end() ? nullptr
                                                                                    : &*found);
                entry["selected"] = id == selected_;
                entry["rank_order"] = starting_rank_order_[slot];
                entry["acting"] = id == snapshot.actor && snapshot.outcome == Outcome::ongoing &&
                                  !showing_spell_resolution();
                entry["quick"] = is_quick(id);
                entry["can_disable_quick"] = campaign_->member(id).quick && !flee_mode_ &&
                                             snapshot.outcome == Outcome::ongoing &&
                                             found != snapshot.combatants.end() &&
                                             can_set_quick(*found);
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
    const auto &s = visible_combat();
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
        if (!presenting_action() && show_moves_ && selected_ == s.actor && !aims_square(mode_) &&
            mode_ != "aim_shot")
        {
            for (const auto &move : demo_.move_previews())
            {
                add_overlay(move.destination, move.can_attack ? "move_attack" : "move_only");
            }
        }
        if (selected_ != s.actor)
        {
            add_squares(*selected, "selected");
        }
    }
    if (active != s.combatants.end() && active->side == rules::Side::party && !active->dead &&
        s.outcome == Outcome::ongoing)
    {
        add_squares(*active, "acting");
    }
    if (active != s.combatants.end() && active->side == rules::Side::party && mode_ != "move")
    {
        for (const auto &command : demo_.legal_commands())
        {
            if (mode_ == "aim" && command.verb == "aim" && !command.target)
            {
                add_overlay(command.destination, "target");
                continue;
            }
            if ((mode_ == "aim_shot" ? aim_shot_target(s, command) : command.verb == mode_) &&
                matches_item(command) && command.target && !s.effect_targeting)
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
        if (std::ranges::find(s.stinking_clouds, cell) == s.stinking_clouds.end())
        {
            add_overlay(cell, "obscured");
        }
    }
    for (const auto cell : s.stinking_clouds)
    {
        add_overlay(cell, "stinking_cloud");
    }
    Array movement_route;
    for (const auto cell : movement_route_)
    {
        movement_route.push_back(Vector2i(cell.x, cell.y));
    }
    data["movement_route"] = movement_route;
    const auto &area = s.area_targeting && (!preview_cell_ ||
                                            (s.area_targeting->step > 1 && preview_cells_.empty()))
                           ? s.area_targeting->cells
                           : preview_cells_;
    for (const auto cell : area)
    {
        add_overlay(cell, "area");
    }
    if (preview_cell_ && !preview_cells_.empty())
    {
        add_overlay(*preview_cell_, "area_aim");
    }
    else if (s.area_targeting && !s.area_targeting->cells.empty())
    {
        add_overlay(s.area_targeting->center, "area_aim");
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
        const bool hidden = hide_downed_monster(s, actor);
        const bool downed_cue = hidden && downed_seconds_.contains(actor.id);
        if (hidden && !downed_cue)
        {
            continue;
        }
        if (downed_cue)
        {
            add_squares(actor, "downed_monster");
        }
        Dictionary entry;
        entry["id"] = static_cast<std::int64_t>(actor.id);
        entry["cell"] = Vector2i(actor.cell.x, actor.cell.y);
        entry["footprint"] = Vector2i(actor.footprint.width, actor.footprint.height);
        entry["party"] = actor.side == rules::Side::party;
        entry["conscious"] = actor.conscious;
        entry["hit_points"] = actor.hit_points;
        entry["acting"] = action_seconds_.contains(actor.id);
        const bool skull_cue = downed_cue || skull_seconds_.contains(actor.id);
        if (downed_cue || actor.dead || (skull_cue && skull_art_.is_valid()))
        {
            if (skull_art_.is_valid() && skull_cue)
            {
                entry["skull"] = skull_art_;
            }
        }
        else if (const auto *found = combatant_art(actor))
        {
            const bool left = actor.facing_left;
            const bool acting = entry["acting"] && found->action.is_valid();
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
        if (flight.missile == Missile::none || flight.elapsed < 0 ||
            flight.elapsed >= flight.seconds)
        {
            continue;
        }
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
        entry["travel"] = gs(cast.travel);
        entry["arrive"] = gs(cast.effect->arrive);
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

void CombatView::release_shots()
{
    for (auto &flight : missile_flights_)
    {
        if (!flight.awaits_release || flight.elapsed < 0)
        {
            continue;
        }
        flight.awaits_release = false;
        if (flight.missile == Missile::none)
        {
            action_seconds_[flight.actor] = sweep_pose_seconds;
            if (before_projectile_impact_)
            {
                auto &figures = before_projectile_impact_->combatants;
                if (const auto attacker =
                        std::ranges::find(figures, flight.actor, &CombatantView::id);
                    attacker != figures.end())
                {
                    attacker->facing_left = flight.to.x < flight.from.x;
                }
            }
        }
        else
        {
            action_seconds_[flight.actor] = 1.0;
            if (attack_sound_)
            {
                play_effect(*attack_sound_, release_sound);
            }
        }
    }
}

void CombatView::advance_projectiles()
{
    if (!before_projectile_impact_)
    {
        return;
    }
    const auto &resolved = demo_.snapshot();
    auto &visible = *before_projectile_impact_;
    bool changed = false, struck = false, defeated = false;
    for (auto &flight : missile_flights_)
    {
        if (!flight.reached_target() || !flight.impact)
        {
            continue;
        }
        const auto contact = *std::exchange(flight.impact, std::nullopt);
        const bool sweep = contact.missile == Missile::none;
        if (sweep && attack_sound_)
        {
            play_effect(*attack_sound_, contact.hit ? hit_sound : 9);
        }
        struck |= !sweep && contact.hit;
        const auto target =
            std::ranges::find(visible.combatants, contact.target, &CombatantView::id);
        if (target != visible.combatants.end())
        {
            const auto previous = *target;
            target->hit_points = contact.target_hit_points;
            target->conscious = contact.target_conscious;
            target->dead = contact.target_dead;
            defeated |= has_fallen(visible, previous, visible, *target);
        }
        projectile_defeat_pending_ |= !sweep && defeated;
        const auto visible_end = visible.log_entries_discarded + visible.log_entries.size();
        const auto first = std::max(visible_end, resolved.log_entries_discarded);
        const auto last =
            std::min(contact.log_end, resolved.log_entries_discarded + resolved.log_entries.size());
        if (!projectile_defeat_pending_ && first < last)
        {
            SharedLog::Lines shown(visible.log_entries.begin(), visible.log_entries.end());
            if (visible_end < first)
            {
                shown.clear();
                visible.log_entries_discarded = first;
            }
            for (auto index = first; index < last; ++index)
            {
                shown.push_back(resolved.log_entries[index - resolved.log_entries_discarded]);
            }
            visible.log_entries = SharedLog(std::move(shown));
        }
        changed = true;
    }
    if (struck && effect_sound_)
    {
        play_effect(*effect_sound_, hit_sound);
    }
    const bool arrived = std::ranges::all_of(missile_flights_,
                                             [](const MissileFlight &flight)
                                             {
                                                 return flight.missile == Missile::none
                                                            ? flight.elapsed >= flight.seconds
                                                            : flight.reached_target();
                                             });
    // A lethal impact starts its defeat cue in refresh(). Keep the visible
    // result until that cue has finished, then publish the remaining log.
    const bool defeat_playing = projectile_defeat_pending_ &&
                                (changed || !skull_seconds_.empty() || !downed_seconds_.empty());
    if (arrived && !defeat_playing)
    {
        defeated |= fell_during(visible, resolved);
        before_projectile_impact_.reset();
        projectile_defeat_pending_ = false;
        refresh();
    }
    else if (changed)
    {
        refresh();
    }
    if (defeated && death_sound_)
    {
        play_effect(*death_sound_, 5);
    }
}

void CombatView::_process(double delta)
{
    if (Engine::get_singleton()->is_editor_hint() ||
        required_node<Window>(*this, "CombatChoices").is_visible() ||
        required_node<Window>(*this, "CombatGear").is_visible())
    {
        return;
    }
    try
    {
        if (hover_deadline_ != std::chrono::steady_clock::time_point{} &&
            std::chrono::steady_clock::now() >= hover_deadline_)
        {
            hover_deadline_ = {};
            required_node<PanelContainer>(*this, "HoverInfo").hide();
        }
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
        for (auto *seconds : {&skull_seconds_, &downed_seconds_})
        {
            for (auto it = seconds->begin(); it != seconds->end();)
            {
                it->second -= delta;
                if (it->second <= 0)
                {
                    it = seconds->erase(it);
                }
                else
                {
                    ++it;
                }
                required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
            }
        }
        if (movement_playback_)
        {
            advance_movement(delta);
            return;
        }
        for (auto &flight : missile_flights_)
        {
            flight.elapsed += delta;
        }
        release_shots();
        advance_projectiles();
        if (!missile_flights_.empty())
        {
            std::erase_if(missile_flights_,
                          [](const auto &flight)
                          {
                              return flight.elapsed >= flight.seconds;
                          });
            required_node<Control>(*this, "BattlefieldScroll/Canvas").queue_redraw();
        }
        if (before_projectile_impact_)
        {
            return;
        }
        const bool was_resolving_spell = showing_spell_resolution();
        for (auto &cast : spell_casts_)
        {
            cast.elapsed += delta;
            if (cast.sound && cast.elapsed >= (cast.is_fireball() ? cast.travel_seconds : 0.0))
            {
                action_seconds_[cast.caster] = 1.0;
                const auto sound = std::exchange(cast.sound, 0U);
                if (attack_sound_)
                {
                    play_effect(*attack_sound_, sound);
                }
            }
        }
        if (before_fireball_impact_ && std::ranges::none_of(spell_casts_,
                                                            [](const SpellCast &cast)
                                                            {
                                                                return cast.is_fireball() &&
                                                                       cast.elapsed <
                                                                           cast.travel_seconds;
                                                            }))
        {
            const bool defeated = fell_during(*before_fireball_impact_, demo_.snapshot());
            before_fireball_impact_.reset();
            refresh();
            if (defeated && death_sound_)
            {
                play_effect(*death_sound_, 5);
            }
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
        if (was_resolving_spell)
        {
            if (showing_spell_resolution())
            {
                return;
            }
            refresh();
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
        if (center_frames_ && --center_frames_ == 0)
        {
            if (opening_frame_)
            {
                frame_encounter();
                stop_camera_adjustment();
            }
            else
            {
                center_on_current();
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
            if (demo_->asking_to_continue())
            {
                show_continue_question();
            }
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
                required_node<Button>(*this, "%ActionChoices/AdrenalineRush")
                    .emit_signal("pressed");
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
