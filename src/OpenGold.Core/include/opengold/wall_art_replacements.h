#ifndef OPENGOLD_WALL_ART_REPLACEMENTS_H
#define OPENGOLD_WALL_ART_REPLACEMENTS_H

#include "opengold/png_decoder.h"
#include "opengold/wall_art.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace opengold::por
{
namespace detail
{
template <class Value> class Lazy;
}

// One appearance's ten pieces of new art. Pieces read from files are decoded
// when first asked for, as an area shows few of the sets; copies share them.
class ReplacementPieces
{
  public:
    using Pieces = std::array<Image, 10>;
    // Returns nothing when the pieces cannot be decoded.
    using Decode = std::function<std::optional<Pieces>()>;

    explicit ReplacementPieces(Pieces decoded);
    explicit ReplacementPieces(Decode decode);

    // The pieces, or null when their files cannot be decoded.
    [[nodiscard]] const Pieces *get() const;

  private:
    std::shared_ptr<detail::Lazy<std::optional<Pieces>>> pieces_;
};

// New perspective pieces for original wall appearances, keyed by
// wall_appearance_key. Every piece is the original's size times `scale`.
struct WallArtReplacements
{
    static constexpr unsigned scale = 4;
    std::map<std::string, ReplacementPieces> sets;
    // Files rejected during discovery, before decoding any pixels.
    std::vector<std::string> problems;
};

// "WALLDEF1.DAX:1:4": appearance 4 (one-based) of WALLDEF1.DAX record 1.
[[nodiscard]] std::string wall_appearance_key(std::string_view archive, unsigned record,
                                              unsigned appearance);

// The file each perspective piece is stored in, such as "far_front.png".
[[nodiscard]] std::string_view wall_view_file(WallView view);

// Reads the new art's walls/: one folder per appearance, named after its key with
// "." and ":" as "_" (WALLDEF1_DAX_1_4), holding the ten wall_view_file PNGs.
// A missing folder means no new art. A set the game cannot use (a piece that is
// missing, or whose PNG header is unreadable or not the original's size times
// `scale`) is left out and named in `problems`. Pixels that cannot be decoded
// are found when the set is first shown, and told to `report`.
[[nodiscard]] WallArtReplacements
load_wall_art_replacements(const std::filesystem::path &folder, const PngDecoder &decode,
                           const std::function<void(const std::string &)> &report = {});

// In pack priority order. The first complete set that decodes wins. Both
// callbacks must remain usable until the last deferred set has been read.
[[nodiscard]] WallArtReplacements
load_wall_art_packs(std::span<const std::filesystem::path> folders, const PngDecoder &decode,
                    const std::function<void(const std::string &)> &report = {});

// The original art with each appearance that has new art replaced. keys[i]
// names appearance i + 1. With any new art loaded, every remaining original
// piece is enlarged to the new art's scale so one view can show both.
[[nodiscard]] WallArtSet with_replacements(WallArtSet original, std::span<const std::string> keys,
                                           const WallArtReplacements &replacements);

// Keys for the appearances of one decoded WALLDEF record, in order.
[[nodiscard]] std::vector<std::string> wall_appearance_keys(std::string_view archive,
                                                            unsigned record, std::size_t count);
} // namespace opengold::por
#endif
