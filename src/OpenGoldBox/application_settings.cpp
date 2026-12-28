#include "application_settings.h"
#include "localization.h"
#include "opengold/diagnostic_log.h"
#include "opengold/difficulty.h"
#include "opengold/encounter_budget.h"
#include "opengold/game_census.h"
#include "opengold/game_finder.h"
#include "opengold/path_text.h"
#include "opengold/tour_snapshot.h"
#include "opengold/ua_design.h"
#include "godot_game_search.h"
#include "godot_path.h"
#include "godot_text.h"
#include <godot_cpp/classes/config_file.hpp>
#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <utility>

using namespace godot;

namespace
{
// The loudness the games' samples and music played at before the volume
// settings, and still play at with a volume slider at its top.
constexpr double full_sound_volume = 0.125;
constexpr int full_volume_percent = 100;
constexpr int default_combat_zoom = 300;

const char *volume_key(settings::SoundKind kind)
{
    return kind == settings::SoundKind::effects ? "effects" : "music";
}

String read(const char *section, const char *key)
{
    Ref<ConfigFile> config;
    config.instantiate();
    if (config->load(settings::path()) != OK)
    {
        return {};
    }
    const Variant value = config->get_value(section, key, String());
    return value.get_type() == Variant::STRING ? String(value).strip_edges() : String();
}

// Applies `change` to the settings and writes them, the defaults of keys they
// lack included.
bool save_config(const std::function<void(ConfigFile &)> &change)
{
    Ref<ConfigFile> config;
    config.instantiate();
    const auto loaded = config->load(settings::path());
    // Do not overwrite unreadable or malformed configuration and unrelated keys.
    if (loaded != OK && loaded != ERR_FILE_NOT_FOUND)
    {
        return false;
    }
    change(**config);
    if (!config->has_section_key("combat", "combat_zoom"))
    {
        config->set_value("combat", "combat_zoom", default_combat_zoom);
    }
    for (const char *key : {"walls", "combat", "portraits"})
    {
        if (!config->has_section_key("art", key))
        {
            config->set_value("art", key, "new");
        }
    }
    if (!config->has_section_key("combat", "encounter_challenge"))
    {
        config->set_value("combat", "encounter_challenge",
                          static_cast<int>(opengold::default_encounter_challenge));
    }
    for (const auto &[ability, from] : opengold::ability_defaults)
    {
        if (!config->has_section_key("monsters", presentation::gs(ability)))
        {
            config->set_value("monsters", presentation::gs(ability), presentation::gs(from));
        }
    }
    if (!config->has_section_key("game", "difficulty"))
    {
        config->set_value("game", "difficulty",
                          presentation::gs(opengold::difficulty_names[static_cast<std::size_t>(
                              opengold::default_difficulty)]));
    }
    const String temporary = settings::path() + ".tmp";
    if (config->save(temporary) != OK)
    {
        return false;
    }
    if (DirAccess::rename_absolute(temporary, settings::path()) == OK)
    {
        return true;
    }
    DirAccess::remove_absolute(temporary);
    return false;
}

bool save(const char *section, const char *key, const Variant &value)
{
    opengold::log_diagnostic(opengold::LogPriority::notice, "settings",
                             std::string(section) + "/" + key + " = " +
                                 String(value).utf8().get_data());
    return save_config(
        [&](ConfigFile &config)
        {
            config.set_value(section, key, value);
        });
}

// A game's on/off setting: its section is the setting's name and its key the
// game's folder, so each game keeps its own. Unset, it is `on_by_default`.
bool game_switch(const char *setting, opengold::GoldBoxGame game, bool on_by_default)
{
    const std::string folder(opengold::game_folder(game));
    const auto value = read(setting, folder.c_str()).to_lower();
    return on_by_default ? value != "off" : value == "on";
}

bool save_game_switch(const char *setting, opengold::GoldBoxGame game, bool on)
{
    const std::string folder(opengold::game_folder(game));
    return save(setting, folder.c_str(), on ? "on" : "off");
}

// The game's own folder, where the search for the games' folders starts: the
// source checkout in a developer's or a check's run, else the folder holding
// the program (on macOS, the folder holding OpenGoldBox.app).
std::filesystem::path own_folder()
{
    auto *os = OS::get_singleton(); // borrowed engine singleton
    if (os->has_feature("editor"))
    {
        return opengold::checkout_folder(presentation::path_from_godot(
            ProjectSettings::get_singleton()->globalize_path("res://")));
    }
    auto folder = presentation::path_from_godot(os->get_executable_path()).parent_path();
    if (folder.filename() == "MacOS" && folder.parent_path().filename() == "Contents")
    {
        return folder.parent_path().parent_path().parent_path();
    }
    return folder;
}
} // namespace

namespace settings
{
String Settings::chosen_game_folder(opengold::GoldBoxGame game) const
{
    if (game == opengold::GoldBoxGame::pool_of_radiance)
    {
        return confirmed_path_ ? *confirmed_path_ : settings::saved_game_path();
    }
    if (const auto found = confirmed_folders_.find(game); found != confirmed_folders_.end())
    {
        return found->second;
    }
    return read("games", std::string(opengold::game_folder(game)).c_str());
}

// The chosen folder while it holds the game's files, else the one the
// environment's folders and the upward search find (opengold/game_finder.h).
// A run looks once for each game, chosen folder and environment: the search
// lists folders.
std::optional<opengold::GameFolder> Settings::locate_game_folder(opengold::GoldBoxGame game) const
{
    // The start is looked up only when the search runs: finding the checkout
    // reads the disk.
    auto search = presentation::godot_game_search({});
    const auto chosen = chosen_game_folder(game).strip_edges();
    String key = String::num_int64(static_cast<int>(game)) + "\n" + chosen;
    if (!chosen.is_empty())
    {
        search.chosen = presentation::path_from_godot(chosen);
    }
    for (const auto &folder : search.named)
    {
        key += "\n" + String::utf8(opengold::path_text(folder).c_str());
    }
    key += "\t" + String::utf8(opengold::path_text(search.home).c_str());

    if (const auto known = located_folders_.find(key); known != located_folders_.end())
    {
        return known->second;
    }
    search.start = own_folder();
    return located_folders_[key] = opengold::locate_game_folder(game, search);
}

bool flag(const char *name)
{
    auto *os = OS::get_singleton();
    return os->get_cmdline_args().has(name) || os->get_cmdline_user_args().has(name);
}

String path()
{
    auto *os = OS::get_singleton();
    // Each Godot check names its own file, so checks can run at the same time
    // without sharing the project's settings.
    auto override = os->get_environment("OPENGOLD_SETTINGS_FILE").strip_edges();
    if (!override.is_empty())
    {
        return override;
    }

    // Editor runs share Godot's executable, so keep development settings in the project.
    if (os->has_feature("editor"))
    {
        return ProjectSettings::get_singleton()->globalize_path("res://settings.cfg");
    }
    // Beside saves, in the player's own folder: the game's folder may be read-only.
    return ProjectSettings::get_singleton()->globalize_path("user://settings.cfg");
}

String saved_game_path()
{
    return read("game", "path");
}

String saved_language()
{
    return read("interface", "language");
}

display_units::Choice units()
{
    const auto value = read("interface", "units");
    if (value == "metric")
    {
        return display_units::Choice::metric;
    }
    if (value == "imperial")
    {
        return display_units::Choice::imperial;
    }
    return display_units::Choice::automatic;
}

bool save_units(display_units::Choice choice)
{
    static constexpr std::array names{"automatic", "imperial", "metric"};
    const auto index = static_cast<std::size_t>(choice);
    if (index >= names.size() || !save("interface", "units", String(names[index])))
    {
        return false;
    }
    display_units::initialize(choice, i18n::language());
    return true;
}

static constexpr std::array adventure_clock_formats{"original", "12-hour", "24-hour"};

opengold::por::AdventureClockFormat adventure_clock_format()
{
    const auto value = read("interface", "adventure_clock_format");
    for (std::size_t i = 0; i < adventure_clock_formats.size(); ++i)
    {
        if (value == adventure_clock_formats[i])
        {
            return static_cast<opengold::por::AdventureClockFormat>(i);
        }
    }
    return opengold::por::AdventureClockFormat::original;
}

bool save_adventure_clock_format(opengold::por::AdventureClockFormat format)
{
    const auto index = static_cast<std::size_t>(format);
    return index < adventure_clock_formats.size() &&
           save("interface", "adventure_clock_format", String(adventure_clock_formats[index]));
}

int dialogue_history_size_kib()
{
    const auto kib = read("interface", "dialogue_history_kib").to_int();
    const auto found = std::ranges::find(dialogue_history_sizes_kib, kib);
    return found == dialogue_history_sizes_kib.end() ? dialogue_history_sizes_kib.front() : *found;
}

bool save_dialogue_history_size_kib(int kib)
{
    return std::ranges::find(dialogue_history_sizes_kib, kib) != dialogue_history_sizes_kib.end() &&
           save("interface", "dialogue_history_kib", String::num_int64(kib));
}

int text_size_percent()
{
    Ref<ConfigFile> config;
    config.instantiate();
    if (config->load(path()) == OK)
    {
        const Variant value = config->get_value("interface", "text_size", 100);
        if (value.get_type() == Variant::INT)
        {
            const int64_t percent = value;
            if (percent >= 100 && percent <= 200 && percent % 25 == 0)
            {
                return static_cast<int>(percent);
            }
        }
    }
    return 100;
}

bool save_text_size(int percent)
{
    return percent >= 100 && percent <= 200 && percent % 25 == 0 &&
           save("interface", "text_size", percent);
}

bool show_available_moves()
{
    return read("combat", "show_available_moves").to_lower() != "off";
}

bool save_show_available_moves(bool show)
{
    return save("combat", "show_available_moves", show ? "on" : "off");
}

int combat_zoom_percent()
{
    Ref<ConfigFile> config;
    config.instantiate();
    if (config->load(path()) == OK)
    {
        const Variant value = config->get_value("combat", "combat_zoom", default_combat_zoom);
        if (value.get_type() == Variant::INT)
        {
            return std::clamp(static_cast<int>(value), 10, 1000);
        }
    }
    const Variant fallback =
        ProjectSettings::get_singleton()->get_setting("opengold/combat_zoom", default_combat_zoom);
    return fallback.get_type() == Variant::INT ? std::clamp(static_cast<int>(fallback), 10, 1000)
                                               : default_combat_zoom;
}

unsigned encounter_challenge()
{
    Ref<ConfigFile> config;
    config.instantiate();
    if (config->load(path()) == OK)
    {
        const Variant fallback = static_cast<int>(opengold::default_encounter_challenge);
        const Variant value = config->get_value("combat", "encounter_challenge", fallback);
        if (value.get_type() == Variant::INT)
        {
            return static_cast<unsigned>(std::clamp(
                static_cast<int>(value), 0, static_cast<int>(opengold::max_encounter_challenge)));
        }
    }
    return opengold::default_encounter_challenge;
}

opengold::Difficulty difficulty()
{
    const auto name = read("game", "difficulty").to_lower();
    return opengold::parse_difficulty(name.utf8().get_data())
        .value_or(opengold::default_difficulty);
}

opengold::DifficultySetting difficulty_setting()
{
    const auto name = read("game", "difficulty").to_lower();
    return opengold::parse_difficulty_setting(name.utf8().get_data())
        .value_or(opengold::difficulty_setting(opengold::default_difficulty));
}

std::vector<std::string> monster_abilities_off()
{
    std::vector<std::pair<std::string, std::string>> options;
    Ref<ConfigFile> config;
    config.instantiate();
    if (config->load(path()) == OK && config->has_section("monsters"))
    {
        for (const auto &key : config->get_section_keys("monsters"))
        {
            const Variant value = config->get_value("monsters", key, String());
            options.emplace_back(key.utf8().get_data(),
                                 String(value).strip_edges().to_lower().utf8().get_data());
        }
    }
    return opengold::abilities_off(difficulty(), options);
}

String monster_ability_option(const std::string &ability)
{
    const auto key = String(ability.c_str());
    const auto fallback =
        std::find_if(opengold::ability_defaults.begin(), opengold::ability_defaults.end(),
                     [&](const auto &option)
                     {
                         return option.first == ability;
                     });
    const String standard = fallback == opengold::ability_defaults.end()
                                ? presentation::gs(opengold::difficulty_names.front())
                                : presentation::gs(fallback->second);
    const auto value = read("monsters", std::string(ability).c_str()).to_lower();
    return value == "never" || opengold::parse_difficulty(value.utf8().get_data()) ? value
                                                                                   : standard;
}

bool save_difficulty(opengold::Difficulty difficulty)
{
    return save("game", "difficulty",
                presentation::gs(opengold::difficulty_names[static_cast<std::size_t>(difficulty)]));
}

bool save_difficulty_setting(opengold::DifficultySetting setting)
{
    return save("game", "difficulty", presentation::gs(opengold::difficulty_setting_name(setting)));
}

bool original_wall_art()
{
    return read("art", "walls").to_lower() == "original";
}

bool original_combat_art()
{
    return read("art", "combat").to_lower() == "original";
}

String new_art_problem(const String &directory)
{
    if (!directory.is_absolute_path() || !DirAccess::dir_exists_absolute(directory))
    {
        return N_("Choose an existing folder holding the OpenGoldBox new art.");
    }
    Ref<JSON> json;
    json.instantiate();
    const auto manifest = directory.path_join("asset-pack.json");
    if (!FileAccess::file_exists(manifest) ||
        json->parse(FileAccess::get_file_as_string(manifest)) != OK ||
        json->get_data().get_type() != Variant::DICTIONARY ||
        Dictionary(json->get_data()).get("format", "") != Variant("opengold-asset-pack-v1"))
    {
        return N_("This folder is not the OpenGoldBox new art: it has no asset-pack.json.");
    }
    return {};
}

String new_art_directory()
{
    const auto override =
        OS::get_singleton()->get_environment("OPENGOLD_NEW_ART_DIR").strip_edges();
    const auto directory = override.is_empty() ? read("art", "directory") : override;
    // Asked for on every portrait drawn, so each folder is checked once.
    static String checked;
    static bool usable{};
    if (directory != checked)
    {
        checked = directory;
        usable = !directory.is_empty() && new_art_problem(directory).is_empty();
    }
    return usable ? directory : String();
}

String asset_pack_root()
{
    const auto override = OS::get_singleton()->get_environment("OPENGOLD_SETTINGS_FILE");
    return override.is_empty()
               ? ProjectSettings::get_singleton()->globalize_path("user://asset-packs")
               : path() + ".packs";
}

std::vector<String> art_directories(opengold::GoldBoxGame game, const char *category)
{
    const auto profile =
        asset_pack_root().path_join(presentation::gs(opengold::game_folder(game)) + ".json");
    std::vector<String> result;
    if (!OS::get_singleton()->get_environment("OPENGOLD_NEW_ART_DIR").strip_edges().is_empty() ||
        !FileAccess::file_exists(profile))
    {
        const auto folder = new_art_directory();
        if (!folder.is_empty())
        {
            result.push_back(folder.path_join(category));
        }
        return result;
    }
    Ref<JSON> json;
    json.instantiate();
    if (json->parse(FileAccess::get_file_as_string(profile)) != OK ||
        json->get_data().get_type() != Variant::DICTIONARY)
    {
        return result;
    }
    const Variant ordered = Dictionary(json->get_data()).get("enabled", Variant());
    if (ordered.get_type() == Variant::ARRAY)
    {
        const Array folders = ordered;
        for (int64_t i = 0; i < folders.size(); ++i)
        {
            if (folders[i].get_type() == Variant::STRING)
            {
                const String folder = folders[i];
                if (folder.is_absolute_path() &&
                    DirAccess::dir_exists_absolute(folder.path_join(category)))
                {
                    result.push_back(folder.path_join(category));
                }
            }
        }
    }
    return result;
}

bool original_portraits()
{
    return read("art", "portraits").to_lower() == "original";
}

bool save_original_portraits(bool original)
{
    return save("art", "portraits", original ? "original" : "new");
}

bool original_shops(opengold::GoldBoxGame game)
{
    return game_switch("original_shops", game, true);
}

bool save_original_shops(opengold::GoldBoxGame game, bool original)
{
    return save_game_switch("original_shops", game, original);
}

bool gateway_money_kept()
{
    return game_switch("gateway_money", opengold::GoldBoxGame::treasures_of_the_savage_frontier,
                       false);
}

bool save_gateway_money_kept(bool kept)
{
    return save_game_switch("gateway_money",
                            opengold::GoldBoxGame::treasures_of_the_savage_frontier, kept);
}

bool darkness_gazes()
{
    return game_switch("darkness_gazes", opengold::GoldBoxGame::pools_of_darkness, false);
}

bool save_darkness_gazes(bool played)
{
    return save_game_switch("darkness_gazes", opengold::GoldBoxGame::pools_of_darkness, played);
}

bool secret_mines_stay_safe()
{
    return game_switch("mines_stay_safe", opengold::GoldBoxGame::secret_of_the_silver_blades,
                       false);
}

bool curse_win_training()
{
    return game_switch("win_training", opengold::GoldBoxGame::curse_of_the_azure_bonds, true);
}

bool save_curse_win_training(bool on)
{
    return save_game_switch("win_training", opengold::GoldBoxGame::curse_of_the_azure_bonds, on);
}

bool save_secret_mines_stay_safe(bool safe)
{
    return save_game_switch("mines_stay_safe", opengold::GoldBoxGame::secret_of_the_silver_blades,
                            safe);
}

bool gateway_ghouls_spare_elves()
{
    return game_switch("ghouls_spare_elves", opengold::GoldBoxGame::gateway_to_the_savage_frontier,
                       false);
}

bool save_gateway_ghouls_spare_elves(bool spared)
{
    return save_game_switch("ghouls_spare_elves",
                            opengold::GoldBoxGame::gateway_to_the_savage_frontier, spared);
}

bool gateway_stone_golem_needs_plus_two()
{
    return game_switch("stone_golem_plus_two",
                       opengold::GoldBoxGame::gateway_to_the_savage_frontier, false);
}

bool save_gateway_stone_golem_needs_plus_two(bool needed)
{
    return save_game_switch("stone_golem_plus_two",
                            opengold::GoldBoxGame::gateway_to_the_savage_frontier, needed);
}

bool command_every_round(opengold::GoldBoxGame game)
{
    return game_switch("command_every_round", game, false);
}

bool save_command_every_round(opengold::GoldBoxGame game, bool on)
{
    return save_game_switch("command_every_round", game, on);
}

bool empty_helm_dodges(opengold::GoldBoxGame game)
{
    return game_switch("empty_helm_dodges", game, false);
}

bool save_empty_helm_dodges(opengold::GoldBoxGame game, bool on)
{
    return save_game_switch("empty_helm_dodges", game, on);
}

bool boarding_fuel(opengold::GoldBoxGame game)
{
    return game_switch("boarding_fuel", game, true);
}

bool save_boarding_fuel(opengold::GoldBoxGame game, bool on)
{
    return save_game_switch("boarding_fuel", game, on);
}

bool direct_flight(opengold::GoldBoxGame game)
{
    return game_switch("direct_flight", game, true);
}

bool save_direct_flight(opengold::GoldBoxGame game, bool on)
{
    return save_game_switch("direct_flight", game, on);
}

bool original_movement(opengold::GoldBoxGame game)
{
    return game_switch("original_movement", game, true);
}

bool save_original_movement(opengold::GoldBoxGame game, bool on)
{
    return save_game_switch("original_movement", game, on);
}

bool ring_spells_forgotten(opengold::GoldBoxGame game)
{
    return game_switch("ring_spells", game, true);
}

bool save_ring_spells_forgotten(opengold::GoldBoxGame game, bool forgotten)
{
    return save_game_switch("ring_spells", game, forgotten);
}

bool gifts_to_npcs(opengold::GoldBoxGame game)
{
    return game_switch("npc_gifts", game, false);
}

bool save_gifts_to_npcs(opengold::GoldBoxGame game, bool on)
{
    return save_game_switch("npc_gifts", game, on);
}

namespace
{
// A game's time setting in seconds, `original` unless it is one of `choices`.
template <std::size_t Count>
std::chrono::seconds game_time(const char *setting, opengold::GoldBoxGame game,
                               const std::array<int, Count> &choices, std::chrono::seconds original)
{
    Ref<ConfigFile> config;
    config.instantiate();
    if (config->load(path()) != OK)
    {
        return original;
    }
    const std::string folder(opengold::game_folder(game));
    const Variant value =
        config->get_value(setting, folder.c_str(), static_cast<int>(original.count()));
    const auto seconds = static_cast<int>(value);
    const bool number = value.get_type() == Variant::INT;
    if (!number || std::find(choices.begin(), choices.end(), seconds) == choices.end())
    {
        return original;
    }
    return std::chrono::seconds{seconds};
}
} // namespace

std::chrono::seconds step_time(opengold::GoldBoxGame game)
{
    return game_time("step_time", game, step_time_choices, opengold::por::StepTimes{}.step);
}

std::chrono::seconds search_step_time(opengold::GoldBoxGame game)
{
    return game_time("search_step_time", game, search_step_time_choices,
                     opengold::por::StepTimes{}.searching);
}

bool save_step_time(opengold::GoldBoxGame game, std::chrono::seconds time)
{
    const std::string folder(opengold::game_folder(game));
    return save("step_time", folder.c_str(), static_cast<int>(time.count()));
}

bool save_search_step_time(opengold::GoldBoxGame game, std::chrono::seconds time)
{
    const std::string folder(opengold::game_folder(game));
    return save("search_step_time", folder.c_str(), static_cast<int>(time.count()));
}

opengold::rules::AreaSpellLimits party_spell_limits()
{
    opengold::rules::AreaSpellLimits limits;
    Ref<ConfigFile> config;
    config.instantiate();
    if (config->load(path()) != OK)
    {
        return limits;
    }
    // A number of the section, kept within its bounds; `fallback` when unset
    // or no number.
    const auto number = [&](const char *key, double fallback, double lowest, double highest)
    {
        if (!config->has_section_key("party_spell_ai", key))
        {
            return fallback;
        }
        const Variant value = config->get_value("party_spell_ai", key);
        if (value.get_type() != Variant::INT && value.get_type() != Variant::FLOAT)
        {
            return fallback;
        }
        return std::clamp(static_cast<double>(value), lowest, highest);
    };
    limits.death_limit = number("death_limit", limits.death_limit * 100, 0, 100) / 100;
    limits.hurt_share = number("hurt_share", limits.hurt_share * 100, 0, 100) / 100;
    limits.hurt_chance = number("hurt_chance", limits.hurt_chance * 100, 0, 100) / 100;
    limits.fight_end_chance =
        number("fight_end_chance", limits.fight_end_chance * 100, 0, 100) / 100;
    limits.party_weight = number("party_weight", limits.party_weight, 1, 5);
    return limits;
}

bool save_party_spell_limits(const opengold::rules::AreaSpellLimits &limits)
{
    const auto percent = [](double share)
    {
        return static_cast<int>(std::lround(std::clamp(share, 0.0, 1.0) * 100));
    };
    opengold::log_diagnostic(opengold::LogPriority::notice, "settings", "party_spell_ai changed");
    return save_config(
        [&](ConfigFile &config)
        {
            config.set_value("party_spell_ai", "death_limit", percent(limits.death_limit));
            config.set_value("party_spell_ai", "hurt_share", percent(limits.hurt_share));
            config.set_value("party_spell_ai", "hurt_chance", percent(limits.hurt_chance));
            config.set_value("party_spell_ai", "fight_end_chance",
                             percent(limits.fight_end_chance));
            config.set_value("party_spell_ai", "party_weight",
                             std::clamp(limits.party_weight, 1.0, 5.0));
        });
}

bool course_flown(opengold::GoldBoxGame game)
{
    return game_switch("course_flown", game, false);
}

bool save_course_flown(opengold::GoldBoxGame game, bool on)
{
    return save_game_switch("course_flown", game, on);
}

bool ship_picture_shrinks(opengold::GoldBoxGame game)
{
    return game_switch("ship_picture_shrinks", game, true);
}

bool save_ship_picture_shrinks(opengold::GoldBoxGame game, bool on)
{
    return save_game_switch("ship_picture_shrinks", game, on);
}

namespace
{
// The names settings.cfg spells design_difficulty's choices with, in order.
constexpr std::array<const char *, 3> design_difficulty_names{"design", "table", "both"};
} // namespace

opengold::ua::DesignDifficulty design_difficulty()
{
    const std::string folder(opengold::game_folder(opengold::GoldBoxGame::unlimited_adventures));
    const auto name = read("design_difficulty", folder.c_str()).to_lower();
    for (std::size_t n = 0; n < design_difficulty_names.size(); ++n)
    {
        if (name == design_difficulty_names[n])
        {
            return static_cast<opengold::ua::DesignDifficulty>(n);
        }
    }
    return opengold::ua::default_design_difficulty;
}

bool save_design_difficulty(opengold::ua::DesignDifficulty plays)
{
    const std::string folder(opengold::game_folder(opengold::GoldBoxGame::unlimited_adventures));
    return save("design_difficulty", folder.c_str(),
                design_difficulty_names[static_cast<std::size_t>(plays)]);
}

std::filesystem::path vault_folder()
{
    return presentation::path_from_godot(
        ProjectSettings::get_singleton()->globalize_path("user://vaults"));
}

bool save_original_wall_art(bool original)
{
    return save("art", "walls", original ? "original" : "new");
}

bool save_original_combat_art(bool original)
{
    return save("art", "combat", original ? "original" : "new");
}

bool auto_equip()
{
    return read("gear", "auto_equip").to_lower() != "off";
}

bool skip_unidentified_magic()
{
    return read("gear", "unidentified_magic").to_lower() != "equip";
}

bool save_auto_equip(bool on)
{
    return save("gear", "auto_equip", on ? "on" : "off");
}

bool save_skip_unidentified_magic(bool skip)
{
    return save("gear", "unidentified_magic", skip ? "skip" : "equip");
}

bool keep_quick()
{
    return read("combat", "keep_quick").to_lower() == "on";
}

bool save_keep_quick(bool keep)
{
    return save("combat", "keep_quick", keep ? "on" : "off");
}

bool downed_monsters_block()
{
    return read("combat", "downed_monsters_block").to_lower() == "on";
}

bool save_downed_monsters_block(bool block)
{
    return save("combat", "downed_monsters_block", block ? "on" : "off");
}

int combat_speed()
{
    Ref<ConfigFile> config;
    config.instantiate();
    if (config->load(path()) == OK)
    {
        const Variant value = config->get_value("combat", "combat_speed", default_combat_speed);
        if (value.get_type() == Variant::INT)
        {
            return std::clamp(static_cast<int>(value), 0, slowest_combat_speed);
        }
    }
    return default_combat_speed;
}

bool save_combat_speed(int speed)
{
    return save("combat", "combat_speed", std::clamp(speed, 0, slowest_combat_speed));
}

bool always_show_position()
{
    return read("exploration", "always_show_position").to_lower() == "on";
}

bool save_always_show_position(bool show)
{
    return save("exploration", "always_show_position", show ? "on" : "off");
}

bool save_combat_zoom(int percent)
{
    return save("combat", "combat_zoom", std::clamp(percent, 10, 1000));
}

bool save_encounter_challenge(unsigned challenge)
{
    return save("combat", "encounter_challenge",
                static_cast<int>(std::min(challenge, opengold::max_encounter_challenge)));
}

bool save_monster_ability(const std::string &ability, const String &from)
{
    return save("monsters", ability.c_str(), from);
}

int volume_percent(SoundKind kind)
{
    Ref<ConfigFile> config;
    config.instantiate();
    if (config->load(path()) != OK)
    {
        return full_volume_percent;
    }
    const Variant value = config->get_value("sound", volume_key(kind), full_volume_percent);
    return value.get_type() == Variant::INT
               ? std::clamp(static_cast<int>(value), 0, full_volume_percent)
               : full_volume_percent;
}

bool save_volume_percent(SoundKind kind, int percent)
{
    return save("sound", volume_key(kind), std::clamp(percent, 0, full_volume_percent));
}

double volume_share(SoundKind kind)
{
    return static_cast<double>(volume_percent(kind)) / full_volume_percent;
}

double sound_volume(SoundKind kind)
{
    return full_sound_volume * volume_share(kind);
}

bool restore_monster_abilities()
{
    opengold::log_diagnostic(opengold::LogPriority::notice, "settings",
                             "monster abilities back to their defaults");
    return save_config(
        [](ConfigFile &config)
        {
            if (config.has_section("monsters"))
            {
                config.erase_section("monsters");
            }
        });
}

bool valid_language(const String &locale)
{
    return std::ranges::any_of(languages,
                               [&](const Language &language)
                               {
                                   return locale == language.code;
                               });
}

String Settings::game_path() const
{
    return game_folder(opengold::GoldBoxGame::pool_of_radiance);
}

String Settings::language() const
{
    if (confirmed_language_)
    {
        return *confirmed_language_;
    }
    auto override = OS::get_singleton()->get_environment("OPENGOLD_LANG").strip_edges().to_lower();
    if (!flag("--reset-lang") && valid_language(override))
    {
        return override;
    }
    auto saved = saved_language();
    if (valid_language(saved))
    {
        return saved;
    }
    const auto system = OS::get_singleton()->get_locale_language().to_lower();
    return valid_language(system) ? system : String("en");
}

bool Settings::save_game_path(const String &directory)
{
    if (!save("game", "path", directory))
    {
        return false;
    }
    confirmed_path_ = directory;
    return true;
}

bool Settings::save_language(const String &locale)
{
    if (!valid_language(locale) || !save("interface", "language", locale))
    {
        return false;
    }
    confirmed_language_ = locale;
    return true;
}

Validation validate_game_path(const String &directory)
{
    Validation result;
    if (!directory.is_absolute_path() || !DirAccess::dir_exists_absolute(directory))
    {
        result.error = "Choose an existing folder containing the Pool of Radiance game files.";
        return result;
    }
    Ref<JSON> json;
    json.instantiate();
    if (json->parse(FileAccess::get_file_as_string("res://config/por-pc13-md5.json")) != OK ||
        json->get_data().get_type() != Variant::DICTIONARY)
    {
        result.error = "Cannot read the bundled game-file checksum manifest.";
        return result;
    }
    const Dictionary manifest = json->get_data();
    const Dictionary hashes = manifest.get("files", Dictionary());
    if (hashes.is_empty())
    {
        result.error = "Cannot read the bundled game-file checksum manifest.";
        return result;
    }
    const auto names = hashes.keys();
    for (int i = 0; i < names.size(); ++i)
    {
        const String name = names[i];
        const auto file = directory.path_join(name);
        if (!FileAccess::file_exists(file))
        {
            result.missing.append(name);
            continue;
        }
        const auto actual = FileAccess::get_md5(file);
        if (actual.is_empty())
        {
            result.missing.append(name);
            continue;
        }
        if (actual != String(hashes[name]))
        {
            result.different.append(name);
        }
    }
    // Missing/unreadable source files cannot support the existing loaders. A different
    // revision can be tried after an explicit compatibility warning.
    result.usable = result.missing.is_empty();
    return result;
}

opengold::GoldBoxGame Settings::chosen_game() const
{
    return current_game_;
}

void Settings::choose_game(opengold::GoldBoxGame game)
{
    current_game_ = game;
}

GameRules Settings::chosen_rules() const
{
    return current_rules_;
}

void Settings::choose_rules(GameRules rules)
{
    current_rules_ = rules;
}

GameStart Settings::chosen_game_start() const
{
    return current_start_;
}

void Settings::choose_game_start(GameStart start)
{
    current_start_ = std::move(start);
}

String Settings::game_folder(opengold::GoldBoxGame game) const
{
    const auto located = locate_game_folder(game);
    return located ? String::utf8(opengold::path_text(located->folder).c_str()) : String();
}

bool Settings::save_game_folder(opengold::GoldBoxGame game, const String &directory)
{
    if (game == opengold::GoldBoxGame::pool_of_radiance)
    {
        return save_game_path(directory);
    }
    const std::string folder(opengold::game_folder(game));
    if (!save("games", folder.c_str(), directory))
    {
        return false;
    }
    confirmed_folders_[game] = directory;
    return true;
}

Validation validate_game_folder(const String &directory, opengold::GoldBoxGame game)
{
    if (game == opengold::GoldBoxGame::pool_of_radiance)
    {
        return validate_game_path(directory);
    }
    Validation result;
    if (directory.is_absolute_path() && DirAccess::dir_exists_absolute(directory) &&
        opengold::identify_game(presentation::path_from_godot(directory)) == game)
    {
        result.usable = true;
        return result;
    }
    result.error = N_("Choose the folder that holds this game's files.");
    return result;
}

String Settings::design_folder() const
{
    return confirmed_design_ ? *confirmed_design_ : read("games", "UA_DESIGN");
}

bool Settings::save_design_folder(const String &directory)
{
    if (!save("games", "UA_DESIGN", directory))
    {
        return false;
    }
    confirmed_design_ = directory;
    return true;
}

Validation validate_design_folder(const String &directory)
{
    Validation result;
    if (directory.is_absolute_path() &&
        opengold::ua::is_design_folder(presentation::path_from_godot(directory)))
    {
        result.usable = true;
        return result;
    }
    result.error = N_("Choose a design's folder: its name ends in .DSN.");
    return result;
}
} // namespace settings
