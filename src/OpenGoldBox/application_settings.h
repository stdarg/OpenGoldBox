#ifndef OPENGOLDBOX_APPLICATION_SETTINGS_H
#define OPENGOLDBOX_APPLICATION_SETTINGS_H
#include "display_units.h"
#include "game_rules.h"
#include "opengold/difficulty.h"
#include "opengold/tour_snapshot.h"
#include "opengold/ua_design.h"
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <array>
#include <chrono>
#include <filesystem>
#include <map>
#include <optional>

#include "opengold/game_finder.h"
#include "opengold/gold_box_game.h"
#include "opengold/rules.h"

namespace settings
{
bool flag(const char *name);
godot::String path();
godot::String saved_game_path();
godot::String saved_language();
display_units::Choice units();
bool save_units(display_units::Choice choice);
opengold::por::AdventureClockFormat adventure_clock_format();
bool save_adventure_clock_format(opengold::por::AdventureClockFormat format);
inline constexpr std::array dialogue_history_sizes_kib{512, 1024, 2048, 4096, 8192};
int dialogue_history_size_kib();
bool save_dialogue_history_size_kib(int kib);
int text_size_percent();
bool save_text_size(int percent);
int combat_zoom_percent();
bool show_available_moves();
bool save_show_available_moves(bool show);
// [combat] encounter_challenge: a percentage of the SRD's Moderate XP budget, 0-200.
unsigned encounter_challenge();
// [game] difficulty: easy, normal, hard, nightmare or infernal (DIFF-1), or
// novice, which only the Buck Rogers games offer and the others play as easy.
opengold::Difficulty difficulty();
// The setting as the Buck Rogers games read it, Novice included.
opengold::DifficultySetting difficulty_setting();
// [monsters]: each monster ability's lowest difficulty, or "never"; the
// abilities off at the set difficulty (MONSTER-2).
std::vector<std::string> monster_abilities_off();
// One monster ability's option: a difficulty name or "never", its default
// when unset or unreadable.
godot::String monster_ability_option(const std::string &ability);
// The Options screen's writes; each keeps the other settings.
bool save_difficulty(opengold::Difficulty difficulty);
bool save_difficulty_setting(opengold::DifficultySetting setting);
bool save_encounter_challenge(unsigned challenge);
bool save_combat_zoom(int percent);
bool save_monster_ability(const std::string &ability, const godot::String &from);
// [art] walls and combat: "original" shows the original game's art in the 3D
// view and for the creatures in a fight in place of the new art (#274). Party
// members keep theirs either way. portraits: "original" shows the player
// characters' original head-and-body portraits in place of the new ones.
bool original_wall_art();
bool original_combat_art();
bool original_portraits();
// [art] directory: the folder of the optional new art download, or empty
// while there is none or it is not the new art: then the game shows only the
// original art. OPENGOLD_NEW_ART_DIR overrides it.
godot::String new_art_directory();
godot::String asset_pack_root();
std::vector<godot::String> art_directories(opengold::GoldBoxGame game, const char *category);
// Why `directory` is not the new art's folder, or empty when it is.
godot::String new_art_problem(const godot::String &directory);
bool save_original_wall_art(bool original);
bool save_original_combat_art(bool original);
bool save_original_portraits(bool original);
// [original_shops] by game folder: "off" lets the game's modified shops sell
// (Pool of Radiance's New Phlan adds the Rogue's Shop and OpenGoldBox's gear);
// otherwise its shops are as they were in the original, at its prices.
bool original_shops(opengold::GoldBoxGame game);
bool save_original_shops(opengold::GoldBoxGame game, bool original);
// [gateway_money] TREASURE: "on" lets a character brought from Gateway into
// Treasures keep its own platinum, gems and jewelry, as the original does;
// otherwise it starts with Treasures' 200 platinum.
bool gateway_money_kept();
bool save_gateway_money_kept(bool kept);
// [darkness_gazes] DARKNESS: "on" plays Pools of Darkness's paralyzing and
// charming gazes (its effects 114 and 124), which the original registers but
// never runs; otherwise they do nothing, as in the original.
bool darkness_gazes();
bool save_darkness_gazes(bool played);
// [mines_stay_safe] SECRET: "on" keeps Secret of the Silver Blades' mines
// safe after the mayor's thanks, as its cluebook says; otherwise they turn
// dangerous again, as in the original.
bool secret_mines_stay_safe();
bool save_secret_mines_stay_safe(bool safe);
// [ghouls_spare_elves] GATEWAY: "on" spares elves a ghoul's paralyzing touch
// in Gateway to the Savage Frontier, the AD&D 2nd edition rule; otherwise its
// ghouls paralyze elves too, as in the original
// (rules::RulesModule::spare_elves_from_ghouls).
bool gateway_ghouls_spare_elves();
bool save_gateway_ghouls_spare_elves(bool spared);
// [stone_golem_plus_two] GATEWAY: "on" lets only a weapon of +2 or better
// harm Gateway to the Savage Frontier's stone golem; otherwise any magic
// weapon does, as in the original
// (rules::RulesModule::harm_stone_golem_only_by_plus_two).
bool gateway_stone_golem_needs_plus_two();
bool save_gateway_stone_golem_needs_plus_two(bool needed);
// [win_training] CURSE: "off" wins Curse at once as Tyranthraxus falls;
// otherwise, as the original does, its training hall opens for every class
// once the closing story is read, and the game is won as the party leaves it.
bool curse_win_training();
bool save_curse_win_training(bool on);
// The Buck Rogers games' ship-combat options, by game folder
// (opengold::original::ShipCombatOptions). [command_every_round]: "on"
// offers COMMAND once a round even while the pilot is well, as the original
// does; otherwise only while the pilot is down, as the Rule Book says.
// [empty_helm_dodges]: "on" lets a ship with no one at the helm dodge a ram
// by its own pilot value, as the original does; otherwise it dodges with 0.
// [boarding_fuel]: "off" takes no fuel from a boarded ship, as the original;
// otherwise the captured ship's fuel is transferred, as the Rule Book says.
bool command_every_round(opengold::GoldBoxGame game);
bool save_command_every_round(opengold::GoldBoxGame game, bool on);
bool empty_helm_dodges(opengold::GoldBoxGame game);
bool save_empty_helm_dodges(opengold::GoldBoxGame game, bool on);
bool boarding_fuel(opengold::GoldBoxGame game);
bool save_boarding_fuel(opengold::GoldBoxGame game, bool on);
// The Buck Rogers games' solar-map options, by game folder.
// [direct_flight]: "off" flies the rocket only in the original's Move mode
// (Move first, Done to stop); otherwise the pad and keys fly it at once.
// [course_flown]: "on" marks the cells the rocket has flown with dots;
// otherwise the map shows none, as the original.
bool direct_flight(opengold::GoldBoxGame game);
bool save_direct_flight(opengold::GoldBoxGame game, bool on);
bool course_flown(opengold::GoldBoxGame game);
bool save_course_flown(opengold::GoldBoxGame game, bool on);
// [original_movement], by game folder: "off" moves the original rules' fights
// as OpenGoldBox did before (every walkable square one step, no corner
// passed); otherwise they move as the original game does
// (rules::RulesModule::move_as_the_original).
bool original_movement(opengold::GoldBoxGame game);
bool save_original_movement(opengold::GoldBoxGame game, bool on);
// [ring_spells], by game folder: "off" keeps memorized the spells a Ring of
// Wizardry's slots held after it comes off, uncast until it is readied again;
// otherwise they are forgotten, as in the original
// (rules::RulesModule::forget_spells_past_worn_slots).
bool ring_spells_forgotten(opengold::GoldBoxGame game);
bool save_ring_spells_forgotten(opengold::GoldBoxGame game, bool forgotten);
// Gifts to NPCs: whether an item handed to an NPC raises its morale (off, as
// in the originals; CampaignParty::gifts_raise_npc_morale).
bool gifts_to_npcs(opengold::GoldBoxGame game);
bool save_gifts_to_npcs(opengold::GoldBoxGame game, bool on);
// [step_time] and [search_step_time], by game folder: how long a step takes,
// and a step in Search mode, in seconds, one of the choices below. Unset or
// any other value, the original's (opengold::por::StepTimes).
inline constexpr std::array<int, 5> step_time_choices{6, 60, 120, 300, 600};
inline constexpr std::array<int, 4> search_step_time_choices{60, 600, 1200, 1800};
[[nodiscard]] std::chrono::seconds step_time(opengold::GoldBoxGame game);
[[nodiscard]] std::chrono::seconds search_step_time(opengold::GoldBoxGame game);
bool save_step_time(opengold::GoldBoxGame game, std::chrono::seconds time);
bool save_search_step_time(opengold::GoldBoxGame game, std::chrono::seconds time);
// [party_spell_ai]: the player's limits on the area spells a computer-run
// party member casts under the original rules (rules::AreaSpellLimits), the
// same for every game. death_limit, hurt_share, hurt_chance and
// fight_end_chance are percentages, 0-100 (5, 50, 50 and 75 unless set);
// party_weight is 1.0 to 5.0 (2.0 unless set).
[[nodiscard]] opengold::rules::AreaSpellLimits party_spell_limits();
bool save_party_spell_limits(const opengold::rules::AreaSpellLimits &limits);

// [ship_picture_shrinks], by game folder: "off" draws the enemy ship at one
// size, as the original does; otherwise its picture grows smaller with the
// range (an OpenGoldBox touch, the user's choice of 2026-11-20).
bool ship_picture_shrinks(opengold::GoldBoxGame game);
bool save_ship_picture_shrinks(opengold::GoldBoxGame game, bool on);
// [design_difficulty] UA: how the difficulty plays in an Unlimited Adventures
// design, "design" (the kit's own levels), "table" (OpenGoldBox's table) or
// "both", the default.
opengold::ua::DesignDifficulty design_difficulty();
bool save_design_difficulty(opengold::ua::DesignDifficulty plays);
// The folder where Secret's vault, one for all its saved games, is written.
std::filesystem::path vault_folder();
// [gear] auto_equip: "off" leaves gained gear in the pack; otherwise a better
// weapon, armor, shield or worn item goes on (EQUIP-1). unidentified_magic: "equip" lets
// auto-equip put on an unidentified magic item; otherwise it stays packed.
bool auto_equip();
bool skip_unidentified_magic();
bool save_auto_equip(bool on);
bool save_skip_unidentified_magic(bool skip);
// [combat] keep_quick: "on" keeps members on Quick for the next fight;
// otherwise a fight's end returns every member to the player.
bool keep_quick();
bool save_keep_quick(bool keep);
bool downed_monsters_block();
bool save_downed_monsters_block(bool block);
// [combat] combat_speed: the original's game speed, 0 (fastest, no pause) to
// 9 (slowest), how long a fight waits after each action of a creature the
// computer plays; 1, the default, is the original's own default.
inline constexpr int default_combat_speed = 1, slowest_combat_speed = 9;
// The pause each step of the speed adds: the default is the pace fights had
// before the setting.
inline constexpr double seconds_per_combat_speed_step = 0.65;
int combat_speed();
bool save_combat_speed(int speed);
// [exploration] always_show_position: "on" shows the party's coordinates and
// the area map even where the area's script hides them, as the original does
// ("off", the default).
bool always_show_position();
bool save_always_show_position(bool show);
// [sound] effects and music: each a percentage, 0-100, of the games' full
// loudness, the same for every game. Effects are the games' samples (a fight,
// thunder, a title's sound, footsteps); music is a title's music.
enum class SoundKind
{
    effects,
    music
};
[[nodiscard]] int volume_percent(SoundKind kind);
bool save_volume_percent(SoundKind kind, int percent);
// The volume percentage as a share of full loudness, 0-1.
[[nodiscard]] double volume_share(SoundKind kind);
// The volume a SoundPlayer of `kind` plays at: its percentage of the loudness
// the games' sounds have always played at.
[[nodiscard]] double sound_volume(SoundKind kind);
// Every monster ability back to its default.
bool restore_monster_abilities();

struct Language
{
    const char *code;
    const char *native_name;
};

inline constexpr std::array<Language, 3> languages{
    {{"en", "English"}, {"es", "Español"}, {"fr", "Français"}}};
bool valid_language(const godot::String &locale);

struct Validation
{
    bool usable{};
    godot::PackedStringArray missing;
    godot::PackedStringArray different;
    godot::String error;
};

Validation validate_game_path(const godot::String &directory);

// How the game screen begins: a new party made on the creation screens, the
// game's default party (data/default_parties), or a save loaded.
struct GameStart
{
    enum class Kind
    {
        new_party,
        default_party,
        saved_game
    };
    Kind kind{Kind::new_party};
    std::filesystem::path save; // The save to load, for saved_game.
};

// Pool of Radiance's folder is checked file by file (validate_game_path);
// another game's must hold that game's files.
[[nodiscard]] Validation validate_game_folder(const godot::String &directory,
                                              opengold::GoldBoxGame game);
[[nodiscard]] Validation validate_design_folder(const godot::String &directory);

// The choices of this run that settings.cfg does not hold, or holds only from
// the next run on: the game, rules and start the startup menu chose, and the
// folders and language the player confirmed. The lifecycle owns the one the
// game plays with (application_settings in game_lifecycle.h).
class Settings
{
  public:
    // Pool of Radiance's folder: game_folder's.
    [[nodiscard]] godot::String game_path() const;
    [[nodiscard]] godot::String language() const;
    bool save_game_path(const godot::String &directory);
    bool save_language(const godot::String &locale);

    // The game chosen on the startup menu: Pool of Radiance until another is chosen.
    [[nodiscard]] opengold::GoldBoxGame chosen_game() const;
    void choose_game(opengold::GoldBoxGame game);
    // Startup sets the player's choice before opening a new party.
    [[nodiscard]] GameRules chosen_rules() const;
    void choose_rules(GameRules rules);
    [[nodiscard]] GameStart chosen_game_start() const;
    void choose_game_start(GameStart start);

    // A game's folder and where it came from: the one the player chose (Pool of
    // Radiance's under [game]; another's under [games] by its game_folder name)
    // while it still holds the game's files, else the one OPENGOLD_GAME_DIR,
    // OPENGOLD_GOLDBOX_DIR or the search upward from the game's own folder finds
    // by its files (opengold/game_finder.h, docs/PROJECT-REFERENCE.md); nothing when neither.
    // Startup asks the player to confirm a found folder before saving it.
    [[nodiscard]] std::optional<opengold::GameFolder>
    locate_game_folder(opengold::GoldBoxGame game) const;
    // locate_game_folder's folder, or empty; Pool of Radiance's is game_path().
    [[nodiscard]] godot::String game_folder(opengold::GoldBoxGame game) const;
    bool save_game_folder(opengold::GoldBoxGame game, const godot::String &directory);
    // The design an Unlimited Adventures game plays: a folder the construction
    // kit made (NAME.DSN), kept under [games] as UA_DESIGN (docs/PROJECT-REFERENCE.md).
    [[nodiscard]] godot::String design_folder() const;
    bool save_design_folder(const godot::String &directory);

  private:
    // The folder the player chose for game, this run or in settings.cfg (Pool
    // of Radiance's under [game], another's under [games] by its game_folder
    // name), or empty.
    [[nodiscard]] godot::String chosen_game_folder(opengold::GoldBoxGame game) const;

    std::optional<godot::String> confirmed_path_, confirmed_language_;
    opengold::GoldBoxGame current_game_{opengold::GoldBoxGame::pool_of_radiance};
    // Standalone scene checks bypass startup and use SRD unless run with --original-rules.
    GameRules current_rules_{GameRules::Set::srd};
    GameStart current_start_;
    std::map<opengold::GoldBoxGame, godot::String> confirmed_folders_;
    std::optional<godot::String> confirmed_design_;
    // locate_game_folder's answers by chosen folder and environment: a run
    // looks once for each, as the search lists folders.
    mutable std::map<godot::String, std::optional<opengold::GameFolder>> located_folders_;
};
} // namespace settings
#endif
