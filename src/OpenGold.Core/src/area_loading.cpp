#include "area_loading.h"
#include "opengold/death_knights_records.h"

#include "archive_io.h"
#include "memo.h"
#include "opengold/creature_catalog.h"
#include "opengold/gateway_formats.h"
#include "opengold/magic_item_catalog.h"
#include "opengold/path_text.h"
#include "opengold/por_sound.h"
#include "opengold/vga_picture.h"

#include <algorithm>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace opengold::por::detail
{

void classify_phlan_passages(WallArtSet &walls, std::span<const std::string> keys)
{
    // GEO can give an open gateway the same barrier flag as a physical door.
    // The original appearance keys stay the same when replacement art is used.
    static constexpr std::array<std::string_view, 6> openings{
        "WALLDEF3.DAX:0:1",  // New Phlan's open gate
        "WALLDEF2.DAX:1:1",  // Slums' east gate
        "WALLDEF2.DAX:1:3",  // Slums' rectangular archway
        "WALLDEF8.DAX:1:3",  // Kuto's Well plaza opening
        "WALLDEF8.DAX:3:3",  // Kuto's Well stone archway
        "WALLDEF8.DAX:17:3", // Kuto's Well catacombs stalagmites
    };
    for (std::size_t i = 0; i < keys.size(); ++i)
    {
        if (std::ranges::find(openings, keys[i]) != openings.end())
        {
            walls.passages.push_back(static_cast<unsigned>(i + 1));
        }
        if (keys[i] == "WALLDEF8.DAX:20:1")
        {
            walls.rubble.push_back(static_cast<unsigned>(i + 1));
        }
    }
}

std::filesystem::path resolve_archive(const std::filesystem::path &directory, std::string_view name)
{
    return find_archive<EclError>(directory, name, "Ambiguous archive " + std::string(name),
                                  "Missing " + std::string(name));
}

std::vector<std::uint8_t> read_archive(const std::filesystem::path &path)
{
    return read_archive_bytes<EclError>(path, "Archive exceeds size limit",
                                        "Cannot open " + path_text(path),
                                        "Incomplete archive read");
}

ItemNaming read_item_naming(const std::filesystem::path &folder, GoldBoxGame game)
{
    auto types =
        decode_item_templates(read_archive(resolve_archive(folder, item_types_file(game))), game);
    if (!types)
    {
        throw std::runtime_error("The game's ITEMS file cannot be read");
    }
    const auto program = item_words_program(game);
    auto words = decode_item_words(
        unpack_sound_executable(read_archive(resolve_archive(folder, program))), game);
    if (!words)
    {
        throw std::runtime_error(std::string(program) + " has no item name table");
    }
    return {std::move(*types), std::move(*words)};
}

AreaFiles::AreaFiles(std::filesystem::path directory, std::vector<ItemTemplate> templates,
                     std::vector<std::string> item_words, GoldBoxGame game)
    : directory_(std::move(directory)), templates_(std::move(templates)),
      item_words_(std::move(item_words)), game_(game)
{
}

const DaxDecodeResult &AreaFiles::archive(const std::string &name) const
{
    return *shared_archive(name);
}

std::shared_ptr<const DaxDecodeResult> AreaFiles::shared_archive(const std::string &name) const
{
    if (const auto found = archives_.find(name); found != archives_.end())
    {
        return found->second;
    }
    auto records = archive_loader().dax(resolve_archive(directory_, name), read_archive);
    if (!*records)
    {
        throw EclError("Invalid wall archive " + name);
    }
    return archives_.emplace(name, std::move(records)).first->second;
}

std::string AreaFiles::disk_archive(std::string_view family, unsigned disk) const
{
    const bool one_for_every_disk =
        (game_ == GoldBoxGame::secret_of_the_silver_blades &&
         (family == "SPRIT" || family == "CPIC")) ||
        (game_ == GoldBoxGame::death_knights_of_krynn && family == "CPIC");
    return std::string(family) + std::to_string(one_for_every_disk ? 1 : disk) + ".DAX";
}

bool AreaFiles::has_archive(const std::string &name) const
{
    try
    {
        static_cast<void>(resolve_archive(directory_, name));
        return true;
    }
    catch (const EclError &)
    {
        return false;
    }
}

std::vector<std::string> AreaFiles::disk_archives(std::string_view family, unsigned disk) const
{
    std::vector<std::string> names;
    if (const auto unnumbered = std::string(family) + ".DAX";
        game_ == GoldBoxGame::gateway_to_the_savage_frontier && has_archive(unnumbered))
    {
        names.push_back(unnumbered);
    }
    names.push_back(std::string(family) + std::to_string(disk) + ".DAX");
    return names;
}

std::string AreaFiles::disk_record_archive(std::string_view family, unsigned disk,
                                           unsigned id) const
{
    if (game_ == GoldBoxGame::death_knights_of_krynn &&
        (family == "WALLDEF" || family == "8X8D" || family == "BACK") && id >= 1 && id <= 7)
    {
        static constexpr std::array<unsigned, 7> disks{1, 4, 2, 2, 3, 3, 5};
        disk = disks[id - 1];
    }
    for (const auto &name : disk_archives(family, disk))
    {
        if (!archives_.contains(name) && !has_archive(name))
        {
            continue;
        }
        const auto &records = archive(name).records;
        if (std::any_of(records.begin(), records.end(),
                        [id](const auto &record)
                        {
                            return record.id == id;
                        }))
        {
            return name;
        }
    }
    throw EclError("Missing required " + std::string(family) + " record " + std::to_string(id) +
                   " for disk " + std::to_string(disk));
}

const std::vector<std::uint8_t> &AreaFiles::record(const std::string &archive_name,
                                                   unsigned id) const
{
    for (const auto &record : archive(archive_name).records)
    {
        if (record.id == id)
        {
            return record.bytes;
        }
    }
    throw EclError("Missing required Phlan wall/tile record " + std::to_string(id));
}

std::map<unsigned, std::vector<Equipment>> AreaFiles::item_lists(const std::string &name) const
{
    std::map<unsigned, std::vector<Equipment>> lists;
    for (const auto &record : archive(name).records)
    {
        lists[record.id] = equipment_list(record.bytes, name);
    }
    return lists;
}

// The item's type must be one of the templates: the callers check it, each
// with its own words for a record that names no type.
Equipment AreaFiles::equipment_from(const ItemRecord &item) const
{
    Equipment equipment;
    equipment.stored = item;
    equipment.base = templates_[item.type];
    equipment.bonuses = equipment_bonuses(item, equipment.base);
    // Fixed lists name their magic items as the original does ("Long
    // Sword +2 Flame Tongue"); without START.EXE's words they keep the
    // generic label and bonus. A game that names every item by its words
    // (names_every_item) names its plain items so too.
    if ((is_magic(item) || names_every_item(game_)) && !item_words_.empty())
    {
        equipment.decoded_name = item_name(item, item_words_);
        equipment.unidentified_name = item_name(item, item_words_, item.hidden_name_words);
    }

    return equipment;
}

std::vector<Equipment> AreaFiles::equipment_list(std::span<const std::uint8_t> bytes,
                                                 const std::string &source) const
{
    // The later games' records carry no name text (decode_items).
    const auto items = decode_items(bytes, game_);
    if (!items)
    {
        throw EclError("Invalid item list in " + source);
    }
    std::vector<Equipment> list;
    for (const auto &item : *items)
    {
        if (item.type >= templates_.size())
        {
            throw EclError("Invalid item type in " + source);
        }
        auto equipment = equipment_from(item);
        equipment.index = list.size();
        list.push_back(std::move(equipment));
    }
    return list;
}

std::map<unsigned, Equipment> AreaFiles::item_definitions(const std::string &name,
                                                          unsigned record_id) const
{
    constexpr std::uint8_t empty = 0xFF;
    const auto items = game_ == GoldBoxGame::death_knights_of_krynn
                           ? death_knights::decode_item_list(record(name, record_id))
                           : decode_items(record(name, record_id), game_);
    if (!items)
    {
        throw EclError("Invalid item definitions in " + name);
    }
    std::map<unsigned, Equipment> definitions;
    for (std::size_t n = 0; n < items->size(); ++n)
    {
        const auto &item = (*items)[n];
        if (item.type == empty)
        {
            continue;
        }
        if (game_ == GoldBoxGame::death_knights_of_krynn &&
            (item.type >= templates_.size() || item.magic_bonus < -10 || item.magic_bonus > 10 ||
             std::ranges::any_of(item.name_components,
                                 [this](auto word)
                                 {
                                     return word >= item_words_.size();
                                 })))
        {
            // This release's ITEM0 allocation includes trailing machine-code
            // and screen-fill bytes. Preserve them in the format reader, but
            // never expose those non-items as inventory or shop definitions.
            continue;
        }
        if (item.type >= templates_.size())
        {
            throw EclError("Invalid item type in " + name);
        }
        definitions.emplace(static_cast<unsigned>(n + 1), equipment_from(item));
    }
    return definitions;
}

namespace
{
using Animations = std::map<unsigned, std::vector<AnimationFrame>>;

// An archive's records, as one game reads them. Converting its pictures is
// most of the time a load takes, so each archive's are converted once.
using ConvertedFrom = std::pair<std::shared_ptr<const DaxDecodeResult>, GoldBoxGame>;

std::map<unsigned, Image> decode_pictures(const DaxDecodeResult &records, GoldBoxGame game)
{
    std::map<unsigned, Image> destination;

    for (const auto &record : records.records)
    {
        if (vga_art(game))
        {
            // A big picture is drawn whole, in the colors it sets.
            if (const auto picture = decode_vga_picture(record.bytes);
                picture && !picture->frames.empty())
            {
                destination.emplace(record.id, vga_rgba(picture->frames.front(),
                                                        vga_color_table(picture->palette)));
            }
            continue;
        }
        if (game == GoldBoxGame::gateway_to_the_savage_frontier)
        {
            // A record of colors alone has no frame to show.
            if (const auto picture = gateway::decode_picture(record.bytes);
                picture && !picture->frames.empty())
            {
                destination.emplace(record.id, gateway::picture_image(*picture));
            }
            continue;
        }
        auto image = decode_ega_picture(record.bytes);
        if (image)
        {
            destination.emplace(record.id, std::move(image.image));
        }
    }

    return destination;
}

Animations decode_animations(const DaxDecodeResult &records, GoldBoxGame game)
{
    Animations destination;

    for (const auto &record : records.records)
    {
        if (vga_art(game))
        {
            if (const auto animation = decode_vga_animation(record.bytes))
            {
                const auto colors = vga_color_table(animation->palette);
                std::vector<AnimationFrame> frames;
                for (const auto &frame : animation->frames)
                {
                    frames.push_back({frame.delay, vga_rgba(frame.image, colors)});
                }
                destination.emplace(record.id, std::move(frames));
            }
            continue;
        }
        if (game == GoldBoxGame::gateway_to_the_savage_frontier)
        {
            if (const auto animation = gateway::decode_animation(record.bytes))
            {
                // The original keeps at most six frames (its LoadAnimation).
                constexpr std::size_t kept_frames = 6;
                std::vector<AnimationFrame> frames;
                for (const auto &frame : *animation)
                {
                    if (frames.size() == kept_frames)
                    {
                        break;
                    }
                    frames.push_back({frame.delay, gateway::picture_image(frame.picture)});
                }
                destination.emplace(record.id, std::move(frames));
            }
            continue;
        }
        if (auto animation = decode_ega_animation(record.bytes))
        {
            destination.emplace(record.id, std::move(animation.frames));
        }
    }

    return destination;
}

} // namespace

void AreaFiles::pictures(const std::string &name, std::map<unsigned, Image> &destination) const
{
    static Memo<ConvertedFrom, std::map<unsigned, Image>> converted;
    const auto records = shared_archive(name);
    const auto kept = converted.get({records, game_},
                                    [&]
                                    {
                                        return decode_pictures(*records, game_);
                                    });

    // As emplace, this leaves a record already there as it is.
    destination.insert(kept->begin(), kept->end());
}

void AreaFiles::animations(const std::string &name,
                           std::map<unsigned, std::vector<AnimationFrame>> &destination) const
{
    static Memo<ConvertedFrom, Animations> converted;
    const auto records = shared_archive(name);
    const auto kept = converted.get({records, game_},
                                    [&]
                                    {
                                        return decode_animations(*records, game_);
                                    });

    destination.insert(kept->begin(), kept->end());
}

namespace
{

constexpr std::size_t wall_block_size = 780, slot_tiles = 70, large_set_tiles = 210,
                      common_tiles = 45;

// A LOAD PIECES bank of several blocks fills that many slots, block n's tiles
// in record id * 10 + n (the original's LoadWallSet): Valhingen Graveyard's
// LOAD PIECES 21,22,20, whose script sets the cells that keep the original
// from loading slot 2's own bank.
std::size_t bank_blocks(const AreaFiles &files, unsigned disk, unsigned id)
{
    const auto blocks =
        files.record(files.disk_record_archive("WALLDEF", disk, id), id).size() / wall_block_size;
    if (blocks == 0)
    {
        throw EclError("Invalid wall definition bank " + std::to_string(id));
    }
    return blocks;
}

WallTiles slot_tile_bank(const AreaFiles &files, unsigned disk, unsigned id, std::size_t blocks,
                         std::size_t block)
{
    const auto tile_record = blocks == 1 ? id : static_cast<unsigned>(id * 10 + block + 1);
    auto tiles = decode_wall_tiles(
        files.record(files.disk_record_archive("8X8D", disk, tile_record), tile_record));
    if (!tiles || (tiles->size() != slot_tiles && tiles->size() != large_set_tiles))
    {
        throw EclError("Invalid wall tile bank " + std::to_string(tile_record));
    }
    return std::move(*tiles);
}

// decode_wall_art, done once for the same definitions and tiles. They are the
// key themselves: the callers build both from several records.
std::shared_ptr<const std::optional<WallArtSet>>
converted_wall_art(const std::vector<std::uint8_t> &definitions, const WallTiles &tiles)
{
    static Memo<std::pair<std::vector<std::uint8_t>, WallTiles>, std::optional<WallArtSet>>
        converted;

    return converted.get({definitions, tiles},
                         [&]
                         {
                             return decode_wall_art(definitions, tiles);
                         });
}

// A bank LOAD PIECES loaded: its first slot and each block's tiles.
struct LoadedBank
{
    unsigned id{};
    std::size_t slot{};
    std::vector<WallTiles> blocks;
};

// A bank's walls in the original art, with the key of each appearance.
struct KeyedWalls
{
    WallArtSet walls;
    std::vector<std::string> keys;
};

// The walls with their new art, swapped in when first shown.
DistrictWalls
with_new_art_when_shown(KeyedWalls keyed, GoldBoxGame game,
                        const std::shared_ptr<const WallArtReplacements> &new_wall_art)
{
    if (game == GoldBoxGame::pool_of_radiance)
    {
        classify_phlan_passages(keyed.walls, keyed.keys);
    }
    if (!new_wall_art)
    {
        return DistrictWalls{std::move(keyed.walls)};
    }

    return DistrictWalls{[source = std::move(keyed), new_wall_art]
                         {
                             return with_replacements(source.walls, source.keys, *new_wall_art);
                         }};
}

// A bank's walls. A block of 70 tiles names the view's space of symbols: the
// original adds 70 for each slot past the bank's first to every symbol from
// the shared set's last (45) up, and one past the space is drawn blank. A
// large block of 210 names the shared 45 as 1 to 45 and its own tiles as 46
// to 255, in whatever slot it is (docs/PROJECT-REFERENCE.md).
KeyedWalls wall_bank(const AreaFiles &files, unsigned disk, const LoadedBank &bank,
                     const WallTiles &symbols)
{
    const auto archive = files.disk_record_archive("WALLDEF", disk, bank.id);
    const auto &definition = files.record(archive, bank.id);
    WallArtSet walls;
    for (std::size_t block = 0; block < bank.blocks.size(); ++block)
    {
        const auto first =
            definition.begin() + static_cast<std::ptrdiff_t>(block * wall_block_size);
        std::vector<std::uint8_t> block_definition(first, first + wall_block_size);
        const auto &tiles = bank.blocks[block];
        WallTiles large_symbols;
        if (tiles.size() == large_set_tiles)
        {
            large_symbols.assign(symbols.begin(), symbols.begin() + 1 + common_tiles);
            large_symbols.insert(large_symbols.end(), tiles.begin(), tiles.end());
        }
        else
        {
            for (auto &symbol : block_definition)
            {
                if (symbol >= common_tiles)
                {
                    const auto shifted = symbol + slot_tiles * bank.slot;
                    symbol = shifted < symbols.size() ? static_cast<std::uint8_t>(shifted) : 0;
                }
            }
        }
        const auto converted =
            converted_wall_art(block_definition, large_symbols.empty() ? symbols : large_symbols);
        const auto &decoded = *converted;
        if (!decoded || decoded->appearances.size() != 5)
        {
            throw EclError("Invalid wall definition bank " + std::to_string(bank.id));
        }
        walls.appearances.insert(walls.appearances.end(), decoded->appearances.begin(),
                                 decoded->appearances.end());
    }

    auto keys = wall_appearance_keys(archive, bank.id, walls.appearances.size());
    return {std::move(walls), std::move(keys)};
}

} // namespace

DistrictWalls load_wall_art(const AreaFiles &files, unsigned disk,
                            const std::array<unsigned, 3> &pieces,
                            const std::shared_ptr<const WallArtReplacements> &new_wall_art)
{
    if (files.game() == GoldBoxGame::death_knights_of_krynn)
    {
        KeyedWalls keyed;
        auto &walls = keyed.walls;
        walls.appearances.resize(15);
        walls.originals.resize(15);
        keyed.keys.resize(15);
        bool any_bank = false;
        for (std::size_t slot = 0; slot < pieces.size(); ++slot)
        {
            const auto bank = pieces[slot];
            if (bank == no_wall_bank || bank == 127)
            {
                continue;
            }
            const auto archive = files.disk_record_archive("WALLDEF", disk, bank);
            const auto &bytes = files.record(archive, bank);
            const auto tiles = decode_wall_tiles(
                files.record(files.disk_record_archive("8X8D", disk, bank), bank));
            auto decoded = tiles ? *converted_wall_art(bytes, *tiles) : std::nullopt;
            if (!decoded || decoded->appearances.size() + slot * 5 > 15)
            {
                throw EclError("Invalid Death Knights wall bank " + std::to_string(bank));
            }

            const auto keys =
                wall_appearance_keys(archive, bank, bytes.size() / wall_block_size * 5);

            if (keys.size() != decoded->appearances.size())
            {
                throw EclError("Invalid Death Knights wall bank " + std::to_string(bank));
            }

            std::copy(decoded->appearances.begin(), decoded->appearances.end(),
                      walls.appearances.begin() + slot * 5);
            std::copy(keys.begin(), keys.end(), keyed.keys.begin() + slot * 5);
            any_bank = true;
            if (slot == 0)
            {
                auto backdrop = decode_ega_picture(
                    files.record(files.disk_record_archive("BACK", disk, bank), bank));
                auto sky = decode_ega_picture(files.record("SKYGRND.DAX", 2));
                if (!backdrop || !sky)
                {
                    throw EclError("Invalid Death Knights backdrop");
                }
                walls.indoor_backdrop = std::move(backdrop.image);
                walls.sky_backdrop = std::move(sky.image);
            }
        }

        if (!any_bank)
        {
            return DistrictWalls{std::move(walls)};
        }

        return with_new_art_when_shown(std::move(keyed), files.game(), new_wall_art);
    }
    // The view draws every slot's walls from one space of symbols: blank, the
    // shared 45, then each slot's first 70. A slot left empty is blank, and a
    // wall may draw on the slots beside its own (docs/PROJECT-REFERENCE.md).
    WallTiles symbols(1 + common_tiles + slot_tiles * pieces.size());
    auto common = decode_wall_tiles(files.record("8X8D1.DAX", 203));
    if (!common || common->size() != common_tiles)
    {
        throw EclError("Invalid common wall tiles");
    }
    std::copy(common->begin(), common->end(), symbols.begin() + 1);
    std::vector<LoadedBank> loaded;
    for (std::size_t slot = 0; slot < pieces.size();)
    {
        const auto id = pieces[slot];
        if (id == no_wall_bank)
        {
            ++slot;
            continue;
        }
        const auto blocks = bank_blocks(files, disk, id);
        if (slot + blocks > pieces.size())
        {
            throw EclError("Invalid wall definition bank " + std::to_string(id));
        }
        LoadedBank bank{id, slot, {}};
        for (std::size_t block = 0; block < blocks; ++block)
        {
            auto tiles = slot_tile_bank(files, disk, id, blocks, block);
            std::copy(tiles.begin(), tiles.begin() + slot_tiles,
                      symbols.begin() + static_cast<std::ptrdiff_t>(1 + common_tiles +
                                                                    slot_tiles * (slot + block)));
            bank.blocks.push_back(std::move(tiles));
        }
        loaded.push_back(std::move(bank));
        slot += blocks;
    }

    KeyedWalls keyed;
    auto &walls = keyed.walls;
    // Three five-appearance slots, each from its LOAD PIECES bank.
    std::size_t next_slot = 0;
    for (const auto &bank : loaded)
    {
        for (; next_slot < bank.slot; ++next_slot)
        {
            walls.appearances.resize(walls.appearances.size() + 5);
            keyed.keys.resize(walls.appearances.size());
        }

        auto filled = wall_bank(files, disk, bank, symbols);
        walls.appearances.insert(walls.appearances.end(), filled.walls.appearances.begin(),
                                 filled.walls.appearances.end());
        keyed.keys.insert(keyed.keys.end(), filled.keys.begin(), filled.keys.end());
        next_slot = bank.slot + filled.walls.appearances.size() / 5;
    }
    for (; next_slot < pieces.size(); ++next_slot)
    {
        walls.appearances.resize(walls.appearances.size() + 5);
        keyed.keys.resize(walls.appearances.size());
    }

    walls.originals.resize(walls.appearances.size());

    if (loaded.empty())
    {
        return DistrictWalls{std::move(walls)};
    }

    return with_new_art_when_shown(std::move(keyed), files.game(), new_wall_art);
}

std::optional<Image> first_vga_frame(const AreaFiles &files, const std::string &archive,
                                     unsigned record, std::optional<std::uint8_t> clear)
{
    if (!files.has_archive(archive))
    {
        return std::nullopt;
    }
    const auto &records = files.archive(archive).records;
    const auto found = std::ranges::find(records, record, &DaxRecord::id);
    const auto picture = found == records.end() ? std::nullopt : decode_vga_picture(found->bytes);
    if (!picture || picture->frames.empty())
    {
        return std::nullopt;
    }
    return vga_rgba(picture->frames.front(), vga_color_table(picture->palette), clear);
}

namespace
{

// One wall set of the 256-color engine: WALLDEF1 record `set` drawn from the
// tiles of 8X8D1 record `set` in the colors they set, with its backdrops.
WallArtSet decode_vga_wall_set(const AreaFiles &files, unsigned set, unsigned disk)
{
    // The original draws its tiles through color 13 (its Load8x8Set).
    constexpr std::uint8_t see_through = 13;
    const auto number = std::to_string(disk);
    const auto tiles = decode_vga_picture(files.record("8X8D" + number + ".DAX", set));
    const auto views =
        tiles ? decode_vga_wall_art(files.record("WALLDEF" + number + ".DAX", set), *tiles)
              : std::nullopt;
    if (!views)
    {
        throw EclError("Invalid wall set " + std::to_string(set));
    }
    const auto colors = vga_color_table(tiles->palette);
    WallArtSet walls;
    for (const auto &appearance : *views)
    {
        std::array<Image, 10> images;
        for (std::size_t view = 0; view < images.size(); ++view)
        {
            images[view] = vga_rgba(appearance[view], colors, see_through);
        }
        walls.appearances.push_back(std::move(images));
    }
    walls.originals.resize(walls.appearances.size());
    // Its backdrops: BACK1's picture of the set's number indoors, and the
    // daytime sky (SKYGRND 1), drawn through color 13, elsewhere.
    constexpr unsigned daytime_sky = 1;
    walls.indoor_backdrop = first_vga_frame(files, "BACK" + number + ".DAX", set, std::nullopt);
    // The Buck Rogers games' backdrop out of doors is their disk's BACK
    // picture 80h past the set's (view3d.pas LoadBackdrop), drawn over the
    // sky's color as the original blits it (BlitTileClipped).
    walls.sky_backdrop =
        is_buck_rogers(files.game())
            ? first_vga_frame(files, "BACK" + number + ".DAX", set + 0x80, see_through)
            : first_vga_frame(files, "SKYGRND.DAX", daytime_sky, see_through);
    return walls;
}

// The same, converted once for the archives it is drawn from.
std::shared_ptr<const WallArtSet> vga_wall_set(const AreaFiles &files, unsigned set, unsigned disk)
{
    using Records = std::shared_ptr<const DaxDecodeResult>;
    using Key = std::tuple<GoldBoxGame, unsigned, unsigned, std::array<Records, 4>>;
    static Memo<Key, WallArtSet> converted;
    const auto number = std::to_string(disk);
    const auto records = [&files](const std::string &name)
    {
        return files.has_archive(name) ? files.shared_archive(name) : Records{};
    };
    const Key key{files.game(),
                  set,
                  disk,
                  {records("8X8D" + number + ".DAX"), records("WALLDEF" + number + ".DAX"),
                   records("BACK" + number + ".DAX"),
                   is_buck_rogers(files.game()) ? Records{} : records("SKYGRND.DAX")}};

    return converted.get(key,
                         [&]
                         {
                             return decode_vga_wall_set(files, set, disk);
                         });
}

} // namespace

WallArtSet load_vga_wall_art(const AreaFiles &files, const std::array<unsigned, 3> &slots,
                             unsigned disk)
{
    // A slot's set copies its appearances into that slot and the ones after
    // it (the original's LoadWallSet), so a later slot's set covers what an
    // earlier one spilled; 0 or 255 leaves a slot as it is. The view's
    // backdrops are the first slot's set's.
    constexpr unsigned no_set = 0;
    constexpr std::size_t slot_appearances = 5;
    WallArtSet walls;
    for (std::size_t slot = 0; slot < slots.size(); ++slot)
    {
        if (slots[slot] == no_set || slots[slot] == no_wall_bank)
        {
            continue;
        }
        auto set = *vga_wall_set(files, slots[slot], disk);
        const auto first = slot * slot_appearances;
        if (walls.appearances.size() < first + set.appearances.size())
        {
            walls.appearances.resize(first + set.appearances.size());
        }
        std::ranges::move(set.appearances,
                          walls.appearances.begin() + static_cast<std::ptrdiff_t>(first));
        if (slot == 0)
        {
            walls.indoor_backdrop = std::move(set.indoor_backdrop);
            walls.sky_backdrop = std::move(set.sky_backdrop);
        }
    }
    walls.originals.resize(walls.appearances.size());
    return walls;
}

std::shared_ptr<PhlanResources>
load_district(const AreaFiles &files, const MapCatalog &maps, const AreaSource &area,
              const DistrictMap &geo,
              const std::shared_ptr<const WallArtReplacements> &new_wall_art,
              const std::vector<Image> &terrain_art)
{
    const auto bank = std::to_string(area.bank);
    auto district = std::make_shared<PhlanResources>();
    const auto area_map = maps.find({"GEO" + bank + ".DAX", static_cast<std::uint8_t>(geo.id)});
    if (!area_map)
    {
        throw EclError("Missing area map GEO" + bank + ":" + std::to_string(geo.id));
    }
    district->map = area_map->get();
    district->script = area.script;
    district->shared_with = geo.shared_with;
    district->bank = area.bank;
    district->pieces = geo.pieces;
    // Pools of Darkness's TREASURE names its items itself: it has no lists.
    // The Buck Rogers games' TREASURE names ITEM0's templates too, and their
    // walls are the 256-color engine's, each disk's own (docs/PROJECT-REFERENCE.md).
    const bool buck_rogers = is_buck_rogers(files.game());
    const bool vga = vga_art(files.game());
    if (!vga && files.game() != GoldBoxGame::death_knights_of_krynn)
    {
        district->treasure = files.item_lists("ITEM" + bank + ".DAX");
    }

    district->wall_art =
        vga ? DistrictWalls{load_vga_wall_art(files, geo.pieces, buck_rogers ? area.bank : 1)}
            : load_wall_art(files, area.bank, geo.pieces, new_wall_art);
    // Gateway to the Savage Frontier has no sprite files.
    if (files.game() != GoldBoxGame::gateway_to_the_savage_frontier)
    {
        district->sprite_archive = read_archive(
            resolve_archive(files.directory(), files.disk_archive("SPRIT", area.bank)));
    }
    district->combat_archive =
        read_archive(resolve_archive(files.directory(), files.disk_archive("CPIC", area.bank)));
    district->terrain_art = terrain_art;
    // Secret of the Silver Blades has no portraits for its scripts.
    for (auto [family, destination] :
         {std::pair{"HEAD", &district->heads}, std::pair{"BODY", &district->bodies}})
    {
        for (const auto &name : files.disk_archives(family, area.bank))
        {
            if (files.has_archive(name))
            {
                files.pictures(name, *destination);
            }
        }
    }
    for (const auto &name : files.disk_archives("PIC", area.bank))
    {
        files.pictures(name, district->pictures);
        files.animations(name, district->animations);
    }
    return district;
}

} // namespace opengold::por::detail
