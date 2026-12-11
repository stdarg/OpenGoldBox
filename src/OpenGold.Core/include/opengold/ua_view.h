#ifndef OPENGOLD_UA_VIEW_H
#define OPENGOLD_UA_VIEW_H

#include "opengold/formats.h"
#include "opengold/geo_map.h"
#include "opengold/wall_art.h"
#include "opengold/ua_design.h"

#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Unlimited Adventures' first-person view (docs/PROJECT-REFERENCE.md, The 3D view): an
// 88 x 88 window, three squares deep, the Gold Box games' geometry drawn from
// the area's three wall sets over the backdrop of the party's square.
namespace opengold::ua
{

// A set's 48 glyphs (0 its colors, 1 and 11 the far filler, 2 to 10 and 12 to
// 20 two walls by slot, 21 to 47 three overlays) and the colors they use.
struct WallSet
{
    std::vector<std::optional<Glyph>> glyphs;
    std::array<VgaColor, 256> palette{};
};

// A backdrop of BACK.TLB: an 88 x 88 picture and its colors.
struct Backdrop
{
    Glyph picture;
    std::array<VgaColor, 256> palette{};
};

struct ViewArt
{
    // By the area's wall set slots; empty for a slot with no set.
    std::array<std::optional<WallSet>, 3> sets;
    // By backdrop number.
    std::map<unsigned, Backdrop> backdrops;
};

// The glyphs of the inner library the index of `outer` gives `number` (a
// wall set of 8X8DB.TLB, a battlefield set of DUNGCOM.TLB). Throws, naming
// `what`, when there is none or it does not decode.
[[nodiscard]] TileLibrary nested_tiles(const Library &outer, unsigned number,
                                       const std::string &what);
// The palette glyph among `tiles`, applied over `palette`.
void apply_palette_glyph(std::array<VgaColor, 256> &palette, const TileLibrary &tiles);
// An image glyph in `palette`'s colors, its see-through pixels clear.
[[nodiscard]] Image glyph_image(const Glyph &glyph, const std::array<VgaColor, 256> &palette);

// Compose library glyphs into the shared ten-piece wall renderer's images.
// Both engines use the same two plain walls and three overlays per set.
[[nodiscard]] por::WallArtSet wall_art(const ViewArt &art);

// The wall sets and backdrops the area names, from the design's files. Throws
// when a set or backdrop it names is missing or does not decode.
[[nodiscard]] ViewArt load_view_art(const DesignFiles &files, const Area &area);

// An overland area's picture (docs/PROJECT-REFERENCE.md, Overland areas): the kit's
// big picture of the area, in its colors, and the party's marker, ALWAYS.TLB's
// glyph 19h, which the kit draws over the party's square (view3d.c,
// wild_pic_open; cursor.c).
struct OverlandArt
{
    Image picture;
    Image marker;
    // Where the marker's corner lies from its square's.
    int marker_x{}, marker_y{};
};

// The big picture an overland area shows: the header's first backdrop, or
// else the kit's own for area `number` (1 to 4), from the design's loose
// BIGP1nnn.TLB first, then BIGPIC.TLB (BIGPIX.TLB from F8h). Throws when it
// is missing or does not decode.
[[nodiscard]] OverlandArt load_overland_art(const DesignFiles &files, const Area &area,
                                            unsigned number);

// The overland picture with the party's marker on square (x, y), 8 pixels a
// square from the picture's corner.
[[nodiscard]] Image render_overland(const OverlandArt &art, unsigned x, unsigned y);

// What a wall byte says: its low four bits the graphic (0 none; 1 to 15 the
// set slot (v - 1) / 5 and its variant (v - 1) % 5 + 1), its high four bits
// what it does to a step.
enum class WallKind : std::uint8_t
{
    open = 0,
    open_secret = 1,
    locked = 2,
    locked_secret = 3,
    locked_wizard = 4,
    locked_wizard_secret = 5,
    first_key = 6, // 6 to 13: opens with key 1 to 8.
    last_key = 13,
    blocked = 14,
    false_door = 15,
};

[[nodiscard]] constexpr WallKind wall_kind(std::uint8_t wall) noexcept
{
    return WallKind{static_cast<std::uint8_t>(wall >> 4)};
}

// The view from square (x, y) facing `facing`; `night` picks a backdrop's
// night picture where it has one (numbers from 20h).
[[nodiscard]] Image render_view(const Area &area, const ViewArt &art, unsigned x, unsigned y,
                                por::MapDirection facing, bool night);

} // namespace opengold::ua

#endif
