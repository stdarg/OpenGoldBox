#include "archive_loader.h"
#include "test_support.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>

using opengold::por::detail::ArchiveLoader;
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

    write(file, "third");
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

} // namespace

int main()
{
    const auto folder =
        std::filesystem::temp_directory_path() /
        ("opengold-archive-loader-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    try
    {
        std::filesystem::create_directories(folder);
        archives_are_read_again_only_when_they_change(folder);
        folders_are_listed_again_when_they_change(folder);
        std::filesystem::remove_all(folder);
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        std::filesystem::remove_all(folder);
        return 1;
    }

    std::cout << "Archive loader tests passed.\n";
}
