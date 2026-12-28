#include "area_loading.h"
#include "installed_games.h"
#include "opengold/gold_box_game.h"
#include "test_support.h"
#include "temporary_directory.h"

#include <array>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

using opengold::GoldBoxGame;
using opengold::test::check;
namespace fs = std::filesystem;

namespace
{
std::vector<std::uint8_t> bytes_of(const fs::path &file)
{
    std::ifstream input(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), {}};
}

// The disks whose wall files this game has.
std::vector<unsigned> disks_of(const fs::path &folder)
{
    std::vector<unsigned> disks;

    for (unsigned disk = 1; disk <= 9; ++disk)
    {
        const auto number = std::to_string(disk);

        if (fs::exists(folder / ("8X8D" + number + ".DAX")) &&
            fs::exists(folder / ("WALLDEF" + number + ".DAX")) &&
            fs::exists(folder / ("BACK" + number + ".DAX")))
        {
            disks.push_back(disk);
        }
    }

    return disks;
}

// A copy of a game's wall files for one disk, with a SKYGRND.DAX that is no
// archive, the file an unrelated program might leave in an installation.
fs::path copy_with_invalid_sky(const fs::path &folder, unsigned disk, const fs::path &into)
{
    fs::create_directories(into);
    const auto number = std::to_string(disk);

    for (const auto *family : {"8X8D", "WALLDEF", "BACK"})
    {
        const auto name = family + number + ".DAX";
        fs::copy_file(folder / name, into / name, fs::copy_options::overwrite_existing);
    }

    std::ofstream(into / "SKYGRND.DAX", std::ios::binary) << "not a DAX archive";
    return into;
}

void walls_load_beside_an_invalid_sky(GoldBoxGame game, const fs::path &scratch)
{
    const auto folder = opengold::test::installed_game_folder(game);
    const std::string title(opengold::game_title(game));
    const auto disks = folder.empty() ? std::vector<unsigned>{} : disks_of(folder);

    if (disks.empty())
    {
        std::cout << title << "'s files are not here; its wall sets are not loaded.\n";
        return;
    }

    for (const auto disk : disks)
    {
        const auto number = std::to_string(disk);
        const auto definitions =
            opengold::decode_dax_archive(bytes_of(folder / ("WALLDEF" + number + ".DAX")));
        check(static_cast<bool>(definitions) && !definitions.records.empty(),
              title + " disk " + number + " has wall definitions");

        // Not the title: Windows allows no colon in a folder's name.
        const auto copy_name = std::to_string(static_cast<unsigned>(game)) + "-" + number;
        const auto beside = copy_with_invalid_sky(folder, disk, scratch / copy_name);
        const opengold::por::detail::AreaFiles files(folder, {}, {}, game);
        const opengold::por::detail::AreaFiles files_beside(beside, {}, {}, game);

        for (const auto &record : definitions.records)
        {
            const std::array<unsigned, 3> slots{record.id, 0, 0};
            const auto walls = opengold::por::detail::load_vga_wall_art(files, slots, disk);
            check(!walls.appearances.empty(),
                  title + " disk " + number + " loads wall set " + std::to_string(record.id));

            bool loaded = true;
            opengold::por::WallArtSet beside_walls;

            try
            {
                beside_walls = opengold::por::detail::load_vga_wall_art(files_beside, slots, disk);
            }
            catch (const std::exception &error)
            {
                loaded = false;
                std::cout << title << " disk " << number << " set " << +record.id
                          << " is rejected beside an invalid SKYGRND.DAX: " << error.what() << '\n';
            }

            check(loaded, title + " disk " + number + " loads beside an invalid SKYGRND.DAX");
            check(beside_walls.appearances.size() == walls.appearances.size() &&
                      beside_walls.sky_backdrop.has_value() == walls.sky_backdrop.has_value() &&
                      beside_walls.indoor_backdrop.has_value() == walls.indoor_backdrop.has_value(),
                  title + " disk " + number + " draws the same walls and backdrops");
        }
    }

    std::cout << title << "'s wall sets load beside an invalid SKYGRND.DAX.\n";
}
} // namespace

int main()
{
    try
    {
        const opengold::test::TemporaryDirectory scratch("opengold-buck-walls");
        walls_load_beside_an_invalid_sky(GoldBoxGame::countdown_to_doomsday, scratch.path());
        walls_load_beside_an_invalid_sky(GoldBoxGame::matrix_cubed, scratch.path());
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }

    std::cout << "Buck Rogers wall tests passed.\n";
}
