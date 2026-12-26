#ifndef OPENGOLD_FORMATS_H
#define OPENGOLD_FORMATS_H

#include <array>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace opengold
{

enum class FormatResult
{
    ok = 0,
    invalid_data,
    not_found
};

struct DaxRecord
{
    std::uint8_t id{};
    std::vector<std::uint8_t> bytes;
};

struct DaxDecodeResult
{
    FormatResult status{FormatResult::invalid_data};
    std::vector<DaxRecord> records;

    [[nodiscard]] explicit operator bool() const noexcept
    {
        return status == FormatResult::ok;
    }
};

// Validates the entire archive. Malformed records fail atomically. Repeated IDs
// in original archives are preserved in directory order.
[[nodiscard]] DaxDecodeResult decode_dax_archive(std::span<const std::uint8_t> bytes);

// Decompresses the first directory entry with this ID, or returns nullopt when
// the entry is missing or malformed.
[[nodiscard]] std::optional<std::vector<std::uint8_t>>
decode_dax_record(std::span<const std::uint8_t> dax, std::uint8_t record_id);

// An image's pixel bytes. Every copy of an image shares them, so they cannot be
// changed in place; to make different pixels, fill a vector and assign it. The
// bytes are never written, so threads may share them.
class Pixels
{
  public:
    using value_type = std::uint8_t;
    using const_iterator = std::vector<std::uint8_t>::const_iterator;

    Pixels() = default;

    // Implicit, so a filled vector becomes an image's pixels.
    Pixels(std::vector<std::uint8_t> bytes)
        : bytes_(std::make_shared<const std::vector<std::uint8_t>>(std::move(bytes)))
    {
    }

    Pixels(std::initializer_list<std::uint8_t> bytes) : Pixels(std::vector<std::uint8_t>(bytes))
    {
    }

    [[nodiscard]] const std::vector<std::uint8_t> &bytes() const noexcept
    {
        static const std::vector<std::uint8_t> none;
        return bytes_ ? *bytes_ : none;
    }

    [[nodiscard]] std::shared_ptr<const std::vector<std::uint8_t>> storage() const noexcept
    {
        return bytes_;
    }

    [[nodiscard]] std::size_t size() const noexcept
    {
        return bytes().size();
    }

    [[nodiscard]] bool empty() const noexcept
    {
        return bytes().empty();
    }

    [[nodiscard]] const std::uint8_t *data() const noexcept
    {
        return bytes().data();
    }

    [[nodiscard]] const_iterator begin() const noexcept
    {
        return bytes().begin();
    }

    [[nodiscard]] const_iterator end() const noexcept
    {
        return bytes().end();
    }

    [[nodiscard]] const std::uint8_t &operator[](std::size_t at) const noexcept
    {
        return bytes()[at];
    }

    [[nodiscard]] friend bool operator==(const Pixels &a, const Pixels &b) noexcept
    {
        return a.bytes_ == b.bytes_ || a.bytes() == b.bytes();
    }

  private:
    std::shared_ptr<const std::vector<std::uint8_t>> bytes_;
};

struct Image
{
    std::uint16_t width{};
    std::uint16_t height{};
    std::int16_t x_offset{};
    std::int16_t y_offset{};
    Pixels rgba;
};

// An image's pixels are width x height RGBA quadruplets, row by row. Image is a
// plain record the decoders fill; code that accepts an image from elsewhere
// checks this before indexing it (Effective C++ Item 22).
[[nodiscard]] inline bool consistent(const Image &image) noexcept
{
    return image.rgba.size() == std::size_t{image.width} * image.height * 4;
}

struct ImageDecodeResult
{
    FormatResult status{FormatResult::invalid_data};
    Image image;

    [[nodiscard]] explicit operator bool() const noexcept
    {
        return status == FormatResult::ok;
    }
};

[[nodiscard]] std::uint32_t formats_checksum(std::span<const std::uint8_t> bytes) noexcept;
[[nodiscard]] ImageDecodeResult decode_ega_sprite(std::span<const std::uint8_t> dax,
                                                  std::uint8_t record_id,
                                                  std::uint8_t frame_index = 0);
[[nodiscard]] ImageDecodeResult decode_ega_combat_icon(std::span<const std::uint8_t> dax,
                                                       std::uint8_t record_id,
                                                       std::uint8_t frame_index = 0);
// The red, green and blue of an EGA color, 0 to 15, as the decoders draw it.
[[nodiscard]] std::array<std::uint8_t, 3> ega_rgb(std::uint8_t index);

// A decompressed 17-byte-header HEAD/BODY/PIC record, using normal EGA colors.
[[nodiscard]] ImageDecodeResult decode_ega_picture(std::span<const std::uint8_t> record);

struct AnimationFrame
{
    std::uint32_t delay{}; // Original timer ticks this frame stays on screen.
    Image image;
};

struct AnimationDecodeResult
{
    FormatResult status{FormatResult::invalid_data};
    std::vector<AnimationFrame> frames;

    [[nodiscard]] explicit operator bool() const noexcept
    {
        return status == FormatResult::ok;
    }
};

// One character of the game's 8x8 font: a byte a row, top row first, with the
// leftmost pixel in bit 7.
using FontGlyph = std::array<std::uint8_t, 8>;

// The game's font (8X8D1.DAX record 201): its glyphs in order, eight bytes each.
// The original draws a character from glyph (upper-case code mod 64).
[[nodiscard]] std::optional<std::vector<FontGlyph>>
decode_game_font(std::span<const std::uint8_t> record);

// A decompressed PIC record: a frame count, then per frame a 32-bit delay and a
// picture. Frames after the first store only the XOR difference from the first.
[[nodiscard]] AnimationDecodeResult decode_ega_animation(std::span<const std::uint8_t> record);

} // namespace opengold

#endif
