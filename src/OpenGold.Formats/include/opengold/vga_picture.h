#ifndef OPENGOLD_VGA_PICTURE_H
#define OPENGOLD_VGA_PICTURE_H

#include "opengold/formats.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// The pictures of the 256-color games, Pools of Darkness and Treasures of the
// Savage Frontier: one byte a pixel, an index into the 256-entry color table,
// and the run of that table each picture sets. The layouts:
// docs/PROJECT-REFERENCE.md, "Pictures and graphics".
namespace opengold
{

// Red, green and blue, 0 to 63 each, as the games hand a color to the display.
using VgaColor = std::array<std::uint8_t, 3>;

// The colors a picture sets: entries first, first + 1 and so on of the color
// table. Its pixels may also use entries other pictures set.
struct VgaPaletteRange
{
    std::uint8_t first{};
    std::vector<VgaColor> colors;
};

// Pixels row by row, each an index into the color table.
struct VgaImage
{
    std::uint16_t width{};
    std::uint16_t height{};
    std::vector<std::uint8_t> pixels;
};

// A run of the color table that turns while the picture is shown
// (Treasures' overland maps): every `delay` hundredths of a second each of
// `count` entries from `first` takes the color of the one before it, the
// first the last's (its portrait.pas, CyclePaletteRange).
struct VgaColorCycle
{
    std::uint8_t first{}, count{}, delay{};
};

// A still picture, or a strip of same-sized frames such as a set of 8x8 tiles.
struct VgaPicture
{
    std::uint16_t x{}; // The position the record gives; most records give 0.
    std::uint16_t y{};
    VgaPaletteRange palette;
    std::vector<VgaImage> frames; // A record that only sets colors has 0 x 0 frames.
    // The four bytes after the colors, when their first is 1 (Treasures).
    std::optional<VgaColorCycle> cycle;
};

// A decompressed record of TITLE, BIGPIC, BACK, SKYGRND, CPIC, CHEAD, CBODY,
// COMSPR, DUNGCOM, WILDCOM, 8X8D, BORDERS, CURSOR and the like: the record
// the original's picture loader reads. nullopt when the sizes do not add up.
[[nodiscard]] std::optional<VgaPicture> decode_vga_picture(std::span<const std::uint8_t> record);

struct VgaAnimationFrame
{
    std::uint8_t delay{}; // Tenths of a second on screen; 99 stops the animation there.
    VgaImage image;
};

// A PIC or SPRIT record: up to nine frames of the same size. The original
// shows them in turn and, after the last, goes back to first_frame. A sprite's
// frames are its near, middle and far views, and color 0 is see-through in
// them.
struct VgaAnimation
{
    std::uint16_t x{};
    std::uint16_t y{};
    VgaPaletteRange palette;
    std::uint8_t first_frame{};
    std::vector<VgaAnimationFrame> frames;
};

// A decompressed PIC or SPRIT record, every frame whole. nullopt when a frame
// does not unpack to the picture's size or the sizes do not add up.
[[nodiscard]] std::optional<VgaAnimation>
decode_vga_animation(std::span<const std::uint8_t> record);

// The color table a picture is shown with: the 16 EGA colors the games set
// first, then the run the picture sets over them; the rest black.
using VgaColorTable = std::array<VgaColor, 256>;
[[nodiscard]] VgaColorTable vga_color_table(const VgaPaletteRange &colors);
// The table after `steps` turns of a color cycle.
[[nodiscard]] VgaColorTable cycled(VgaColorTable colors, const VgaColorCycle &cycle,
                                   unsigned steps);

// A picture's pixels in the colors of the table, each 0 to 63 scaled to 0 to
// 255; pixels of the see-through color, if one is given, are left clear.
[[nodiscard]] Image vga_rgba(const VgaImage &image, const VgaColorTable &colors,
                             std::optional<std::uint8_t> see_through = std::nullopt);

// A monster's combat icon in a CPIC record of the 256-color games: its one
// frame in the colors it sets, color 8 see-through (the original draws icons
// through it). The second pose is the record 128 above.
[[nodiscard]] ImageDecodeResult decode_vga_combat_icon(std::span<const std::uint8_t> dax,
                                                       std::uint8_t record_id);

} // namespace opengold

#endif
