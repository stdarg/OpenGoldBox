#include "godot_text.h"
#include "portrait_catalog.h"
#include "buck_rogers_icons.h"
#include "opengold/buck_rogers_characters.h"
#include "application_settings.h"
#include "game_resources.h"
#include "godot_images.h"
#include "godot_path.h"
#include "unloadable_art.h"
#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <algorithm>
#include <stdexcept>
using namespace godot;

namespace
{
using presentation::gs;

std::string normalized(std::string s)
{
    for (auto &c : s)
    {
        if (c >= 'A' && c <= 'Z')
        {
            c += 32;
        }
    }
    s.erase(std::remove_if(s.begin(), s.end(),
                           [](char c)
                           {
                               return c == '-' || c == '_' || c == ' ';
                           }),
            s.end());
    return s;
}
} // namespace

PortraitCatalog PortraitCatalog::load(const settings::Settings &settings)
{
    PortraitCatalog result;
    result.settings_ = &settings;
    for (const auto &folder : settings::art_directories(settings.chosen_game(), "portraits"))
    {
        result.add_folder(folder);
    }
    std::sort(result.portraits_.begin(), result.portraits_.end(),
              [](const auto &a, const auto &b)
              {
                  return a.filename < b.filename;
              });
    return result;
}

void PortraitCatalog::add_folder(const String &folder)
{
    Ref<JSON> json;
    json.instantiate();
    const auto catalog_file = folder.path_join("portraits.json");
    if (!FileAccess::file_exists(catalog_file))
    {
        return;
    }
    if (json->parse(FileAccess::get_file_as_string(catalog_file)) != OK ||
        json->get_data().get_type() != Variant::DICTIONARY)
    {
        log_unloadable_art(std::string("Cannot load the portrait catalog ") +
                           catalog_file.utf8().get_data());
        return;
    }
    const Dictionary catalog = json->get_data();
    const Array keys = catalog.keys();
    for (int64_t i = 0; i < keys.size(); ++i)
    {
        const auto filename = std::string(String(keys[i]).utf8().get_data());
        const Dictionary entry = catalog[keys[i]].get_type() == Variant::DICTIONARY
                                     ? Dictionary(catalog[keys[i]])
                                     : Dictionary();
        const auto field = [&](const char *key)
        {
            return entry.has(key) && entry[key].get_type() == Variant::STRING
                       ? std::string(String(entry[key]).utf8().get_data())
                       : std::string();
        };
        Portrait p{filename, field("Gender"), field("Class"), field("Race")};
        const auto file = folder.path_join(gs(filename));
        // A file name a save may hold: no folders, a .png.
        const bool storable = [&]
        {
            opengold::por::CharacterAppearance a;
            a.portrait = filename;
            try
            {
                opengold::por::validate_character_appearance(a);
                return true;
            }
            catch (const std::exception &)
            {
                return false;
            }
        }();
        if (!storable || p.gender.empty() || p.klass.empty() || p.race.empty())
        {
            log_unloadable_art("Cannot load portrait " + std::string(file.utf8().get_data()) +
                               ": its entry in portraits.json is not usable");
            continue;
        }
        if (!FileAccess::file_exists(file))
        {
            log_unloadable_art("Cannot load portrait " + std::string(file.utf8().get_data()) +
                               ": the file is missing");
            continue;
        }
        auto &paths = files_[filename];
        if (paths.empty())
        {
            portraits_.push_back(std::move(p));
        }
        paths.push_back(file);
    }
}

String PortraitCatalog::file_path(const std::string &filename) const
{
    const auto found = files_.find(filename);
    return found == files_.end() ? String() : found->second.front();
}

Dictionary PortraitCatalog::fallback_paths() const
{
    Dictionary result;
    for (const auto &entry : files_)
    {
        const auto &paths = entry.second;
        if (paths.size() > 1)
        {
            PackedStringArray alternatives;
            for (std::size_t i = 1; i < paths.size(); ++i)
            {
                alternatives.push_back(paths[i]);
            }
            result[paths.front()] = alternatives;
        }
    }
    return result;
}

bool PortraitCatalog::same(const std::string &catalog_value, const std::string &draft_value)
{
    return normalized(catalog_value) == normalized(draft_value);
}

std::string PortraitCatalog::recommended(const opengold::rules::CharacterDraft &draft) const
{
    if (portraits_.empty())
    {
        return {};
    }
    const Portrait *best = &portraits_.front();
    int score = -1;
    for (const auto &p : portraits_)
    {
        const int value = 4 * (normalized(p.race) == normalized(draft.race)) +
                          2 * (normalized(p.gender) == normalized(draft.gender)) +
                          (normalized(p.klass) == normalized(draft.character_class));
        if (value > score)
        {
            score = value;
            best = &p;
        }
    }
    return best->filename;
}

std::string PortraitCatalog::of_race_and_gender(const opengold::rules::CharacterDraft &draft,
                                                std::uint32_t pick) const
{
    std::vector<const Portrait *> matches;
    for (const auto &p : portraits_)
    {
        if (normalized(p.race) == normalized(draft.race) &&
            normalized(p.gender) == normalized(draft.gender))
        {
            matches.push_back(&p);
        }
    }
    if (matches.empty())
    {
        return recommended(draft);
    }
    return matches[pick % matches.size()]->filename;
}

std::string PortraitCatalog::shown_file(const opengold::por::CharacterAppearance &appearance,
                                        const opengold::rules::CharacterDraft &draft) const
{
    const bool cataloged = std::any_of(portraits_.begin(), portraits_.end(),
                                       [&](const auto &p)
                                       {
                                           return p.filename == appearance.portrait;
                                       });
    return cataloged ? appearance.portrait : recommended(draft);
}

bool PortraitCatalog::shows_new(const opengold::por::CharacterAppearance &appearance,
                                const opengold::rules::CharacterDraft &draft)
{
    if (settings::original_portraits() || portraits_.empty())
    {
        return false;
    }
    return new_texture(shown_file(appearance, draft)).is_valid();
}

Ref<ImageTexture> PortraitCatalog::texture(const opengold::por::CharacterAppearance &appearance,
                                           const opengold::rules::CharacterDraft &draft)
{
    // A Buck Rogers character has no portrait: it shows its body icon.
    if (const auto record = opengold::original::buck_rogers_record_of(draft.rules_data))
    {
        return presentation::buck_rogers_body_icon(*settings_, record->creature.icon).ready;
    }
    return shows_new(appearance, draft) ? new_texture(shown_file(appearance, draft))
                                        : original(appearance);
}

String PortraitCatalog::small_copy(const String &file)
{
    const auto folder =
        ProjectSettings::get_singleton()->globalize_path("res://bin/portrait_copies");

    // A game without copies must not pay for reading each original's hash.
    if (!DirAccess::dir_exists_absolute(folder))
    {
        return String();
    }

    const auto copy = folder.path_join(FileAccess::get_sha256(file) + ".jpg");
    return FileAccess::file_exists(copy) ? copy : String();
}

Ref<ImageTexture> PortraitCatalog::new_texture(const std::string &filename)
{
    if (auto texture = kept(filename); texture.is_valid())
    {
        return texture;
    }
    if (unloadable_.contains(filename))
    {
        return {};
    }
    const auto found = files_.find(filename);
    if (found != files_.end())
    {
        auto &paths = found->second;
        for (auto it = paths.begin(); it != paths.end(); ++it)
        {
            // Screens show a portrait far smaller than its file, and the
            // small copy decodes many times faster. The zoom reads the original.
            const auto copy = small_copy(*it);
            Ref<Image> image;

            if (!copy.is_empty())
            {
                image = Image::load_from_file(copy);
            }

            if (image.is_null())
            {
                image = Image::load_from_file(*it);
            }

            if (image.is_null())
            {
                log_unloadable_art("Cannot load portrait " + std::string(it->utf8().get_data()));
                continue;
            }
            paths.erase(paths.begin(), it);
            auto result = ImageTexture::create_from_image(image);
            result->set_name(gs(filename));
            keep(filename, result);
            return result;
        }
    }
    unloadable_.insert(filename);
    return {};
}

const opengold::por::CharacterArt &PortraitCatalog::original_art()
{
    if (!original_art_)
    {
        auto art = opengold::por::CharacterArt::load(
            presentation::path_from_godot(settings_->game_path()));
        presentation::load_additional_portrait_heads(art);
        original_art_ = std::move(art);
    }
    return *original_art_;
}

Ref<ImageTexture> PortraitCatalog::original(const opengold::por::CharacterAppearance &appearance)
{
    const auto &art = original_art();
    // A saved part the game's files lack shows as their first.
    auto shown = appearance;
    if (!art.heads().contains(shown.portrait_head))
    {
        shown.portrait_head = art.heads().begin()->first;
    }
    if (!art.bodies().contains(shown.portrait_body))
    {
        shown.portrait_body = art.bodies().begin()->first;
    }
    const auto name = "original-head-" + std::to_string(shown.portrait_head) + "-body-" +
                      std::to_string(shown.portrait_body);
    if (auto texture = kept(name); texture.is_valid())
    {
        return texture;
    }
    auto result = presentation::image_texture(art.portrait(shown));
    result->set_name(gs(name));
    keep(name, result);
    return result;
}

Ref<ImageTexture> PortraitCatalog::kept(const std::string &name)
{
    const auto found = textures_.find(name);
    if (found == textures_.end())
    {
        return {};
    }
    recent_uses_.splice(recent_uses_.begin(), recent_uses_, found->second.use);
    return found->second.texture;
}

void PortraitCatalog::keep(const std::string &name, const Ref<ImageTexture> &texture)
{
    // Enough for a party of eight, the pool's page and the creation preview.
    constexpr std::size_t kept_limit = 24;
    recent_uses_.push_front(name);
    textures_.insert_or_assign(name, KeptTexture{texture, recent_uses_.begin()});
    if (recent_uses_.size() > kept_limit)
    {
        textures_.erase(recent_uses_.back());
        recent_uses_.pop_back();
    }
}
