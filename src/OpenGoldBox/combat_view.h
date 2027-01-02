#ifndef OPENGOLD_COMBAT_VIEW_H
#define OPENGOLD_COMBAT_VIEW_H
#include "cached_combat.h"
#include "opengold/character_art.h"
#include "opengold/combat_demo.h"
#include "item_page_dialog.h"
#include "spell_effects.h"
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <array>
#include <chrono>
#include <exception>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string_view>
#include <vector>
#include "opengold/sound_player.h"

namespace settings
{
class Settings;
} // namespace settings

namespace opengold::original
{
struct Content;
}

class CombatView : public godot::Control
{
    GDCLASS(CombatView, godot::Control)
  public:
    void _ready() override;
    void _process(double delta) override;
    void _draw() override;
    void _input(const godot::Ref<godot::InputEvent> &event) override;
    // Shows a failed handler's error; called by presentation::run_guarded.
    void report_failure(const std::exception &failure);

    [[nodiscard]] std::int64_t selected_character_id() const
    {
        return static_cast<std::int64_t>(selected_);
    }

    [[nodiscard]] godot::Vector2i selected_character_cell() const;
    [[nodiscard]] std::optional<opengold::rules::CombatantView>
    inventory_state(opengold::rules::EntityId member) const;
    [[nodiscard]] godot::String inventory_action_blocker(opengold::rules::EntityId member) const;
    [[nodiscard]] godot::String pack_action_refusal(opengold::rules::EntityId member,
                                                    std::uint64_t item,
                                                    opengold::PackAction action) const;
    bool change_pack(opengold::rules::EntityId member, std::uint64_t item,
                     opengold::PackAction action, std::optional<unsigned> retained);
#ifndef PRODUCTION_BUILD
    // CombatDemo::change_member_for_testing() in the fight on screen.
    void change_member_for_testing(opengold::rules::EntityId member,
                                   const std::function<void()> &change);
#endif
    [[nodiscard]] std::vector<opengold::rules::Command>
    inventory_commands(opengold::rules::EntityId member) const;
    void use_inventory_command(const opengold::rules::Command &command);
    // Whether the command changes what the member holds or wears, and the item
    // that change is for: the one it takes up, else its own.
    [[nodiscard]] static bool changes_gear(const opengold::rules::Command &command);
    // Why the member cannot equip an item, or put it away, now, in the
    // language on screen; empty when it can or there is nothing to say.
    [[nodiscard]] godot::String gear_refusal(opengold::rules::EntityId member,
                                             std::uint64_t inventory_id) const;
    // Pixels per battlefield square at the current zoom, for play-test clicks.
    [[nodiscard]] double cell_pixels();
    // Squares of the enemies still standing, for play-test scripts.
    [[nodiscard]] godot::Array enemy_cells() const;
    // Their ready sprites' widths, for checks of the Combat art setting.
    [[nodiscard]] godot::Array enemy_sprite_widths() const;
    [[nodiscard]] godot::Dictionary weapon_sets_shown() const;
    [[nodiscard]] godot::Array missiles_in_flight() const;
    [[nodiscard]] godot::PackedStringArray spell_effects_in_play() const;
    [[nodiscard]] godot::Array spell_effect_rows() const;
    [[nodiscard]] bool sprite_facing_left(std::int64_t id) const;
    [[nodiscard]] godot::Ref<godot::Texture2D> sprite_texture(opengold::rules::EntityId id,
                                                              opengold::por::IconPose pose) const;

    [[nodiscard]] bool attack_pose_active(std::int64_t id) const
    {
        return action_seconds_.contains(static_cast<opengold::rules::EntityId>(id));
    }

    // Prepare while detached so the caller can keep its current screen on
    // failure: the settings come from the caller, as a detached view cannot
    // reach the lifecycle's.
    void prepare_combat(const settings::Settings &settings);
    void remember_starting_rank_order();
    // The Combat art setting changed: the creatures follow it at once (#274).
    void refresh_art();
    void refresh_units();
    void refresh_display_settings();
    // The Sound effects volume, to the fight's sounds, playing or not.
    void apply_sound_volume();
    // A note from the game around the fight, such as a refused quick save:
    // the screen shows it as it shows a refused choice, until the next one.
    void show_note(const godot::String &note);

    void campaign_party(std::shared_ptr<opengold::CampaignParty> party,
                        std::vector<opengold::CombatArt> art)
    {
        campaign_ = std::move(party);
        campaign_art_ = std::move(art);
    }

    [[nodiscard]] bool defeated() const
    {
        return campaign_ && demo_ && demo_->has_combat() &&
               visible_combat().outcome == opengold::rules::Outcome::defeat;
    }

    [[nodiscard]] bool can_leave() const
    {
        return !demo_ || !demo_->has_combat() || (!defeated() && outcome_ready());
    }

    void campaign_encounter(opengold::CampaignEncounter encounter)
    {
        encounter_ = std::move(encounter);
    }

    // The items the party may read in this fight, which the Items list offers
    // their bearers.
    void readable_items(std::vector<presentation::ReadableItem> items)
    {
        readable_items_ = std::move(items);
        refresh();
    }

    [[nodiscard]] bool expedition() const
    {
        return encounter_.has_value();
    }

    [[nodiscard]] std::optional<opengold::rules::Snapshot> completed_outcome() const
    {
        return demo_ && demo_->has_combat() && outcome_ready() ? std::optional{visible_combat()}
                                                               : std::nullopt;
    }

  protected:
    static void _bind_methods();
    void _notification(int what);

  private:
    void respond_to_notification(int what);
    void loadout_selected(std::int64_t index);
    void respond_to_input(const godot::Ref<godot::InputEvent> &event);
    void draw_view();
    presentation::CachedCombat demo_;
    std::shared_ptr<opengold::CampaignParty> campaign_;
    std::vector<opengold::CombatArt> campaign_art_;
    std::map<opengold::rules::EntityId, std::string> missing_art_;
    std::optional<opengold::CampaignEncounter> encounter_;
    std::array<int, 8> starting_rank_order_{};
    std::vector<presentation::ReadableItem> readable_items_;
    std::vector<godot::Ref<godot::ImageTexture>> terrain_art_;

    struct SpriteArt
    {
        godot::Ref<godot::ImageTexture> texture;
        godot::Ref<godot::ImageTexture> action;
        godot::Ref<godot::ImageTexture> left_texture;
        godot::Ref<godot::ImageTexture> left_action;
        godot::Ref<godot::ImageTexture> unconscious;
        godot::Rect2 visible;
        godot::Rect2 left_visible;
        godot::Rect2 unconscious_visible;
        bool goliath{};
        // New monster art (#274): art squares to a combat square and the ready
        // pose's foot row; zero scale fits the art to the square instead.
        double planted_scale{};
        double ground{};
    };

    // The original's missile art (COMSPR): straight-flight art for each of eight facings,
    // clockwise from north, and the two frames of what tumbles as it flies.
    struct MissileArt
    {
        std::array<godot::Ref<godot::ImageTexture>, 8> directional;
        std::map<opengold::rules::Missile, std::array<godot::Ref<godot::ImageTexture>, 2>> tumbling;
    };

    // Everything sync_art() installs, built off to the side first.
    struct ArtSet
    {
        std::map<opengold::rules::EntityId, std::string> missing;
        std::map<opengold::rules::EntityId, SpriteArt> sprites;
        std::map<std::string, SpriteArt> forms;
        std::map<opengold::rules::EntityId, SpriteArt> melee, ranged, melee_without_shield;
        std::map<std::pair<opengold::rules::EntityId, std::string>, SpriteArt> in_hand;
        std::map<opengold::rules::EntityId, godot::Ref<godot::Texture2D>> portraits;
        std::vector<godot::Ref<godot::ImageTexture>> terrain;
        godot::Ref<godot::ImageTexture> skull;
        std::vector<opengold::CombatArt> campaign;
        MissileArt missiles;
    };

    [[nodiscard]] ArtSet build_art(const settings::Settings &settings) const;

    std::map<opengold::rules::EntityId, SpriteArt> art_;
    // Wild Shape's Beast forms and summoned creatures, by form key: the catalog's
    // new art, else the original combat icons.
    std::map<std::string, SpriteArt> form_art_;
    // The weapon sets monsters show once they attack in melee or shoot (#274).
    std::map<opengold::rules::EntityId, SpriteArt> melee_art_, ranged_art_,
        melee_without_shield_art_;
    // A party member's art for each thing it can have in hand.
    std::map<std::pair<opengold::rules::EntityId, std::string>, SpriteArt> in_hand_art_;
    [[nodiscard]] const SpriteArt *combatant_art(const opengold::rules::CombatantView &a) const;
    [[nodiscard]] bool hide_downed_monster(const opengold::rules::Snapshot &state,
                                           const opengold::rules::CombatantView &actor) const;
    godot::Ref<godot::ImageTexture> skull_art_;
    std::map<opengold::rules::EntityId, bool> known_dead_;
    std::map<opengold::rules::EntityId, bool> known_downed_;
    std::map<opengold::rules::EntityId, double> skull_seconds_;
    std::map<opengold::rules::EntityId, double> downed_seconds_;
    std::map<opengold::rules::EntityId, double> action_seconds_;
    bool block_downed_monsters_{};

    // A shot on its way, in combat squares. Its rules are already settled: a
    // hit ends on the target, a miss sails past it.
    struct MissileFlight
    {
        opengold::rules::EntityId actor{};
        opengold::rules::Missile missile{};
        godot::Vector2 from, to, target;
        double elapsed{}, seconds{};

        std::optional<opengold::rules::ProjectileCue> impact;
        // A projectile waiting for the previous flight in its volley.
        bool awaits_release{};
        [[nodiscard]] bool reached_target() const;
    };

    [[nodiscard]] const opengold::rules::Snapshot &visible_combat() const;
    void queue_projectile(const opengold::rules::ProjectileCue &cue,
                          const opengold::rules::Snapshot &before);
    [[nodiscard]] godot::Ref<godot::ImageTexture>
    missile_texture(const MissileFlight &flight) const;

    // A spell being shown. Like a shot its rules are settled; `from` and `to` are
    // in combat squares, and each arrival holds a square and its delay in seconds.
    struct SpellCast
    {
        const presentation::SpellEffect *effect{};
        godot::Vector2 from, to;
        godot::PackedVector3Array arrivals;
        bool missed{};
        double elapsed{}, travel_seconds{}, seconds{};
        float size_scale{1.0F};
        // Whoever casts it and its sound, when they wait for it to start.
        opengold::rules::EntityId caster{};
        unsigned sound{};
        std::string_view travel;
        [[nodiscard]] bool is_fireball() const;
    };

    void start_spell_effect(const presentation::SpellEffect &effect, godot::Vector2 from,
                            godot::Vector2 to, godot::PackedVector3Array arrivals, double delay,
                            bool missed, std::string_view travel = {});
    void start_area_spell_effect(const presentation::SpellEffect &effect, godot::Vector2 from,
                                 godot::Vector2 center, godot::Vector2 spread,
                                 std::span<const opengold::rules::Cell> cells,
                                 std::optional<opengold::rules::Cell> impact, double delay);
    // Shows the spells that went off by the rules' own account, one after
    // another from `delay` on, with the sound starting with each spell.
    void launch_spell_cues(double delay);
    bool showing_spell_resolution() const;

    void launch_spell_effects(const opengold::rules::Command &command,
                              const opengold::rules::Snapshot &before,
                              const opengold::rules::Snapshot &after);

    MissileArt missile_art_;
    std::vector<MissileFlight> missile_flights_;
    // The rules have committed the result; the player still sees the field
    // and log from before the attack until the projectile reaches its target.
    std::optional<opengold::rules::Snapshot> before_projectile_impact_;
    std::optional<opengold::rules::Snapshot> before_fireball_impact_;
    bool projectile_defeat_pending_{};
    void advance_projectiles();

    struct MovementPlayback
    {
        opengold::rules::Command command;
        opengold::rules::Snapshot before, visible;
        std::vector<opengold::rules::MovementCue> steps;
        std::size_t next{};
        double interval{}, remaining{};
    };

    std::optional<MovementPlayback> movement_playback_;
    void advance_movement(double delta);
    [[nodiscard]] bool presenting_action() const;
    // Sounds each shot, and poses whoever fires it, as it leaves the bow.
    void release_shots();
    std::vector<SpellCast> spell_casts_;
    std::unique_ptr<opengold::por::SoundPlayer> attack_sound_;
    std::unique_ptr<opengold::por::SoundPlayer> effect_sound_;
    std::unique_ptr<opengold::por::SoundPlayer> death_sound_;
    // Plays a sound effect, which stops the music a town's script started
    // (the group game_music), as the later games' does (music.pas,
    // SendSoundCommand).
    void play_effect(opengold::por::SoundPlayer &player, unsigned sound);
    std::map<opengold::rules::EntityId, godot::Ref<godot::Texture2D>> portraits_;
    opengold::rules::EntityId selected_{};
    opengold::rules::EntityId last_actor_{};
    // The rows of controls the battlefield was last sized to leave room for.
    double combat_zoom_{1.0};
    bool show_moves_{true};
    std::string mode_{"move"}, error_;
    std::vector<opengold::rules::Message> combat_log_history_;
    std::size_t seen_combat_log_entries_{};
    opengold::rules::EntityId aid_target_{};
    double ai_delay_{}, ai_movement_interval_{};
    // How long the computer's creatures wait between actions (the Options
    // screen's Combat speed), read as the fight opens.
    double ai_pause_seconds_{};
    // The Flee button hands every party member to the flee policy until the
    // fight ends.
    bool flee_mode_{};
    void flee();
    // Quick combat, as in the original: the computer plays party members on
    // Quick until the player takes control. A campaign party holds who is on
    // Quick and Quick magic; the standalone demo keeps them here.
    std::set<opengold::rules::EntityId> quick_;
    bool quick_magic_{};
    [[nodiscard]] bool is_quick(opengold::rules::EntityId id) const;
    [[nodiscard]] bool can_set_quick(const opengold::rules::CombatantView &member) const;
    [[nodiscard]] std::optional<bool> all_quick(const opengold::rules::Snapshot &state) const;
    [[nodiscard]] godot::Array ally_controls() const;
    [[nodiscard]] bool quick_magic() const;
    void quick();
    void quick_all();
    void disable_member_quick(int slot);
    void take_control();
    void toggle_quick_magic();
    [[nodiscard]] bool quick_turn(const opengold::rules::Snapshot &state) const;
    bool quick_key(godot::Key key, bool shift);
    bool command_key(godot::Key key, bool shift);
    void set_member_quick(opengold::rules::EntityId id, bool on);
    bool ready_{}, checking_{}, capture_{}, captured_{}, check_slums_{}, checked_input_{};
    bool party_check_{}, defeat_check_{}, expedition_check_{};
    unsigned check_steps_{}, completion_frames_{};
    // ScrollContainer applies its new child's bounds during the layout pass.
    // A new fight frames the formations; a zoom centers on the selection.
    static constexpr unsigned layout_pass_frames = 3;
    unsigned center_frames_{};
    bool opening_frame_{};
    [[nodiscard]] godot::Dictionary battlefield_visuals();
    opengold::rules::EntityId hovered_combatant_{};
    std::chrono::steady_clock::time_point hover_deadline_{};
    void update_hover(const godot::Vector2 &pointer);
    void center_on(opengold::rules::Cell cell);
    void center_on_current();
    void frame_encounter();
    void stop_camera_adjustment();
    bool panning_{}, check_target_centered_{};
    void layout();
    void refresh_encounter();
    void refresh();
    void sync_art(const settings::Settings &settings, bool preserve_effects = false);
    // By value: the command often comes from the cached legal commands, which
    // acting drops (Effective Modern C++ Item 41).
    void act(opengold::rules::Command command);
    void present_action(const opengold::rules::Command &command,
                        const opengold::rules::Snapshot &before,
                        const opengold::rules::Snapshot *after_walk = nullptr);
    void select_mode(const godot::String &verb);
    void immediate(const godot::String &verb);
    // Area spells (CLASS-5): whether `verb` starts aiming one, and moving the preview.
    [[nodiscard]] bool aims_area(std::string_view verb) const;
    [[nodiscard]] const opengold::rules::CombatantView *
    battlefield_character_at(const opengold::rules::Snapshot &state, opengold::rules::Cell cell,
                             godot::Vector2 canvas_point, bool opposing_only = false) const;
    void aim_shot_at(opengold::rules::Cell cell, godot::Vector2 canvas_point);
    void target_area(opengold::rules::Cell cell);
    void aim_area_at(opengold::rules::Cell cell);
    void preview_spell(std::optional<opengold::rules::Cell> cell);
    std::optional<opengold::rules::Cell> preview_cell_;
    std::vector<opengold::rules::Cell> preview_cells_;
    // Launch or throw, and Land (Buck Rogers): the squares the selected one
    // is offered at, the one the keyboard has chosen, moving it, and acting
    // at a square.
    [[nodiscard]] std::vector<opengold::rules::Cell> square_cells() const;
    void start_square_cell(const std::vector<opengold::rules::Cell> &cells);
    void step_square_cell(opengold::rules::Cell direction);
    void act_at_square(opengold::rules::Cell cell);
    opengold::rules::Cell square_cell_{};
    void select_party(opengold::rules::EntityId id);
    void select_party_slot(int slot);
    void select_acting_character();
    // The party slot of the selected combatant, a campaign party's member;
    // none for a monster, an ally outside the party or a fight without one.
    [[nodiscard]] std::optional<std::size_t> selected_member_slot() const;
    void view_party_slot(int slot);
    // V or View: asks the host for the selected member's sheet
    // (sheet_requested), which a fight shows to read only.
    void view_selected_member();
    void move_selected(opengold::rules::Cell direction);
    void preview_move(opengold::rules::Cell destination);
    void confirm_move();
    std::vector<opengold::rules::Cell> movement_route_;
    void use_cunning_action();
    void cunning_selected(std::int64_t);
    void open_cast();
    void confirm_combat_choice(std::int64_t index);
    void enter_command_mode(std::string verb,
                            std::optional<opengold::rules::Command> item_target = std::nullopt);
    std::vector<std::optional<opengold::rules::Command>> combat_choices_;
    void cantrip_selected(std::int64_t index);
    void cast_cantrip();
    std::string cantrip_;
    void spell_slot();
    unsigned thrown_item_{}, light_item_{};
    void weapon_selected(std::int64_t index);
    bool matches_item(const opengold::rules::Command &command) const;
    void thrown_selected(std::int64_t index);
    void begin_throw();
    void open_combat_actions();
    void open_inventory(bool acting);
    void open_party_inventory(int slot);
    void open_member_inventory(opengold::rules::EntityId member);
    void standalone_inventory_action(std::int64_t member, std::int64_t item, std::int64_t index);
    std::vector<opengold::rules::Command> standalone_inventory_;
    std::optional<opengold::rules::Command> inventory_target_;
    unsigned effect_target_index_{};
    void initiative_input(const godot::Ref<godot::InputEvent> &event);
    void optional_effect_input(const godot::Ref<godot::InputEvent> &event);
    // The original's "Attack Ally": an attack by a member under the player's
    // command on its own side waits for the player's yes.
    std::optional<opengold::rules::Command> ally_attack_;
    bool ally_attack_confirmed_{};
    [[nodiscard]] bool attacks_own_side(const opengold::rules::Command &command) const;
    void attack_ally();
    void spare_ally();
    void ally_attack_input(const godot::Ref<godot::InputEvent> &event);
    // The answers to "Continue Battle" (CombatDemo::answer_continue).
    void continue_battle();
    void end_battle();
    void continue_battle_input(const godot::Ref<godot::InputEvent> &event);
    void show_continue_question();

    [[nodiscard]] bool outcome_ready() const
    {
        // A win the player may fight on from, or whose last cue is still
        // playing, has not returned control to the party yet.
        return visible_combat().outcome != opengold::rules::Outcome::ongoing &&
               !demo_->asking_to_continue() && !battle_feedback_pending();
    }

    [[nodiscard]] bool battle_feedback_pending() const;
    void begin_nick();
    void nick_selected(std::int64_t index);
    void confirm_nick();
    void cancel_nick();
    void nick_input(const godot::Ref<godot::InputEvent> &event);
    void adjust_zoom(int percentage_points);
    void apply_zoom(int percent);
    unsigned spell_slot_{1};
    void training();
    void slums();
    void replay();
    void next();
    void revisit();
    void save_game();
    void load_game();
    void restore_original(std::string_view checkpoint, opengold::original::Content content);
    [[nodiscard]] bool load_original_check(const godot::String &save_path, std::int64_t game,
                                           bool ask_to_continue);
    std::filesystem::path local_path(const char *path) const;
};
#endif
