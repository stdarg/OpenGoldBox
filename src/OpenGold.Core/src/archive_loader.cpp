#include "archive_loader.h"

#include <chrono>
#include <system_error>

namespace opengold::por::detail
{
template <class Value, class Make>
std::shared_ptr<const Value> ArchiveLoader::keep(Shelf<Value> &shelf,
                                                 const std::filesystem::path &path,
                                                 const Stamp &stamp, const Make &make)
{
    {
        const std::scoped_lock lock(mutex_);

        if (const auto found = shelf.find(path);
            found != shelf.end() && found->second.stamp == stamp)
        {
            return found->second.value;
        }
    }

    auto value = std::make_shared<const Value>(make());
    const auto age = std::filesystem::file_time_type::clock::now() - stamp.changed;

    if (age > std::chrono::seconds(1))
    {
        const std::scoped_lock lock(mutex_);
        shelf.insert_or_assign(path, Kept<Value>{stamp, value});
    }

    return value;
}

std::shared_ptr<const DaxDecodeResult> ArchiveLoader::dax(const std::filesystem::path &file,
                                                          const Reader &read)
{
    std::error_code size_error, time_error;
    const Stamp stamp{std::filesystem::file_size(file, size_error),
                      std::filesystem::last_write_time(file, time_error)};

    const auto decode = [&]
    {
        return decode_dax_archive(read(file));
    };

    // A file that cannot be examined is left to the reader to report.
    if (size_error || time_error)
    {
        return std::make_shared<const DaxDecodeResult>(decode());
    }

    return keep(archives_, file, stamp, decode);
}

std::shared_ptr<const std::vector<std::filesystem::directory_entry>>
ArchiveLoader::entries(const std::filesystem::path &folder)
{
    // Adding, removing, or renaming an entry changes the folder's time.
    const Stamp stamp{0, std::filesystem::last_write_time(folder)};

    return keep(folders_, folder, stamp,
                [&]
                {
                    return std::vector<std::filesystem::directory_entry>(
                        std::filesystem::directory_iterator(folder),
                        std::filesystem::directory_iterator{});
                });
}

ArchiveLoader &archive_loader()
{
    static ArchiveLoader loader;
    return loader;
}

} // namespace opengold::por::detail
