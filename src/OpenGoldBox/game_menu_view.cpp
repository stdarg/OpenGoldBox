#include "game_menu_view.h"
#include <utility>
#include "application_settings.h"
#include "display_units.h"
#include "game_lifecycle.h"
#include "godot_nodes.h"
#include "godot_keys.h"
#include "godot_text.h"
#include "guarded_handlers.h"
#include "localization.h"
#include "monster_ability_options.h"
#include "opengold/difficulty.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/h_slider.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <algorithm>
#include <array>
#include <chrono>

using namespace godot;
using presentation::required_node;

namespace
{
constexpr std::int64_t first_game_tab = 4;

// Each volume's slider, by settings::SoundKind.
constexpr std::array<const char *, 2> volume_sliders{"Options/Interface/Page/Volume/SoundEffects",
                                                     "Options/Interface/Page/Volume/Music"};
constexpr std::array<settings::SoundKind, 2> volume_kinds{settings::SoundKind::effects,
                                                          settings::SoundKind::music};

// The Options rows of the party's area spell limits, in
// GameMenuView::PartySpellLimit's order.
constexpr std::array<const char *, 5> party_spell_rows{"DeathLimit", "HurtShare", "HurtChance",
                                                       "FightEndChance", "PartyWeight"};

// Where a time setting stands among its row's choices; the settings only
// return one of them.
template <std::size_t Count>
int choice_index(const std::array<int, Count> &choices, std::chrono::seconds time)
{
    const auto found = std::find(choices.begin(), choices.end(), static_cast<int>(time.count()));
    return static_cast<int>(found - choices.begin());
}
} // namespace

void GameMenuView::_bind_methods()
{
    ADD_SIGNAL(MethodInfo("save_requested", PropertyInfo(Variant::BOOL, "saving")));
    ADD_SIGNAL(MethodInfo("quick_save_requested"));
    ADD_SIGNAL(MethodInfo("quick_load_requested"));
    ADD_SIGNAL(MethodInfo("main_menu_requested"));
    ADD_SIGNAL(MethodInfo("closed"));
    // The 3D view art or the Combat art setting changed (#274).
    // Another new art folder was chosen and kept.
    ADD_SIGNAL(MethodInfo("new_art_changed"));
    // The sound effects or music volume changed.
    ADD_SIGNAL(MethodInfo("volume_changed"));
    ADD_SIGNAL(MethodInfo("units_changed"));
    ADD_SIGNAL(MethodInfo("adventure_clock_changed"));
    ADD_SIGNAL(MethodInfo("dialogue_history_size_changed"));
}

void GameMenuView::_ready()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  connect_controls();
                              });
}

void GameMenuView::connect_controls()
{
    i18n::prepare_ui(*this);
    required_node<Button>(*this, "Menu/Resume")
        .connect("pressed", presentation::guarded(this, &GameMenuView::close));
    for (bool saving : {true, false})
    {
        required_node<Button>(*this, saving ? "Menu/Save" : "Menu/Load")
            .connect("pressed", presentation::guarded(this, &GameMenuView::menu_save).bind(saving));
        required_node<Button>(*this, saving ? "Menu/QuickSave" : "Menu/QuickLoad")
            .connect("pressed",
                     presentation::guarded(this, &GameMenuView::menu_quick).bind(saving));
    }
    required_node<Button>(*this, "Menu/Options")
        .connect("pressed", presentation::guarded(this, &GameMenuView::open_options));
    required_node<Button>(*this, "Menu/MainMenu")
        .connect("pressed", presentation::guarded(this, &GameMenuView::exit_to_main_menu));
    required_node<Button>(*this, "Menu/Desktop")
        .connect("pressed", presentation::guarded(this, &GameMenuView::exit_to_desktop));
    required_node<Button>(*this, "Options/Close")
        .connect("pressed", presentation::guarded(this, &GameMenuView::close_options));
    required_node<Control>(*this, "AssetPacks")
        .connect("closed", presentation::guarded(this, &GameMenuView::close_asset_packs));
    required_node<Button>(*this, "Options/Interface/Page/Choices/NewArtChoose")
        .connect("pressed", presentation::guarded(this, &GameMenuView::open_asset_packs));
    required_node<Button>(*this, "Options/Gameplay/Defaults")
        .connect("pressed", presentation::guarded(this, &GameMenuView::restore_ability_defaults));
    required_node<Control>(*this, "Options")
        .connect("section_selected", presentation::guarded(this, &GameMenuView::show_section));
    build_options();
}

void GameMenuView::_input(const Ref<InputEvent> &event)
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  respond_to_input(event);
                              });
}

// Escape over Options goes back to the menu; over the menu it closes it.
void GameMenuView::respond_to_input(const Ref<InputEvent> &event)
{
    if (!is_visible() || !presentation::escape_pressed(event))
    {
        return;
    }
    get_viewport()->set_input_as_handled();
    auto &packs = required_node<Control>(*this, "AssetPacks");
    if (packs.is_visible())
    {
        packs.call("back");
    }
    else if (required_node<Control>(*this, "Options").is_visible())
    {
        close_options();
    }
    else
    {
        close();
    }
}

void GameMenuView::open(Allowed allowed)
{
    may_save_ = allowed.save;
    exit_only_save_ = allowed.exit_only_save;
    refresh_save_controls();
    required_node<Button>(*this, "Menu/Load").set_disabled(!allowed.load);
    required_node<Button>(*this, "Menu/QuickLoad").set_disabled(!allowed.load);
    required_node<Button>(*this, "Menu/MainMenu").set_disabled(!allowed.main_menu);
    may_change_art_ = allowed.load;
    srd_rules_ = allowed.srd_rules;
    required_node<Control>(*this, "Options").hide();
    required_node<Control>(*this, "Menu").show();
    show();
    required_node<Button>(*this, "Menu/Resume").grab_focus();
}

void GameMenuView::show_options()
{
    open_options();
    const auto game = application_settings(*this).chosen_game();
    const auto section = first_game_tab + static_cast<std::int64_t>(game);
    show_section(section);
    required_node<Control>(*this, "Options").call("focus_section", section);
}

void GameMenuView::open_options_alone()
{
    options_alone_ = true;
    may_change_art_ = true;
    // Until a campaign is active, show the options for the new-game default.
    srd_rules_ = new_game_rules.set == GameRules::Set::srd;
    required_node<Control>(*this, "Menu").hide();
    show();
    open_options();
}

void GameMenuView::close()
{
    if (!is_visible())
    {
        return;
    }
    hide();
    emit_signal("closed");
}

bool GameMenuView::is_open() const
{
    return is_visible();
}

void GameMenuView::report_failure(const std::exception &failure)
{
    UtilityFunctions::push_error(String::utf8(failure.what()));
}

void GameMenuView::menu_save(bool saving)
{
    close();
    emit_signal("save_requested", saving);
}

void GameMenuView::menu_quick(bool saving)
{
    close();
    emit_signal(saving ? "quick_save_requested" : "quick_load_requested");
}

void GameMenuView::exit_to_main_menu()
{
    close();
    emit_signal("main_menu_requested");
}

void GameMenuView::exit_to_desktop()
{
    get_tree()->get_root()->emit_signal("close_requested");
}

void GameMenuView::refresh_save_controls()
{
    const bool disabled = !may_save_ || exit_only_save_;
    for (const auto *button : {"Menu/Save", "Menu/QuickSave"})
    {
        required_node<Button>(*this, button).set_disabled(disabled);
    }
}

void GameMenuView::refresh_autosave_options()
{
    const auto saved = settings::autosave_settings();
    const bool restricted = exit_only_save_;
    auto &location =
        required_node<Button>(*this, "Options/Gameplay/Scroll/Page/Choices/MapAutosave");
    auto &timed =
        required_node<Button>(*this, "Options/Gameplay/Scroll/Page/Choices/TimedAutosave");
    auto &interval =
        required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/AutosaveInterval");
    location.set_pressed_no_signal(saved.map_changes);
    timed.set_pressed_no_signal(saved.timed);
    location.set_disabled(restricted);
    timed.set_disabled(restricted);
    interval.set_disabled(restricted || !saved.timed);
    interval.clear();
    for (int minutes : settings::autosave_intervals_minutes)
    {
        interval.add_item(minutes < 60
                              ? i18n::plural("{count} minute", "{count} minutes", minutes)
                              : i18n::plural("{count} hour", "{count} hours", minutes / 60));
    }
    const auto &choices = settings::autosave_intervals_minutes;
    interval.select(
        static_cast<int>(std::ranges::find(choices, saved.interval_minutes) - choices.begin()));
}

void GameMenuView::map_autosave_toggled(bool enabled)
{
    settings::save_map_autosave(enabled);
    refresh_autosave_options();
}

void GameMenuView::timed_autosave_toggled(bool enabled)
{
    settings::save_timed_autosave(enabled);
    refresh_autosave_options();
}

void GameMenuView::autosave_interval_selected(std::int64_t index)
{
    settings::save_autosave_interval(
        settings::autosave_intervals_minutes.at(static_cast<std::size_t>(index)));
    refresh_autosave_options();
}

void GameMenuView::open_options()
{
    auto &difficulty =
        required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/Difficulty");
    difficulty.clear();
    if (opengold::offers_novice(application_settings(*this).chosen_game()))
    {
        for (const auto *name :
             {N_("Novice"), N_("Cadet"), N_("Trooper"), N_("Veteran"), N_("Ace"), N_("Admiral")})
        {
            difficulty.add_item(i18n::text(name));
        }
        difficulty.select(static_cast<int>(settings::difficulty_setting()));
    }
    else
    {
        for (std::size_t n = 0; n + 1 < i18n::ability_from_names.size(); ++n)
        {
            difficulty.add_item(i18n::text(i18n::ability_from_names[n]));
        }
        difficulty.select(static_cast<int>(settings::difficulty()));
    }
    refresh_autosave_options();
    // SpinBoxes, which the game's Godot class list leaves out: called by name.
    required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices/Challenge")
        .call("set_value_no_signal", settings::encounter_challenge());
    required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices/CombatSpeed")
        .call("set_value_no_signal", settings::combat_speed());
    required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices/AIMovementPause")
        .call("set_value_no_signal", settings::ai_movement_pause_ms());
    required_node<Control>(*this, "Options/Interface/Page/Choices/Zoom")
        .call("set_value_no_signal", settings::combat_zoom_percent());
    required_node<Button>(*this, "Options/Interface/Page/Choices/ShowMoves")
        .set_pressed_no_signal(settings::show_available_moves());
    for (std::int64_t kind : {0, 1})
    {
        show_volume(kind);
    }
    show_asset_packs();
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/WarnBeforeDrop")
        .select(settings::warn_before_drop() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/AutoEquip")
        .select(settings::auto_equip() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/UnidentifiedMagic")
        .select(settings::skip_unidentified_magic() ? 0 : 1);
    show_unidentified_magic(settings::auto_equip());
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/KeepQuick")
        .select(settings::keep_quick() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/DownedMonstersBlock")
        .select(settings::downed_monsters_block() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/AlwaysShowPosition")
        .select(settings::always_show_position() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/OriginalShops")
        .select(settings::original_shops(opengold::GoldBoxGame::pool_of_radiance) ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/TreasuresMoney")
        .select(settings::gateway_money_kept() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/GatewayGhouls")
        .select(settings::gateway_ghouls_spare_elves() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/GatewayGolem")
        .select(settings::gateway_stone_golem_needs_plus_two() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/DarknessGazes")
        .select(settings::darkness_gazes() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/SecretMines")
        .select(settings::secret_mines_stay_safe() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/CurseWinTraining")
        .select(settings::curse_win_training() ? 0 : 1);
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/DesignDifficulty")
        .select(static_cast<int>(settings::design_difficulty()));
    show_party_spell_limits();
    configure_options_tabs();
    movement_game_ = application_settings(*this).chosen_game();
    const auto language = application_settings(*this).language();
    auto &units = required_node<OptionButton>(*this, "Options/Interface/Page/Choices/Units");
    units.select(static_cast<int>(settings::units()));
    required_node<OptionButton>(*this, "Options/Interface/Page/Choices/AdventureClock")
        .select(static_cast<int>(settings::adventure_clock_format()));
    auto &history =
        required_node<OptionButton>(*this, "Options/Interface/Page/Choices/DialogueHistorySize");
    for (int index = 0; index < history.get_item_count(); ++index)
    {
        if (static_cast<int>(history.get_item_metadata(index)) ==
            settings::dialogue_history_size_kib())
        {
            history.select(index);
            break;
        }
    }
    auto &picker = required_node<OptionButton>(*this, "Options/Interface/Page/Choices/Language");
    for (int index = 0; index < picker.get_item_count(); ++index)
    {
        if (String(picker.get_item_metadata(index)) == language)
        {
            picker.select(index);
            break;
        }
    }
    auto &rows = required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Abilities/Rows");
    for (std::size_t row = 0; row < i18n::monster_ability_options.size(); ++row)
    {
        const auto value =
            settings::monster_ability_option(i18n::monster_ability_options[row].ability);
        auto &from = *Object::cast_to<OptionButton>(
            rows.get_child(static_cast<int>(row))->get_node_or_null("From"));
        from.select(value == "never"
                        ? static_cast<int>(i18n::ability_from_names.size()) - 1
                        : static_cast<int>(*opengold::parse_difficulty(value.utf8().get_data())));
    }
    show_section(0);
    required_node<Control>(*this, "Menu").hide();
    required_node<Control>(*this, "Options").show();
    required_node<Control>(*this, "Options").call("focus_gameplay");
}

void GameMenuView::close_options()
{
    if (std::exchange(options_alone_, false))
    {
        required_node<Control>(*this, "Options").hide();
        close();
        return;
    }
    required_node<Control>(*this, "Options").hide();
    required_node<Control>(*this, "Menu").show();
    required_node<Button>(*this, "Menu/Options").grab_focus();
}

namespace
{
// The game's own on/off options: each row's dropdown (On, then Off), the
// setting it reads and saves for the game being played, and whether only a
// Buck Rogers game shows it. The ship-combat and solar-map options are the
// Buck Rogers games'; whether fights under the original rules move as the
// original's is every game's.
struct GameSwitch
{
    const char *node;
    bool (*read)(opengold::GoldBoxGame);
    bool (*save)(opengold::GoldBoxGame, bool);
    bool buck_rogers_only;
};

constexpr std::array game_switches{
    GameSwitch{"CommandEveryRound", settings::command_every_round,
               settings::save_command_every_round, true},
    GameSwitch{"EmptyHelmDodges", settings::empty_helm_dodges, settings::save_empty_helm_dodges,
               true},
    GameSwitch{"BoardingFuel", settings::boarding_fuel, settings::save_boarding_fuel, true},
    GameSwitch{"DirectFlight", settings::direct_flight, settings::save_direct_flight, true},
    GameSwitch{"CourseFlown", settings::course_flown, settings::save_course_flown, true},
    GameSwitch{"ShipPictureShrinks", settings::ship_picture_shrinks,
               settings::save_ship_picture_shrinks, true},
    GameSwitch{"RingSpells", settings::ring_spells_forgotten, settings::save_ring_spells_forgotten,
               false},
    GameSwitch{"NpcGifts", settings::gifts_to_npcs, settings::save_gifts_to_npcs, false}};

using opengold::GoldBoxGame;

constexpr std::array game_only_rows{
    std::pair{"PoolPaladins", GoldBoxGame::pool_of_radiance},
    std::pair{"OriginalShops", GoldBoxGame::pool_of_radiance},
    std::pair{"TreasuresMoney", GoldBoxGame::treasures_of_the_savage_frontier},
    std::pair{"GatewayGhouls", GoldBoxGame::gateway_to_the_savage_frontier},
    std::pair{"GatewayGolem", GoldBoxGame::gateway_to_the_savage_frontier},
    std::pair{"DarknessGazes", GoldBoxGame::pools_of_darkness},
    std::pair{"SecretMines", GoldBoxGame::secret_of_the_silver_blades},
    std::pair{"DesignDifficulty", GoldBoxGame::unlimited_adventures},
    std::pair{"CurseWinTraining", GoldBoxGame::curse_of_the_azure_bonds},
};

bool original_options_for(GoldBoxGame game, GoldBoxGame current, bool srd)
{
    return game != current || !srd || opengold::is_buck_rogers(game);
}

bool has_game_row(const GameSwitch &row, GoldBoxGame game, bool original)
{
    const bool buck = opengold::is_buck_rogers(game);
    if (row.buck_rogers_only)
    {
        return buck;
    }
    return original && !buck;
}

bool has_game_row(std::string_view node, GoldBoxGame game, GoldBoxGame title, bool original)
{
    return game == title && (original || (node != "PoolPaladins" && node != "CurseWinTraining"));
}

void show_option_row(Control &grid, const char *name, bool visible)
{
    for (const char *suffix : {"Label", "", "Note"})
    {
        required_node<Control>(grid, String(name) + suffix).set_visible(visible);
    }
}
} // namespace

void GameMenuView::configure_options_tabs()
{
    const auto current = application_settings(*this).chosen_game();
    Dictionary tabs;
    for (const auto game : opengold::gold_box_games)
    {
        const bool original = original_options_for(game, current, srd_rules_);
        auto count = std::ranges::count_if(game_switches,
                                           [game, original](const GameSwitch &row)
                                           {
                                               return has_game_row(row, game, original);
                                           });
        count +=
            std::ranges::count_if(game_only_rows,
                                  [game, original](const auto &row)
                                  {
                                      return has_game_row(row.first, game, row.second, original);
                                  });
        Dictionary tab;
        tab["title"] = i18n::text(opengold::game_title(game));
        tab["rows"] = static_cast<std::int64_t>(count);
        tab["section"] = first_game_tab + static_cast<std::int64_t>(game);
        tabs[presentation::gs(opengold::game_folder(game))] = tab;
    }
    required_node<Control>(*this, "Options").call("configure_game_tabs", tabs);
}

void GameMenuView::show_section(std::int64_t section)
{
    auto &options = required_node<Control>(*this, "Options");
    if (section == 0)
    {
        auto &page = required_node<Control>(*this, "Options/Gameplay/Scroll/Page");
        auto &grid = required_node<Control>(page, "Choices");
        for (int n = 0; n < page.get_child_count(); ++n)
        {
            Object::cast_to<Control>(page.get_child(n))->show();
        }
        for (int n = 0; n < grid.get_child_count(); ++n)
        {
            Object::cast_to<Control>(grid.get_child(n))->show();
        }
        for (const auto &row : game_switches)
        {
            show_option_row(grid, row.node, false);
        }
        for (const auto &[node, title] : game_only_rows)
        {
            show_option_row(grid, node, false);
        }
        show_movement_options(movement_game_);
        show_unidentified_magic(settings::auto_equip());
        show_srd_balance();
        required_node<Control>(*this, "Options/Gameplay/Note").show();
    }
    else if (section >= first_game_tab)
    {
        if (const auto game =
                opengold::game_numbered(static_cast<unsigned>(section - first_game_tab)))
        {
            show_game_options(*game);
        }
    }
    options.call("select_section", section);
}

void GameMenuView::build_options()
{
    required_node<Button>(*this, "Options/Gameplay/Scroll/Page/Choices/MapAutosave")
        .connect("toggled", presentation::guarded(this, &GameMenuView::map_autosave_toggled));
    required_node<Button>(*this, "Options/Gameplay/Scroll/Page/Choices/TimedAutosave")
        .connect("toggled", presentation::guarded(this, &GameMenuView::timed_autosave_toggled));
    required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/AutosaveInterval")
        .connect("item_selected",
                 presentation::guarded(this, &GameMenuView::autosave_interval_selected));
    auto &difficulty =
        required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/Difficulty");
    difficulty.connect("item_selected",
                       presentation::guarded(this, &GameMenuView::difficulty_selected));
    required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices/Challenge")
        .connect("value_changed", presentation::guarded(this, &GameMenuView::challenge_changed));
    required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices/CombatSpeed")
        .connect("value_changed", presentation::guarded(this, &GameMenuView::combat_speed_changed));
    required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices/AIMovementPause")
        .connect("value_changed",
                 presentation::guarded(this, &GameMenuView::ai_movement_pause_changed));
    required_node<Button>(*this, "Options/Interface/Page/Choices/ShowMoves")
        .connect("toggled", presentation::guarded(this, &GameMenuView::moves_toggled));
    // Auto-equip (EQUIP-1), Keep Quick and Original Shops: each On, then Off.
    for (const auto &[path, selected] :
         {std::pair{"Options/Gameplay/Scroll/Page/Choices/AutoEquip",
                    &GameMenuView::auto_equip_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/WarnBeforeDrop",
                    &GameMenuView::warn_before_drop_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/UnidentifiedMagic",
                    &GameMenuView::unidentified_magic_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/KeepQuick",
                    &GameMenuView::keep_quick_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/DownedMonstersBlock",
                    &GameMenuView::downed_monsters_block_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/AlwaysShowPosition",
                    &GameMenuView::always_show_position_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/PoolPaladins",
                    &GameMenuView::pool_paladins_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/OriginalShops",
                    &GameMenuView::original_shops_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/TreasuresMoney",
                    &GameMenuView::treasures_money_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/GatewayGhouls",
                    &GameMenuView::gateway_ghouls_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/GatewayGolem",
                    &GameMenuView::gateway_golem_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/DarknessGazes",
                    &GameMenuView::darkness_gazes_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/SecretMines",
                    &GameMenuView::secret_mines_selected},
          std::pair{"Options/Gameplay/Scroll/Page/Choices/CurseWinTraining",
                    &GameMenuView::curse_win_training_selected}})
    {
        auto &choice = required_node<OptionButton>(*this, path);
        choice.add_item(i18n::text(N_("On")));
        choice.add_item(i18n::text(N_("Off")));
        choice.connect("item_selected", presentation::guarded(this, selected));
    }
    auto &gameplay = required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices");
    auto &movement_game = required_node<OptionButton>(gameplay, "MovementGame");
    for (const auto game : opengold::gold_box_games)
    {
        movement_game.add_item(i18n::text(opengold::game_title(game)), static_cast<int>(game));
        movement_game.set_item_metadata(movement_game.get_item_count() - 1,
                                        presentation::gs(opengold::game_folder(game)));
    }
    movement_game.connect("item_selected",
                          presentation::guarded(this, &GameMenuView::movement_game_selected));
    auto &original_movement = required_node<OptionButton>(gameplay, "OriginalMovement");
    original_movement.add_item(i18n::text(N_("On")));
    original_movement.add_item(i18n::text(N_("Off")));
    original_movement.connect(
        "item_selected", presentation::guarded(this, &GameMenuView::original_movement_selected));
    for (std::size_t option = 0; option < game_switches.size(); ++option)
    {
        auto &choice = required_node<OptionButton>(gameplay, game_switches[option].node);
        choice.add_item(i18n::text(N_("On")));
        choice.add_item(i18n::text(N_("Off")));
        choice.connect("item_selected",
                       presentation::guarded(this, &GameMenuView::game_switch_selected)
                           .bind(static_cast<std::int64_t>(option)));
    }
    // A step's time and a searching step's, in the order of their settings'
    // choices; the original's is the one marked.
    auto &step_time =
        required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/StepTime");
    for (const char *choice : {N_("6 seconds"), N_("1 minute, as the original"), N_("2 minutes"),
                               N_("5 minutes"), N_("10 minutes")})
    {
        step_time.add_item(i18n::text(choice));
    }
    step_time.connect("item_selected",
                      presentation::guarded(this, &GameMenuView::step_time_selected));
    auto &search_step_time =
        required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/SearchStepTime");
    for (const char *choice :
         {N_("1 minute"), N_("10 minutes, as the original"), N_("20 minutes"), N_("30 minutes")})
    {
        search_step_time.add_item(i18n::text(choice));
    }
    search_step_time.connect("item_selected",
                             presentation::guarded(this, &GameMenuView::search_step_time_selected));
    // How the difficulty plays in an Unlimited Adventures design, in
    // ua::DesignDifficulty's order.
    auto &design_difficulty =
        required_node<OptionButton>(*this, "Options/Gameplay/Scroll/Page/Choices/DesignDifficulty");
    for (const char *choice : {N_("The design's"), N_("OpenGoldBox's"), N_("Both")})
    {
        design_difficulty.add_item(i18n::text(choice));
    }
    design_difficulty.connect(
        "item_selected", presentation::guarded(this, &GameMenuView::design_difficulty_selected));
    for (std::size_t row = 0; row < party_spell_rows.size(); ++row)
    {
        required_node<Control>(*this, NodePath(String("Options/Gameplay/Scroll/Page/PartyLimits/") +
                                               party_spell_rows.at(row)))
            .connect("value_changed",
                     presentation::guarded(this, &GameMenuView::party_spell_limit_changed)
                         .bind(static_cast<std::int64_t>(row)));
    }
    auto &rows = required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Abilities/Rows");
    for (std::size_t row = 0; row < i18n::monster_ability_options.size(); ++row)
    {
        const auto &option = i18n::monster_ability_options[row];
        auto line = presentation::instantiate_control<HBoxContainer>(
            "res://scenes/control_templates/ability_row.tscn");
        required_node<Label>(*line, "Name").set_text(i18n::text(option.label));
        required_node<Label>(*line, "Monsters").set_text(i18n::text(option.monsters));
        auto &from = required_node<OptionButton>(*line, "From");
        for (const auto *choice : i18n::ability_from_names)
        {
            from.add_item(i18n::text(choice));
        }
        from.connect("item_selected", presentation::guarded(this, &GameMenuView::ability_selected)
                                          .bind(static_cast<std::int64_t>(row)));
        presentation::attach_child(rows, std::move(line));
    }
    auto &language = required_node<OptionButton>(*this, "Options/Interface/Page/Choices/Language");
    // Each language under its own name, as the first-run language choice shows them.
    for (const auto &entry : settings::languages)
    {
        language.add_item(String::utf8(entry.native_name));
        language.set_item_metadata(language.get_item_count() - 1, entry.code);
    }
    language.connect("item_selected",
                     presentation::guarded(this, &GameMenuView::language_selected));
    auto &units = required_node<OptionButton>(*this, "Options/Interface/Page/Choices/Units");
    const auto imperial = i18n::text(N_("Imperial"));
    const auto metric = i18n::text(N_("Metric"));
    units.add_item(
        i18n::format(N_("Automatic ({system})"),
                     {{"system", display_units::automatic_metric() ? metric : imperial}}));
    units.add_item(imperial);
    units.add_item(metric);
    units.connect("item_selected", presentation::guarded(this, &GameMenuView::units_selected));
    auto &clock =
        required_node<OptionButton>(*this, "Options/Interface/Page/Choices/AdventureClock");
    clock.add_item(i18n::text(N_("Original")));
    clock.add_item(i18n::text(N_("12-hour (AM/PM)")));
    clock.add_item(i18n::text(N_("24-hour")));
    clock.connect("item_selected",
                  presentation::guarded(this, &GameMenuView::adventure_clock_selected));
    auto &history =
        required_node<OptionButton>(*this, "Options/Interface/Page/Choices/DialogueHistorySize");
    for (const auto kib : settings::dialogue_history_sizes_kib)
    {
        history.add_item(kib < 1024 ? i18n::format(N_("{size} KiB"), {{"size", kib}})
                                    : i18n::format(N_("{size} MiB"), {{"size", kib / 1024}}));
        history.set_item_metadata(history.get_item_count() - 1, kib);
    }
    history.connect("item_selected",
                    presentation::guarded(this, &GameMenuView::dialogue_history_size_selected));
    required_node<Control>(*this, "Options/Interface/Page/Choices/Zoom")
        .connect("value_changed", presentation::guarded(this, &GameMenuView::zoom_changed));
    for (std::int64_t kind : {0, 1})
    {
        required_node<HSlider>(*this, volume_sliders.at(static_cast<std::size_t>(kind)))
            .connect("value_changed",
                     presentation::guarded(this, &GameMenuView::volume_changed).bind(kind));
    }
}

void GameMenuView::difficulty_selected(std::int64_t index)
{
    if (opengold::offers_novice(application_settings(*this).chosen_game()))
    {
        settings::save_difficulty_setting(static_cast<opengold::DifficultySetting>(index));
    }
    else
    {
        settings::save_difficulty(static_cast<opengold::Difficulty>(index));
    }
}

void GameMenuView::challenge_changed(double value)
{
    settings::save_encounter_challenge(static_cast<unsigned>(std::max(0.0, value)));
}

void GameMenuView::ability_selected(std::int64_t index, std::int64_t row)
{
    const auto never = static_cast<std::int64_t>(i18n::ability_from_names.size()) - 1;
    const String from =
        index == never
            ? String("never")
            : presentation::gs(opengold::difficulty_names[static_cast<std::size_t>(index)]);
    settings::save_monster_ability(
        i18n::monster_ability_options[static_cast<std::size_t>(row)].ability, from);
}

// The encounter challenge and the monster abilities balance the SRD rules
// only: under the original rules every difficulty plays the original's fights
// as they were (docs/CAMPAIGN-GUIDE.md), but in an Unlimited Adventures
// design, where Design difficulty says how it plays.
void GameMenuView::show_srd_balance()
{
    auto &gameplay = required_node<Control>(*this, "Options/Gameplay/Scroll/Page");
    // A Buck Rogers game has no rules but the original's, and shows Original
    // movement where the SRD balance's rows would stand.
    const bool buck_rogers = opengold::is_buck_rogers(application_settings(*this).chosen_game());
    const bool srd_balance = srd_rules_ && !buck_rogers;
    for (const char *name : {"Choices/ChallengeLabel", "Choices/Challenge", "Choices/ChallengeNote",
                             "AbilitiesHeader", "AbilityColumns", "Abilities"})
    {
        required_node<Control>(gameplay, name).set_visible(srd_balance);
    }
    required_node<Control>(*this, "Options/Gameplay/Defaults").set_visible(srd_balance);
    // Party spell risk limits are used by Original rules with fantasy magic.
    const bool party_spells = !srd_balance && !buck_rogers;
    required_node<Control>(gameplay, "PartyLimits").set_visible(party_spells);
    required_node<Control>(gameplay, "PartySpellsHeader").set_visible(party_spells);
    required_node<Control>(gameplay, "PartySpellsNote").set_visible(party_spells);
    for (const char *row : party_spell_rows)
    {
        for (const char *part : {"Label", ""})
        {
            required_node<Control>(gameplay, NodePath(String("PartyLimits/") + row + part))
                .set_visible(party_spells);
        }
    }
    required_node<Label>(gameplay, "Choices/DifficultyNote")
        .set_text(
            srd_balance
                ? i18n::text(N_(
                      "From Hard: monsters use their potions, wands and scrolls, and temples cast no Resurrection. Each monster ability below has its own lowest difficulty."))
            : opengold::is_buck_rogers(application_settings(*this).chosen_game())
                ? i18n::text(N_(
                      "Trooper plays as the original game did. The other levels change the party's to-hit and the monsters' Hit Points, to-hit and Armor Class."))
            : application_settings(*this).chosen_game() ==
                    opengold::GoldBoxGame::unlimited_adventures
                ? i18n::text(N_(
                      "In this design, difficulty follows Design difficulty on the Unlimited Adventures tab."))
                : i18n::text(N_(
                      "Under the original rules, Normal plays as the original game did; the other levels change only the monsters' to-hit, Hit Points and Armor Class.")));
}

void GameMenuView::restore_ability_defaults()
{
    settings::restore_monster_abilities();
    open_options();
}

void GameMenuView::language_selected(std::int64_t index)
{
    auto &picker = required_node<OptionButton>(*this, "Options/Interface/Page/Choices/Language");
    application_settings(*this).save_language(picker.get_item_metadata(static_cast<int>(index)));
}

void GameMenuView::units_selected(std::int64_t index)
{
    const bool previous = display_units::metric();
    const bool saved = settings::save_units(static_cast<display_units::Choice>(index));
    required_node<Label>(*this, "Options/Interface/Page/Choices/UnitsNote")
        .set_text(
            i18n::text(saved ? N_("Automatic follows your region.") : N_("Could not save units.")));
    if (!saved)
    {
        required_node<OptionButton>(*this, "Options/Interface/Page/Choices/Units")
            .select(static_cast<int>(settings::units()));
    }
    else if (previous != display_units::metric())
    {
        emit_signal("units_changed");
    }
}

void GameMenuView::adventure_clock_selected(std::int64_t index)
{
    const auto format = static_cast<opengold::por::AdventureClockFormat>(index);
    if (settings::save_adventure_clock_format(format))
    {
        emit_signal("adventure_clock_changed");
    }
    else
    {
        required_node<OptionButton>(*this, "Options/Interface/Page/Choices/AdventureClock")
            .select(static_cast<int>(settings::adventure_clock_format()));
    }
}

void GameMenuView::dialogue_history_size_selected(std::int64_t index)
{
    auto &history =
        required_node<OptionButton>(*this, "Options/Interface/Page/Choices/DialogueHistorySize");
    const auto kib = static_cast<int>(history.get_item_metadata(static_cast<int>(index)));
    if (settings::save_dialogue_history_size_kib(kib))
    {
        emit_signal("dialogue_history_size_changed");
    }
    else
    {
        for (int at = 0; at < history.get_item_count(); ++at)
        {
            if (static_cast<int>(history.get_item_metadata(at)) ==
                settings::dialogue_history_size_kib())
            {
                history.select(at);
                break;
            }
        }
    }
}

void GameMenuView::moves_toggled(bool show)
{
    settings::save_show_available_moves(show);
}

void GameMenuView::zoom_changed(double value)
{
    settings::save_combat_zoom(static_cast<int>(value));
}

void GameMenuView::volume_changed(double value, std::int64_t kind)
{
    settings::save_volume_percent(volume_kinds.at(static_cast<std::size_t>(kind)),
                                  static_cast<int>(value));
    show_volume(kind);
    emit_signal("volume_changed");
}

// The slider and, beside it, its percentage.
void GameMenuView::show_volume(std::int64_t kind)
{
    const auto index = static_cast<std::size_t>(kind);
    const auto percent = settings::volume_percent(volume_kinds.at(index));
    auto &slider = required_node<HSlider>(*this, volume_sliders.at(index));
    slider.set_value_no_signal(percent);
    required_node<Label>(*this, NodePath(String(volume_sliders.at(index)) + "Percent"))
        .set_text(String::num_int64(percent) + "%");
}

void GameMenuView::show_asset_packs()
{
    const auto folder = settings::new_art_directory();
    const String summary =
        required_node<Control>(*this, "AssetPacks")
            .call(
                "summary", settings::asset_pack_root(),
                presentation::gs(opengold::game_folder(application_settings(*this).chosen_game())),
                folder);
    required_node<Label>(*this, "Options/Interface/Page/NewArtStatus").set_text(summary);
    required_node<Button>(*this, "Options/Interface/Page/Choices/NewArtChoose")
        .set_disabled(!may_change_art_);
    required_node<Label>(*this, "Options/Interface/Page/NewArtNote").set_visible(!may_change_art_);
}

void GameMenuView::open_asset_packs()
{
    if (!may_change_art_)
    {
        return;
    }
    Dictionary games;
    for (const auto game : opengold::gold_box_games)
    {
        games[presentation::gs(opengold::game_folder(game))] =
            i18n::text(opengold::game_title(game));
    }
    required_node<Control>(*this, "Options").hide();
    required_node<Control>(*this, "AssetPacks")
        .call("open_packs", settings::asset_pack_root(), settings::new_art_directory(), games,
              presentation::gs(opengold::game_folder(application_settings(*this).chosen_game())));
}

void GameMenuView::close_asset_packs(bool changed)
{
    required_node<Control>(*this, "Options").show();
    show_asset_packs();
    required_node<Button>(*this, "Options/Interface/Page/Choices/NewArtChoose").grab_focus();
    if (changed)
    {
        emit_signal("new_art_changed");
    }
}

void GameMenuView::warn_before_drop_selected(std::int64_t index)
{
    settings::save_warn_before_drop(index == 0);
}

void GameMenuView::auto_equip_selected(std::int64_t index)
{
    settings::save_auto_equip(index == 0);
    show_unidentified_magic(index == 0);
}

void GameMenuView::unidentified_magic_selected(std::int64_t index)
{
    settings::save_skip_unidentified_magic(index == 0);
}

void GameMenuView::keep_quick_selected(std::int64_t index)
{
    settings::save_keep_quick(index == 0);
}

void GameMenuView::downed_monsters_block_selected(std::int64_t index)
{
    settings::save_downed_monsters_block(index == 0);
}

void GameMenuView::combat_speed_changed(double value)
{
    settings::save_combat_speed(static_cast<int>(value));
}

void GameMenuView::ai_movement_pause_changed(double value)
{
    settings::save_ai_movement_pause_ms(static_cast<int>(value));
}

void GameMenuView::always_show_position_selected(std::int64_t index)
{
    settings::save_always_show_position(index == 0);
}

void GameMenuView::pool_paladins_selected(std::int64_t index)
{
    settings::save_pool_paladins(index == 0);
}

// Only Pool of Radiance has modified shops so far.
void GameMenuView::original_shops_selected(std::int64_t index)
{
    settings::save_original_shops(opengold::GoldBoxGame::pool_of_radiance, index == 0);
}

void GameMenuView::treasures_money_selected(std::int64_t index)
{
    settings::save_gateway_money_kept(index == 0);
}

void GameMenuView::gateway_ghouls_selected(std::int64_t index)
{
    settings::save_gateway_ghouls_spare_elves(index == 0);
}

void GameMenuView::gateway_golem_selected(std::int64_t index)
{
    settings::save_gateway_stone_golem_needs_plus_two(index == 0);
}

void GameMenuView::darkness_gazes_selected(std::int64_t index)
{
    settings::save_darkness_gazes(index == 0);
}

void GameMenuView::secret_mines_selected(std::int64_t index)
{
    settings::save_secret_mines_stay_safe(index == 0);
}

void GameMenuView::curse_win_training_selected(std::int64_t index)
{
    settings::save_curse_win_training(index == 0);
}

void GameMenuView::step_time_selected(std::int64_t index)
{
    settings::save_step_time(movement_game_, std::chrono::seconds{settings::step_time_choices.at(
                                                 static_cast<std::size_t>(index))});
}

void GameMenuView::search_step_time_selected(std::int64_t index)
{
    settings::save_search_step_time(movement_game_,
                                    std::chrono::seconds{settings::search_step_time_choices.at(
                                        static_cast<std::size_t>(index))});
}

void GameMenuView::design_difficulty_selected(std::int64_t index)
{
    settings::save_design_difficulty(static_cast<opengold::ua::DesignDifficulty>(index));
}

void GameMenuView::game_switch_selected(std::int64_t index, std::int64_t option)
{
    game_switches.at(static_cast<std::size_t>(option)).save(options_game_, index == 0);
}

void GameMenuView::movement_game_selected(std::int64_t index)
{
    const NodePath picker_path{"Options/Gameplay/Scroll/Page/Choices/MovementGame"};
    const auto &picker = required_node<OptionButton>(*this, picker_path);
    const auto id = picker.get_item_id(static_cast<int>(index));
    if (const auto game = opengold::game_numbered(static_cast<unsigned>(id)))
    {
        show_movement_options(*game);
    }
}

void GameMenuView::original_movement_selected(std::int64_t index)
{
    settings::save_original_movement(movement_game_, index == 0);
}

void GameMenuView::show_movement_options(GoldBoxGame game)
{
    movement_game_ = game;
    auto &grid = required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices");
    auto &picker = required_node<OptionButton>(grid, "MovementGame");
    picker.select(picker.get_item_index(static_cast<int>(game)));
    picker.set_tooltip_text(i18n::text(opengold::game_title(game)));
    show_option_row(
        grid, "OriginalMovement",
        original_options_for(game, application_settings(*this).chosen_game(), srd_rules_));
    required_node<OptionButton>(grid, "OriginalMovement")
        .select(settings::original_movement(game) ? 0 : 1);
    required_node<OptionButton>(grid, "StepTime")
        .select(choice_index(settings::step_time_choices, settings::step_time(game)));
    required_node<OptionButton>(grid, "SearchStepTime")
        .select(choice_index(settings::search_step_time_choices, settings::search_step_time(game)));
}

void GameMenuView::show_game_options(GoldBoxGame game)
{
    options_game_ = game;
    const bool original =
        original_options_for(game, application_settings(*this).chosen_game(), srd_rules_);
    auto &page = required_node<Control>(*this, "Options/Gameplay/Scroll/Page");
    auto &grid = required_node<Control>(page, "Choices");
    for (int n = 0; n < page.get_child_count(); ++n)
    {
        auto &control = *Object::cast_to<Control>(page.get_child(n));
        control.set_visible(&control == &grid);
    }
    for (int n = 0; n < grid.get_child_count(); ++n)
    {
        Object::cast_to<Control>(grid.get_child(n))->hide();
    }
    required_node<Control>(*this, "Options/Gameplay/Defaults").hide();
    required_node<Control>(*this, "Options/Gameplay/Note").hide();
    for (const auto &[node, title] : game_only_rows)
    {
        show_option_row(grid, node, has_game_row(node, game, title, original));
    }
    required_node<OptionButton>(grid, "PoolPaladins").select(settings::pool_paladins() ? 0 : 1);
    for (const auto &row : game_switches)
    {
        const bool visible = has_game_row(row, game, original);
        show_option_row(grid, row.node, visible);
        if (visible)
        {
            required_node<OptionButton>(grid, row.node).select(row.read(game) ? 0 : 1);
        }
    }
}

// Each limit as a percentage, the party's weight as it is.
void GameMenuView::show_party_spell_limits()
{
    const auto limits = settings::party_spell_limits();
    const std::array<double, 5> shown{limits.death_limit * 100, limits.hurt_share * 100,
                                      limits.hurt_chance * 100, limits.fight_end_chance * 100,
                                      limits.party_weight};
    for (std::size_t row = 0; row < party_spell_rows.size(); ++row)
    {
        // SpinBoxes, which the game's Godot class list leaves out: called by name.
        required_node<Control>(*this, NodePath(String("Options/Gameplay/Scroll/Page/PartyLimits/") +
                                               party_spell_rows.at(row)))
            .call("set_value_no_signal", shown.at(row));
    }
}

void GameMenuView::party_spell_limit_changed(double value, std::int64_t row)
{
    auto limits = settings::party_spell_limits();
    const double share = value / 100;
    switch (static_cast<PartySpellLimit>(row))
    {
    case PartySpellLimit::death_limit:
        limits.death_limit = share;
        break;
    case PartySpellLimit::hurt_share:
        limits.hurt_share = share;
        break;
    case PartySpellLimit::hurt_chance:
        limits.hurt_chance = share;
        break;
    case PartySpellLimit::fight_end_chance:
        limits.fight_end_chance = share;
        break;
    case PartySpellLimit::party_weight:
        limits.party_weight = value;
        break;
    }
    settings::save_party_spell_limits(limits);
}

void GameMenuView::show_unidentified_magic(bool shown)
{
    required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices/UnidentifiedMagicNote")
        .set_visible(shown);
    required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices/UnidentifiedMagicLabel")
        .set_visible(shown);
    required_node<Control>(*this, "Options/Gameplay/Scroll/Page/Choices/UnidentifiedMagic")
        .set_visible(shown);
}
