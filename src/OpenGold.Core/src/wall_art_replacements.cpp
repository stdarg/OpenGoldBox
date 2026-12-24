#include "opengold/wall_art_replacements.h"
#include "lazy.h"
#include "memo.h"
#include "opengold/path_text.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <system_error>
#include <tuple>
#include <utility>

namespace opengold::por
{
namespace
{
constexpr std::array<std::string_view, 10> view_files{
    "far_front.png",    "far_left.png",   "far_right.png", "middle_front.png", "middle_left.png",
    "middle_right.png", "near_front.png", "near_left.png", "near_right.png",   "far_extension.png"};

// WALLDEF1_DAX_1_4 names the key WALLDEF1.DAX:1:4; anything else is not a set.
std::optional<std::string> key_from_folder(const std::string &name)
{
    constexpr std::string_view prefix = "WALLDEF", middle = "_DAX_";
    if (!name.starts_with(prefix) || name.size() <= prefix.size() + middle.size() ||
        name.compare(prefix.size() + 1, middle.size(), middle) != 0)
    {
        return std::nullopt;
    }
    const char bank = name[prefix.size()];
    const auto rest = name.substr(prefix.size() + 1 + middle.size());
    const auto separator = rest.find('_');
    if (bank < '1' || bank > '8' || separator == std::string::npos || separator == 0 ||
        separator + 1 == rest.size())
    {
        return std::nullopt;
    }
    const auto record = rest.substr(0, separator), appearance = rest.substr(separator + 1);
    const auto digits = [](const std::string &text)
    {
        return text.size() <= 3 && text.find_first_not_of("0123456789") == std::string::npos;
    };
    if (!digits(record) || !digits(appearance) || std::stoul(appearance) == 0)
    {
        return std::nullopt;
    }
    return wall_appearance_key(std::string(prefix) + bank + ".DAX",
                               static_cast<unsigned>(std::stoul(record)),
                               static_cast<unsigned>(std::stoul(appearance)));
}

void require_size(const std::filesystem::path &path, unsigned view, unsigned width, unsigned height)
{
    const auto original = wall_view_size(static_cast<WallView>(view));
    const auto wanted_width = original.width * WallArtReplacements::scale,
               wanted_height = original.height * WallArtReplacements::scale;

    if (width != wanted_width || height != wanted_height)
    {
        throw std::runtime_error("Cannot load wall art " + path_text(path) + ": it must be " +
                                 std::to_string(wanted_width) + " x " +
                                 std::to_string(wanted_height));
    }
}

constexpr std::streamoff piece_size_limit = 16 * 1024 * 1024;
constexpr std::size_t piece_header_size = 33;

// Match the pack installer's limit and IHDR checks even for loose files: the
// start of a piece's file, at most `limit` bytes of it, once its size and its
// header are found to be a piece's.
std::vector<std::uint8_t> read_piece_start(const std::filesystem::path &path, unsigned view,
                                           std::size_t limit)
{
    static constexpr std::array<std::uint8_t, 16> prefix{
        0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n', 0, 0, 0, 13, 'I', 'H', 'D', 'R'};
    if (!std::filesystem::is_regular_file(path))
    {
        throw std::runtime_error("Cannot read wall art " + path_text(path));
    }
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    const std::streamoff length = in.tellg();
    if (!in || length < static_cast<std::streamoff>(piece_header_size) || length > piece_size_limit)
    {
        throw std::runtime_error("Invalid wall art file size " + path_text(path));
    }
    std::vector<std::uint8_t> bytes(std::min(static_cast<std::size_t>(length), limit));
    in.seekg(0);
    if (!in.read(reinterpret_cast<char *>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size())) ||
        !std::equal(prefix.begin(), prefix.end(), bytes.begin()))
    {
        throw std::runtime_error("Cannot decode wall art " + path_text(path));
    }
    const auto word = [&](std::size_t at)
    {
        unsigned value = 0;
        for (std::size_t byte = at; byte < at + 4; ++byte)
        {
            value = value << 8 | bytes[byte];
        }
        return value;
    };

    require_size(path, view, word(16), word(20));
    return bytes;
}

// Recheck the bytes sent to the decoder in case a file changed after discovery.
std::vector<std::uint8_t> read_piece(const std::filesystem::path &path, unsigned view)
{
    return read_piece_start(path, view, static_cast<std::size_t>(piece_size_limit));
}

// Throws as read_piece does for a file that is not a piece of the view's size.
void check_piece_header(const std::filesystem::path &path, unsigned view)
{
    (void)read_piece_start(path, view, piece_header_size);
}

// One appearance's ten pieces, each the original's size times the new art's
// scale. Throws naming the first file that cannot be used.
std::array<Image, 10> wall_pieces(const std::filesystem::path &folder, const PngDecoder &decode)
{
    std::array<Image, 10> pieces;
    for (unsigned view = 0; view < pieces.size(); ++view)
    {
        const auto path = folder / view_files[view];
        auto image = decode(read_piece(path, view));
        if (!image || !consistent(*image) || image->width == 0 || image->height == 0)
        {
            throw std::runtime_error("Cannot decode wall art " + path_text(path));
        }

        require_size(path, view, image->width, image->height);
        pieces[view] = std::move(*image);
    }
    return pieces;
}

// Nearest-neighbor enlargement, so an original piece keeps its hard pixels.
Image enlarged(const Image &piece, unsigned scale)
{
    Image result;
    result.width = static_cast<std::uint16_t>(piece.width * scale);
    result.height = static_cast<std::uint16_t>(piece.height * scale);
    std::vector<std::uint8_t> rgba(std::size_t{result.width} * result.height * 4);
    const auto row_bytes = static_cast<std::size_t>(result.width) * 4;
    for (unsigned y = 0; y < piece.height; ++y)
    {
        // Widen one source row, then repeat it for the rows below.
        const auto row = rgba.begin() + static_cast<std::ptrdiff_t>(y * scale * row_bytes);
        for (unsigned x = 0; x < result.width; ++x)
        {
            std::copy_n(piece.rgba.begin() + (y * piece.width + x / scale) * 4, 4, row + x * 4);
        }
        for (unsigned copy = 1; copy < scale; ++copy)
        {
            std::copy_n(row, row_bytes, row + static_cast<std::ptrdiff_t>(copy * row_bytes));
        }
    }

    result.rgba = std::move(rgba);
    return result;
}

// Districts share immutable original pieces. Keep the source alive as the
// cache key so a recycled address can never match an unrelated image.
Image enlarged_once(const Image &piece, unsigned scale)
{
    static detail::Memo<
        std::tuple<std::uint16_t, std::uint16_t, unsigned, decltype(piece.rgba.storage())>, Image>
        kept;
    return *kept.get({piece.width, piece.height, scale, piece.rgba.storage()},
                     [&]
                     {
                         return enlarged(piece, scale);
                     });
}
} // namespace

ReplacementPieces::ReplacementPieces(Pieces decoded)
    : pieces_(std::make_shared<detail::Lazy<std::optional<Pieces>>>(
          std::optional<Pieces>{std::move(decoded)}))
{
}

ReplacementPieces::ReplacementPieces(Decode decode)
    : pieces_(std::make_shared<detail::Lazy<std::optional<Pieces>>>(std::move(decode)))
{
}

const ReplacementPieces::Pieces *ReplacementPieces::get() const
{
    const auto &pieces = pieces_->get();

    return pieces ? &*pieces : nullptr;
}

std::string wall_appearance_key(std::string_view archive, unsigned record, unsigned appearance)
{
    return std::string(archive) + ":" + std::to_string(record) + ":" + std::to_string(appearance);
}

std::string_view wall_view_file(WallView view)
{
    return view_files[static_cast<unsigned>(view)];
}

std::vector<std::string> wall_appearance_keys(std::string_view archive, unsigned record,
                                              std::size_t count)
{
    std::vector<std::string> keys;
    for (std::size_t appearance = 1; appearance <= count; ++appearance)
    {
        keys.push_back(wall_appearance_key(archive, record, static_cast<unsigned>(appearance)));
    }
    return keys;
}

WallArtReplacements
load_wall_art_replacements(const std::filesystem::path &folder, const PngDecoder &decode,
                           const std::function<void(const std::string &)> &report)
{
    return load_wall_art_packs(std::array{folder}, decode, report);
}

WallArtReplacements load_wall_art_packs(std::span<const std::filesystem::path> folders,
                                        const PngDecoder &decode,
                                        const std::function<void(const std::string &)> &report)
{
    WallArtReplacements result;
    std::map<std::string, std::vector<std::filesystem::path>> candidates;
    for (const auto &folder : folders)
    {
        std::error_code error;
        if (!std::filesystem::is_directory(folder, error))
        {
            if (error && error != std::errc::no_such_file_or_directory)
            {
                result.problems.push_back("Cannot read wall art " + path_text(folder));
            }
            continue;
        }
        for (std::filesystem::directory_iterator entry(folder, error), end; !error && entry != end;
             entry.increment(error))
        {
            const auto &path = entry->path();
            try
            {
                if (!entry->is_directory())
                {
                    continue;
                }
                const auto key = key_from_folder(path_text(path.filename()));
                if (!key)
                {
                    result.problems.push_back("Cannot load wall art " + path_text(path) +
                                              ": the folder names no wall appearance");
                    continue;
                }
                for (unsigned view = 0; view < view_files.size(); ++view)
                {
                    check_piece_header(path / view_files[view], view);
                }
                candidates[*key].push_back(path);
            }
            catch (const std::exception &problem)
            {
                result.problems.emplace_back(problem.what());
            }
        }
        if (error)
        {
            result.problems.push_back("Cannot read wall art " + path_text(folder));
        }
    }

    for (auto &[key, paths] : candidates)
    {
        auto later = [sources = std::move(paths), decode,
                      report]() -> std::optional<ReplacementPieces::Pieces>
        {
            for (const auto &path : sources)
            {
                try
                {
                    return wall_pieces(path, decode);
                }
                catch (const std::exception &problem)
                {
                    if (report)
                    {
                        report(problem.what());
                    }
                }
            }
            return std::nullopt;
        };
        result.sets.emplace(key, ReplacementPieces{std::move(later)});
    }
    return result;
}

WallArtSet with_replacements(WallArtSet original, std::span<const std::string> keys,
                             const WallArtReplacements &replacements)
{
    if (replacements.sets.empty())
    {
        return original;
    }
    if (keys.size() != original.appearances.size() || original.scale != 1)
    {
        throw std::invalid_argument("Wall art keys do not match its appearances");
    }
    constexpr auto scale = WallArtReplacements::scale;
    original.originals.resize(original.appearances.size());
    for (std::size_t appearance = 0; appearance < keys.size(); ++appearance)
    {
        auto &pieces = original.appearances[appearance];
        const auto found = replacements.sets.find(keys[appearance]);
        const auto *replacement = found == replacements.sets.end() ? nullptr : found->second.get();
        for (unsigned view = 0; view < pieces.size(); ++view)
        {
            if (!replacement)
            {
                pieces[view] = enlarged_once(pieces[view], scale);
                continue;
            }

            original.originals[appearance][view] = enlarged_once(pieces[view], scale);
            const auto &piece = (*replacement)[view];
            if (piece.width != pieces[view].width * scale ||
                piece.height != pieces[view].height * scale)
            {
                throw std::runtime_error("Wall art " + keys[appearance] + " " +
                                         std::string(view_files[view]) + " must be " +
                                         std::to_string(pieces[view].width * scale) + " x " +
                                         std::to_string(pieces[view].height * scale));
            }
            pieces[view] = piece;
        }
    }
    original.scale = scale;
    return original;
}
} // namespace opengold::por
