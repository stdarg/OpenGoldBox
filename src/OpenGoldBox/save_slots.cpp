#include "godot_nodes.h"
#include "opengold/diagnostic_log.h"
#include "opengold/path_text.h"
#include "application_settings.h"
#include "game_lifecycle.h"
#include "localization.h"
#include "save_slots.h"
#include "save_slot_names.h"
#include "godot_path.h"
#include "guarded_handlers.h"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>
using namespace godot;
using presentation::decoded_save_name;
using presentation::encoded_save_name;
using presentation::required_node;

namespace
{

// The quick save's file name is the same in every language, so a player who
// changes language keeps the one quick save.
constexpr std::string_view quick_save_name = "Quick save";
} // namespace

std::filesystem::path campaign_save_directory(opengold::GoldBoxGame game)
{
    const auto saves = presentation::path_from_godot(
        ProjectSettings::get_singleton()->globalize_path("user://saves"));
    return game == opengold::GoldBoxGame::pool_of_radiance ? saves
                                                           : saves / opengold::game_folder(game);
}

std::string campaign_save_name(const std::filesystem::path &file)
{
    return decoded_save_name(opengold::path_text(file.stem()));
}

std::optional<std::filesystem::path> newest_campaign_save(opengold::GoldBoxGame game)
{
    const auto directory = campaign_save_directory(game);
    std::error_code missing;
    if (!std::filesystem::is_directory(directory, missing))
    {
        return std::nullopt;
    }
    std::optional<std::filesystem::path> newest;
    std::filesystem::file_time_type newest_time{};
    for (const auto &entry : std::filesystem::directory_iterator(directory))
    {
        // Previous versions (.bak) are for recovery, never what Continue loads.
        const auto &file = entry.path();
        if (!entry.is_regular_file() || file.extension() != ".ogs" ||
            campaign_save_name(file).empty())
        {
            continue;
        }
        const auto written = entry.last_write_time();
        if (!newest || written > newest_time)
        {
            newest = file;
            newest_time = written;
        }
    }
    return newest;
}

std::filesystem::path quick_save_file(opengold::GoldBoxGame game)
{
    return campaign_save_directory(game) / (encoded_save_name(quick_save_name) + ".ogs");
}

std::filesystem::path exit_save_file(opengold::GoldBoxGame game)
{
    return campaign_save_directory(game) / (encoded_save_name("Exit save") + ".ogs");
}

std::filesystem::path autosave_file(opengold::GoldBoxGame game)
{
    return campaign_save_directory(game) / (encoded_save_name("Autosave") + ".ogs");
}

std::filesystem::path winning_party_file(opengold::GoldBoxGame game)
{
    // A player's save is named by its name's hexadecimal digits, which a
    // "w" is not among.
    return campaign_save_directory(game) / "winning-party.ogs";
}

void SaveSlots::_ready()
{
    presentation::run_guarded(*this,
                              [&]
                              {
                                  prepare_dialog();
                              });
}

void SaveSlots::prepare_dialog()
{
    presentation::attach_dialog_layout(*this, "SaveSlots");
    set_flag(Window::FLAG_RESIZE_DISABLED, true);
    set_exclusive(true);
    set_transient(true);
    presentation::dialog_control<Label>(*this, "Help");
    presentation::dialog_control<ItemList>(*this, "Slots");
    presentation::dialog_control<LineEdit>(*this, "Name");
    presentation::dialog_control<Label>(*this, "Status");
    presentation::dialog_control<Button>(*this, "Action");
    presentation::dialog_control<Button>(*this, "Cancel");
    required_node<LineEdit>(*this, "Name").set_placeholder(i18n::text(N_("Save name")));
    required_node<LineEdit>(*this, "Name").set_max_length(60);
    required_node<ItemList>(*this, "Slots")
        .set_auto_translate_mode(Node::AUTO_TRANSLATE_MODE_DISABLED);
    required_node<ItemList>(*this, "Slots")
        .connect("item_selected", presentation::guarded(this, &SaveSlots::select));
    required_node<LineEdit>(*this, "Name")
        .connect("text_changed", presentation::guarded(this, &SaveSlots::changed));
    required_node<Button>(*this, "Action")
        .connect("pressed", presentation::guarded(this, &SaveSlots::act));
    required_node<Button>(*this, "Cancel").set_text(i18n::text(N_("Cancel")));
    required_node<Button>(*this, "Cancel")
        .connect("pressed", presentation::guarded(this, &SaveSlots::close));
    connect("close_requested", presentation::guarded(this, &SaveSlots::close));
    hide();
}

void SaveSlots::connect_host(FileAction save, FileAction load)
{
    if (!save || !load)
    {
        throw std::logic_error("Save slots need both a save and a load action");
    }
    save_ = std::move(save);
    load_ = std::move(load);
}

void SaveSlots::use_character_directory(std::filesystem::path directory)
{
    if (directory.empty())
    {
        throw std::invalid_argument("Character save directory is empty");
    }
    directory_ = std::move(directory);
    character_saves_ = true;
}

void SaveSlots::report_failure(const std::exception &failure)
{
    required_node<Label>(*this, "Status").set_text(i18n::text(failure.what()));
}

void SaveSlots::open(bool saving)
{
    saving_ = saving;
    confirmed_ = false;
    if (!character_saves_)
    {
        directory_ = campaign_save_directory(application_settings(*this).chosen_game());
    }
    pending_.clear();
    paths_.clear();
    set_title(i18n::text(character_saves_ ? (saving ? N_("Save character") : N_("Load character"))
                                          : (saving ? N_("Save game") : N_("Load game"))));
    required_node<Label>(*this, "Help")
        .set_text(i18n::text(
            character_saves_
                ? (saving
                       ? N_("Select a character save to overwrite, or enter a new name.")
                       : N_("Select a character save. Previous versions are available for recovery."))
                : (saving ? N_("Select a save to overwrite, or enter a new name.")
                          : N_("Select a save. Previous versions are available for recovery."))));
    required_node<LineEdit>(*this, "Name")
        .set_placeholder(
            i18n::text(character_saves_ ? N_("Character save name") : N_("Save name")));
    auto *list = &required_node<ItemList>(*this, "Slots");
    list->clear();
    try
    {
        if (std::filesystem::exists(directory_))
        {
            for (const auto &e : std::filesystem::directory_iterator(directory_))
            {
                if (!e.is_regular_file())
                {
                    continue;
                }
                auto p = e.path();
                bool backup = p.extension() == ".bak";
                if (backup)
                {
                    p = p.stem();
                }
                if (p.extension() != ".ogs" || (saving && backup))
                {
                    continue;
                }
                auto name = decoded_save_name(opengold::path_text(p.stem()));
                if (name.empty())
                {
                    continue;
                }
                paths_.push_back(e.path());
            }
        }
        std::sort(paths_.begin(), paths_.end());
        const auto exit_save = character_saves_
                                   ? std::filesystem::path()
                                   : exit_save_file(application_settings(*this).chosen_game());
        const auto autosave = character_saves_
                                  ? std::filesystem::path()
                                  : autosave_file(application_settings(*this).chosen_game());
        if (saving && !exit_save.empty())
        {
            std::erase(paths_, exit_save);
            std::erase(paths_, autosave);
        }
        const auto quick_save = character_saves_
                                    ? std::filesystem::path()
                                    : quick_save_file(application_settings(*this).chosen_game());
        // The winning party may be loaded, never saved over.
        const auto winning_party =
            character_saves_ ? std::filesystem::path()
                             : winning_party_file(application_settings(*this).chosen_game());
        if (!saving && !winning_party.empty() && std::filesystem::exists(winning_party))
        {
            paths_.insert(paths_.begin(), winning_party);
        }
        for (auto &p : paths_)
        {
            bool backup = p.extension() == ".bak";
            auto base = backup ? p.stem() : p;
            auto name =
                base == quick_save  ? i18n::text(N_("Quick save"))
                : base == exit_save ? i18n::text(N_("Exit save"))
                : base == autosave  ? i18n::text(N_("Autosave"))
                : base == winning_party
                    ? i18n::text(N_("Winning party"))
                    : String::utf8(decoded_save_name(opengold::path_text(base.stem())).c_str());
            list->add_item(name + (backup ? i18n::text(" (previous version)") : String()));
        }
        required_node<Label>(*this, "Status").set_text("");
    }
    catch (const std::exception &e)
    {
        opengold::log_diagnostic(opengold::LogPriority::error, "save", e.what());
        required_node<Label>(*this, "Status").set_text(i18n::text(e.what()));
    }
    required_node<LineEdit>(*this, "Name").set_text("");
    required_node<LineEdit>(*this, "Name").set_visible(saving);
    required_node<Button>(*this, "Action").set_text(i18n::text(saving ? N_("Save") : N_("Load")));
    popup_centered();
    if (saving)
    {
        required_node<LineEdit>(*this, "Name").grab_focus();
    }
    else
    {
        list->grab_focus();
    }
}

void SaveSlots::changed(const String &)
{
    confirmed_ = false;
    pending_.clear();
    required_node<Button>(*this, "Action").set_text(i18n::text(saving_ ? N_("Save") : N_("Load")));
}

void SaveSlots::select(std::int64_t index)
{
    changed("");
    if (index < 0 || static_cast<std::size_t>(index) >= paths_.size())
    {
        return;
    }
    if (saving_)
    {
        required_node<LineEdit>(*this, "Name")
            .set_text(
                String::utf8(decoded_save_name(opengold::path_text(paths_[index].stem())).c_str()));
    }
}

void SaveSlots::act()
{
    try
    {
        std::filesystem::path path;
        if (saving_)
        {
            auto text = required_node<LineEdit>(*this, "Name").get_text().strip_edges();
            std::string name = text.utf8().get_data();
            if (name.empty() || name.size() > 120)
            {
                throw std::runtime_error("Enter a save name of at most 120 UTF-8 bytes.");
            }
            path = directory_ / (encoded_save_name(name) + ".ogs");
            if (!character_saves_)
            {
                const auto game = application_settings(*this).chosen_game();
                if (path == exit_save_file(game))
                {
                    throw std::runtime_error(N_("Choose another name. Exit save is reserved."));
                }
                if (path == autosave_file(game))
                {
                    throw std::runtime_error(N_("Choose another name. Autosave is reserved."));
                }
            }
        }
        else
        {
            auto selected = required_node<ItemList>(*this, "Slots").get_selected_items();
            if (selected.is_empty())
            {
                throw std::runtime_error("Select a save first.");
            }
            path = paths_.at(selected[0]);
        }
        if ((!saving_ || std::filesystem::exists(path)) && (!confirmed_ || pending_ != path))
        {
            confirmed_ = true;
            pending_ = std::move(path);
            required_node<Label>(*this, "Status")
                .set_text(i18n::text(
                    saving_ ? N_("Overwrite this save? Its previous version will be retained.")
                    : character_saves_
                        ? N_("Load this character? Any unsaved demo progress will be discarded.")
                        : N_("Load this save? Any unsaved campaign progress will be discarded.")));
            required_node<Button>(*this, "Action")
                .set_text(i18n::text(saving_ ? N_("Overwrite") : N_("Confirm load")));
            return;
        }
        if (saving_)
        {
            save_(path);
        }
        else
        {
            load_(path);
        }
        if (!saving_ || character_saves_)
        {
            opengold::log_diagnostic(opengold::LogPriority::notice, "save",
                                     std::string(saving_ ? "saved " : "loaded ") +
                                         opengold::path_text(path));
        }
        hide();
    }
    catch (const std::exception &e)
    {
        opengold::log_diagnostic(opengold::LogPriority::error, "save", e.what());
        confirmed_ = false;
        required_node<Label>(*this, "Status").set_text(i18n::text(e.what()));
        required_node<Button>(*this, "Action")
            .set_text(i18n::text(saving_ ? N_("Save") : N_("Load")));
    }
}

void SaveSlots::close()
{
    hide();
}
