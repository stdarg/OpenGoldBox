#include "opengold/game_census.h"

#include "archive_io.h"
#include "census_rows.h"
#include "ua_census.h"
#include "opengold/ail_files.h"
#include "opengold/buck_rogers_records.h"
#include "opengold/character_art.h"
#include "opengold/curse_records.h"
#include "opengold/death_knights_records.h"
#include "opengold/ecl.h"
#include "opengold/formats.h"
#include "opengold/gateway_formats.h"
#include "opengold/geo_map.h"
#include "opengold/music_bank.h"
#include "opengold/path_text.h"
#include "opengold/pool_radiance.h"
#include "opengold/por_sound.h"
#include "opengold/treasures_texts.h"
#include "opengold/ua_media.h"
#include "opengold/vga_picture.h"
#include "opengold/vace_film.h"
#include "opengold/wall_art.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace opengold
{
namespace
{

using census_detail::extension;
using census_detail::GameFile;
using census_detail::read_bytes;
using census_detail::require;
using census_detail::RowBuilder;
using Bytes = std::vector<std::uint8_t>;

// The file's name without its extension and without the disk number at its end:
// "ECL3.DAX" is "ECL", "8X8D1.DAX" is "8X8D".
std::string family(std::string_view name)
{
    auto stem = std::string(name.substr(0, name.find('.')));
    while (stem.size() > 1 && stem.back() >= '0' && stem.back() <= '9')
    {
        stem.pop_back();
    }
    return stem;
}

bool is_program_file(const GameFile &file)
{
    static const std::set<std::string> programs{"EXE", "OVR", "COM", "BAT", "CFG", "DRV"};
    return file.name != "START.EXE" && programs.contains(extension(file.name));
}

std::vector<DaxRecord> archive_records(const GameFile &file)
{
    auto archive = decode_dax_archive(read_bytes(file.path));
    if (!archive)
    {
        throw std::runtime_error("not a valid DAX archive");
    }
    return std::move(archive.records);
}

std::string record_name(const GameFile &file, const DaxRecord &record)
{
    return file.name + " record " + std::to_string(record.id);
}

// Each record of each file through one decoder.
void check_records(RowBuilder &row, const std::vector<GameFile> &files,
                   const std::function<void(const GameFile &, const DaxRecord &)> &decode)
{
    for (const auto &file : files)
    {
        row.add_file(file.name);
        std::vector<DaxRecord> records;
        try
        {
            records = archive_records(file);
        }
        catch (const std::exception &error)
        {
            row.check(file.name,
                      [&error]
                      {
                          throw std::runtime_error(error.what());
                      });
            continue;
        }
        for (const auto &record : records)
        {
            row.check(record_name(file, record),
                      [&]
                      {
                          decode(file, record);
                      });
        }
    }
}

void check_creature(GoldBoxGame game, const Bytes &bytes)
{
    if (game == GoldBoxGame::unlimited_adventures)
    {
        throw std::runtime_error("this game's creature records are not decoded yet");
    }
    if (is_buck_rogers(game))
    {
        require(buck_rogers::decode_creature(bytes).has_value(), "not a creature record");
        return;
    }
    require(por::decode_character(bytes, game).has_value(), "not a creature record");
}

void check_script(GoldBoxGame game, const GameFile &file, const DaxRecord &record)
{
    const auto program = por::EclProgram::decode(record.bytes, record_name(file, record), game);
    // A path reached only by falling through an ON GOTO is the walker's guess:
    // scripts keep the choice in range, and data may follow the ON GOTO.
    const auto walk = por::walk_reachable(program);
    for (const auto &error : walk.errors)
    {
        if (!error.fallthrough_from)
        {
            throw std::runtime_error("instruction at " + std::to_string(error.address) + ": " +
                                     error.message);
        }
    }
    // The Buck Rogers games' 3Bh and 3Ch never move on: a script that reached
    // one would hang the original.
    if (is_buck_rogers(game))
    {
        for (const auto &instruction : walk.instructions)
        {
            require(instruction.opcode != 0x3B && instruction.opcode != 0x3C,
                    "a script reaches a command that never ends");
        }
    }
}

// A picture, or an animation whose frames are pictures.
void check_picture(const Bytes &bytes)
{
    require(decode_ega_picture(bytes) || decode_ega_animation(bytes),
            "neither a picture nor an animation");
}

void check_combat_icon(const GameFile &file, const DaxRecord &record)
{
    const auto bytes = read_bytes(file.path);
    require(static_cast<bool>(decode_ega_combat_icon(bytes, record.id, 0)), "not a combat icon");
}

// Gateway to the Savage Frontier's pictures carry a color header
// (docs/PROJECT-REFERENCE.md); every frame is drawn to be sure its colors read.
void check_color_header_picture(const Bytes &bytes)
{
    if (const auto picture = gateway::decode_picture(bytes))
    {
        for (std::size_t frame = 0; frame < picture->frames.size(); ++frame)
        {
            static_cast<void>(gateway::picture_image(*picture, frame));
        }
        return;
    }
    const auto animation = gateway::decode_animation(bytes);
    require(animation.has_value(), "neither a picture nor an animation");
    for (const auto &frame : *animation)
    {
        static_cast<void>(gateway::picture_image(frame.picture));
    }
}

struct ColorHeaderFamily
{
    std::string_view name, description;
    std::function<void(const GameFile &, const DaxRecord &)> decode;
};

// Gateway's decoders in place of the earlier games' for the families whose
// format it changed: pictures and combat icons with a color header, and its
// digitized sound effects.
std::vector<ColorHeaderFamily> color_header_families()
{
    const auto picture = [](const GameFile &, const DaxRecord &record)
    {
        check_color_header_picture(record.bytes);
    };
    const auto combat_icon = [](const GameFile &, const DaxRecord &record)
    {
        require(gateway::decode_picture(record.bytes).has_value(), "not a combat icon");
    };
    std::vector<ColorHeaderFamily> families;
    for (const auto *name : {"HEAD", "BODY", "PIC", "TITLE", "BIGPIC", "SKY"})
    {
        families.push_back({name, "pictures", picture});
    }
    for (const auto *name : {"CPIC", "COMSPR", "DUNGCOM", "RANDCOM", "WILDCOM"})
    {
        families.push_back({name, "combat icons", combat_icon});
    }
    families.push_back({"ZOUNDS", "sound effects", [](const GameFile &, const DaxRecord &record)
                        {
                            require(
                                gateway::decode_sound_sample(record.id, record.bytes).has_value(),
                                "not a sound effect");
                        }});
    return families;
}

// A record of the music driver's archive: the driver program, or one of its
// parameter blocks of instruments and songs.
void check_music(GoldBoxGame game, const Bytes &bytes)
{
    if (is_music_driver(bytes, game))
    {
        return;
    }
    require(decode_music_bank(bytes, game).has_value(), "neither the music driver nor its songs");
}

void check_sprite(const GameFile &file, const DaxRecord &record)
{
    require(!record.bytes.empty(), "empty sprite");
    const auto bytes = read_bytes(file.path);
    for (std::uint8_t frame = 0; frame < record.bytes[0]; ++frame)
    {
        require(static_cast<bool>(decode_ega_sprite(bytes, record.id, frame)),
                "a sprite frame does not decode");
    }
}

const Bytes *find_record(const std::vector<DaxRecord> &records, unsigned id)
{
    const auto found = std::find_if(records.begin(), records.end(),
                                    [id](const DaxRecord &record)
                                    {
                                        return record.id == id;
                                    });
    return found == records.end() ? nullptr : &found->bytes;
}

// A wall definition block is drawn with the shared tiles (8X8D1 record 203) and
// the tiles of its own disk's 8X8D file: record id, or id * 10 + n for block n
// of a bank of several blocks (the original's LoadWallSet).
void check_wall_art(GoldBoxGame game, const std::map<std::string, GameFile> &by_name,
                    const GameFile &file, const DaxRecord &record)
{
    constexpr std::size_t block_size = 780;
    const auto blocks = record.bytes.size() / block_size;
    require(blocks > 0 && record.bytes.size() % block_size == 0, "not whole wall blocks");
    if (game == GoldBoxGame::death_knights_of_krynn)
    {
        // Each DKK bank has its complete 256-symbol sheet, shared by all
        // appearances in this definition record rather than split by block.
        const auto disk = file.name.substr(std::string_view("WALLDEF").size());
        const auto local_file = by_name.find("8X8D" + disk);
        require(local_file != by_name.end(), "the wall bank's 8X8D file is missing");
        const auto local = archive_records(local_file->second);
        const auto *bank = find_record(local, record.id);
        require(bank != nullptr, "the wall bank's tile sheet is missing");
        const auto tiles = por::decode_wall_tiles(*bank);
        require(tiles.has_value(), "the wall bank's tile sheet does not decode");
        const auto art = por::decode_wall_art(record.bytes, *tiles);
        require(art && art->appearances.size() == 5 * blocks, "not Death Knights wall art");
        return;
    }
    const auto shared_file = by_name.find("8X8D1.DAX");
    require(shared_file != by_name.end(), "8X8D1.DAX is missing");
    const auto shared = archive_records(shared_file->second);
    const auto *common = find_record(shared, 203);
    require(common != nullptr, "8X8D1.DAX has no shared tiles");
    por::WallTiles tiles(1); // Tile zero is blank.
    const auto common_tiles = por::decode_wall_tiles(*common);
    require(common_tiles.has_value(), "the shared tiles do not decode");
    tiles.insert(tiles.end(), common_tiles->begin(), common_tiles->end());

    const auto disk = file.name.substr(std::string_view("WALLDEF").size());
    const auto local_file = by_name.find("8X8D" + disk);
    require(local_file != by_name.end(), "the disk's 8X8D file is missing");
    const auto local = archive_records(local_file->second);
    for (std::size_t block = 0; block < blocks; ++block)
    {
        const auto id = blocks == 1 ? record.id : record.id * 10 + block + 1;
        const auto *bank = find_record(local, static_cast<unsigned>(id));
        // Pool of Radiance's Phlan block 0 is drawn with tiles 101 to 103 (rolf_tour.cpp).
        if (bank == nullptr && record.id == 0)
        {
            bank = find_record(local, static_cast<unsigned>(100 + block + 1));
        }
        require(bank != nullptr, "its tiles are missing");
        const auto block_tiles = por::decode_wall_tiles(*bank);
        require(block_tiles.has_value(), "its tiles do not decode");
        tiles.insert(tiles.end(), block_tiles->begin(), block_tiles->end());
    }
    // The original draws every wall from one space of symbols: the shared ones,
    // then the three slots' tiles, 70 a slot. Secret of the Silver Blades'
    // walls also use the tiles of the sets loaded beside them (docs/PROJECT-REFERENCE.md),
    // which this record alone cannot name, so the slots it leaves free are blank.
    constexpr std::size_t symbol_space = 1 + 45 + 3 * 70;
    tiles.resize(std::max(tiles.size(), symbol_space));
    const auto art = por::decode_wall_art(record.bytes, tiles);
    require(art.has_value() && art->appearances.size() == 5 * blocks, "not wall art");
}

// Pools of Darkness and Treasures draw in 256 colors: their pictures, tiles and
// icons share one layout, their PIC and SPRIT animations another
// (docs/PROJECT-REFERENCE.md).
bool uses_vga_pictures(GoldBoxGame game)
{
    return game == GoldBoxGame::pools_of_darkness ||
           game == GoldBoxGame::treasures_of_the_savage_frontier;
}

void check_vga_picture(const Bytes &bytes)
{
    require(decode_vga_picture(bytes).has_value(), "not a 256-color picture");
}

void check_vga_tiles(const Bytes &bytes)
{
    const auto tiles = decode_vga_picture(bytes);
    require(tiles && tiles->frames.front().width == 8 && tiles->frames.front().height == 8,
            "not 8x8 tiles");
}

// A wall definition record is drawn with the record of its own id in its own
// disk's 8X8D file (the original's LoadWallSet and Load8x8Set). Pools of
// Darkness and Treasures have one disk; Countdown to Doomsday has six.
void check_vga_wall_art(const std::map<std::string, GameFile> &by_name, const GameFile &file,
                        const DaxRecord &record)
{
    const auto disk = file.name.substr(std::string_view("WALLDEF").size());
    const auto tile_file = by_name.find("8X8D" + disk);
    require(tile_file != by_name.end(), "the disk's 8X8D file is missing");
    const auto tile_records = archive_records(tile_file->second);
    const auto *tile_record = find_record(tile_records, record.id);
    require(tile_record != nullptr, "its tiles are missing");
    const auto tiles = decode_vga_picture(*tile_record);
    require(tiles.has_value(), "its tiles do not decode");
    require(por::decode_vga_wall_art(record.bytes, *tiles).has_value(), "not wall art");
}

// Treasures' BORD.DAX: the frames' tiles and pictures, the font (record 8, a
// picture of 64 glyphs), the frames' tile runs, and two name tables.
void check_border_record(const DaxRecord &record)
{
    switch (record.id)
    {
    case 7:
        require(treasures::decode_border_runs(record.bytes).has_value(),
                "not runs of border tiles");
        return;
    case 9:
        require(treasures::decode_name_table(record.bytes, 37).has_value(), "not the effect names");
        return;
    case 10:
        require(treasures::decode_name_table(record.bytes, 20).has_value(), "not the item words");
        return;
    default:
        check_vga_picture(record.bytes);
    }
}

void check_names_and_sounds(RowBuilder &row, GoldBoxGame game, const GameFile &start,
                            const std::filesystem::path &folder)
{
    row.add_file(start.name);
    const auto image = por::unpack_sound_executable(read_bytes(start.path));
    row.check(start.name + " item names",
              [&]
              {
                  require(por::decode_item_words(image, game).has_value(), "no item name table");
              });
    // The Buck Rogers games have no spells.
    if (!is_buck_rogers(game))
    {
        row.check(start.name + " spell names",
                  [&]
                  {
                      require(por::decode_spell_names(image, game).has_value(),
                              "no spell name table");
                  });
    }
    row.check(start.name + " sound effects",
              [&]
              {
                  const auto effects = por::load_sound_effects(folder, game);
                  require(std::any_of(effects.begin(), effects.end(),
                                      [](const por::SoundEffect &effect)
                                      {
                                          return effect.audible();
                                      }),
                          "no audible sound effect");
              });
}

bool is_film_file(const GameFile &file)
{
    const auto kind = extension(file.name);
    return kind == "ACF" || kind == "BMA";
}

// Pools of Darkness' opening and ending films: each a control file (.ACF) and
// its frames (.BMA), played by VACE.EXE (docs/PROJECT-REFERENCE.md, "The opening and ending films").
// One piece a film.
void add_film_row(GameCensus &census, const std::map<std::string, GameFile> &by_name,
                  const std::vector<GameFile> &film_files)
{
    if (film_files.empty())
    {
        return;
    }
    RowBuilder row("FILM: opening and ending films");
    std::set<std::string> films;
    for (const auto &file : film_files)
    {
        row.add_file(file.name);
        films.insert(file.name.substr(0, file.name.rfind('.')));
    }
    for (const auto &film : films)
    {
        row.check(film + " film",
                  [&]
                  {
                      const auto control = by_name.find(film + ".ACF");
                      const auto frames = by_name.find(film + ".BMA");
                      require(control != by_name.end() && frames != by_name.end(),
                              "needs both its .ACF and its .BMA");
                      require(decode_vace_film(read_bytes(control->second.path),
                                               read_bytes(frames->second.path))
                                  .has_value(),
                              "not a film");
                  });
    }
    census.rows.push_back(std::move(row).take());
}

// Matrix Cubed's music through the Audio Interface Library (docs/PROJECT-REFERENCE.md,
// "Files"): the XMI songs, the drivers, the global timbre library, and the
// bank and catalog the library was made from.
bool is_ail_file(const GameFile &file)
{
    static const std::set<std::string, std::less<>> kinds{"XMI", "ADV", "AD", "BNK", "CAT"};
    return kinds.contains(extension(file.name));
}

std::vector<ail::GlobalTimbre> timbre_library(const std::map<std::string, GameFile> &by_name)
{
    const auto library = by_name.find("FATV9.AD");
    require(library != by_name.end(), "FATV9.AD is missing");
    auto timbres = ail::decode_global_timbre_library(read_bytes(library->second.path));
    require(timbres.has_value(), "FATV9.AD is not a timbre library");
    return std::move(*timbres);
}

// Each song is a piece; it decodes when every timbre it asks for is in the
// library, as the game needs to play it (xmidi.pas StartSequence).
void add_song_row(GameCensus &census, const std::map<std::string, GameFile> &by_name,
                  const std::vector<GameFile> &songs)
{
    RowBuilder row("XMI: songs");
    for (const auto &file : songs)
    {
        row.add_file(file.name);
        std::optional<std::vector<ua::XmiSequence>> sequences;
        try
        {
            sequences = ua::decode_xmi(read_bytes(file.path));
        }
        catch (const std::exception &)
        {
            sequences.reset();
        }
        if (!sequences)
        {
            row.check(file.name,
                      []
                      {
                          require(false, "not XMI music");
                      });
            continue;
        }
        for (std::size_t sequence = 0; sequence < sequences->size(); ++sequence)
        {
            row.check(file.name + " sequence " + std::to_string(sequence),
                      [&]
                      {
                          const auto &song = (*sequences)[sequence];
                          require(!song.events.empty(), "no events");
                          const auto timbres = timbre_library(by_name);
                          for (const auto &[patch, bank] : song.timbres)
                          {
                              require(std::any_of(timbres.begin(), timbres.end(),
                                                  [&](const ail::GlobalTimbre &timbre)
                                                  {
                                                      return timbre.patch == patch &&
                                                             timbre.bank == bank;
                                                  }),
                                      "a timbre it asks for is not in FATV9.AD");
                          }
                      });
        }
    }
    census.rows.push_back(std::move(row).take());
}

// The library was built from the catalog's assignments of the bank's
// instruments: every instrument the catalog names is in the bank, and every
// timbre of the library is in the catalog.
void check_timbre_sources(const std::map<std::string, GameFile> &by_name, const GameFile &catalog)
{
    const auto bank_file = by_name.find("FATV9.BNK");
    require(bank_file != by_name.end(), "FATV9.BNK is missing");
    const auto bank = ail::decode_instrument_bank(read_bytes(bank_file->second.path));
    require(bank.has_value(), "FATV9.BNK is not an instrument bank");
    const auto assignments = ail::decode_timbre_catalog(read_bytes(catalog.path));
    require(assignments.has_value(), "not a timbre catalog");
    const auto lower = [](std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(),
                       [](unsigned char c)
                       {
                           return static_cast<char>(std::tolower(c));
                       });
        return text;
    };
    std::set<std::string, std::less<>> instruments;
    for (const auto &instrument : *bank)
    {
        instruments.insert(lower(instrument.name));
    }
    std::set<std::pair<int, int>> catalogued;
    for (const auto &timbre : *assignments)
    {
        require(instruments.contains(lower(timbre.instrument)),
                "the catalog names an instrument the bank lacks");
        catalogued.emplace(timbre.bank, timbre.patch);
    }
    for (const auto &timbre : timbre_library(by_name))
    {
        require(catalogued.contains({timbre.bank, timbre.patch}),
                "the library holds a timbre the catalog lacks");
    }
}

void add_ail_rows(GameCensus &census, const std::map<std::string, GameFile> &by_name,
                  const std::vector<GameFile> &files)
{
    if (files.empty())
    {
        return;
    }
    std::vector<GameFile> songs;
    RowBuilder drivers("ADV: music drivers (recognized, never run)");
    RowBuilder library("AD: the global timbre library");
    RowBuilder sources("BNK, CAT: the timbre library's sources (the game never opens them)");
    for (const auto &file : files)
    {
        const auto kind = extension(file.name);
        if (kind == "XMI")
        {
            songs.push_back(file);
        }
        else if (kind == "ADV")
        {
            drivers.add_file(file.name);
            drivers.check(file.name,
                          [&file]
                          {
                              require(ail::decode_driver(read_bytes(file.path)).has_value(),
                                      "not an AIL driver");
                          });
        }
        else if (kind == "AD")
        {
            library.add_file(file.name);
            library.check(file.name,
                          [&by_name]
                          {
                              require(!timbre_library(by_name).empty(), "no timbres");
                          });
        }
        else if (kind == "BNK")
        {
            sources.add_file(file.name);
            sources.check(file.name,
                          [&file]
                          {
                              require(
                                  ail::decode_instrument_bank(read_bytes(file.path)).has_value(),
                                  "not an instrument bank");
                          });
        }
        else
        {
            sources.add_file(file.name);
            sources.check(file.name,
                          [&]
                          {
                              check_timbre_sources(by_name, file);
                          });
        }
    }
    add_song_row(census, by_name, songs);
    for (auto *row : {&drivers, &library, &sources})
    {
        if (auto taken = std::move(*row).take(); taken.pieces > 0)
        {
            census.rows.push_back(std::move(taken));
        }
    }
}

// Files in a game's folder that are not the game's: the original never opens
// them. Matrix Cubed's copy holds two scrambled text fragments and an empty
// folder (docs/PROJECT-REFERENCE.md, "Files").
bool is_foreign_file(GoldBoxGame game, std::string_view name)
{
    return game == GoldBoxGame::matrix_cubed &&
           (name == "SEG00036.001" || name == "SEG00036.002" || name == "JOURNAL/");
}

// A saved game the original wrote into its own folder (saveload.pas SaveGame:
// SAVGAM, the slot's letter, .DAT).
bool is_saved_game(const GameFile &file)
{
    return file.name.starts_with("SAVGAM") && extension(file.name) == "DAT";
}

// Whether a folder, named with its slash, holds the player's saved games and not
// the game's data. Every game saves in SAVE. Death Knights also takes Champions
// of Krynn's from SAVE_CH, the folder its DKK.CFG names as shipped.
[[nodiscard]] bool is_save_folder(std::string_view directory, GoldBoxGame game)
{
    static constexpr std::array<std::pair<GoldBoxGame, std::string_view>, 1> also_saves{
        {{GoldBoxGame::death_knights_of_krynn, "SAVE_CH/"}}};

    return directory == "SAVE/" ||
           std::ranges::find(also_saves, std::pair{game, directory}) != also_saves.end();
}

using RecordDecoder = std::function<void(const GameFile &, const DaxRecord &)>;

struct FamilyDecoder
{
    std::string_view description;
    RecordDecoder decode;
};

// The 256-color games' pictures in place of the EGA games' decoders, and the
// files only those games have.
void add_vga_decoders(std::map<std::string, FamilyDecoder, std::less<>> &decoders,
                      const std::map<std::string, GameFile> &by_name)
{
    const auto picture = [](const GameFile &, const DaxRecord &record)
    {
        check_vga_picture(record.bytes);
    };
    const auto picture_or_animation = [](const GameFile &, const DaxRecord &record)
    {
        require(decode_vga_animation(record.bytes) || decode_vga_picture(record.bytes),
                "neither a 256-color picture nor an animation");
    };
    const auto sprite = [](const GameFile &, const DaxRecord &record)
    {
        require(decode_vga_animation(record.bytes).has_value(), "not a 256-color sprite");
    };
    const auto tiles_and_font = [](const GameFile &file, const DaxRecord &record)
    {
        if (record.id == 201 && file.name == "8X8D0.DAX")
        {
            require(decode_game_font(record.bytes).has_value(), "not the font");
            return;
        }
        check_vga_tiles(record.bytes);
    };
    const auto wall_art = [&by_name](const GameFile &file, const DaxRecord &record)
    {
        check_vga_wall_art(by_name, file, record);
    };
    const auto border = [](const GameFile &, const DaxRecord &record)
    {
        check_border_record(record);
    };
    const auto luck_text = [](const GameFile &, const DaxRecord &record)
    {
        require(treasures::decode_luck_text(record.bytes).has_value(), "not a text");
    };
    const std::array<std::pair<std::string_view, FamilyDecoder>, 20> vga_families{{
        {"TITLE", {"pictures", picture}},
        {"BIGPIC", {"pictures", picture}},
        // Treasures' PIC1A.DAX continues PIC1.DAX. Both also hold records that
        // only set colors, in the still pictures' layout.
        {"PIC", {"pictures", picture_or_animation}},
        {"PIC1A", {"pictures", picture_or_animation}},
        {"SPRIT", {"sprites", sprite}},
        {"CHEAD", {"combat heads", picture}},
        {"CBODY", {"combat bodies", picture}},
        {"CPIC", {"combat icons", picture}},
        {"COMSPR", {"combat icons", picture}},
        {"DUNGCOM", {"combat icons", picture}},
        {"WILDCOM", {"combat icons", picture}},
        {"8X8D", {"wall tiles and the font", tiles_and_font}},
        {"WALLDEF", {"wall art", wall_art}},
        {"BACK", {"backdrops", picture}},
        {"SKYGRND", {"skies", picture}},
        {"BORDERS", {"border tiles", picture}},
        {"CURSOR", {"the cursor", picture}},
        {"OVER", {"overland maps", picture}},
        {"BORD", {"frames, the font and name tables", border}},
        {"LUCK", {"luck, lucky paper and romance texts", luck_text}},
    }};
    for (const auto &[name, decoder] : vga_families)
    {
        decoders.insert_or_assign(std::string(name), decoder);
    }
}

// A Buck Rogers combat tile set: a picture of 24 by 24 tiles. The game
// copies a fixed count of tiles from it (combatst.pas, Load24x24Set), more
// than LOTEK, MARSCOM and VENUSCOM hold (docs/PROJECT-REFERENCE.md).
void check_combat_tiles(const Bytes &bytes)
{
    const auto picture = decode_vga_picture(bytes);
    require(picture && picture->frames.front().width == 24 && picture->frames.front().height == 24,
            "not a set of 24x24 tiles");
}

// The Buck Rogers games draw in 256 colors as Pools of Darkness does, with
// their font in 8X8D1 and their own records, icons and ships
// (docs/PROJECT-REFERENCE.md).
void add_buck_rogers_decoders(std::map<std::string, FamilyDecoder, std::less<>> &decoders)
{
    const auto tiles_and_font = [](const GameFile &file, const DaxRecord &record)
    {
        if (record.id == 201 && file.name == "8X8D1.DAX")
        {
            require(decode_game_font(record.bytes).has_value(), "not the font");
            return;
        }
        check_vga_tiles(record.bytes);
    };
    const auto items = [](const GameFile &, const DaxRecord &record)
    {
        require(buck_rogers::decode_items(record.bytes).has_value(), "not an item list");
    };
    const auto templates = [](const GameFile &, const DaxRecord &record)
    {
        require(buck_rogers::decode_item_templates(record.bytes).has_value(), "not item templates");
    };
    const auto icon = [](const GameFile &, const DaxRecord &record)
    {
        check_vga_picture(record.bytes);
    };
    // SHIPS.DAX: the enemy ships' pictures (0 to 4), the ship screen's and
    // ship combat's pictures (10 to 38), the solar map's backdrop (128) and
    // the ships themselves (40 to 44 the enemies' types, 50 the party's).
    const auto ships = [](const GameFile &, const DaxRecord &record)
    {
        if ((record.id >= 40 && record.id <= 44) || record.id == 50)
        {
            require(buck_rogers::decode_ship(record.bytes).has_value(), "not a ship");
            return;
        }
        check_vga_picture(record.bytes);
    };
    decoders.insert_or_assign("8X8D", FamilyDecoder{"wall tiles and the font", tiles_and_font});
    decoders.insert_or_assign("MONITM", FamilyDecoder{"creatures' items", items});
    decoders.insert_or_assign("ITEM", FamilyDecoder{"item templates", templates});
    decoders.insert_or_assign("CHARS", FamilyDecoder{"character icons", icon});
    decoders.insert_or_assign("SHIPS", FamilyDecoder{"ships and their pictures", ships});
    for (const auto *name : {"HITEK", "LOTEK", "MARSCOM", "VENUSCOM"})
    {
        decoders.insert_or_assign(name, FamilyDecoder{"combat tile sets",
                                                      [](const GameFile &, const DaxRecord &record)
                                                      {
                                                          check_combat_tiles(record.bytes);
                                                      }});
    }
}

std::map<std::string, FamilyDecoder, std::less<>>
family_decoders(GoldBoxGame game, const std::map<std::string, GameFile> &by_name)
{
    const auto picture = [](const GameFile &, const DaxRecord &record)
    {
        check_picture(record.bytes);
    };
    const auto icon_part = [](const GameFile &, const DaxRecord &record)
    {
        static_cast<void>(por::decode_character_icon(record.bytes));
    };
    const auto items = [game](const GameFile &, const DaxRecord &record)
    {
        require(por::decode_items(record.bytes, game).has_value(), "not an item list");
    };
    std::map<std::string, FamilyDecoder, std::less<>> decoders{
        {"GEO",
         {"maps",
          [](const GameFile &, const DaxRecord &record)
          {
              require(por::decode_geo_map(record.bytes).has_value(), "not a map");
          }}},
        {"ECL",
         {"scripts",
          [game](const GameFile &file, const DaxRecord &record)
          {
              check_script(game, file, record);
          }}},
        {"8X8D",
         {"wall tiles and the font",
          [](const GameFile &file, const DaxRecord &record)
          {
              // Secret of the Silver Blades keeps the font alone in 8X8D5.
              if (record.id == 201 && (file.name == "8X8D1.DAX" || file.name == "8X8D5.DAX"))
              {
                  require(decode_game_font(record.bytes).has_value(), "not the font");
                  return;
              }
              require(por::decode_wall_tiles(record.bytes).has_value(), "not 8x8 tiles");
          }}},
        {"WALLDEF",
         {"wall art",
          [game, &by_name](const GameFile &file, const DaxRecord &record)
          {
              check_wall_art(game, by_name, file, record);
          }}},
        {"MONCHA",
         {"creatures",
          [game](const GameFile &, const DaxRecord &record)
          {
              check_creature(game, record.bytes);
          }}},
        {"MONITM", {"creatures' items", items}},
        {"ITEM",
         {"item lists",
          [game, items](const GameFile &file, const DaxRecord &record)
          {
              if (game == GoldBoxGame::death_knights_of_krynn)
              {
                  require(death_knights::decode_item_list(record.bytes).has_value(),
                          "not a numbered item-template list");
                  return;
              }
              items(file, record);
          }}},
        {"MONWIZ",
         {"creatures' spells",
          [](const GameFile &, const DaxRecord &record)
          {
              require(death_knights::decode_spells(record.bytes).has_value(),
                      "not a Death Knights spell block");
          }}},
        {"MONSPC",
         {"creatures' effects",
          [](const GameFile &, const DaxRecord &record)
          {
              require(por::decode_effects(record.bytes).has_value(), "not an effect list");
          }}},
        {"CHEAD", {"combat heads", icon_part}},
        {"CBODY", {"combat bodies", icon_part}},
        {"SPRIT",
         {"sprites", [](const GameFile &file, const DaxRecord &record)
          {
              check_sprite(file, record);
          }}}};
    for (const auto *name : {"HEAD", "BODY", "PIC", "TITLE", "BIGPIC", "BACPAC", "SQRPACI", "FINAL",
                             "SKY", "BACK", "SKYGRND"})
    {
        decoders.emplace(name, FamilyDecoder{"pictures", picture});
    }
    for (const auto *name : {"CPIC", "COMSPR", "ICON", "DUNGCOM", "RANDCOM", "WILDCOM"})
    {
        decoders.emplace(name, FamilyDecoder{"combat icons", check_combat_icon});
    }
    if (game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        for (const auto &family : color_header_families())
        {
            decoders.insert_or_assign(std::string(family.name),
                                      FamilyDecoder{family.description, family.decode});
        }
    }

    const auto music = [game](const GameFile &, const DaxRecord &record)
    {
        check_music(game, record.bytes);
    };
    // Secret of the Silver Blades names the music driver's archive SOUND.DAX.
    decoders.emplace("MUSIC", FamilyDecoder{"music", music});
    decoders.emplace("SOUND", FamilyDecoder{"music", music});
    if (game == GoldBoxGame::champions_of_krynn)
    {
        decoders.emplace("MIDI", FamilyDecoder{"music drivers", music});
        decoders.emplace("CURSOR", FamilyDecoder{"the cursor", picture});
    }
    if (game == GoldBoxGame::pools_of_darkness ||
        game == GoldBoxGame::treasures_of_the_savage_frontier)
    {
        decoders.insert_or_assign(
            "ZOUNDS",
            FamilyDecoder{
                "sound effects", [](const GameFile &, const DaxRecord &record)
                {
                    require(gateway::decode_later_sound_sample(record.id, record.bytes).has_value(),
                            "not a sound effect");
                }});
    }

    // Curse's copy protection draws its symbols from TILES.DAX, in the combat icons' format.
    decoders.emplace("TILES", FamilyDecoder{"copy-protection symbols", check_combat_icon});
    if (uses_vga_pictures(game) || is_buck_rogers(game))
    {
        add_vga_decoders(decoders, by_name);
    }
    if (is_buck_rogers(game))
    {
        add_buck_rogers_decoders(decoders);
    }
    return decoders;
}

// MON3CHA.DAX belongs to the family MONCHA: the disk number sits in the middle.
std::string decoder_family(std::string_view name)
{
    auto stem = family(name);
    if (stem.starts_with("MON") && stem.size() > 3)
    {
        auto rest = stem.substr(3);
        while (!rest.empty() && rest.front() >= '0' && rest.front() <= '9')
        {
            rest.erase(rest.begin());
        }
        return "MON" + rest;
    }
    return stem;
}

std::vector<GameFile> folder_files(const std::filesystem::path &folder,
                                   std::vector<std::string> &directories)
{
    std::vector<GameFile> files;
    for (const auto &entry : std::filesystem::directory_iterator(folder))
    {
        auto name = por::detail::upper_ascii(path_text(entry.path().filename()));
        if (entry.is_directory())
        {
            directories.push_back(name + "/");
        }
        else if (entry.is_regular_file())
        {
            files.push_back({std::move(name), entry.path()});
        }
    }
    std::sort(files.begin(), files.end(),
              [](const GameFile &a, const GameFile &b)
              {
                  return a.name < b.name;
              });
    std::sort(directories.begin(), directories.end());
    return files;
}

// SHIPS.DAX marks the Buck Rogers games. Matrix Cubed's XMI music tells it
// from Countdown to Doomsday, whose sixth disk holds ECL6.DAX. ECL6.DAX alone
// marks nothing: Pool, Curse and Gateway have one too.
std::optional<GoldBoxGame> buck_rogers_game(const std::set<std::string, std::less<>> &names)
{
    if (!names.contains("SHIPS.DAX"))
    {
        return std::nullopt;
    }
    if (names.contains("BUCKA.XMI"))
    {
        return GoldBoxGame::matrix_cubed;
    }
    if (names.contains("ECL6.DAX"))
    {
        return GoldBoxGame::countdown_to_doomsday;
    }
    return std::nullopt;
}

} // namespace

bool GameCensus::complete() const noexcept
{
    return unread_files.empty() && std::all_of(rows.begin(), rows.end(),
                                               [](const CensusRow &row)
                                               {
                                                   return row.complete();
                                               });
}

std::optional<GoldBoxGame> identify_game(const std::filesystem::path &folder)
{
    // Each file below exists in only one of the games' folders.
    static constexpr std::array<std::pair<std::string_view, GoldBoxGame>, 10> markers{{
        {"DQK.EXE", GoldBoxGame::dark_queen_of_krynn},
        {"CKIT.EXE", GoldBoxGame::unlimited_adventures},
        {"DKK.CFG", GoldBoxGame::death_knights_of_krynn},
        // Champions also has TILES.DAX and SOUND.DAX; prefer its own marker.
        {"KRYNN.CFG", GoldBoxGame::champions_of_krynn},
        {"SQRPACI.DAX", GoldBoxGame::pool_of_radiance},
        {"TILES.DAX", GoldBoxGame::curse_of_the_azure_bonds},
        {"SOUND.DAX", GoldBoxGame::secret_of_the_silver_blades},
        {"ITEMS.1", GoldBoxGame::gateway_to_the_savage_frontier},
        {"INTRO.BMA", GoldBoxGame::pools_of_darkness},
        {"LUCK.DAX", GoldBoxGame::treasures_of_the_savage_frontier},
    }};
    std::error_code error;
    if (!std::filesystem::is_directory(folder, error))
    {
        return std::nullopt;
    }
    std::set<std::string, std::less<>> names;
    for (const auto &entry : std::filesystem::directory_iterator(folder, error))
    {
        names.insert(por::detail::upper_ascii(path_text(entry.path().filename())));
    }
    for (const auto &[marker, game] : markers)
    {
        if (names.contains(marker))
        {
            return game;
        }
    }
    return buck_rogers_game(names);
}

GameCensus take_census(const std::filesystem::path &folder, GoldBoxGame game)
{
    // Unlimited Adventures keeps its data in folders and files unlike the DAX games'.
    if (game == GoldBoxGame::unlimited_adventures || game == GoldBoxGame::dark_queen_of_krynn)
    {
        return take_ua_census(folder, game);
    }
    GameCensus census;
    census.game = game;
    std::vector<std::string> directories;
    const auto files = folder_files(folder, directories);
    std::map<std::string, GameFile> by_name;
    for (const auto &file : files)
    {
        by_name.emplace(file.name, file);
    }
    const auto decoders = family_decoders(game, by_name);

    // The files of each family, in the order the decoders list them.
    std::map<std::string, std::vector<GameFile>> families;
    std::vector<GameFile> film_files, ail_files;
    // Pools of Darkness' introduction and finale play songs of their own.
    RowBuilder song_files("SMS: the introduction's and finale's songs");
    for (const auto &file : files)
    {
        if (is_program_file(file) || is_saved_game(file))
        {
            census.program_files.push_back(file.name);
            continue;
        }
        if (is_foreign_file(game, file.name))
        {
            census.foreign_files.push_back(file.name);
            continue;
        }
        const auto name = decoder_family(file.name);
        if (extension(file.name) == "DAX" && decoders.contains(name))
        {
            families[name].push_back(file);
        }
        else if (is_film_file(file))
        {
            film_files.push_back(file);
        }
        // Gateway to the Savage Frontier names the file ITEMS.1.
        else if (file.name == "ITEMS" || file.name == "ITEMS.1")
        {
            RowBuilder row("ITEMS: item types");
            row.add_file(file.name);
            row.check(file.name,
                      [&file, game]
                      {
                          const auto bytes = read_bytes(file.path);
                          require(is_buck_rogers(game)
                                      ? buck_rogers::decode_item_types(bytes).has_value()
                                      : por::decode_item_templates(bytes, game).has_value(),
                                  "not item types");
                      });
            census.rows.push_back(std::move(row).take());
        }
        else if (file.name == "START.EXE")
        {
            RowBuilder row(is_buck_rogers(game) ? "START.EXE: item names and sounds"
                                                : "START.EXE: item names, spell names and sounds");
            try
            {
                check_names_and_sounds(row, game, file, folder);
            }
            catch (const std::exception &error)
            {
                row.check(file.name,
                          [&error]
                          {
                              throw std::runtime_error(error.what());
                          });
            }
            census.rows.push_back(std::move(row).take());
        }
        else if (extension(file.name) == "SMS")
        {
            song_files.add_file(file.name);
            song_files.check(file.name,
                             [&file, game]
                             {
                                 require(decode_music_bank(read_bytes(file.path), game).has_value(),
                                         "not the music driver's songs");
                             });
        }
        else if (is_buck_rogers(game) && is_ail_file(file))
        {
            ail_files.push_back(file);
        }
        else
        {
            census.unread_files.push_back(file.name);
        }
    }
    add_film_row(census, by_name, film_files);
    add_ail_rows(census, by_name, ail_files);
    if (auto row = std::move(song_files).take(); row.pieces > 0)
    {
        census.rows.push_back(std::move(row));
    }
    for (const auto &[name, members] : families)
    {
        const auto &decoder = decoders.find(name)->second;
        RowBuilder row(name + ": " + std::string(decoder.description));
        check_records(row, members, decoder.decode);
        census.rows.push_back(std::move(row).take());
    }
    for (auto &directory : directories)
    {
        if (is_save_folder(directory, game))
        {
            census.program_files.push_back(std::move(directory));
        }
        else if (is_foreign_file(game, directory))
        {
            census.foreign_files.push_back(std::move(directory));
        }
        else
        {
            census.unread_files.push_back(std::move(directory));
        }
    }
    std::sort(census.rows.begin(), census.rows.end(),
              [](const CensusRow &a, const CensusRow &b)
              {
                  return a.kind < b.kind;
              });
    return census;
}

} // namespace opengold
