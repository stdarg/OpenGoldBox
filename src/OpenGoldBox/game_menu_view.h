#ifndef OPENGOLDBOX_GAME_MENU_VIEW_H
#define OPENGOLDBOX_GAME_MENU_VIEW_H
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <cstdint>
#include <exception>

// The in-game menu Escape opens (Return to game, Save game, Load game, Quick
// save, Quick load, Options, Exit to main menu, Exit to desktop) and its
// Options screen. The host decides what the menu allows, pauses the game
// beneath it and answers its signals: save_requested(saving),
// quick_save_requested, quick_load_requested, main_menu_requested, closed,
// art_changed, new_art_changed (the active game's load order changed) and
// volume_changed.
class GameMenuView : public godot::Control
{
    GDCLASS(GameMenuView, godot::Control)
  public:
    struct Allowed
    {
        bool save{}, load{}, main_menu{};
        // The game plays by the SRD rules, whose balance settings (the
        // encounter challenge and the monster abilities) the Options show.
        bool srd_rules{true};
    };

    void _ready() override;
    void _input(const godot::Ref<godot::InputEvent> &event) override;
    void open(Allowed allowed);
    // The open menu turns to its Options; closing them returns to the menu.
    void show_options();
    // Only the Options screen, as the startup menu opens it; closing it closes the view.
    void open_options_alone();
    void close();
    [[nodiscard]] bool is_open() const;
    // Shows a failed handler's error; called by presentation::run_guarded.
    void report_failure(const std::exception &failure);

  protected:
    static void _bind_methods();

  private:
    void connect_controls();
    void respond_to_input(const godot::Ref<godot::InputEvent> &event);
    void menu_save(bool saving);
    void menu_quick(bool saving);
    void exit_to_main_menu();
    void exit_to_desktop();
    void open_options();
    void show_srd_balance();
    bool options_alone_{};
    bool srd_rules_{true};
    void close_options();
    void show_section(std::int64_t section);
    void build_options();
    void difficulty_selected(std::int64_t index);
    void challenge_changed(double value);
    void ability_selected(std::int64_t index, std::int64_t row);
    void restore_ability_defaults();
    void language_selected(std::int64_t index);
    void units_selected(std::int64_t index);
    void dialogue_history_size_selected(std::int64_t index);
    void adventure_clock_selected(std::int64_t index);
    void zoom_changed(double value);
    void moves_toggled(bool show);
    // `kind` is a settings::SoundKind. A volume applies at once, to the
    // sounds playing too.
    void volume_changed(double value, std::int64_t kind);
    void show_volume(std::int64_t kind);
    void wall_art_selected(std::int64_t index);
    void combat_art_selected(std::int64_t index);
    void portrait_art_selected(std::int64_t index);
    void show_asset_packs();
    void open_asset_packs();
    // Changes are applied together on return, while reloading is safe.
    void close_asset_packs(bool changed);
    void auto_equip_selected(std::int64_t index);
    void unidentified_magic_selected(std::int64_t index);
    void keep_quick_selected(std::int64_t index);
    void downed_monsters_block_selected(std::int64_t index);
    void combat_speed_changed(double value);
    void always_show_position_selected(std::int64_t index);
    // How long this game's steps take, and its steps in Search mode
    // (settings::step_time_choices, search_step_time_choices).
    void step_time_selected(std::int64_t index);
    void search_step_time_selected(std::int64_t index);
    void original_shops_selected(std::int64_t index);
    // Whether a character brought from Gateway into Treasures keeps its money.
    void treasures_money_selected(std::int64_t index);
    void gateway_ghouls_selected(std::int64_t index);
    void gateway_golem_selected(std::int64_t index);
    void darkness_gazes_selected(std::int64_t index);
    // Whether Secret's mines stay safe after the mayor's thanks.
    void secret_mines_selected(std::int64_t index);
    // Whether Curse's win opens its training first.
    void curse_win_training_selected(std::int64_t index);
    // How the difficulty plays in an Unlimited Adventures design.
    void design_difficulty_selected(std::int64_t index);
    // The game's own on/off options (game_switches): row `option` chose On
    // (0) or Off (1) for the game being played.
    void game_switch_selected(std::int64_t index, std::int64_t option);

    // The player's limits on a computer-run party member's area spells, by
    // their Options rows (settings::party_spell_limits).
    enum class PartySpellLimit
    {
        death_limit,
        hurt_share,
        hurt_chance,
        fight_end_chance,
        party_weight
    };

    void show_party_spell_limits();
    void party_spell_limit_changed(double value, std::int64_t row);

    // A Buck Rogers game shows its ship-combat options where the other games'
    // own options stand.
    void show_game_options();
    // "Do not equip unidentified magic items" is offered only while auto-equip is on.
    void show_unidentified_magic(bool shown);
    bool may_change_art_{};
};
#endif
