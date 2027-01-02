#ifndef OPENGOLD_CHARACTER_CREATION_VIEW_H
#define OPENGOLD_CHARACTER_CREATION_VIEW_H
#include "character_sheet_data.h"
#include "application_settings.h"
#include <tuple>
#include "opengold/buck_rogers_rules.h"
#include "opengold/character_creator.h"
#include "opengold/campaign_party.h"
#include "opengold/winner_bank.h"
#include "opengold/combat_body_catalog.h"
#include "opengold/equipment.h"
#include "opengold/original_class_facts.h"
#include "original_portrait_parts.h"
#include "portrait_catalog.h"
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#ifndef PRODUCTION_BUILD
#include <godot_cpp/classes/input_event_key.hpp>
#endif
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/window.hpp>
#include <exception>
#include <optional>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace opengold::por
{
class RolfTourSession;
struct BuckRogersTraining;
} // namespace opengold::por

class RolfTourView;
class TownSheetDialog;

#ifndef PRODUCTION_BUILD
namespace godot
{
class LineEdit;
} // namespace godot
#endif

namespace presentation
{
enum class CampaignSaveKind;
struct CampaignSaveResult;
} // namespace presentation

// The creation wizard, party panel, save/load and drag-and-drop stay in this
// class on purpose: they all read and write its creator, campaign and party
// state. The parts with state of their own are separate classes (Effective
// C++ Item 31): PortraitCatalog, LevelUpDialog, EquipmentChoiceDialog,
// CharacterPoolDialog, TownSheetDialog and presentation::sheet_text.
class CharacterCreationView : public godot::Control
{
    GDCLASS(CharacterCreationView, godot::Control)
  public:
    void _ready() override;
    void _draw() override;
    void _process(double delta) override;
    // Escape that nothing else used opens the in-game menu.
    void _unhandled_input(const godot::Ref<godot::InputEvent> &event) override;
    // Shows a failed handler's error; called by presentation::run_guarded.
    void report_failure(const std::exception &failure);
    void save_before_exit();
    void edit_record_portrait(opengold::MemberId member, TownSheetDialog &record);
#ifndef PRODUCTION_BUILD
    bool admin_shortcut(const godot::InputEventKey &key);
#endif
    void campaign_save_finished(const presentation::CampaignSaveResult &result);

  protected:
    static void _bind_methods();
    void _notification(int what);

  private:
    void respond_to_notification(int what);
    void draw_view();
    std::unique_ptr<opengold::CharacterCreator> creator_;
    std::optional<opengold::Character> completed_;
    std::optional<std::vector<std::string>> completed_spell_plan_;
    std::optional<opengold::por::CharacterArt> art_;
    // The combat bodies that look alike without weapons and shields, grouped.
    std::vector<std::vector<unsigned>> body_groups_;
    std::optional<opengold::por::CombatBodyCatalog> body_catalog_;
    std::optional<opengold::por::CharacterAppearance> rendered_;
    unsigned rendered_equipment_body_{};
    [[nodiscard]] unsigned combat_preview_body() const;
    std::array<godot::Ref<godot::ImageTexture>, 3> images_;
    // A random portrait of the race chosen on the first page, and that race.
    godot::Ref<godot::ImageTexture> race_portrait_;
    std::string race_portrait_of_, race_portrait_gender_, race_portrait_file_;
    godot::String error_;
    // An attribute chosen to swap scores with the next one chosen, and a rolled
    // result chosen to assign to the next attribute chosen: the ways to assign
    // and swap without dragging. -1 when none is chosen.
    int selected_score_{-1}, selected_roll_{-1}, color_bank_{}, color_part_{};
    unsigned check_stage_{}, check_frames_{}, check_head_{}, check_default_{};
    unsigned drag_check_stage_{}, modal_check_stage_{};
    bool ready_{}, refreshing_{}, checking_{}, portrait_check_{}, capture_{}, fatal_{},
        portrait_chosen_{}, original_chosen_{}, on_portrait_page_{};
    // The race and gender the original portrait was last chosen at random for.
    std::string original_portrait_of_;
    void layout();
    void refresh();
    // Whether the game's rules roll a character whole, scores in place (the
    // original's), not assigned from six rolls.
    [[nodiscard]] bool rolls_in_place() const;
    void show_rolled_character(const opengold::rules::CharacterSheet *sheet);
    bool adjusting_assigned_{};
    opengold::Difficulty creation_difficulty_{};
    void adjust_attribute(std::int64_t index, bool raise);
    // The Original D&D Attributes page's Store and Restore: one roll, with
    // the points spent on it, kept to bring back.
    void store_attributes();
    void restore_attributes();
    void text_size_changed(std::int64_t percent);
    void show_attributes(const opengold::rules::CharacterSheet *sheet);
    // The game and rules line above the creation steps.
    [[nodiscard]] godot::String steps_title() const;
    [[nodiscard]] godot::String steps_rules() const;
    [[nodiscard]] godot::String steps_name() const;
    [[nodiscard]] godot::String steps_identity() const;
    [[nodiscard]] bool original_dnd() const;
    // The first page's Description for the race it highlights.
    void show_race_page(const opengold::rules::CreationChoice &race);
    [[nodiscard]] godot::String chosen_label(opengold::rules::CreationField field) const;
    // The Alignment step's text: what the highlighted alignment means and how
    // alignment affects play in this game (creation_alignment_page.cpp).
    [[nodiscard]] godot::String alignment_page_text() const;
    // The Class step (creation_class_page.cpp): the choices a step lists,
    // which under the original D&D rules are only the classes open to the
    // race; the list's size; and the explanation of the classes below it.
    [[nodiscard]] std::vector<opengold::rules::CreationChoice>
    listed_choices(opengold::rules::CreationField field) const;
    [[nodiscard]] bool explains_classes() const;
    void show_class_step();
    [[nodiscard]] const std::map<unsigned, opengold::por::Equipment> *
    starting_item_definitions(const opengold::rules::CharacterRules &rules) const;
    // The kinds of items the game's characters ready, when the game being
    // made for is the rules' and its files can be read.
    [[nodiscard]] const std::vector<opengold::original::ItemKind> *
    item_kinds(const opengold::rules::CharacterRules &rules) const;
    void refresh_art();
    void recommend_portrait();
    // The original portrait's head or body, `direction` places on.
    void original_head(std::int64_t direction);
    void original_body(std::int64_t direction);
    void step_original_part(presentation::OriginalPart part, std::int64_t direction);
    // Short for Gnomes, Large for Goliaths, Regular for everyone else.
    void recommend_icon_size();
    // Shows a random portrait of the draft's race; `again` picks a new one
    // even when the race is unchanged.
    void show_race_portrait(bool again);
    std::optional<PortraitCatalog> portraits_;
    std::vector<std::size_t> filtered_portraits_;
    void load_portraits();
    void fill_portrait_filters(PortraitCatalog catalog);
    void refresh_portraits();

    struct RecordPortrait
    {
        opengold::MemberId member{};
        TownSheetDialog *record{};
        std::vector<std::pair<godot::StringName, bool>> controls;
    };

    std::optional<RecordPortrait> record_portrait_;
    void refresh_record_portrait();
    void return_to_character_record();
    [[nodiscard]] const opengold::rules::CharacterDraft &portrait_draft() const;
    [[nodiscard]] const opengold::por::CharacterAppearance &portrait_appearance() const;
    [[nodiscard]] bool portrait_uses_pack();
    void apply_portrait(opengold::por::CharacterAppearance appearance, bool original);

    void match_portrait_filters();
    void portrait_filter_selected(std::int64_t index);

    // Runs a handler's change and refreshes, or shows its error. The
    // handlers' lambdas run at once, so the callable is not type-erased
    // (Effective Modern C++ Item 5).
    template <class Action> void perform(Action &&action)
    {
        if (!creator_ || fatal_)
        {
            return;
        }
        try
        {
            error_ = "";
            std::forward<Action>(action)();
            refresh();
        }
        catch (const std::exception &e)
        {
            report_failure(e);
            redraw_after_refusal();
        }
    }

    // A refused change leaves the clicked control showing a choice the
    // character does not have; the page is drawn again from the character,
    // with the refusal's message.
    void redraw_after_refusal();

    void next();
    void back();
    void open_sheet_spells(bool draft);
    godot::String store_sheet_spell_plan(const godot::PackedStringArray &ids, std::int64_t member);
    void restart();
    void choice_selected(std::int64_t index);
    void gender_selected(std::int64_t index);
    void background_selected(std::int64_t index);
    void target_toggled(bool selected, int index);
    void bonus_selected(std::int64_t index);
    void creation_spell_toggled(bool selected, godot::String group, godot::String option);
    void cantrip_toggled(bool selected, godot::String option);
    void training_toggled(bool selected, godot::String group, godot::String option);
    void roll();
    void score_selected(int index);
    void dice_input(const godot::Ref<godot::InputEvent> &event, int index);
    void roll_selected(int index);
    godot::Variant drag_roll(godot::Vector2 position, int index);
    bool can_drop_roll(godot::Vector2 position, const godot::Variant &data, int index);
    void drop_roll(godot::Vector2 position, const godot::Variant &data, int index);
    // The party's member whose sheet is on screen; null for a character still
    // being created.
    [[nodiscard]] const opengold::PartyMember *shown_member() const;
    void show_modifiers();
    void close_modifiers();
    void show_saving_throws();
    void close_saving_throws();
    void update_saving_throws(const godot::String &value);
    void update_name_feedback();
    void name_changed(godot::String value);
    void portrait_part(int direction);
    void portrait_selected(std::int64_t index);
    void combat_part(int part, int direction);
    void size_selected(std::int64_t index);
    // Which of body_groups_ holds the body.
    [[nodiscard]] std::size_t combat_body_group(unsigned body) const;
    void color_selected(int bank, int part);
    void palette_selected(int index);
    void check_run();
    void capture(const char *name);
    // The Buck Rogers games' pages (buck_rogers_creation_pages.cpp): the
    // character is its record, the roll shows its seven abilities, and the
    // skill screen, a Warrior's specializations and the body icon change it.
    [[nodiscard]] bool buck_rogers() const;
    void setup_buck_rogers();
    // The step refresh() last drew.
    std::optional<opengold::CreationStep> shown_step_;
    void refresh_buck_rogers(opengold::CreationStep step);
    [[nodiscard]] godot::String buck_rogers_description(opengold::CreationStep step,
                                                        const std::string &id) const;
    void show_buck_rogers_roll();
    void show_buck_rogers_specializations();
    void show_buck_rogers_skills();
    void show_buck_rogers_icons();
    // The record with `change` made, and the skills the screen spent; the
    // skill screen starts over when the character is rolled again.
    template <class Change> void change_record(Change &&change);
    void keep_spending_current();
    void skill_tab_selected(std::int64_t tab);
    void skill_selected(int number);
    void skill_raised(int number);
    void skill_lowered(int number);
    void specialization_changed(int item_type, int direction);
    void body_icon_chosen(int icon);
    // Leaving the skill screen with points unspent asks first, as the
    // original does (skills.pas EditSkills).
    [[nodiscard]] bool skill_points_unspent() const;
    void ask_to_leave_skills();
    void stay_on_skills();
    void unspent_skills_input(const godot::Ref<godot::InputEvent> &event);
    void leave_skills();
    // A Buck Rogers training's choices on the same pages (TourPhase::training):
    // the town's session holds them; the specialization page comes first when
    // one is owed, then the skill screen, then the town's team menu again.
    // The nodes the pages hid are shown again when they close.
    [[nodiscard]] opengold::por::RolfTourSession *training_session() const;
    [[nodiscard]] const opengold::por::BuckRogersTraining *buck_rogers_training() const;
    void open_buck_rogers_training();
    void refresh_buck_rogers_training();
    void finish_buck_rogers_training();
    bool training_open_{}, training_on_skills_{};
    int training_career_given_{}, training_general_given_{};
    std::vector<godot::String> training_hidden_;
    std::optional<opengold::original::SkillSpending> spending_;
    // The roll the spending began from, and the points it began with.
    std::string spending_roll_;
    int career_points_given_{}, general_points_given_{};
    int skill_tab_{}, selected_skill_{};
    std::shared_ptr<opengold::CampaignParty> campaign_;
#ifndef PRODUCTION_BUILD
    unsigned admin_key_index_{};
    void open_admin_panel();
    void fit_admin_panel(godot::Window *window);
    void open_admin_shop();
    void admin_window_input(const godot::Ref<godot::InputEvent> &event, godot::Window *window);
    void admin_item_selected(std::int64_t index);
    void admin_amount_edited(const godot::String &text, godot::LineEdit *field);
    void admin_add_gold();
    void admin_give_experience();
    void admin_enable_spells(bool permanently);
    void admin_level_up();
    void admin_preview_secret_doors(bool enabled);
    void admin_set_map_revealed(bool revealed);
    void admin_filter_items();
    void admin_give_item();
    void admin_change_member(opengold::MemberId member, const std::function<void()> &change);
    void admin_refresh_party();
    std::vector<opengold::por::Equipment> admin_catalog_;
#endif
    std::size_t roster_index_{};
    bool party_open_{}, added_to_party_{}, party_check_{};
    bool saved_to_pool_{};
    bool loaded_campaign_{};
    bool equipment_art_check_{};
    void equipment_art_check();
    unsigned party_check_stage_{};
    unsigned pool_check_stage_{};
    void show_pool();
    // Curse's Add Character from Pool of Radiance and Treasures' from
    // Gateway, offered when the party plays them under the original rules.
    void show_earlier_game();
    // The original games' Modify Character for the roster's chosen member,
    // offered under the original rules while its rules still allow it.
    void show_modify();
    // Modify on the roll, where the rules offer it while a character is made
    // (Unlimited Adventures').
    void modify_on_roll();
    [[nodiscard]] bool bringing_across() const;
    // The leader speaks for the party and deals with shopkeepers.
    void make_roster_leader();
    void show_leader_change();
    // Offers a choice of hands when the item has one; false when it has none.
    bool open_equipment_choice(opengold::MemberId member, std::uint64_t item);
    void setup_party();
    // How the startup menu began the game (settings::Settings::chosen_game_start), read
    // once so a later return here makes a new party; for the checks,
    // --default-party chooses the default party and --load-save=PATH a save.
    void begin_chosen_start();
    // Play with Default Party: the game's default party under the game's rules
    // (data/default_parties), then Begin Adventuring; a party that cannot be
    // made leaves the creation screen with the reason.
    void play_with_default_party();
    // Continue or Load Game: the save, then exploring where it was made.
    void load_saved_start();
    std::filesystem::path saved_start_;

    // Reincarnate from camp (LEVELS-5): the creation pages for a dead
    // member's new body, then back to the town.
    struct Reincarnation
    {
        opengold::MemberId caster{}, target{};
        std::string action;
    };

    std::optional<Reincarnation> reincarnation_;

    // The character being made when the spell took over the pages, back
    // when it ends.
    struct CreationInProgress
    {
        std::unique_ptr<opengold::CharacterCreator> creator;
        std::optional<opengold::Character> completed;
        bool added_to_party{}, portrait_chosen{};
    };

    std::optional<CreationInProgress> waiting_creation_;
    void open_reincarnation(std::int64_t caster, std::int64_t target, const godot::String &action);
    void begin_reincarnation(Reincarnation spell, const std::string &species);
    void reincarnate_check();
    bool reincarnate_check_{};
    unsigned reincarnate_stage_{}, reincarnate_frames_{};
    void finish_reincarnation();
    void leave_reincarnation();
    // Drops the reincarnation pages' creator, which borrows the campaign's
    // rules module, before that campaign is replaced (#239).
    void end_reincarnation();
    void setup_advancement();
    void refresh_advancement_arrows();
    // Whether the member may level up where the party is now: ready under
    // rules that level up anywhere, out of a fight and of a town's event.
    [[nodiscard]] bool advancement_allowed(opengold::MemberId id) const;
    void open_advancement(std::int64_t id);
    void level_up_selected();
    // Shows the roster's Level up button while the selected member may use it.
    void show_level_up_button();
    void advancement_check();
    bool advancement_check_{}, advancement_review_{};
    unsigned advancement_stage_{}, advancement_frames_{};
    void setup_saves();
    void setup_defeat();
    void show_defeat();
    void reload_after_defeat();
    void exit_after_defeat();
    void save_dialog_visibility_changed();
    void restore_defeat_dialog();
    void defeat_check();
    void expedition_check();
    void add_original_expedition_party();
    bool expedition_check_{}, expedition_started_{}, expedition_saved_{};
    unsigned expedition_frames_{};
    bool campaign_defeated_{}, defeat_check_{};
    unsigned defeat_check_stage_{}, defeat_check_frames_{};
    void open_saves(bool saving);
    void connect_exploration(RolfTourView &town);
    void refresh_exploration_save_buttons();
    [[nodiscard]] godot::String quick_save_blocker() const;
    [[nodiscard]] godot::String quick_load_blocker() const;
    // The exploration controls, menu and shortcuts all use the same quick slot.
    void quick_save();
    void quick_load();
    void confirm_quick_load();
    void cancel_quick_load();
    // A short note on the party screen and, while exploring, on the
    // exploration screen.
    void show_note(const godot::String &note);
    void save_campaign(const std::filesystem::path &path, presentation::CampaignSaveKind kind);
    void save_fixture(const std::filesystem::path &path);
    void load_campaign(const std::filesystem::path &path);
    // The winner bank: as the exploration screen shows the game, banks its
    // party at its win beside the game's saves (winning_party_file).
    void bank_winners(bool game_won);
    opengold::WinnerCapture winner_capture_;
    void ask_save_folders();
    // Another game's save, loaded once its game's folders are known.
    std::filesystem::path save_awaiting_folders_;
    // Loads a campaign from a save's bytes: a file's, or the game in progress
    // saved in memory.
    void load_campaign_bytes(const std::string &bytes, const std::filesystem::path &path = {});
    void dialogue_history_size_changed();
    void reload_in_memory();
    void save_checkpoint_check(const std::string &name);
    void load_checkpoint_check();
    bool save_read_check_{};
    // --fixed-seed: a loaded save keeps its dice.
    bool fixed_seed_{};
    unsigned save_capture_frames_{};
    void capture_save_ui();
    // The party panel's commands, named so a call says which one it means
    // rather than passing a bare number (Effective C++ Item 18).
    enum class PartyAction
    {
        open,
        add_created,
        save_created_to_pool,
        export_to_pool,
        create,
        rejoin,
        explore,
        return_to_party,
        close,
    };
    void connect_party_button(const char *path, PartyAction action);
    void party_button_pressed(int action);
    void party_action(PartyAction action);
    void party_selected(std::int64_t index);
    // The roster's rows, as indices into the campaign's roster: the party in
    // its order, which a fight stands it in, then the members out of it.
    [[nodiscard]] std::vector<std::size_t> roster_rows() const;
    // Dragging a player character in the roster moves it in the party's order.
    godot::Variant drag_member(godot::Vector2 position);
    bool can_drop_member(godot::Vector2 position, const godot::Variant &data);
    void drop_member(godot::Vector2 position, const godot::Variant &data);
    // The place among the party's player characters a member dropped at
    // `position` takes, or none when the row there is not one of them.
    [[nodiscard]] std::optional<std::size_t> drop_place(godot::Vector2 position) const;
    void refresh_party();
    // Shows the chosen member on the original rules' character sheet, or
    // `text` on the text sheet.
    void show_party_sheet(bool character_sheet, const godot::String &text);
    void open_party_inventory();
    void open_roster_inventory(std::int64_t row);
    void refresh_party_inventory(opengold::MemberId member);
    void change_party_inventory_set(std::int64_t slot, bool save_set);
    void use_party_inventory_item(std::int64_t item);
    void choose_inventory_strategy(std::int64_t index);
    // The member the party screen's character sheet shows, which a change to
    // that member leaves where the player was reading; 0 with none shown.
    opengold::MemberId party_sheet_member_{};
    opengold::MemberId inventory_member_{};
    void party_layout();
    void party_check();
    // The checks' fight: one Bandit on an open field, begun as exploration begins a
    // campaign fight, with no exploration to report to when it ends.
    void start_check_fight();
    bool check_fight_{};
    // A fight's V or View shows the selected member's sheet to read only; the
    // fight waits beneath it until it closes, as beneath the in-game menu.
    void connect_fight_sheet(godot::Object &combat);
    void view_fighter_sheet(std::int64_t slot);
    void view_fighter_inventory(std::int64_t slot);
    void pause_fight_for(godot::Window &window);
    void resume_fight_after_sheet();
    bool fight_processed_before_sheet_{};
    bool fight_input_before_sheet_{};
    // The roster gives way to exploration or a fight, with the way back on top.
    void leave_roster();
    // The in-game menu (game_menu_host.cpp): opened with what it allows, the
    // exploration screen and the fight paused beneath it until it closes.
    void attach_game_menu();
    void respond_to_unhandled_key(const godot::Ref<godot::InputEvent> &event);
    void open_game_menu();
    // The in-game menu opened on its Options, as the solar map's Change asks.
    void open_game_options();

    // What the game is doing now, which decides what the in-game menu, quick
    // save and quick load allow.
    struct PlayState
    {
        bool fighting{}, exploring{}, idle{}, checkpoint{};
    };

    [[nodiscard]] PlayState play_state() const;
    [[nodiscard]] bool can_save_campaign(bool require_member = true) const;
    [[nodiscard]] bool exit_only_save() const noexcept;
    [[nodiscard]] bool may_load() const;
    void game_menu_closed();
    void refresh_autosave_settings();
    void update_autosave(double delta);
    settings::AutosaveSettings autosave_;
    bool autosave_blocked_{};
    double autosave_elapsed_{};
    std::optional<std::tuple<unsigned, bool, bool>> last_autosave_map_;
    // The town's walls and a fight's creatures take the new art setting.
    void new_art_changed();
    void asset_pack_enabled(const godot::String &game_folder);
    // The exploration screen's and a fight's sounds take the new volume.
    void volume_changed();
    void display_options_changed();
    // Reads the portraits again, from another new art folder.
    void reload_portraits();

    struct Paused
    {
        const char *node;
        bool process, input;
    };

    std::vector<Paused> paused_;
    void update_party_navigation();
};
#endif
