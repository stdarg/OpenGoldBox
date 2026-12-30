#include "godot_nodes.h"
#include "application_settings.h"
#include "game_lifecycle.h"
#include "localization.h"
#include "game_resources.h"
#include "shop_data_files.h"
#include "game_companions.h"
#include "game_encounters.h"
#include "game_monsters.h"
#include "game_wall_art.h"
#include "character_creation_view.h"
#include "ship_combat_view.h"
#include "character_pool_dialog.h"
#include "town_sheet_dialog.h"
#include "rolf_tour_view.h"
#include "combat_view.h"
#include "save_slots.h"
#include "game_folder_questions.h"
#include "opengold/campaign_save.h"
#include "opengold/save_file.h"
#include "opengold/campaign_session.h"
#include "opengold/diagnostic_log.h"
#include "opengold/ua_session.h"
#include "game_rules.h"
#include "godot_path.h"
#include "guarded_handlers.h"
#include "scoped_flag.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <chrono>
using namespace godot;
using namespace opengold;
using presentation::required_node;

namespace
{
std::filesystem::path game_directory(const settings::Settings &settings, GoldBoxGame game)
{
    return presentation::path_from_godot(settings.game_folder(game));
}

// The campaign as a save of the game being played records it, with that
// game's files.
std::string encoded_campaign(const settings::Settings &settings, const CampaignParty &party,
                             const RolfTourView *town)
{
    const auto game = settings.chosen_game();
    auto design = town ? town->saved_design() : std::nullopt;
    // A party made for a design and not yet exploring is saved at its start.
    if (!design && game == GoldBoxGame::unlimited_adventures)
    {
        const auto folder = settings.design_folder();
        design = DesignSave{folder.utf8().get_data(),
                            opengold::ua::UaSession::start(
                                opengold::ua::DesignFiles(game_directory(settings, game),
                                                          presentation::path_from_godot(folder)))
                                .saved_state()};
    }
    return encode_campaign(party, town ? town->saved_session() : nullptr,
                           campaign_asset_identity(game_directory(settings, game)), game,
                           design ? &*design : nullptr);
}

// Plays a save's game while the save loads: a load that fails goes back to the
// game being played, however it ends (Effective C++ Item 13).
class SavedGameChoice
{
  public:
    SavedGameChoice(settings::Settings &settings, GoldBoxGame game)
        : settings_(settings), playing_(settings.chosen_game())
    {
        settings_.choose_game(game);
    }

    // A design's save plays its own design: its folder is chosen too, and
    // goes back with the game on a failed load.
    SavedGameChoice(settings::Settings &settings, GoldBoxGame game, const String &design)
        : SavedGameChoice(settings, game)
    {
        if (!design.is_empty() && design != settings_.design_folder())
        {
            design_ = settings_.design_folder();
            settings_.save_design_folder(design);
        }
    }

    SavedGameChoice(const SavedGameChoice &) = delete;
    SavedGameChoice(SavedGameChoice &&) = delete;
    SavedGameChoice &operator=(const SavedGameChoice &) = delete;
    SavedGameChoice &operator=(SavedGameChoice &&) = delete;

    ~SavedGameChoice()
    {
        if (!kept_)
        {
            settings_.choose_game(playing_);
            if (design_)
            {
                settings_.save_design_folder(*design_);
            }
        }
    }

    void keep() noexcept
    {
        kept_ = true;
    }

  private:
    settings::Settings &settings_;
    GoldBoxGame playing_;
    std::optional<String> design_;
    bool kept_{};
};
} // namespace

void CharacterCreationView::setup_saves()
{
    const auto args = OS::get_singleton()->get_cmdline_user_args();
    save_read_check_ = args.has("--save-check-read");
    fixed_seed_ = args.has("--fixed-seed");
    auto dialog = presentation::make_node<SaveSlots>();
    dialog->set_name("SaveSlots");
    dialog->connect_host(
        [this](const auto &p)
        {
            if (settings::exit_only_save())
            {
                throw std::runtime_error(N_("Exit-Only Save is enabled."));
            }
            save_campaign(p);
        },
        [this](const auto &p)
        {
            load_campaign(p);
        });
    presentation::attach_child(*this, std::move(dialog));
    presentation::attach_child(
        *this, presentation::instantiate_scene("res://scenes/dialog_layouts/QuickLoad.tscn"));
    auto &quick_load = required_node<Window>(*this, "QuickLoad");
    quick_load.set_title(i18n::text(N_("Quick load")));
    required_node<Label>(quick_load, "Body")
        .set_text(i18n::text(
            N_("Load the quick save? Any unsaved campaign progress will be discarded.")));
    required_node<Button>(quick_load, "Load").set_text(i18n::text(N_("Confirm load")));
    required_node<Button>(quick_load, "Load")
        .connect("pressed",
                 presentation::guarded(this, &CharacterCreationView::confirm_quick_load));
    required_node<Button>(quick_load, "Cancel").set_text(i18n::text(N_("Cancel")));
    required_node<Button>(quick_load, "Cancel")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::cancel_quick_load));
    quick_load.connect("close_requested",
                       presentation::guarded(this, &CharacterCreationView::cancel_quick_load));
    for (bool saving : {true, false})
    {
        auto &button = required_node<Button>(*this, saving ? "PartyPanel/Save" : "PartyPanel/Load");
        button.set_text(i18n::text(saving ? N_("Save game") : N_("Load game")));
        button.connect(
            "pressed",
            presentation::guarded(this, &CharacterCreationView::open_saves).bind(saving));
    }
}

void CharacterCreationView::open_saves(bool saving)
{
    if (saving && settings::exit_only_save())
    {
        show_note(i18n::text(N_("Exit-Only Save is enabled.")));
        return;
    }
    // The roster can save a new campaign before its first member is created.
    if (!(saving ? can_save_campaign(false) : may_load()))
    {
        return;
    }
    required_node<SaveSlots>(*this, "SaveSlots").open(saving);
}

void CharacterCreationView::connect_exploration(RolfTourView &town)
{
    auto *sheet = &required_node<TownSheetDialog>(*this, "TownSheet");
    town.connect("party_member_selected",
                 presentation::guarded(sheet, &TownSheetDialog::show_member));
    town.connect("level_up_requested",
                 presentation::guarded(this, &CharacterCreationView::open_advancement));
    town.connect("reincarnation_requested",
                 presentation::guarded(this, &CharacterCreationView::open_reincarnation));
    town.connect("save_requested", presentation::guarded(this, &CharacterCreationView::open_saves));
    town.connect("game_shown", presentation::guarded(this, &CharacterCreationView::bank_winners));
    town.connect("menu_requested",
                 presentation::guarded(this, &CharacterCreationView::open_game_menu));
    town.connect("options_requested",
                 presentation::guarded(this, &CharacterCreationView::open_game_options));
    town.connect(
        "exploration_refreshed",
        presentation::guarded(this, &CharacterCreationView::refresh_exploration_save_buttons));
    required_node<Button>(town, "%QuickSave")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::quick_save));
    required_node<Button>(town, "%QuickLoad")
        .connect("pressed", presentation::guarded(this, &CharacterCreationView::quick_load));
}

void CharacterCreationView::refresh_exploration_save_buttons()
{
    auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    if (!town || !town->is_visible_in_tree())
    {
        return;
    }
    const auto update = [&](const char *name, const String &blocker)
    {
        auto &button = required_node<Button>(*town, name);
        button.set_disabled(!blocker.is_empty());
        const String previous = button.get_meta("quick_blocker", String());
        if (previous != blocker)
        {
            button.set_tooltip_text(blocker);
            button.set_meta("quick_blocker", blocker);
        }
    };
    update("%QuickSave", quick_save_blocker());
    update("%QuickLoad", quick_load_blocker());
}

String CharacterCreationView::quick_save_blocker() const
{
    if (settings::exit_only_save())
    {
        return i18n::text(N_("Exit-Only Save is enabled."));
    }
    return can_save_campaign() ? String() : i18n::text(N_("The game cannot be saved now."));
}

String CharacterCreationView::quick_load_blocker() const
{
    if (!may_load())
    {
        return i18n::text(N_("The game cannot be loaded now."));
    }
    return std::filesystem::exists(quick_save_file(application_settings(*this).chosen_game()))
               ? String()
               : i18n::text(N_("There is no quick save."));
}

void CharacterCreationView::quick_save()
{
    if (const auto blocker = quick_save_blocker(); !blocker.is_empty())
    {
        show_note(blocker);
        return;
    }
    save_campaign(quick_save_file(application_settings(*this).chosen_game()));
    show_note(i18n::text(N_("Quick saved.")));
    refresh_exploration_save_buttons();
}

void CharacterCreationView::quick_load()
{
    if (const auto blocker = quick_load_blocker(); !blocker.is_empty())
    {
        show_note(blocker);
        return;
    }
    auto &dialog = required_node<Window>(*this, "QuickLoad");
    dialog.popup_centered();
    required_node<Button>(dialog, "Load").grab_focus();
}

void CharacterCreationView::confirm_quick_load()
{
    required_node<Window>(*this, "QuickLoad").hide();
    load_campaign(quick_save_file(application_settings(*this).chosen_game()));
}

void CharacterCreationView::cancel_quick_load()
{
    required_node<Window>(*this, "QuickLoad").hide();
}

void CharacterCreationView::show_note(const String &note)
{
    error_ = note;
    refresh_party();
    if (auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
        town && town->is_visible())
    {
        town->show_note(note);
    }
    if (auto *fight = Object::cast_to<CombatView>(get_node_or_null("CampaignCombat"));
        fight && fight->is_visible())
    {
        fight->show_note(note);
    }
}

namespace
{
constexpr std::size_t max_dialogue_history = settings::dialogue_history_sizes_kib.back() * 1024U;

std::filesystem::path dialogue_file(std::filesystem::path save)
{
    save += ".dialogue.txt";
    return save;
}

void write_dialogue_history(const std::filesystem::path &save, const String &transcript)
{
    try
    {
        const auto utf8 = transcript.utf8();
        write_save_file(dialogue_file(save),
                        std::string_view(utf8.get_data(), static_cast<std::size_t>(utf8.length())),
                        max_dialogue_history);
    }
    catch (const std::exception &failure)
    {
        log_diagnostic(LogPriority::warning, "save", failure.what());
    }
}

std::optional<String> read_dialogue_history(const std::filesystem::path &save)
{
    const auto file = dialogue_file(save);
    try
    {
        if (std::filesystem::exists(file))
        {
            const auto transcript = read_save_file(file, max_dialogue_history);
            return String::utf8(transcript.data(), static_cast<std::int64_t>(transcript.size()));
        }
    }
    catch (const std::exception &failure)
    {
        log_diagnostic(LogPriority::warning, "save", failure.what());
    }
    return std::nullopt;
}
} // namespace

void RolfTourView::track_dialogue_save(std::filesystem::path path)
{
    dialogue_save_ = std::move(path);
}

String RolfTourView::dialogue_history() const
{
    return required_node<RichTextLabel>(*this, "%Dialogue").call("history_text");
}

void RolfTourView::restore_dialogue_history(const String &transcript)
{
    required_node<RichTextLabel>(*this, "%Dialogue").call("restore_history", transcript);
}

void RolfTourView::persist_dialogue_history() const
{
    if (!dialogue_save_.empty())
    {
        write_dialogue_history(dialogue_save_, dialogue_history());
    }
}

void CharacterCreationView::save_before_exit()
{
    if (!settings::exit_only_save() || !campaign_ || !campaign_->selected())
    {
        return;
    }
    if (!can_save_campaign())
    {
        throw std::runtime_error(N_("The game cannot be saved now."));
    }
    save_campaign(exit_save_file(application_settings(*this).chosen_game()));
}

void CharacterCreationView::refresh_autosave_settings()
{
    const auto current = settings::autosave_settings();
    const bool blocked = settings::exit_only_save();
    if (current != autosave_ || blocked != autosave_blocked_)
    {
        autosave_ = current;
        autosave_blocked_ = blocked;
        autosave_elapsed_ = 0;
        last_autosave_map_.reset();
    }
}

void CharacterCreationView::update_autosave(double delta)
{
    if (autosave_blocked_ || (!autosave_.map_changes && !autosave_.timed))
    {
        return;
    }
    const auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    const auto map = town ? town->autosave_map() : std::nullopt;
    if (!map || !can_save_campaign())
    {
        return;
    }
    const bool changed_maps = last_autosave_map_ && map != last_autosave_map_;
    last_autosave_map_ = map;
    if (autosave_.timed)
    {
        autosave_elapsed_ += delta;
    }
    const bool interval_elapsed =
        autosave_.timed && autosave_elapsed_ >= autosave_.interval_minutes * 60.0;
    if (!(autosave_.map_changes && changed_maps) && !interval_elapsed)
    {
        return;
    }
    // The two triggers can fire on the same frame. A single saved state meets both.
    if (interval_elapsed)
    {
        autosave_elapsed_ = 0;
    }
    try
    {
        save_campaign(autosave_file(application_settings(*this).chosen_game()), false);
    }
    catch (const std::exception &failure)
    {
        log_diagnostic(LogPriority::warning, "save", failure.what());
        show_note(
            i18n::format(N_("Autosave failed: {error}"), {{"error", i18n::text(failure.what())}}));
    }
}

void CharacterCreationView::save_campaign(const std::filesystem::path &path, bool announce)
{
    if (campaign_defeated_)
    {
        throw std::runtime_error("Load a saved game after defeat");
    }
    auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    write_campaign_file(path, encoded_campaign(application_settings(*this), *campaign_, town));
    if (town)
    {
        town->track_dialogue_save(path);
        town->persist_dialogue_history();
    }
    else if (std::filesystem::exists(dialogue_file(path)))
    {
        write_dialogue_history(path, String());
    }
    if (announce)
    {
        error_ = i18n::text("Campaign saved.");
        refresh_party();
    }
}

void CharacterCreationView::bank_winners(bool game_won)
{
    const auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    // Banking the winners never stops the game: a failure is logged.
    try
    {
        winner_capture_.bank(
            game_won, can_save_campaign(), campaign_->state(),
            {[&]
             {
                 return encoded_campaign(application_settings(*this), *campaign_, nullptr);
             },
             [&]
             {
                 return encoded_campaign(application_settings(*this), *campaign_, town);
             }},
            [&](std::string_view bytes)
            {
                write_campaign_file(winning_party_file(application_settings(*this).chosen_game()),
                                    bytes);
            });
    }
    catch (const std::exception &e)
    {
        log_diagnostic(LogPriority::warning, "save", e.what());
    }
}

// The game in progress, saved in memory and loaded again: loading builds its
// session from the new art in use now.
void CharacterCreationView::reload_in_memory()
{
    const auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    load_campaign_bytes(encoded_campaign(application_settings(*this), *campaign_, town));
}

void CharacterCreationView::load_campaign(const std::filesystem::path &path)
{
    const auto bytes = read_campaign_file(path);
    // Another game's save plays from that game's folder: one the search found,
    // or none, is asked about first, as at startup (the user's decision,
    // 2026-11-20).
    const auto game = saved_campaign_rules(bytes).game;
    if (game != application_settings(*this).chosen_game() &&
        !GameFolderQuestions::folder_chosen(application_settings(*this), game))
    {
        save_awaiting_folders_ = path;
        // Once the load screen has closed: both windows are exclusive.
        presentation::guarded(this, &CharacterCreationView::ask_save_folders).call_deferred();
        return;
    }
    load_campaign_bytes(bytes, path);
}

// The save's game's folders, from the questions startup asks; closing them
// goes back to the load screen.
void CharacterCreationView::ask_save_folders()
{
    const auto game = saved_campaign_rules(read_campaign_file(save_awaiting_folders_)).game;
    required_node<GameFolderQuestions>(*this, "FolderQuestions")
        .ask(
            {game},
            [this]
            {
                presentation::run_guarded(*this,
                                          [this]
                                          {
                                              load_campaign(save_awaiting_folders_);
                                          });
                restore_defeat_dialog();
            },
            [this]
            {
                open_saves(false);
            });
}

void CharacterCreationView::load_campaign_bytes(const std::string &bytes,
                                                const std::filesystem::path &path)
{
    if (!may_load())
    {
        throw std::runtime_error(campaign_->in_combat()
                                     ? "Finish combat before loading"
                                     : "Finish the current event before loading");
    }
    auto *town = Object::cast_to<RolfTourView>(get_node_or_null("CampaignTown"));
    // A save starts its own game, whichever game is being played.
    const auto rules = saved_campaign_rules(bytes);
    const auto game = rules.game;
    const bool other_game = game != application_settings(*this).chosen_game();
    // A design's save needs its design's folder, which may be gone.
    const auto design_folder = String::utf8(rules.design_folder.c_str());
    if (game == GoldBoxGame::unlimited_adventures &&
        !settings::validate_design_folder(design_folder).usable)
    {
        throw std::runtime_error(i18n::format(N_("This save's design is no longer at {folder}."),
                                              {{"folder", design_folder}})
                                     .utf8()
                                     .get_data());
    }
    const auto directory = game_directory(application_settings(*this), game);
    SavedGameChoice choice(application_settings(*this), game, design_folder);
    const auto &new_wall_art = game_wall_art(game);
    const auto monsters = game_monsters(game);
    // The save's own rules, which may not be the current game's.
    auto [replacement, saved] = load_campaign_under_its_rules(
        bytes, game_rules_files(application_settings(*this)), campaign_asset_identity(directory),
        [&]
        {
            return opengold::load_campaign(
                directory, game,
                game == GoldBoxGame::pool_of_radiance
                    ? CampaignData{&game_encounters(), &new_wall_art, monsters}
                    : CampaignData{});
        });
    // The design where the save left it, built before anything changes.
    std::unique_ptr<ExplorationSession> design;
    if (saved.design)
    {
        design = std::make_unique<opengold::ua::UaSession>(opengold::ua::UaSession::resume(
            opengold::ua::DesignFiles(directory, presentation::path_from_godot(design_folder)),
            saved.design->state));
    }
    // A game saved already won is not won again by being shown.
    const bool won_already =
        (saved.town && saved.town->snapshot().game_won) || (design && design->snapshot().game_won);
    // The restart check compares what it loads with the file, dice and all, and
    // --fixed-seed repeats the same rolls, so a check's fight goes the same way.
    if (!save_read_check_ && !fixed_seed_)
    {
        const auto microseconds = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::system_clock::now().time_since_epoch());
        reseed_after_load(saved, settings::difficulty(),
                          static_cast<std::uint64_t>(microseconds.count()));
    }
    replacement->restore(std::move(saved.party));
    // The loaded party's rules take the Options screen's setting.
    replacement->forget_spells_past_worn_slots(settings::ring_spells_forgotten(game));
    replacement->gifts_raise_npc_morale(settings::gifts_to_npcs(game));
    for (const auto &m : replacement->state().roster)
    {
        art_->validate(m.character.appearance());
        (void)replacement->profile(m.id);
    }
    std::optional<PortraitCatalog> next_portraits;
    if (other_game)
    {
        next_portraits.emplace(PortraitCatalog::load(application_settings(*this)));
    }
    std::optional<String> dialogue;
    if (path.empty())
    {
        // The in-memory art reload has no save to read back from.
        if (town)
        {
            dialogue = town->dialogue_history();
        }
    }
    else
    {
        if (town)
        {
            town->persist_dialogue_history();
        }
        dialogue = read_dialogue_history(path);
    }
    // Another game's exploration screen is not this one's: the save's game
    // opens its own.
    if (other_game && town)
    {
        presentation::detach_child(*this, *town).reset();
        town = nullptr;
    }
    presentation::NodeOwner<Node> owned;
    if ((saved.town || design) && !town)
    {
        owned = presentation::instantiate_scene("res://scenes/rolf_tour.tscn");
        town = Object::cast_to<RolfTourView>(owned.get());
        if (!town)
        {
            throw std::runtime_error("Invalid town scene");
        }
        town->set_name("CampaignTown");
        town->hide();
        town->campaign_party(replacement, RolfTourView::Entry::saved_campaign);
        connect_exploration(*town);
        presentation::attach_child(*this, std::move(owned));
    }
    // All decoding, resource loading and character validation completed above.
    end_reincarnation();
    // A game under other rules, or of another game, makes its characters
    // under its own.
    if (other_game || game_rules_of(*replacement) != game_rules_of(*campaign_))
    {
        creator_ = std::make_unique<CharacterCreator>(
            replacement->character_rules(),
            static_cast<std::uint64_t>(
                std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    }
    campaign_ = std::move(replacement);
    autosave_elapsed_ = 0;
    last_autosave_map_.reset();
    winner_capture_ = opengold::WinnerCapture(won_already);
    choice.keep();
    if (next_portraits)
    {
        fill_portrait_filters(std::move(*next_portraits));
        required_node<Control>(*this, "PortraitScroll/PortraitSheet").call("clear_thumbnails");
        required_node<TownSheetDialog>(*this, "TownSheet").forget_portraits();
    }
    campaign_defeated_ = false;
    required_node<Window>(*this, "Defeat").hide();
    if (auto *fight = Object::cast_to<CombatView>(get_node_or_null("CampaignCombat")))
    {
        presentation::detach_child(*this, *fight).reset();
    }
    if (auto *ship_fight = Object::cast_to<ShipCombatView>(get_node_or_null("CampaignShipCombat")))
    {
        presentation::detach_child(*this, *ship_fight).reset();
    }
    if (saved.town)
    {
        town->restore_campaign(campaign_, std::move(*saved.town));
        town->hide();
        town->set_process(false);
        town->set_process_input(false);
    }
    else if (design)
    {
        town->restore_design(campaign_, std::move(design));
        town->hide();
        town->set_process(false);
        town->set_process_input(false);
    }
    else if (town)
    {
        presentation::detach_child(*this, *town).reset();
        town = nullptr;
    }
    if (town)
    {
        if (!path.empty())
        {
            town->track_dialogue_save(path);
        }
        if (dialogue)
        {
            town->restore_dialogue_history(*dialogue);
        }
    }
    required_node<CharacterPoolDialog>(*this, "PoolModal").mark_added(*campaign_);
    completed_.reset();
    added_to_party_ = false;
    // The finished character went with the old campaign's sheet: the
    // character is edited again, to finish for the loaded party.
    if (creator_->step() == opengold::CreationStep::sheet)
    {
        creator_->back();
    }
    roster_index_ = 0;
    party_open_ = true;
    loaded_campaign_ = true;
    required_node<Button>(*this, "ReturnParty").hide();
    required_node<Control>(*this, "PartyPanel").show();
    error_ = i18n::text("Campaign loaded.");
    refresh_party();
    party_layout();
}

void RolfTourView::restore_campaign(std::shared_ptr<CampaignParty> party,
                                    por::RolfTourSession session)
{
    loot_search_.reset();
    treasure_notice_ = String();
    treasure_leave_warned_ = false;
    rest_result_ = String();
    rest_member_ = 0;
    // Keeps the Rest dialog from popping up while the restored party is shown,
    // and is cleared however this ends (Effective C++ Item 13).
    const presentation::ScopedFlag restoring(rest_save_open_);
    required_node<Window>(*this, "RestDialog").hide();
    session.attach_restored_party(party);
    campaign_ = std::move(party);
    session_ = std::make_unique<DaxExplorationSession>(std::move(session));
    forget_monster_picture();
    auto &campaign = dax_session();
    apply_session_settings(campaign);
    apply_step_times();
    // OpenGoldBox's shops and companions are Pool of Radiance's, as a new
    // campaign's are.
    if (application_settings(*this).chosen_game() == GoldBoxGame::pool_of_radiance)
    {
        use_shop_data(application_settings(*this), campaign);
        campaign.companion_rules(campaign_->character_rules(), game_companions());
    }
    show_restored_session();
}

void RolfTourView::show_restored_session()
{
    required_node<RichTextLabel>(*this, "%Dialogue").call("reset_history");
    displayed_ticket_ = 0;
    shown_revision_ = 0;
    rendered_pose_.reset();
    rendered_sprite_id_ = 999;
    rendered_picture_revision_ = 0;
    played_footsteps_ = session_->snapshot().footsteps;
    played_thunder_ = session_->snapshot().thunder;
    played_script_sounds_ = session_->snapshot().script_sounds;
    refresh();
}

std::optional<DesignSave> RolfTourView::saved_design() const
{
    const auto *design = played_design();
    if (!design)
    {
        return std::nullopt;
    }
    return DesignSave{design->files().design().string(), design->saved_state()};
}

void RolfTourView::restore_design(std::shared_ptr<CampaignParty> party,
                                  std::unique_ptr<ExplorationSession> design)
{
    rest_result_ = String();
    rest_member_ = 0;
    const presentation::ScopedFlag restoring(rest_save_open_);
    required_node<Window>(*this, "RestDialog").hide();
    design->campaign_party(party);
    campaign_ = std::move(party);
    session_ = std::move(design);
    apply_design_difficulty();
    apply_step_times();
    forget_monster_picture();
    show_restored_session();
}

void RolfTourView::show_note(const String &note)
{
    note_ = note;
    note_seconds_ = 3.0;
    required_node<Label>(*this, "%Movement").set_text(note);
}

void RolfTourView::request_save(bool saving)
{
    if (embedded_party_ && session_ && (saving ? can_save() : can_leave()))
    {
        emit_signal("save_requested", saving);
    }
}

void CharacterCreationView::save_checkpoint_check(const std::string &name)
{
    auto directory = presentation::path_from_godot(
        ProjectSettings::get_singleton()->globalize_path("user://checks/save-check"));
    save_campaign(directory / (name + ".ogs"));
    error_ = "";
    if (name == "final")
    {
        open_saves(true);
        auto *dialog = &required_node<SaveSlots>(*this, "SaveSlots");
        required_node<LineEdit>(*dialog, "Name").set_text(i18n::text(N_("Restart test")));
        required_node<Button>(*dialog, "Action").emit_signal("pressed");
        if (dialog->is_visible())
        {
            required_node<Button>(*dialog, "Action").emit_signal("pressed");
        }
        if (dialog->is_visible())
        {
            throw std::runtime_error("Save slot UI did not complete its write");
        }
        error_ = "";
    }
    UtilityFunctions::print("Saved restart case: ", String::utf8(name.c_str()));
}

void CharacterCreationView::load_checkpoint_check()
{
    auto directory = presentation::path_from_godot(
        ProjectSettings::get_singleton()->globalize_path("user://checks/save-check"));
    for (const char *name :
         {"advancement", "interrupted-rest", "cancelled-service", "temple-payment", "inn-rest",
          "rejected-service", "denied-rest", "short-rest-spending", "final"})
    {
        auto path = directory / (std::string(name) + ".ogs");
        load_campaign(path);
        if (required_node<Button>(*this, "PartyPanel/ActionRow2/Explore").get_text() !=
            i18n::text(N_("Resume Adventuring")))
        {
            throw std::runtime_error("The loaded roster must offer Resume Adventuring");
        }
        auto *town = &required_node<RolfTourView>(*this, "CampaignTown");
        const auto before = encoded_campaign(application_settings(*this), *campaign_, town);
        if (before != read_campaign_file(path))
        {
            throw std::runtime_error(std::string("State changed across process restart: ") + name);
        }
        if (std::string_view(name) != "short-rest-spending")
        {
            campaign_->award_experience(300, "check:bandit:v1");
        }
        if (encoded_campaign(application_settings(*this), *campaign_, town) != before)
        {
            throw std::runtime_error("Reward duplicated after restart");
        }
        if (std::string_view(name) == "inn-rest" || std::string_view(name) == "denied-rest")
        {
            if (campaign_->rest())
            {
                throw std::runtime_error("Rest timer reset after restart");
            }
        }
        auto corrupt = before;
        corrupt.back() ^= 1;
        auto broken = directory / "corrupt.ogs";
        write_campaign_file(broken, corrupt);
        bool rejected = false;
        try
        {
            load_campaign(broken);
        }
        catch (const std::exception &)
        {
            rejected = true;
        }
        if (!rejected || encoded_campaign(application_settings(*this), *campaign_, town) != before)
        {
            throw std::runtime_error("Rejected load changed live campaign");
        }
        if (std::string_view(name) == "short-rest-spending")
        {
            town->show();
            town->resume_party();
            auto *rest = &required_node<Window>(*town, "RestDialog");
            if (!rest->is_visible() || !campaign_->state().short_rest)
            {
                throw std::runtime_error("Reload did not reopen pending rest controls");
            }
            required_node<Button>(*rest, "Save").emit_signal("pressed");
            if (!required_node<SaveSlots>(*this, "SaveSlots").is_visible() || rest->is_visible())
            {
                throw std::runtime_error("Rest save did not use existing save dialog");
            }
            required_node<Button>(required_node<SaveSlots>(*this, "SaveSlots"), "Cancel")
                .emit_signal("pressed");
            required_node<Button>(*town, "%Camp").emit_signal("pressed");
            required_node<Button>(*rest, "Heal").emit_signal("pressed");
            if (encoded_campaign(application_settings(*this), *campaign_, town) == before)
            {
                throw std::runtime_error("Reloaded rest could not heal with its Hit Dice");
            }
            required_node<Button>(*rest, "Finish").emit_signal("pressed");
            town->hide();
        }
        UtilityFunctions::print("Restored restart case: ", name);
    }
    open_saves(false);
    auto *dialog = &required_node<SaveSlots>(*this, "SaveSlots");
    auto *slots = &required_node<ItemList>(*dialog, "Slots");
    int index = -1;
    for (int i = 0; i < slots->get_item_count(); ++i)
    {
        if (slots->get_item_text(i) == "Restart test")
        {
            index = i;
        }
    }
    if (index < 0)
    {
        throw std::runtime_error("Named UI save missing after restart");
    }
    slots->select(index);
    slots->emit_signal("item_selected", index);
    auto original = campaign_;
    required_node<Button>(*dialog, "Action").emit_signal("pressed");
    if (campaign_ != original || !dialog->is_visible())
    {
        throw std::runtime_error("Load failed to wait for confirmation");
    }
    required_node<Button>(*dialog, "Action").emit_signal("pressed");
    if (dialog->is_visible() || campaign_ == original)
    {
        throw std::runtime_error("Confirmed UI load failed");
    }
    UtilityFunctions::print(
        "Godot campaign restart check passed: nine complete states, reward claims, rest timers, rejected-load rollback and named-slot controls.");
    if (capture_)
    {
        open_saves(false);
        slots->select(index);
        slots->emit_signal("item_selected", index);
        required_node<Button>(*dialog, "Action").emit_signal("pressed");
        save_capture_frames_ = 1;
    }
    else
    {
        get_tree()->quit(0);
    }
}

void CharacterCreationView::capture_save_ui()
{
    if (++save_capture_frames_ == 4)
    {
        auto *dialog = &required_node<SaveSlots>(*this, "SaveSlots");
        const auto image = dialog->get_texture()->get_image();
        if (image.is_null() || image->save_png(ProjectSettings::get_singleton()->globalize_path(
                                   "user://checks/campaign-load-dialog.png")) != OK)
        {
            throw std::runtime_error("Cannot capture save dialog");
        }
        dialog->hide();
    }
    if (save_capture_frames_ == 8)
    {
        capture("campaign-party.png");
        party_action(PartyAction::explore);
    }
    if (save_capture_frames_ == 12)
    {
        capture("campaign-town.png");
        save_capture_frames_ = 0;
        get_tree()->quit(0);
    }
}
