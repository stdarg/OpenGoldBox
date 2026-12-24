#ifndef OPENGOLD_AREA_LOADING_H
#define OPENGOLD_AREA_LOADING_H

// What every Gold Box campaign reads for one map of an area: the map, its
// walls, sprites, pictures, treasure lists and combat art. A campaign lists
// its areas; Pool of Radiance's are in rolf_tour.cpp.

#include "opengold/district_walls.h"
#include "opengold/formats.h"
#include "opengold/gold_box_game.h"
#include "opengold/map_catalog.h"
#include "opengold/rolf_tour.h"
#include "opengold/wall_art_replacements.h"

#include <array>
#include <filesystem>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace opengold::por::detail
{

// A game folder's file, whatever the case of its name.
[[nodiscard]] std::filesystem::path resolve_archive(const std::filesystem::path &directory,
                                                    std::string_view name);
[[nodiscard]] std::vector<std::uint8_t> read_archive(const std::filesystem::path &path);

// A game folder's item types (ITEMS) and the words its program names items
// with (item_words_program).
struct ItemNaming
{
    std::vector<ItemTemplate> templates;
    std::vector<std::string> words;
};

// Throws when the folder's item types or item words cannot be read.
[[nodiscard]] ItemNaming read_item_naming(const std::filesystem::path &folder, GoldBoxGame game);

// LOAD PIECES's bank 255 loads nothing: its five wall appearances stay blank.
inline constexpr unsigned no_wall_bank = 255;

// The banks a LOAD PIECES loads: Secret of the Silver Blades' original skips
// a second or third slot of 127 as of 255 (its EclLoadFiles).
[[nodiscard]] inline std::array<unsigned, 3> load_pieces_banks(std::array<unsigned, 3> operands)
{
    constexpr unsigned none_later = 127;
    for (std::size_t slot = 1; slot < operands.size(); ++slot)
    {
        if (operands[slot] == none_later)
        {
            operands[slot] = no_wall_bank;
        }
    }
    return operands;
}

// A map an area's script loads, with its three wall banks (LOAD PIECES).
struct DistrictMap
{
    unsigned id;
    std::array<unsigned, 3> pieces;
    // Other scripts that load this map, whose creatures it also holds.
    std::vector<unsigned> shared_with{};
};

// An area: its script, its archive bank (ECLn, GEOn, WALLDEFn and the rest)
// and the maps its script loads.
struct AreaSource
{
    unsigned script, bank;
    std::vector<DistrictMap> maps;
};

// The game folder's files an area is read from, each archive decoded once.
class AreaFiles
{
  public:
    // The game's item lists are read its way: after Pool of Radiance, the
    // original names an item only by its words, and the records' name bytes
    // are scratch (decode_items).
    AreaFiles(std::filesystem::path directory, std::vector<ItemTemplate> templates,
              std::vector<std::string> item_words,
              GoldBoxGame game = GoldBoxGame::pool_of_radiance);

    [[nodiscard]] const std::filesystem::path &directory() const noexcept
    {
        return directory_;
    }

    [[nodiscard]] GoldBoxGame game() const noexcept
    {
        return game_;
    }

    [[nodiscard]] const DaxDecodeResult &archive(const std::string &name) const;
    // The same records, for what is kept after these files are gone.
    [[nodiscard]] std::shared_ptr<const DaxDecodeResult>
    shared_archive(const std::string &name) const;
    // A family's file for a disk ("SPRIT", 2 is SPRIT2.DAX): Secret of the
    // Silver Blades keeps one sprite and one combat icon file, numbered 1, for
    // every disk.
    [[nodiscard]] std::string disk_archive(std::string_view family, unsigned disk) const;
    [[nodiscard]] bool has_archive(const std::string &name) const;
    // A family's files for a disk, in the order the original looks for a
    // record: Gateway to the Savage Frontier first looks in the file without a
    // disk number (8X8D.DAX), when there is one, then in the disk's (its LoadDax).
    [[nodiscard]] std::vector<std::string> disk_archives(std::string_view family,
                                                         unsigned disk) const;
    // The first of disk_archives that exists and holds the record; throws
    // EclError when none does.
    [[nodiscard]] std::string disk_record_archive(std::string_view family, unsigned disk,
                                                  unsigned id) const;
    // Throws EclError naming the archive when the record is missing.
    [[nodiscard]] const std::vector<std::uint8_t> &record(const std::string &archive_name,
                                                          unsigned id) const;
    // An archive's fixed item lists (shop stock in town, script treasure in areas).
    [[nodiscard]] std::map<unsigned, std::vector<Equipment>>
    item_lists(const std::string &name) const;
    // An item list in the game's layout (a record of item_lists, or the
    // items a saved character carries), named as item_lists names them.
    // Throws EclError naming `source` when it cannot be read.
    [[nodiscard]] std::vector<Equipment> equipment_list(std::span<const std::uint8_t> bytes,
                                                        const std::string &source) const;
    // A record of item definitions numbered from 1 (Pools of Darkness's
    // ITEM0), without the empty ones (type FFh).
    [[nodiscard]] std::map<unsigned, Equipment> item_definitions(const std::string &name,
                                                                 unsigned record) const;
    // The archive's pictures (not its animations), by record, in the colors
    // the game shows them: Gateway to the Savage Frontier's in its VGA mode's.
    // A record already in destination is kept.
    void pictures(const std::string &name, std::map<unsigned, Image> &destination) const;
    // The archive's animations, by record, as pictures does.
    void animations(const std::string &name,
                    std::map<unsigned, std::vector<AnimationFrame>> &destination) const;

  private:
    // An item of a list or of the definitions, by its record and its type's
    // template: its bonuses and, where the game names it by words, its names.
    [[nodiscard]] Equipment equipment_from(const ItemRecord &item) const;

    std::filesystem::path directory_;
    std::vector<ItemTemplate> templates_;
    std::vector<std::string> item_words_;
    GoldBoxGame game_{GoldBoxGame::pool_of_radiance};
    // Held so that the references archive() hands out stay good.
    mutable std::map<std::string, std::shared_ptr<const DaxDecodeResult>> archives_;
};

// The walls LOAD PIECES loads into the view's three slots from the disk's
// WALLDEF and 8X8D files: bank 255 leaves a slot blank, and a bank of several
// blocks fills that many slots. A slot's tiles number 70, or 210 for Gateway
// to the Savage Frontier's large sets.
[[nodiscard]] DistrictWalls
load_wall_art(const AreaFiles &files, unsigned disk, const std::array<unsigned, 3> &pieces,
              const std::shared_ptr<const WallArtReplacements> &new_wall_art);

// The 256-color engine's walls: the wall sets of the view's three slots, each
// WALLDEF1 record drawn from the tiles of the 8X8D1 record of its number in the
// colors they set; the maps name their appearances from 1, five a slot
// (docs/PROJECT-REFERENCE.md, Walls). Pools of Darkness loads one set, in the
// first slot; Treasures of the Savage Frontier up to three. The Buck Rogers
// games draw each disk's WALLDEF with its own disk's 8X8D and BACK.
[[nodiscard]] WallArtSet load_vga_wall_art(const AreaFiles &files,
                                           const std::array<unsigned, 3> &slots, unsigned disk = 1);

// Pools of Darkness's marker of the party's square on its area map: CURSOR
// record 1 in the colors it sets, color 13 see-through; nothing without the
// file (darkness_area_map.cpp).
[[nodiscard]] std::optional<Image> load_darkness_area_map_marker(const AreaFiles &files);
// Draws `marker` over `picture` with its top-left corner at (x, y), leaving
// the picture's pixels under the marker's clear ones (darkness_area_map.cpp).
void draw_over(Image &picture, const Image &marker, unsigned x, unsigned y);

// One map of an area, without its creatures: the campaign adds those.
[[nodiscard]] std::shared_ptr<PhlanResources>
load_district(const AreaFiles &files, const MapCatalog &maps, const AreaSource &area,
              const DistrictMap &geo,
              const std::shared_ptr<const WallArtReplacements> &new_wall_art,
              const std::vector<Image> &terrain_art);

} // namespace opengold::por::detail

#endif
