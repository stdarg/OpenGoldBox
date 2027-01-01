#include "opengold/original_saved_characters.h"

#include "archive_io.h"
#include "area_loading.h"
#include "opengold/coin_purse.h"
#include "opengold/buck_rogers_characters.h"
#include "opengold/death_knights_records.h"
#include "opengold/original_content.h"
#include "opengold/original_combat.h"
#include "opengold/path_text.h"

#include <algorithm>
#include <array>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>

namespace opengold
{
namespace
{

// The files a game saves a character in, by their extensions, and the size
// of its record (Curse's charFileSizes and SaveChar, Pool of Radiance's
// SaveChar).
struct SaveFiles
{
    std::string_view alone, saved_game, items, effects;
    std::uintmax_t record_size;
};

SaveFiles save_files_of(GoldBoxGame game)
{
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance:
        return {"CHA", "SAV", "ITM", "SPC", 285};
    case GoldBoxGame::curse_of_the_azure_bonds:
        return {"GUY", "SAV", "SWG", "FX", 422};
    case GoldBoxGame::gateway_to_the_savage_frontier:
        return {"GUY", "SAV", "SWG", "FX", 422};
    case GoldBoxGame::secret_of_the_silver_blades:
        return {"WHO", "SAV", "STF", "SFX", 439};
    case GoldBoxGame::champions_of_krynn:
        return {"WHO", "SAV", "STF", "SFX", 409};
    case GoldBoxGame::death_knights_of_krynn:
        return {"PC", "GAM", "JNK", "EFF", 216};
    case GoldBoxGame::countdown_to_doomsday:
        return {"WHO", "SAV", "STF", "SFX", buck_rogers::Creature::size};
    default:
        throw std::invalid_argument("No saved characters are read for this game");
    }
}

// The folder's files by their names in capitals: DOS names have no case.
std::map<std::string, std::filesystem::path> files_by_name(const std::filesystem::path &folder)
{
    std::map<std::string, std::filesystem::path> files;
    for (const auto &entry : std::filesystem::directory_iterator(folder))
    {
        if (entry.is_regular_file())
        {
            files.emplace(por::detail::upper_ascii(path_text(entry.path().filename())),
                          entry.path());
        }
    }
    return files;
}

// Where the record keeps its portrait and combat icon: portrait head and
// body, icon head and body, order, icon size, then the icon's six colors.
std::size_t icon_offset(GoldBoxGame game)
{
    switch (game)
    {
    case GoldBoxGame::pool_of_radiance:
        return 189;
    case GoldBoxGame::champions_of_krynn:
        return 0x135;
    case GoldBoxGame::death_knights_of_krynn:
        return 0x70;
    case GoldBoxGame::secret_of_the_silver_blades:
        return 0x153;
    default:
        return 321; // Curse and Gateway
    }
}

// The record's portrait and combat icon. Each of its icon colors colors the
// icon's pixels of one index (1, 2, 3, 4, 6 and 7: defaultIconColors) with
// its low nibble and those of that index + 8 with its high nibble; each
// index is one of the appearance's parts.
por::CharacterAppearance record_appearance(const por::CharacterRecord &record)
{
    const auto &raw = record.raw;
    const auto at = icon_offset(record.game);
    por::CharacterAppearance look;
    if (record.game == GoldBoxGame::pool_of_radiance ||
        record.game == GoldBoxGame::curse_of_the_azure_bonds ||
        record.game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        look.portrait_head = raw[at - 2];
        look.portrait_body = raw[at - 1];
    }
    look.combat_head = raw[at];
    look.combat_body = raw[at + 1];
    constexpr std::uint8_t short_icon = 1;
    look.icon_size = raw[at + 3] == short_icon ? por::IconSize::small : por::IconSize::regular;
    static constexpr std::array<std::size_t, 6> parts{1, 4, 5, 2, 3, 0};
    for (std::size_t color = 0; color < parts.size(); ++color)
    {
        const auto pair = raw[at + 4 + color];
        look.colors[0][parts[color]] = pair & 0x0F;
        look.colors[1][parts[color]] = pair >> 4;
    }
    try
    {
        por::validate_character_appearance(look);
    }
    catch (const std::runtime_error &)
    {
        // A record whose art the game does not have shows the default.
        return {};
    }
    return look;
}

// The saved game a record file belongs to: CHRDAT, its letter, its place.
std::optional<char> saved_game_of(std::string_view stem)
{
    constexpr std::string_view prefix = "CHRDAT";
    if (!stem.starts_with(prefix) || stem.size() <= prefix.size())
    {
        return std::nullopt;
    }
    return stem[prefix.size()];
}

} // namespace

std::filesystem::path original_save_folder(const std::filesystem::path &game_folder)
{
    if (!std::filesystem::is_directory(game_folder))
    {
        return {};
    }
    for (const auto &entry : std::filesystem::directory_iterator(game_folder))
    {
        if (entry.is_directory() &&
            por::detail::upper_ascii(path_text(entry.path().filename())) == "SAVE")
        {
            return entry.path();
        }
    }
    return game_folder / "SAVE";
}

namespace
{
struct CharacterFiles
{
    using Files = std::map<std::string, std::filesystem::path>;
    GoldBoxGame game;
    SaveFiles kinds;
    std::filesystem::path game_folder;
    Files files;
    std::optional<por::detail::AreaFiles> item_names;
    std::optional<BuckRogersStock> stock;

    CharacterFiles(const std::filesystem::path &folder, const std::filesystem::path &install_folder,
                   GoldBoxGame title)
        : game(title), kinds(save_files_of(title)), game_folder(install_folder),
          files(files_by_name(folder))
    {
    }

    std::optional<std::vector<std::uint8_t>> sidecar(const std::string &stem,
                                                     std::string_view ext) const
    {
        auto file = files.find(stem + "." + std::string(ext));
        if (file == files.end())
        {
            return std::nullopt;
        }
        return por::detail::read_archive(file->second);
    }

    std::optional<OriginalSavedCharacter> read(const std::filesystem::path &file,
                                               std::optional<char> letter, bool sequel)
    {
        const auto bytes = por::detail::read_archive(file);
        const auto invalid_record = [&]() -> std::optional<OriginalSavedCharacter>
        {
            if (letter && sequel)
            {
                throw std::runtime_error("Invalid DOS party member: " + path_text(file.filename()));
            }
            return std::nullopt;
        };
        if (bytes.size() != kinds.record_size)
        {
            return invalid_record();
        }
        const auto stem = por::detail::upper_ascii(path_text(file.stem()));
        OriginalSavedCharacter saved;
        saved.record_file = file;
        saved.saved_game = letter;
        if (game == GoldBoxGame::countdown_to_doomsday)
        {
            auto creature = buck_rogers::decode_creature(bytes);
            // ScanSaveFiles rejects a removed record with its exclusion byte set (C2h).
            if (!creature)
            {
                return invalid_record();
            }
            if (!letter && bytes[0xC2] >= 128)
            {
                return std::nullopt;
            }
            original::GroundRecord record;
            record.creature = std::move(*creature);
            if (!stock)
            {
                stock = load_buck_rogers_stock(game_folder, game);
            }
            record.types = stock->types;
            const auto read_items = [&](const auto &raw)
            {
                if (raw.empty())
                {
                    return std::vector<buck_rogers::Item>{};
                }
                auto result = buck_rogers::decode_items(raw);
                if (!result)
                {
                    throw std::runtime_error("Invalid Buck Rogers equipment in " + stem);
                }
                return std::move(*result);
            };
            // Matrix LoadChar opens HID only in the absence of STF.
            if (auto gear = sidecar(stem, kinds.items))
            {
                record.items = read_items(*gear);
            }
            else if (auto hidden = sidecar(stem, "HID"))
            {
                record.alternate_items = read_items(*hidden);
            }
            if (auto raw = sidecar(stem, kinds.effects))
            {
                auto effects = original::decode_ground_effects(*raw);
                if (!effects)
                {
                    throw std::runtime_error("Invalid Buck Rogers effects in " + stem);
                }
                record.effects = std::move(*effects);
            }
            saved.buck_record = original::encode_ground_record(record);
            return saved;
        }
        auto record = por::decode_character(bytes, game);
        if (!record)
        {
            return invalid_record();
        }
        if (record->npc_flag >= 128)
        {
            return std::nullopt;
        }
        if (game == GoldBoxGame::death_knights_of_krynn)
        {
            if (auto spells = sidecar(stem, "WIZ");
                spells && !death_knights::attach_spells(*record, *spells))
            {
                throw std::runtime_error("Invalid Death Knights spell block in " + stem);
            }
        }
        saved.appearance = record_appearance(*record);
        saved.creature.stored = std::move(*record);
        if (sequel && game == GoldBoxGame::curse_of_the_azure_bonds)
        {
            return saved;
        }
        if (auto gear = sidecar(stem, kinds.items); gear && !gear->empty())
        {
            if (!item_names)
            {
                auto naming = por::detail::read_item_naming(game_folder, game);
                item_names.emplace(game_folder, std::move(naming.templates),
                                   std::move(naming.words), game);
            }
            saved.creature.equipment =
                item_names->equipment_list(*gear, path_text(file.filename()));
        }
        if (auto raw = sidecar(stem, kinds.effects))
        {
            auto effects = por::decode_effects(*raw);
            if (!effects)
            {
                throw std::runtime_error("Invalid effects in " + stem);
            }
            for (const auto &effect : *effects)
            {
                saved.creature.effects.push_back({effect, por::describe_effect(effect.code)});
            }
        }
        return saved;
    }
};

std::vector<OriginalSavedCharacter>
read_character_directory(const std::filesystem::path &folder,
                         const std::filesystem::path &game_folder, GoldBoxGame game,
                         bool removed_only)
{
    if (!std::filesystem::is_directory(folder))
    {
        return {};
    }
    CharacterFiles directory(folder, game_folder, game);
    std::vector<OriginalSavedCharacter> found;
    for (const auto &[name, path] : directory.files)
    {
        auto dot = name.rfind('.');
        if (dot == name.npos)
        {
            continue;
        }
        const auto ext = std::string_view(name).substr(dot + 1);
        const bool member = !removed_only && ext == directory.kinds.saved_game;
        if (!member && ext != directory.kinds.alone)
        {
            continue;
        }
        const auto letter = member ? saved_game_of(name.substr(0, dot)) : std::nullopt;
        if (auto saved = directory.read(path, letter, removed_only))
        {
            found.push_back(std::move(*saved));
        }
    }
    std::ranges::stable_sort(found, {},
                             [](const auto &c)
                             {
                                 return c.saved_game.has_value();
                             });
    return found;
}

// Offset of the party count in the actual predecessor format (the sequel's LoadGame).
std::size_t roster_offset(GoldBoxGame game)
{
    switch (game)
    {
    case GoldBoxGame::champions_of_krynn:
    case GoldBoxGame::secret_of_the_silver_blades:
        return 0x1414;
    case GoldBoxGame::gateway_to_the_savage_frontier:
        return 0x3214;
    case GoldBoxGame::death_knights_of_krynn:
        return 0x0A18;
    case GoldBoxGame::countdown_to_doomsday:
        return 0x0A0C;
    default:
        throw std::invalid_argument("This original game has no party transfer");
    }
}
} // namespace

std::vector<OriginalSavedCharacter>
read_original_saved_characters(const std::filesystem::path &folder,
                               const std::filesystem::path &game_folder, GoldBoxGame game)
{
    return read_character_directory(folder, game_folder, game, false);
}

std::vector<OriginalSavedCharacter>
read_removed_characters(const std::filesystem::path &folder,
                        const std::filesystem::path &game_folder, GoldBoxGame game)
{
    return read_character_directory(folder, game_folder, game, true);
}

std::vector<std::filesystem::path> original_party_files(const std::filesystem::path &folder,
                                                        GoldBoxGame game)
{
    if (!std::filesystem::is_directory(folder))
    {
        return {};
    }
    const auto files = files_by_name(folder);
    const auto ext = game == GoldBoxGame::death_knights_of_krynn ? ".PTY" : ".DAT";
    std::vector<std::filesystem::path> result;
    for (char letter = 'A'; letter <= 'J'; ++letter)
    {
        if (auto i = files.find(std::string("SAVGAM") + letter + ext); i != files.end())
        {
            result.push_back(i->second);
        }
    }
    return result;
}

OriginalSavedParty read_original_party(const std::filesystem::path &file,
                                       const std::filesystem::path &game_folder, GoldBoxGame game)
{
    const auto stem = por::detail::upper_ascii(path_text(file.stem()));
    if (stem.size() != 7 || !stem.starts_with("SAVGAM") || stem[6] < 'A' || stem[6] > 'J')
    {
        throw std::invalid_argument("Invalid original party filename");
    }
    const auto extension = por::detail::upper_ascii(path_text(file.extension()));
    if (extension != (game == GoldBoxGame::death_knights_of_krynn ? ".PTY" : ".DAT"))
    {
        throw std::invalid_argument("Wrong original party file type");
    }
    const auto bytes = por::detail::read_archive(file);
    const auto offset = roster_offset(game);
    constexpr std::size_t width = 41, slots = 8;
    if (bytes.size() < offset + 1 + slots * width || bytes[offset] > slots)
    {
        throw std::runtime_error("Invalid original saved-party header: " +
                                 path_text(file.filename()));
    }
    CharacterFiles directory(file.parent_path(), game_folder, game);
    OriginalSavedParty result;
    if (game == GoldBoxGame::champions_of_krynn)
    {
        result.champions_bank_lots = bytes[0x267] + 256U * bytes[0x268];
    }
    for (std::size_t n = 0; n < bytes[offset]; ++n)
    {
        std::string name;
        if (game == GoldBoxGame::death_knights_of_krynn)
        {
            name = std::string("CHRDAT") + stem[6] + static_cast<char>('1' + n);
        }
        else
        {
            const auto at = offset + 1 + width * n;
            const auto length = bytes[at];
            if (length == 0 || length >= width)
            {
                throw std::runtime_error("Invalid DOS party member name");
            }
            name = por::detail::upper_ascii(
                std::string_view(reinterpret_cast<const char *>(bytes.data() + at + 1), length));
            name.resize(std::min(name.find('.'), name.size()));
        }
        // Resolve only entries of this directory. A stored DOS name cannot traverse paths.
        auto member = directory.files.find(name + "." + std::string(directory.kinds.saved_game));
        if (member == directory.files.end())
        {
            if (game == GoldBoxGame::death_knights_of_krynn)
            {
                break;
            }
            continue;
        }
        if (auto saved = directory.read(member->second, stem[6], true))
        {
            result.members.push_back(std::move(*saved));
        }
    }
    return result;
}

MemberId add_original_saved_character(CampaignParty &party, const OriginalSavedCharacter &saved)
{
    const auto &rules = *party.character_rules();
    if (!saved.buck_record.empty())
    {
        const auto native = original::decode_ground_record(saved.buck_record).value();
        Character character(rules, original::buck_rogers_draft(native), saved.appearance);
        const auto id = native.creature.npc >= 128
                            ? party.recruit("dos:" + por::detail::upper_ascii(
                                                         path_text(saved.record_file.filename())),
                                            std::move(character), native.creature.npc & 127)
                            : party.add_pc(std::move(character));
        party.keep_game_record(id, saved.buck_record);
        return id;
    }
    const auto &record = saved.creature.stored;
    auto bytes = record.raw;
    bytes.insert(bytes.end(), record.raw_spell_block.begin(), record.raw_spell_block.end());
    const auto draft = rules.record_draft(bytes);
    if (!draft)
    {
        throw std::runtime_error("These rules take in no character an original game saved");
    }
    // Pool and Curse's LoadChar keep both status and hpCur. A dying
    // character has zero HP. Its deficit lives only in the combat data
    // (charhlp.pas), not in the saved character.
    constexpr unsigned unconscious = 4, dying = 5, dead = 6, petrified = 7, gone = 8;
    rules::VitalState vitals;
    vitals.hit_points = std::min(record.current.hit_points_raw, record.max_hit_points);
    if (record.status == unconscious || record.status == dying || record.status == dead ||
        record.status == gone)
    {
        vitals.hit_points = 0;
    }
    vitals.dead = record.status == dead || record.status == gone;
    if (record.status == dying && (record.game == GoldBoxGame::pool_of_radiance ||
                                   record.game == GoldBoxGame::curse_of_the_azure_bonds))
    {
        vitals.description = original::dying_description;
    }
    if (record.status == petrified)
    {
        vitals.description = original::stoned_description;
        vitals.hit_points = 0;
    }
    if (!saved.creature.effects.empty() &&
        (record.game == GoldBoxGame::champions_of_krynn ||
         record.game == GoldBoxGame::death_knights_of_krynn ||
         record.game == GoldBoxGame::secret_of_the_silver_blades ||
         record.game == GoldBoxGame::gateway_to_the_savage_frontier))
    {
        std::vector<por::EffectRecord> rows;
        for (const auto &effect : saved.creature.effects)
        {
            rows.push_back(effect.stored);
        }
        vitals.resources =
            original::rested_state(original::saved_character_effects(rows, record.game));
    }
    const auto id = party.add_pc(Character(rules, *draft, saved.appearance), std::move(vitals));
    for (const auto &item : saved.creature.equipment)
    {
        const auto before = party.member(id).character.inventory().items().size();
        party.take_item(id, item, ItemAcquisition::native_import);
        const auto &now = party.member(id).character.inventory().items();
        if (!item.stored.readied() || now.size() == before)
        {
            continue;
        }
        try
        {
            party.ready_as_saved(id, now.back().id);
        }
        catch (const std::runtime_error &)
        {
            // The rules will not ready it with the others (its hands full,
            // its class refused): it stays in the pack.
        }
    }
    for (std::size_t coin = 0; coin < record.wealth.size(); ++coin)
    {
        party.add_coins(static_cast<Coin>(coin), record.wealth[coin], id);
    }
    return id;
}

} // namespace opengold
