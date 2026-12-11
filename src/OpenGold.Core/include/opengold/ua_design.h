#ifndef OPENGOLD_UA_DESIGN_H
#define OPENGOLD_UA_DESIGN_H

#include "opengold/ua_formats.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// An adventure made with Unlimited Adventures' construction kit: the files of
// its design folder (NAME.DSN), over the kit's own (docs/PROJECT-REFERENCE.md, Designs).
namespace opengold::ua
{

// Where a design's data comes from. The kit reads a numbered record from the
// design folder's loose file first ("GEO003.DAT", area 3), and from the
// kit's library otherwise ("GEO.GLB", whose index names the record for area
// 3); a library of pictures likewise from the design folder first, then from
// the kit's DISK1 to DISK3. Names are matched without regard to case.
class DesignFiles
{
  public:
    // `design` may be empty: the kit's own templates then make the design.
    DesignFiles(std::filesystem::path kit, std::filesystem::path design);

    // Record `entry` of the data `name` ("GEO", "GAME", "MONST"); nullopt
    // when neither the design nor the kit has it. Throws when a file exists
    // but cannot be read.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> data(std::string_view name,
                                                                unsigned entry) const;

    // A loose file in the same search order, retained as bytes.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> file_bytes(std::string_view file) const;

    // The library `file` ("8X8DB.TLB"); nullopt when there is none. Throws
    // when it exists but does not decode.
    [[nodiscard]] std::optional<Library> library(std::string_view file) const;

    // The kit's program, CKIT.EXE, read only for the words it names items
    // with; nullopt when the kit has none. Throws when it cannot be read.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> program() const;

    [[nodiscard]] const std::filesystem::path &kit() const noexcept
    {
        return kit_;
    }

    [[nodiscard]] const std::filesystem::path &design() const noexcept
    {
        return design_;
    }

  private:
    [[nodiscard]] std::optional<std::filesystem::path> find(std::string_view file) const;

    std::filesystem::path kit_, design_;
};

// The name of a design's loose library: its first four `letters` ("CPIC",
// "BIGP", a kit's letters), bank 1 and `number` in three digits, so
// "CPIC1003.TLB" for icon 3 (tiles.c's tile_open_file).
[[nodiscard]] std::string loose_library_name(std::string_view letters, unsigned number);

// The kit's folder holds CKIT.EXE and DISK1 to DISK3.
[[nodiscard]] bool is_kit_folder(const std::filesystem::path &folder);
// A design's folder, as the kit names it: NAME.DSN.
[[nodiscard]] bool is_design_folder(const std::filesystem::path &folder);

// How the game's Difficulty plays in a design (the user, 2026-11-15; the
// Options screen's choice; ua_session.h, design_strength).
enum class DesignDifficulty : std::uint8_t
{
    // The kit's own five levels.
    design,
    // OpenGoldBox's difficulty table, for the monsters only.
    table,
    // The kit's levels, the table adding its to-hit and Armor Class for the
    // monsters.
    both
};

inline constexpr DesignDifficulty default_design_difficulty = DesignDifficulty::both;

} // namespace opengold::ua

#endif
