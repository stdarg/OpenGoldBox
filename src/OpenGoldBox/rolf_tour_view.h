#ifndef OPENGOLD_ROLF_TOUR_VIEW_H
#define OPENGOLD_ROLF_TOUR_VIEW_H

#include <cstdint>
#include <filesystem>
#include "opengold/campaign_save.h"
#include "opengold/exploration_session.h"
#include "opengold/rolf_tour.h"
#include "item_page_dialog.h"
#include "portrait_catalog.h"
#include "opengold/sound_player.h"
#include "opengold/title_screens.h"
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <atomic>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <functional>
#include <future>
#include <exception>
#include <vector>

namespace opengold::ua
{
class UaSession;
} // namespace opengold::ua

namespace opengold
{
struct CampaignDialogue;
} // namespace opengold

class RolfTourView : public godot::Control
{
    GDCLASS(RolfTourView, godot::Control)
  public:
    // A failed handler is already in the log, and this view has no status
    // line to show it; called by presentation::run_guarded.
    void report_failure(const std::exception &) noexcept
    {
    }

    void _ready() override;
    void _process(double delta) override;
    void _input(const godot::Ref<godot::InputEvent> &event) override;

    [[nodiscard]] godot::String current_dialogue_passage() const;
    [[nodiscard]] godot::String dialogue_history() const;
    void restore_dialogue_history(const opengold::CampaignDialogue &dialogue);

    enum class Entry
    {
        new_campaign,
        saved_campaign
    };

    void campaign_party(std::shared_ptr<opengold::CampaignParty> party,
                        Entry entry = Entry::new_campaign)
    {
        loot_search_.reset();
        loot_filter_ = opengold::por::LootFilter::all;
        shop_sales_.clear();
        campaign_ = std::move(party);
        embedded_party_ = true;
        entry_ = entry;
    }

    [[nodiscard]] bool can_leave() const
    {
        return !session_ || session_->can_leave();
    }

    [[nodiscard]] std::optional<std::tuple<unsigned, bool, bool>> autosave_map() const;
    [[nodiscard]] bool can_save() const
    {
        const auto *town = saved_session();
        return town ? town->can_save() : can_leave();
    }

    // What the Buck Rogers crew menu opens on, and where it was opened from:
    // closed, a menu opened from a member's sheet returns to that sheet.
    enum class CrewMenuPage
    {
        gear,
        trade_credits
    };

    enum class OpenedFrom
    {
        town,
        sheet
    };

    [[nodiscard]] bool can_open_crew_menu(CrewMenuPage page) const;
    bool open_crew_menu(opengold::MemberId owner, CrewMenuPage page, OpenedFrom from);
    bool open_inventory(opengold::MemberId owner, OpenedFrom from);

    void resume_party()
    {
        shown_revision_ = 0;
        refresh();
    }

    // The DAX campaign a save keeps; null for a design.
    [[nodiscard]] const opengold::por::RolfTourSession *saved_session() const
    {
        return dax();
    }

    // A design's play as a save keeps it (docs/PROJECT-REFERENCE.md, Saving and loading
    // a game); nullopt for a DAX campaign.
    [[nodiscard]] std::optional<opengold::DesignSave> saved_design() const;

    // The campaign while its script waits on a Buck Rogers ship fight
    // (TourPhase::ship_combat), for the ship-combat screen to play; null
    // otherwise.
    [[nodiscard]] opengold::por::RolfTourSession *waiting_ship_fight() const noexcept
    {
        auto *campaign = dax();
        return campaign && campaign->snapshot().phase == opengold::por::TourPhase::ship_combat
                   ? campaign
                   : nullptr;
    }

    // The campaign while a Buck Rogers training waits for its choices
    // (TourPhase::training), for the creation screen's skill and
    // specialization pages to make them; null otherwise.
    [[nodiscard]] opengold::por::RolfTourSession *waiting_buck_rogers_training() const noexcept
    {
        auto *campaign = dax();
        return campaign && campaign->snapshot().phase == opengold::por::TourPhase::training
                   ? campaign
                   : nullptr;
    }

    [[nodiscard]] const std::optional<opengold::CampaignEncounter> &pending_encounter() const
    {
        static const std::optional<opengold::CampaignEncounter> none;
        return session_ && !approach_in_progress() ? session_->pending_encounter() : none;
    }

    bool resolve_combat(const opengold::rules::Snapshot &result)
    {
        if (!session_ || !session_->resolve_combat(result))
        {
            return false;
        }
        refresh();
        return true;
    }

    bool reject_combat(std::string diagnostic)
    {
        if (!session_ || !session_->reject_combat(std::move(diagnostic)))
        {
            return false;
        }
        refresh();
        return true;
    }

    // What the party's items show when read (RolfTourSession::item_page), for a
    // fight to offer.
    [[nodiscard]] std::vector<presentation::ReadableItem> readable_items();
    void restore_campaign(std::shared_ptr<opengold::CampaignParty> party,
                          opengold::por::RolfTourSession session);
    // The design a save left (ua::UaSession::resume), played on by the
    // loaded party.
    void restore_design(std::shared_ptr<opengold::CampaignParty> party,
                        std::unique_ptr<opengold::ExplorationSession> design);
    void request_save(bool saving);
    // A short note where "The way is blocked" shows, for three seconds.
    void show_note(const godot::String &note);
    // Reads the difficulty, encounter challenge and auto-equip settings
    // again, as the Options screen changed them.
    void apply_settings();
    // The Sound effects volume, to the thunder and the footsteps, playing or not.
    void apply_sound_volume();

    // The party check's save-and-reload hook; only that check sets one.
    void enable_save_check(std::function<void(const std::string &)> check)
    {
        save_check_ = std::move(check);
    }

    [[nodiscard]] bool party_route_checked() const
    {
        return shop_check_stage_ == 4;
    }

    void start_recovery_check();

    [[nodiscard]] bool recovery_checked() const
    {
        return recovery_stage_ == 8;
    }

    bool check_expedition_step();

    // Redraws from the session and party, e.g. after the leader changes.
    void refresh();
    // Reads the party's portraits again, from another new art folder.
    void forget_portraits();
#ifndef PRODUCTION_BUILD
    void preview_secret_doors(bool enabled);
    [[nodiscard]] bool can_change_map_visibility() const;
    void set_map_revealed(bool revealed);

    [[nodiscard]] bool previewing_secret_doors() const noexcept
    {
        return preview_secret_doors_;
    }
#endif

    [[nodiscard]] godot::Dictionary tour_visuals();
    // Whether the area map, and with it most games' coordinates, are hidden now.
    [[nodiscard]] bool map_withheld() const;

  protected:
    static void _bind_methods();
    void _notification(int what);

  private:
    void respond_to_notification(int what);
    void prepare_view();
    // Private, so only enable_save_check sets it (Effective C++ Item 22).
    std::function<void(const std::string &)> save_check_;
    void advance_frame(double delta);
    void respond_to_input(const godot::Ref<godot::InputEvent> &event);
    // The adventure played: a DAX game's campaign or an Unlimited Adventures
    // design (docs/PROJECT-REFERENCE.md, The seam).
    std::unique_ptr<opengold::ExplorationSession> session_;
    opengold::MemberId return_to_crew_sheet_{};
    opengold::MemberId return_to_inventory_sheet_{};
    opengold::MemberId displayed_inventory_owner_{};
    void return_to_member_sheet(opengold::MemberId member);

    // The DAX campaign played; null without one or while a design plays,
    // whose screen leaves out what only a DAX campaign has.
    [[nodiscard]] opengold::por::RolfTourSession *dax() const noexcept
    {
        return session_ ? session_->dax() : nullptr;
    }

    // A DAX campaign's session, where the view needs one (its checks and
    // what only it shows); throws without one.
    [[nodiscard]] opengold::por::RolfTourSession &dax_session() const;
    // The Unlimited Adventures design played; null without one or while a
    // DAX campaign plays.
    [[nodiscard]] opengold::ua::UaSession *played_design() const noexcept;
    // Auto-equip as the Options screen sets it (EQUIP-1): nothing for off.
    [[nodiscard]] static std::optional<opengold::UnidentifiedMagic> auto_equip_setting();
    // A DAX campaign plays the encounter challenge, difficulty, auto-equip,
    // mines, training and vaults as the Options screen sets them.
    static void apply_session_settings(opengold::por::RolfTourSession &campaign);
    // Shows a session a save has just put back: nothing drawn or played
    // before it counts as shown.
    void show_restored_session();
    // A member's name as the screen shows it.
    [[nodiscard]] godot::String member_name(opengold::MemberId id) const;
    // A design plays the difficulty as the Options screen sets it.
    void apply_design_difficulty();
    // How long the game's steps take, from its settings (step_time).
    void apply_step_times();
    std::shared_ptr<opengold::CampaignParty> campaign_;
    std::array<godot::Ref<godot::ImageTexture>, 3> sprites_;
    godot::Ref<godot::ImageTexture> wall_view_;
    // Complete NPC portraits by file, loaded when first shown.
    std::map<std::string, godot::Ref<godot::Texture2D>, std::less<>> npc_portraits_;
    // The party list's portraits, as the party roster shows them; loaded when
    // the list first shows a member.
    std::optional<PortraitCatalog> portraits_;
    // The member the party list last scrolled to, so it scrolls only when the
    // selection changes.
    std::optional<unsigned> shown_selected_slot_;
    // Monster close-up looping before combat; the pointer identifies the frames shown.
    // Only compared with the session's current close-up, never read: the
    // frames it points to go when the session is reset or replaced.
    const std::vector<opengold::AnimationFrame> *shown_monster_picture_{};
    // The close-up is playing, and the fight opens when it has played.
    bool fight_waits_on_picture_{};
    std::vector<godot::Ref<godot::ImageTexture>> monster_frames_;
    std::vector<std::uint32_t> monster_delays_;
    double monster_picture_seconds_{};
    // The approach on screen (TourSnapshot::approach) and its elapsed time.
    unsigned shown_approach_{};
    double approach_seconds_{};
    unsigned monster_picture_check_frames_{};
    std::optional<opengold::por::PartyPose> rendered_pose_;
    // The Options screen's Always show the position.
    bool always_show_position_{};
    godot::Ref<godot::Image> wall_image_; // what wall_view_ shows
    // The wilderness square and direction last drawn: x, y, direction.
    std::array<unsigned, 3> rendered_overland_{};
    godot::Ref<godot::AudioStreamWAV> footstep_;
    // The footstep's loudness with Sound effects at the top: the scene's.
    float footstep_full_volume_{};
    godot::String error_;
    std::uint64_t shown_revision_{}, checked_ticket_{};
    std::uint64_t shown_shop_purchase_{};
    unsigned played_footsteps_{}, played_thunder_{}, played_script_sounds_{}, check_frames_{},
        check_prompts_{};
    // Whether the last snapshot shown had just won the game (its film, if
    // any, plays once a win).
    bool won_game_shown_{};
    // The original's own closing film while it plays (Pools of Darkness'
    // FINAL): its screens, the one shown, that screen's time left, and its song.
    std::optional<opengold::TitleScreens> closing_film_;
    std::size_t closing_screen_{};
    double closing_seconds_left_{};
    std::unique_ptr<opengold::por::SoundPlayer> closing_song_;
    // The original's sound effects from the player's game, when they have them.
    std::unique_ptr<opengold::por::SoundPlayer> original_sound_;
    // Pools of Darkness's and Treasures' own sound effects (ZOUNDS.DAX, sound
    // n its record n - 1): the footstep, sound 10, which their steps and their
    // scripts' PLAY SOUND 10 play, and their scripts' other effects
    // (TourSnapshot::script_sound); null in the other games, whose footstep is
    // footstep_.
    std::unique_ptr<opengold::por::SoundPlayer> game_sounds_;
    // The later games' music their scripts start (TourSnapshot::music), the
    // piece it holds, and the starts already played.
    std::unique_ptr<opengold::por::SoundPlayer> music_;
    unsigned music_piece_{}, played_music_starts_{};
    // Starts the scripts' music, stops it once a sound effect has.
    void follow_music(const opengold::por::TourSnapshot &snapshot);
    void play_music(unsigned piece);
    unsigned rendered_sprite_id_{999};
    std::uint64_t displayed_ticket_{};
    opengold::MemberId displayed_loot_leader_{};
    // The shop's filter, ShopFilter's index (All by default), and the stock
    // index of each item the shop lists under it.
    std::int64_t shop_filter_{3};
    std::vector<std::size_t> shop_rows_;
    std::uint64_t rendered_picture_revision_{};
#ifndef PRODUCTION_BUILD
    bool preview_secret_doors_{};
#endif
    bool no_fog_{}, ready_{}, checking_{}, capture_{}, capture_pending_{};
    // The rest checks' command-line flags, read once.
    bool rest_check_{}, mastery_rest_check_{};
    bool town_check_{}, embedded_party_{};
    Entry entry_{Entry::new_campaign};
    unsigned shop_check_stage_{};
    // At a treasure: Leave was pressed once with items still in the pile; the
    // next press leaves them behind.
    bool treasure_leave_warned_{};
    // What the last take at a treasure gave, shown under the pile.
    godot::String treasure_notice_;
    opengold::por::LootFilter loot_filter_{opengold::por::LootFilter::all};

    struct LootSearch
    {
        LootSearch(std::uint64_t ticket, std::string party, opengold::por::LootFilter filter,
                   opengold::LootPlanner plan);
        ~LootSearch();

        std::uint64_t ticket;
        std::string party;
        opengold::por::LootFilter filter;
        // Declared before result so its worker finishes before the flag is destroyed.
        std::atomic_bool stop{false};
        std::future<std::vector<opengold::LootPickup>> result;
    };

    std::optional<LootSearch> loot_search_;

    // Drop warns before giving up an item. Sales can be reversed this visit.
    std::optional<std::uint64_t> drop_warned_;
    std::vector<opengold::ShopSale> shop_sales_;
    std::optional<std::tuple<opengold::MemberId, std::uint64_t, opengold::MemberId>> trade_warned_;
    std::optional<opengold::PartyState> identify_check_retained_;
    std::uint64_t identify_check_sword_{};
    // The charged item whose power the Cast menu offers, used as a scroll is
    // read; none while it offers the member's own spells and features.
    std::optional<std::uint64_t> scroll_item_;

    // What the Cast menu offers: an action's id and whether it needs a target.
    struct CastOption
    {
        std::string id;
        bool whole_party{};
    };

    std::vector<CastOption> cast_options_;
    unsigned recovery_stage_{};
    bool save_cancel_checked_{}, save_cancel_pending_{};
    bool slums_labels_checked_{};
    std::uint64_t recovery_capture_ticket_{};
    std::optional<opengold::PartyState> recovery_before_;
    std::set<std::pair<unsigned, unsigned>> check_refused_edges_;
    std::optional<std::pair<unsigned, unsigned>> check_pending_edge_;
    void layout();
    void check_district_labels(const opengold::por::TourSnapshot &s);
    void select_buyer(unsigned slot);
    [[nodiscard]] std::vector<unsigned> occupied_slots() const;
    void buyer_key(godot::Key keycode);
    void shop_member_focused(unsigned slot);
    void sync_monster_picture();
    [[nodiscard]] int shown_sprite_frame() const;
    [[nodiscard]] bool approach_in_progress() const;
    void follow_approach(double delta);
    [[nodiscard]] std::size_t current_monster_frame() const;
    void forget_monster_picture();
    void dismiss_monster_picture();
    // The game's ending film, played over the whole window when the party
    // wins and the film is among the game's files; any key or click ends it.
    void play_ending_film();
    [[nodiscard]] bool play_closing_film();
    void show_closing_screen();
    void advance_closing_film(double delta);
    void end_ending_film();
    [[nodiscard]] bool ending_film_playing() const;
    void restart();
    void next();
    void choices_input(const godot::Ref<godot::InputEvent> &event);
    void choice_window_input(const godot::Ref<godot::InputEvent> &event);
    void fit_choice_columns();
    void shop_filter_selected(std::int64_t index);
    void loot_filter_selected(std::int64_t index);
    [[nodiscard]] bool passes_shop_filter(const opengold::por::Equipment &item) const;
    void left();
    void right();
    void forward();
    void turn_around();
    [[nodiscard]] bool on_overland() const;
    // The Buck Rogers games' solar map (rolf_tour_solar_map.cpp): the map in
    // the 3D view's place; the body's picture, the rocket, the fuel and the
    // clock in the side column; the map's menu and an eight-way pad.
    [[nodiscard]] bool on_solar_map() const;
    void connect_solar_map();
    // The game's Fly at once option ([direct_flight]); off plays the
    // original's Move mode.
    [[nodiscard]] bool flies_at_once() const;
    void fly_rocket(opengold::por::ExplorationCommand command);
    // A pad button's step, its ExplorationCommand as a number.
    void step_pad(std::int64_t command);
    void toggle_rocket_move();
    void view_rocket();
    void change_settings();
    // A key the solar map answers; false for one it leaves to the screen.
    [[nodiscard]] bool solar_map_key(godot::Key key);
    // The pointer over the map names the body under it; a click flies a
    // step toward where it points.
    void solar_map_pointer(const godot::Ref<godot::InputEvent> &event);
    [[nodiscard]] std::optional<opengold::original::OrbitCell>
    solar_cell_at(godot::Vector2 point) const;
    // The side column, labels and buttons while the solar map shows, and
    // the normal screen's back once it does not.
    void show_solar_map(const opengold::por::TourSnapshot &s, bool reading);
    // What TourVisuals draws for the solar map, added to `data`.
    void solar_visuals(godot::Dictionary &data);
    // Move mode is on (the original's, while Fly at once is off); the ship's
    // systems are shown; the body the pointer is over; the cells flown since
    // the solar map opened; and the map's state last drawn.
    bool rocket_move_mode_{}, rocket_shown_{};
    std::optional<std::size_t> hovered_body_;
    std::vector<opengold::original::OrbitCell> solar_course_;
    std::optional<opengold::original::SolarMapState> rendered_solar_;
    // The script's picture beside the map, and the revision it was made from.
    godot::Ref<godot::ImageTexture> solar_picture_;
    std::uint64_t solar_picture_revision_{};
    void look();
    void view_quest_items();
    // The original's Search mode: each step searches, and takes longer.
    void toggle_search();
    void camp();
    void setup_wait();
    [[nodiscard]] bool can_wait() const;
    void show_wait();
    void update_wait(double value);
    void confirm_wait();
    void close_wait();
    void wait_input(const godot::Ref<godot::InputEvent> &event);
    void setup_inn_rest();
    void show_inn_rest();
    void show_rest_options(bool camp);
    void update_inn_rest();
    void confirm_inn_rest();
    void close_inn_rest();
    void inn_rest_input(const godot::Ref<godot::InputEvent> &event);
    [[nodiscard]] opengold::InnRestRequest inn_rest_request() const;
    // The camp dialog, once the camp's opening is done (camp()).
    void show_camp_dialog();
    void show_camp_actions();
    bool rest_options_in_camp_{};
    void setup_rest();
    void check_rest_controls();
    void check_mastery_rest_controls();
    // The rest checks' session: a script named `label` that only waits where
    // the party may camp, played by the party.
    void start_camp_check_session(const char *label);
    // The open Camp dialog's Cast / Use row gives the Orc its Adrenaline Rush.
    void check_camp_adrenaline_rush(opengold::MemberId orc);
    unsigned rest_check_stage_{};
    void refresh_rest();
    // The rest time the dialog shows, under rules that rest any length.
    [[nodiscard]] std::chrono::minutes rest_length() const;
    void rest_selected(std::int64_t index);
    void rest_start();
    // Treasures' camp menu also offers Fix and Crown (camp.pas, CampMainMenu).
    void rest_fix();
    void rest_crown();
    void rest_heal();
    void rest_recover();
    void rest_use();
    std::optional<godot::String>
    use_outside_combat(opengold::MemberId user, opengold::MemberId patient, const godot::String &id,
                       const godot::String &action_text, const godot::String &target_text);
    void confirm_healthy_cure(std::int64_t user, std::int64_t patient, bool from_rest);
    void cast_menu();
    void refresh_cast();
    void cast_action_selected(std::int64_t index);
    void cast_use();
    [[nodiscard]] godot::String charged_item_name(std::uint64_t item) const;
    [[nodiscard]] godot::String read_item_spell(std::uint64_t item, const std::string &action,
                                                opengold::MemberId patient,
                                                const godot::String &spell);
    // The scroll dialog (rolf_tour_scroll_dialog.cpp): the inventory's Use on
    // a scroll offers a Cast and a Write to Spellbook for the spell chosen.
    void setup_scroll_dialog();
    void show_scroll_dialog(std::uint64_t item);
    [[nodiscard]] const opengold::CampaignParty::ScrollUse &selected_scroll_use() const;
    void scroll_spell_selected(std::int64_t index);
    void scroll_cast();
    // Reads the spell as `cast` does, after asking whom to cast it on when it
    // needs a target.
    void cast_scroll_action(const opengold::rules::CampAction &cast);
    void open_scroll_cast_menu();
    void scroll_cast_chosen(std::int64_t id);
    void read_scroll_spell(const opengold::rules::CampAction &cast, opengold::MemberId patient);
    void scroll_write();
    // Closes the dialog on a used scroll and tells the result in the inventory.
    void finish_scroll_use(const godot::String &result);
    void close_scroll_dialog();
    void scroll_dialog_input(const godot::Ref<godot::InputEvent> &event);
    // The scroll the dialog is open on, and what Use offers for each of its
    // spells.
    std::uint64_t scroll_dialog_item_{};
    std::vector<opengold::CampaignParty::ScrollUse> scroll_uses_;
    // The cast the dialog's menu lists targets for; none while the menu lists
    // the ways a spell is cast.
    std::optional<opengold::rules::CampAction> scroll_cast_needing_target_;
    godot::ObjectID scroll_dialog_opener_;
    bool refresh_rest_use(const std::vector<opengold::MemberRestInfo> &infos, bool spending);
    // Teleport's cheapest offer becomes one entry for each place the party has
    // been (TELEPORT-1), its id followed by "@" and the map; its other slots'
    // offers go.
    void expand_teleport(std::vector<opengold::rules::CampAction> &actions,
                         std::vector<godot::String> &labels) const;
    void refresh_rest_spells();
    void rest_spell_toggled(bool selected, const godot::String &group, const godot::String &option);
    void rest_spell_replaced(std::int64_t index);
    void rest_spell_apply();
    void rest_spell_keep();
    void rest_spell_input(const godot::Ref<godot::InputEvent> &event);
    opengold::MemberId rest_spell_member_{};
    opengold::rules::SpellChoices rest_spell_choice_;
    void refresh_rest_training();
    [[nodiscard]] std::vector<opengold::rules::TrainingReplacementOptions>
    rest_training_choices(opengold::MemberId id) const;
    void rest_training_toggled(bool selected, const godot::String &option);
    void rest_training_apply();
    void rest_training_keep();
    void rest_training_input(const godot::Ref<godot::InputEvent> &event);
    opengold::MemberId rest_training_member_{};
    opengold::RestTicket rest_training_ticket_{};
    std::vector<std::string> rest_training_choice_;
    void rest_finish();
    void rest_save();
    void rest_input(const godot::Ref<godot::InputEvent> &event);
    opengold::MemberId rest_member_{};
    godot::String rest_result_;
    bool rest_save_open_{};
    // show_note's note, kept over the movement hint while its seconds last.
    godot::String note_;
    double note_seconds_{};
    // The event whose camp offer the camp dialog last answered, and the one
    // that last opened Treasures' camp menu.
    unsigned camp_offer_run_{}, camp_menu_run_{}, inn_offer_run_{};
    // The Menu button asks the host for the in-game menu.
    void request_menu();
    void inventory();
    [[nodiscard]] opengold::MemberId inventory_holder() const;
    void refresh_inventory();
    void set_inventory_status(const godot::String &message);
    void inventory_selected(std::int64_t index);
    void inventory_input(const godot::Ref<godot::InputEvent> &event);
    void inventory_strategy_selected(std::int64_t index);
    void equip_item(bool equip, bool swap);
    void change_inventory_set(std::int64_t slot, bool save_set);
    void change_stack(bool halve, std::int64_t candidate, std::int64_t retained);
    void split_inventory_stack(std::int64_t candidate, std::int64_t retained);
    void open_trade_menu();
    void trade_popup_input(const godot::Ref<godot::InputEvent> &event);
    void trade_recipient_clicked(std::int64_t row, godot::Vector2 position, std::int64_t button);
    void trade_recipient_chosen(std::int64_t row);
    void trade_item_to(std::int64_t slot);

    // The row selected in the inventory list with a copy of its item: a
    // copy, as equipping, selling or dropping can replace the inventory.
    // Throws when no row, or none of an item, is selected.
    struct InventoryPick
    {
        std::int32_t row{};
        opengold::InventoryItem item;
    };

    [[nodiscard]] std::uint64_t inventory_id_at(std::int64_t row) const;
    void select_inventory_id(std::uint64_t item);
    [[nodiscard]] InventoryPick picked_inventory_item() const;
    [[nodiscard]] std::uint64_t selected_inventory_item() const;
    void identify_item();
    void give_up_item(bool sell);
    void undo_shop_sale();
    // The prices a sale is judged by: the shop the party is in and the town's (SELL-1).
    [[nodiscard]] opengold::SaleMarket sale_market() const;
    void cast_identify();
    void use_inventory_item();
    void check_identification_spells();
    // A click on a party row chooses the member services go to.
    void party_selected(std::int64_t index);
    void reorder_party_member(std::int64_t source, std::int64_t destination);
    // A double click also opens the member's sheet, as do Enter and Space on
    // the selected member's row and V while exploring.
    void open_member_sheet(std::int64_t index);
    void open_selected_member_sheet();
    // A party row has the keyboard's focus, which Enter then acts on.
    [[nodiscard]] bool member_row_has_keyboard_focus() const;
    // The party list's Make leader: the selected member leads the party.
    void open_member_inventory(std::int64_t slot);
    // A shop or a treasure is showing, which lays the screen out for its list.
    [[nodiscard]] bool shop_layout() const;
    void show_party_rows();
    void level_up_requested(int slot);
    // Closes the town's own sheet; the control that opened it gets the
    // keyboard back.
    void close_sheet();
    void open_member_spells();
    godot::String store_member_spell_plan(const godot::PackedStringArray &ids, std::int64_t member);
    void open_sheet_inventory();
    void make_sheet_leader();
    // Escape on the town's own sheet closes it.
    void member_sheet_input(const godot::Ref<godot::InputEvent> &event);
    // What had keyboard focus when the town's own sheet opened.
    godot::ObjectID sheet_opener_;
    opengold::MemberId sheet_member_{};
    void leave_shop();
    void leave_temple();
    // In a shop that appraises (Gateway's): the appraisal menu opens.
    void appraise_at_shop();
    // At a treasure: the selected member takes the pile's `item` (-1: none
    // highlighted).
    void take_treasure(std::int64_t item);
    void take_all_treasure();
    void finish_treasure_search();
    void show_loot_items(bool retain_selection);
    // At a treasure: the selected member casts its Detect Magic, which marks
    // the pile's magic items.
    void detect_treasure_magic();
    void movement(opengold::por::ExplorationCommand command);
    godot::Ref<godot::Texture2D> npc_portrait(std::string_view file);
    void check_run();
    void check_town();
    void check_recovery();
    void check_walk_to(unsigned x, unsigned y);
    void capture_frame(const godot::String &name);
};
#endif
