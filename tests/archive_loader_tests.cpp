#include "archive_loader.h"
#include "memo.h"
#include "test_support.h"
#include "temporary_directory.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>

using opengold::DaxDecodeResult;
using opengold::por::detail::ArchiveLoader;
using opengold::por::detail::Memo;
using opengold::test::check;

namespace
{
// The loader keeps only what has stayed unchanged for a while, so a file or
// folder written here is dated back to count as one that has.
void date_back(const std::filesystem::path &path, std::chrono::hours age)
{
    std::filesystem::last_write_time(path, std::filesystem::file_time_type::clock::now() - age);
}

void write(const std::filesystem::path &file, std::string_view text)
{
    std::ofstream(file, std::ios::binary) << text;
}

void archives_are_read_again_only_when_they_change(const std::filesystem::path &folder)
{
    ArchiveLoader loader;
    int reads = 0;
    const auto read = [&reads](const std::filesystem::path &)
    {
        ++reads;
        return std::vector<std::uint8_t>{};
    };
    const auto file = folder / "PIC1.DAX";
    write(file, "first");
    date_back(file, std::chrono::hours(2));

    const auto first = loader.dax(file, read);
    check(loader.dax(file, read) == first && reads == 1, "An unchanged file is read once");

    write(file, "second");
    date_back(file, std::chrono::hours(1));
    check(loader.dax(file, read) != first && reads == 2, "A changed file is read again");

    // Dated ahead, so a slow machine cannot let the file grow old in between.
    write(file, "third");
    date_back(file, -std::chrono::hours(1));
    static_cast<void>(loader.dax(file, read));
    static_cast<void>(loader.dax(file, read));
    check(reads == 4, "A file changed just now is not kept");
}

void folders_are_listed_again_when_they_change(const std::filesystem::path &folder)
{
    ArchiveLoader loader;
    const auto games = folder / "games";
    std::filesystem::create_directory(games);
    write(games / "ONE.DAX", "");
    date_back(games, std::chrono::hours(2));

    const auto first = loader.entries(games);
    check(first->size() == 1 && loader.entries(games) == first,
          "An unchanged folder is listed once");

    write(games / "TWO.DAX", "");
    date_back(games, std::chrono::hours(1));
    check(loader.entries(games)->size() == 2 && first->size() == 1,
          "A changed folder is listed again, and the old list stays as it was");
}

void converted_art_releases_least_recently_used_entries()
{
    using Records = std::shared_ptr<const DaxDecodeResult>;
    Memo<Records, int> converted(2);
    int conversions = 0;
    const auto convert = [&conversions]
    {
        return ++conversions;
    };
    const auto current = std::make_shared<const DaxDecodeResult>();
    const auto held = converted.get(current, convert);
    std::weak_ptr<const DaxDecodeResult> superseded;
    std::weak_ptr<const int> old_art;
    {
        auto old = std::make_shared<const DaxDecodeResult>();
        superseded = old;
        old_art = converted.get(old, convert);
    }
    check(!superseded.expired() && !old_art.expired(), "The cache owns the old archive and art");
    check(converted.get(current, convert) == held, "Reuse recently requested art");
    (void)converted.get(std::make_shared<const DaxDecodeResult>(), convert);
    check(superseded.expired() && old_art.expired(), "Eviction releases the old archive and art");
    check(converted.get(current, convert) == held, "Keep the recently used entry");
    (void)converted.get(std::make_shared<const DaxDecodeResult>(), convert);
    (void)converted.get(std::make_shared<const DaxDecodeResult>(), convert);
    check(*held == 1 && conversions == 5, "A caller can keep using an evicted result");
}

void failed_conversions_do_not_displace_cached_art()
{
    Memo<int, int> converted(1);
    const auto make = []
    {
        return 7;
    };
    const auto first = converted.get(1, make);
    opengold::test::rejects<std::runtime_error>(
        [&]
        {
            (void)converted.get(2,
                                []() -> int
                                {
                                    throw std::runtime_error("Cannot decode");
                                });
        },
        "The caller sees a failed conversion");
    check(converted.get(1, make) == first, "A failed conversion leaves the existing entry intact");
    const auto retried = converted.get(2, make);
    check(*retried == 7 && converted.get(2, make) == retried && converted.get(1, make) != first,
          "A successful retry is cached, evicting the old entry at capacity one");

    Memo<int, int> disabled(0);
    const auto held = disabled.get(1, make);
    check(*held == 7 && held != disabled.get(1, make), "Zero capacity keeps no results");
}

} // namespace

int main()
{
    try
    {
        const opengold::test::TemporaryDirectory folder("opengold-archive-loader");
        archives_are_read_again_only_when_they_change(folder.path());
        folders_are_listed_again_when_they_change(folder.path());
        converted_art_releases_least_recently_used_entries();
        failed_conversions_do_not_displace_cached_art();
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }

    std::cout << "Archive loader tests passed.\n";
}
