#ifndef OPENGOLD_ARCHIVE_LOADER_H
#define OPENGOLD_ARCHIVE_LOADER_H

#include "opengold/formats.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace opengold::por::detail
{
// Opens game archives, keeping what it has read for the life of the process:
// loading a game, a save, or another map reads the same files over and over.
// Everything handed out is shared and read-only, so a caller that needs to
// change or keep its own copy of anything makes that copy itself.
//
// A file or folder is read again when its size or time of change differs. One
// changed within the last second is not kept at all, because a second change
// could leave the same time on it. Safe to use from several threads.
class ArchiveLoader
{
  public:
    // Reads a file's bytes, throwing the caller's own error when it cannot.
    using Reader = std::function<std::vector<std::uint8_t>(const std::filesystem::path &)>;

    // The decoded records of a DAX file; the result says whether it is valid.
    [[nodiscard]] std::shared_ptr<const DaxDecodeResult> dax(const std::filesystem::path &file,
                                                             const Reader &read);

    // The entries of a folder. Throws std::filesystem::filesystem_error when
    // the folder cannot be listed.
    [[nodiscard]] std::shared_ptr<const std::vector<std::filesystem::directory_entry>>
    entries(const std::filesystem::path &folder);

  private:
    struct Stamp
    {
        std::uintmax_t size{};
        std::filesystem::file_time_type changed{};
        friend bool operator==(const Stamp &, const Stamp &) = default;
    };

    template <class Value> struct Kept
    {
        Stamp stamp;
        std::shared_ptr<const Value> value;
    };

    template <class Value> using Shelf = std::map<std::filesystem::path, Kept<Value>>;

    template <class Value, class Make>
    [[nodiscard]] std::shared_ptr<const Value> keep(Shelf<Value> &shelf,
                                                    const std::filesystem::path &path,
                                                    const Stamp &stamp, const Make &make);

    std::mutex mutex_;
    Shelf<DaxDecodeResult> archives_;
    Shelf<std::vector<std::filesystem::directory_entry>> folders_;
};

// The loader every campaign reads its game's files through.
[[nodiscard]] ArchiveLoader &archive_loader();

} // namespace opengold::por::detail

#endif
