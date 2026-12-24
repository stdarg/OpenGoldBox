// New wall art from asset-pack/walls (#272, #273): the folder the Replacement
// Art Creator exports to, the per-appearance swap with original fallback, and
// the exploration view composed at the new art's scale.
#include "opengold/district_walls.h"
#include "opengold/exploration_view.h"
#include "opengold/rolf_tour.h"
#include "opengold/wall_art_replacements.h"
#include "installed_games.h"
#include "test_support.h"
#include "repository_data.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <memory>
#include <system_error>

using namespace opengold;
using namespace opengold::por;
using opengold::test::check;
using opengold::test::throws;

namespace
{
const auto root = std::filesystem::path(OPENGOLD_SOURCE_DIR);

// The game decodes PNGs through Godot. Here a marker-colored image of the PNG
// header's size stands in, which is all the folder rules depend on.
std::optional<Image> png_size_only(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < 24 || bytes[1] != 'P' || bytes[2] != 'N' || bytes[3] != 'G')
    {
        return std::nullopt;
    }
    const auto word = [&](std::size_t at)
    {
        return static_cast<unsigned>(bytes[at] << 24 | bytes[at + 1] << 16 | bytes[at + 2] << 8 |
                                     bytes[at + 3]);
    };
    Image image;
    image.width = static_cast<std::uint16_t>(word(16));
    image.height = static_cast<std::uint16_t>(word(20));
    std::vector<std::uint8_t> pixels;
    for (std::size_t pixel = 0; pixel < static_cast<std::size_t>(image.width) * image.height;
         ++pixel)
    {
        pixels.insert(pixels.end(), {1, 2, 3, 255});
    }

    image.rgba = std::move(pixels);
    return image;
}

Image solid(unsigned width, unsigned height, std::uint8_t red)
{
    Image image;
    image.width = static_cast<std::uint16_t>(width);
    image.height = static_cast<std::uint16_t>(height);
    std::vector<std::uint8_t> pixels;
    for (unsigned pixel = 0; pixel < width * height; ++pixel)
    {
        pixels.insert(pixels.end(), {red, 0, 0, 255});
    }

    image.rgba = std::move(pixels);
    return image;
}

// One opaque appearance with every piece at its original size.
WallArtSet one_appearance(std::uint8_t red)
{
    static constexpr std::array<std::array<unsigned, 2>, 10> sizes{{{8, 16},
                                                                    {8, 32},
                                                                    {8, 32},
                                                                    {24, 32},
                                                                    {16, 64},
                                                                    {16, 64},
                                                                    {56, 64},
                                                                    {16, 88},
                                                                    {16, 88},
                                                                    {8, 16}}};
    WallArtSet art;
    art.appearances.emplace_back();
    for (unsigned view = 0; view < sizes.size(); ++view)
    {
        art.appearances.back()[view] = solid(sizes[view][0], sizes[view][1], red);
    }
    return art;
}

void shipped_folder()
{
    const auto shipped = load_wall_art_replacements(root / "asset-pack/walls", png_size_only);
    check(shipped.sets.size() == 168, "asset-pack/walls holds the 168 used appearances");
    check(shipped.sets.contains("WALLDEF3.DAX:0:1") && shipped.sets.contains("WALLDEF2.DAX:4:5"),
          "Sets are keyed by their WALLDEF archive, record and appearance");
    const std::string near_front_key{"WALLDEF3.DAX:0:1"};
    const auto *pieces = shipped.sets.at(near_front_key).get();
    check(pieces != nullptr, "The shipped set decodes");
    const auto &near_front = pieces->at(6);
    check(near_front.width == 56 * 4 && near_front.height == 64 * 4,
          "A near front piece is four times the original 56 x 64");
    check(load_wall_art_replacements(root / "no-such-folder", png_size_only).sets.empty(),
          "Without the folder the game shows only original art");
}

struct TestFolder
{
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("opengold-wall-art-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    TestFolder()
    {
        check(std::filesystem::create_directory(path), "Create an isolated wall art folder");
    }

    TestFolder(const TestFolder &) = delete;
    TestFolder &operator=(const TestFolder &) = delete;

    ~TestFolder()
    {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }
};

// A set the game cannot use is left out, naming its file, and the rest load:
// the original shows for that appearance alone.
void broken_folders()
{
    const TestFolder files;
    const auto &folder = files.path;
    const auto shipped = root / "asset-pack/walls/WALLDEF1_DAX_1_1";
    for (const auto *name : {"WALLDEF1_DAX_1_1", "WALLDEF1_DAX_1_2", "WALLDEF1_DAX_1_3"})
    {
        std::filesystem::copy(shipped, folder / name);
    }
    std::filesystem::create_directories(folder / "WALLDEF1_DAX_1_4-0002");
    const auto unreadable = folder / "WALLDEF1_DAX_1_2" / "far_front.png";
    std::ofstream(unreadable, std::ios::trunc) << "not a png";
    const auto wrong_size = folder / "WALLDEF1_DAX_1_3" / "near_front.png";
    std::filesystem::copy_file(shipped / "far_front.png", wrong_size,
                               std::filesystem::copy_options::overwrite_existing);
    const auto loaded = load_wall_art_replacements(folder, png_size_only);
    check(loaded.sets.size() == 1 && loaded.sets.contains("WALLDEF1.DAX:1:1"),
          "Only the usable set loads");
    const auto names = [&](const std::filesystem::path &file)
    {
        return std::ranges::any_of(loaded.problems,
                                   [&](const std::string &problem)
                                   {
                                       return problem.find(file.string()) != std::string::npos;
                                   });
    };
    check(loaded.problems.size() == 3, "Each set left out is named once");
    check(names(unreadable), "An unreadable piece is named");
    check(names(wrong_size), "A piece of the wrong size is named");
    check(names(folder / "WALLDEF1_DAX_1_4-0002"), "A folder named for no appearance is named");
}

// A pack can be replaced between discovery and the first visit to a district.
void validate_again_before_decoding()
{
    const TestFolder folder;
    const auto shipped = root / "asset-pack/walls/WALLDEF1_DAX_1_1";
    const auto set = folder.path / shipped.filename();
    std::filesystem::copy(shipped, set);
    const auto file = set / "far_front.png";
    unsigned calls = 0;
    const auto decode = [&](std::span<const std::uint8_t> bytes)
    {
        ++calls;
        return png_size_only(bytes);
    };
    const auto damage = [&](const auto &change)
    {
        const auto loaded = load_wall_art_replacements(folder.path, decode);
        check(loaded.sets.size() == 1, "The restored set is accepted on reload");
        change();
        check(!loaded.sets.begin()->second.get() && calls == 0,
              "A changed, invalid first piece never reaches the decoder");
        const auto rejected = load_wall_art_replacements(folder.path, decode);
        check(rejected.sets.empty() && rejected.problems.size() == 1 &&
                  rejected.problems.front().find("far_front.png") != std::string::npos,
              "Discovery also rejects the bad file by name");
        std::filesystem::copy_file(shipped / file.filename(), file,
                                   std::filesystem::copy_options::overwrite_existing);
        check(!loaded.sets.begin()->second.get() && calls == 0,
              "The failed snapshot is stable until reloaded");
    };
    for (const auto offset : {11, 12, 16, 20})
    {
        damage(
            [&]
            {
                std::fstream out(file, std::ios::binary | std::ios::in | std::ios::out);
                out.seekp(offset);
                out.put('X');
            });
    }
    damage(
        [&]
        {
            std::filesystem::resize_file(file, 32);
        });
    damage(
        [&]
        {
            std::filesystem::resize_file(file, 16 * 1024 * 1024 + 1);
        });
    damage(
        [&]
        {
            std::filesystem::remove(file);
        });
    const auto restored = load_wall_art_replacements(folder.path, decode);
    check(restored.sets.at("WALLDEF1.DAX:1:1").get() && calls == 10,
          "Reloading repaired files retries a previously failed appearance");
}

void whole_sets_in_priority_order()
{
    const TestFolder folder;
    const auto shipped = root / "asset-pack/walls/WALLDEF1_DAX_1_1";
    const std::array folders{folder.path / "first", folder.path / "second", folder.path / "third"};
    // Test decoder reads a trailing pack marker. Only the first pack's last piece fails.
    char marker = 0;
    for (const auto &pack : folders)
    {
        ++marker;
        std::filesystem::create_directory(pack);
        const auto set = pack / shipped.filename();
        std::filesystem::copy(shipped, set);
        for (const auto &file : std::filesystem::directory_iterator(set))
        {
            const bool bad = marker == 1 && file.path().filename() == "far_extension.png";
            std::ofstream(file.path(), std::ios::binary | std::ios::app).put(bad ? '\0' : marker);
        }
    }
    unsigned calls = 0;
    std::vector<std::string> reported;
    const auto decode = [&](std::span<const std::uint8_t> bytes) -> std::optional<Image>
    {
        ++calls;
        if (bytes.back() == 0)
        {
            return std::nullopt;
        }
        const auto size = png_size_only(bytes).value();
        return solid(size.width, size.height, bytes.back());
    };
    const auto loaded = load_wall_art_packs(folders, decode,
                                            [&](const std::string &problem)
                                            {
                                                reported.push_back(problem);
                                            });
    const std::vector<std::string> keys{"WALLDEF1.DAX:1:1"};
    check(loaded.problems.empty() && calls == 0, "All three candidates wait for first use");
    const auto first = with_replacements(one_appearance(10), keys, loaded);
    const auto &views = first.appearances[0];
    check(calls == 20 && std::ranges::all_of(views,
                                             [](const Image &piece)
                                             {
                                                 return piece.rgba[0] == 2;
                                             }),
          "A bad final piece falls back to the entire second pack and stops there");
    const auto copy = loaded;
    const auto repeat = with_replacements(one_appearance(15), keys, copy);
    check(calls == 20 && reported.size() == 1 &&
              reported.front().find("far_extension.png") != std::string::npos &&
              repeat.appearances[0][0].rgba.data() == views[0].rgba.data() &&
              repeat.originals[0][0].rgba[0] == 15,
          "Copies reuse the winning set, report once and retain their own originals");
    const auto reordered = load_wall_art_packs(std::array{folders[2], folders[1]}, decode);
    const auto changed = with_replacements(one_appearance(10), keys, reordered);
    check(calls == 30 && changed.appearances[0][0].rgba[0] == 3 && views[0].rgba[0] == 2,
          "Reordering packs uses the new winner without changing an open view");
}

// An area shows few of the sets, so loading decodes none of them: each is
// decoded when first shown, once.
void decoded_when_first_shown()
{
    unsigned decoded = 0;
    const auto counting = [&](std::span<const std::uint8_t> bytes)
    {
        ++decoded;
        return png_size_only(bytes);
    };
    const auto shipped = load_wall_art_replacements(root / "asset-pack/walls", counting);
    check(decoded == 0, "Loading the new art decodes no pieces");
    const std::string set_key{"WALLDEF1.DAX:1:1"};
    const auto &set = shipped.sets.at(set_key);
    check(set.get() != nullptr && decoded == 10, "Showing one set decodes its ten pieces alone");
    const auto copy = shipped;
    check(copy.sets.at("WALLDEF1.DAX:1:1").get() == set.get() && decoded == 10,
          "A set is decoded once, whoever shows it");
}

// Pixels that turn out bad when first shown leave the original art, and the
// report names the file.
void bad_pixels_found_when_shown()
{
    std::vector<std::string> reported;
    const auto shipped = load_wall_art_replacements(
        root / "asset-pack/walls",
        [](std::span<const std::uint8_t>)
        {
            return std::optional<Image>{};
        },
        [&](const std::string &problem)
        {
            reported.push_back(problem);
        });
    check(shipped.problems.empty() && reported.empty(), "Sound headers pass at load");
    const std::vector<std::string> keys{"WALLDEF1.DAX:1:1"};
    const auto shown = with_replacements(one_appearance(10), keys, shipped);
    check(shown.appearances[0][6].rgba[0] == 10 && shown.originals[0][6].width == 0,
          "The original walls show instead");
    (void)with_replacements(one_appearance(10), keys, shipped);
    check(reported.size() == 1 && reported[0].find("far_front.png") != std::string::npos,
          "The bad file is reported once");
}

void enlarged_cache_keys_and_eviction()
{
    WallArtReplacements other_set;
    other_set.sets.emplace("unused", ReplacementPieces::Pieces{});
    const std::vector<std::string> keys{"original"};
    const auto enlarge = [&](const Image &image)
    {
        WallArtSet walls;
        walls.appearances.emplace_back().fill(image);
        return with_replacements(std::move(walls), keys, other_set).appearances.front().front();
    };

    Image source = solid(2, 1, 17);
    const auto held = enlarge(source);
    const auto copy = source;
    check(held.rgba.data() == enlarge(copy).rgba.data(), "Copies reuse the enlarged pixels");
    std::swap(source.width, source.height);
    const auto tall = enlarge(source);
    check(tall.width == 4 && tall.height == 8 && held.width == 8 && held.height == 4,
          "Different shapes with identical source storage have distinct cache entries");
    source = solid(2, 1, 19);
    check(enlarge(source).rgba[0] == 19 && held.rgba[0] == 17 && copy.rgba[0] == 17,
          "Replacing pixels at the same dimensions preserves the previous view");

    std::weak_ptr<const std::vector<std::uint8_t>> input;
    std::weak_ptr<const std::vector<std::uint8_t>> output;
    {
        const auto temporary = solid(1, 1, 23);
        input = temporary.rgba.storage();
        output = enlarge(temporary).rgba.storage();
    }
    check(!input.expired() && !output.expired(),
          "The key keeps source storage alive until eviction");
    for (unsigned i = 0; i < 128; ++i)
    {
        (void)enlarge(solid(1, 1, static_cast<std::uint8_t>(i)));
    }
    check(input.expired() && output.expired(), "Eviction releases both source and enlarged pixels");
    const auto rebuilt = enlarge(copy);
    check(held.rgba.data() != rebuilt.rgba.data() && held.rgba == rebuilt.rgba &&
              held.rgba[0] == 17,
          "A held view survives eviction and rebuilding produces the same pixels");
}

void shared_first_use()
{
    std::atomic<unsigned> builds{0};
    std::atomic<unsigned> decodes{0};
    const ReplacementPieces pieces{[&]() -> std::optional<ReplacementPieces::Pieces>
                                   {
                                       ++decodes;
                                       return one_appearance(42).appearances.front();
                                   }};
    const auto district = [&](ReplacementPieces shared)
    {
        return DistrictWalls{[shared, &builds]
                             {
                                 ++builds;
                                 WallArtSet walls;
                                 walls.appearances.push_back(*shared.get());
                                 return walls;
                             }};
    };
    const auto first = district(pieces);
    const auto second = district(pieces);
    check(builds == 0 && decodes == 0, "Copying a deferred district or set does no work");
    std::promise<void> start;
    const auto read = [ready = start.get_future().share()](const DistrictWalls &walls)
    {
        ready.wait();
        return walls.get().appearances.at(0)[0].rgba;
    };
    auto a = std::async(std::launch::async, read, first);
    auto b = std::async(std::launch::async, read, first);
    auto c = std::async(std::launch::async, read, second);
    start.set_value();
    const auto pixels = a.get();
    const auto same = b.get();
    const auto separate = c.get();
    check(builds == 2 && decodes == 1 && pixels[0] == 42 && pixels.data() == same.data() &&
              pixels.data() == separate.data(),
          "Concurrent readers build each district once and share one decoded set");
}

void replacement_and_fallback()
{
    WallArtSet original = one_appearance(10);
    original.appearances.push_back(one_appearance(20).appearances.front());
    const std::vector<std::string> keys{"WALLDEF1.DAX:1:1", "WALLDEF1.DAX:1:2"};
    check(with_replacements(original, keys, {}).scale == 1,
          "With no new art the original art is untouched");

    WallArtReplacements replacements;
    auto enlarged = one_appearance(30).appearances.front();
    for (auto &piece : enlarged)
    {
        piece = solid(piece.width * 4u, piece.height * 4u, 30);
    }
    replacements.sets.emplace("WALLDEF1.DAX:1:2", enlarged);
    const auto mixed = with_replacements(original, keys, replacements);
    check(mixed.scale == 4, "New art sets the scale");
    check(mixed.appearances[1][6].rgba[0] == 30, "The appearance with new art shows it");
    check(mixed.appearances[0][6].rgba[0] == 10 && mixed.appearances[0][6].width == 56 * 4,
          "An appearance without new art falls back to its enlarged original");
    check(mixed.originals.size() == 2 && mixed.originals[0][6].width == 0 &&
              mixed.originals[1][6].rgba[0] == 20 && mixed.originals[1][6].width == 56 * 4,
          "The replaced appearance keeps its original pieces at the new scale");

    auto small_piece = enlarged;
    small_piece[3] = solid(24, 32, 30);
    replacements.sets.insert_or_assign("WALLDEF1.DAX:1:2", ReplacementPieces{small_piece});
    check(throws(
              [&]
              {
                  (void)with_replacements(original, keys, replacements);
              }),
          "A piece that is not four times its original size is refused");
}

void scaled_view()
{
    GeoMap corridor;
    for (auto &cell : corridor.cells)
    {
        cell.walls.fill(1);
    }
    corridor.cells[8 * 16 + 8].walls[0] = 0;
    const auto original = one_appearance(90);
    const auto small = render_exploration_view(corridor, original, 8, 8, MapDirection::north);
    WallArtReplacements none_matching;
    none_matching.sets.emplace("WALLDEF9.DAX:0:1", std::array<Image, 10>{});
    const auto large_art =
        with_replacements(original, std::vector<std::string>{"WALLDEF1.DAX:1:1"}, none_matching);
    const auto large = render_exploration_view(corridor, large_art, 8, 8, MapDirection::north);
    check(large.scale == 4 && large.image.width == 352 && large.image.height == 352,
          "Four-times art composes a 352 x 352 view");
    bool same = true;
    for (unsigned y = 0; y < 352 && same; ++y)
    {
        for (unsigned x = 0; x < 352 && same; ++x)
        {
            same = std::equal(large.image.rgba.begin() + (y * 352 + x) * 4,
                              large.image.rgba.begin() + (y * 352 + x) * 4 + 4,
                              small.image.rgba.begin() + ((y / 4) * 88 + x / 4) * 4);
        }
    }
    check(same, "Enlarged original art draws exactly the original view, four times larger");

    // The 3D view art setting: with new art loaded, the original view shows
    // the replaced appearance's original pieces, at the same scale (#274).
    WallArtReplacements matching;
    auto pieces = one_appearance(70).appearances.front();
    for (auto &piece : pieces)
    {
        piece = solid(piece.width * 4u, piece.height * 4u, 70);
    }
    matching.sets.emplace("WALLDEF1.DAX:1:1", pieces);
    const auto replaced =
        with_replacements(original, std::vector<std::string>{"WALLDEF1.DAX:1:1"}, matching);
    const auto fresh = render_exploration_view(corridor, replaced, 8, 8, MapDirection::north);
    const auto old = render_exploration_view(corridor, replaced, 8, 8, MapDirection::north, true);
    check(old.image.rgba == large.image.rgba && fresh.image.rgba != large.image.rgba,
          "The original view draws the original walls in place of the new art");
    check(large.visible == small.visible, "Scale does not change what the party sees");
    const auto &hit = large.wall_hits[(44 * 4) * 352 + 44 * 4];
    check(hit.cell == small.wall_hits[44 * 88 + 44].cell &&
              hit.perspective == small.wall_hits[44 * 88 + 44].perspective,
          "A wall is picked at the same spot in either view");
}

void game_uses_new_art(const std::filesystem::path &directory)
{
    unsigned decoded = 0;
    const auto shipped = load_wall_art_replacements(root / "asset-pack/walls",
                                                    [&](std::span<const std::uint8_t> bytes)
                                                    {
                                                        ++decoded;
                                                        return png_size_only(bytes);
                                                    });
    const auto tour = RolfTourSession::load(directory, repository_encounters(), shipped);
    // Ten pieces for each of New Phlan's fifteen appearances at most: the
    // other districts' walls wait until the party goes there.
    check(decoded > 0 && decoded <= 150,
          "Loading the town decodes only its own walls: " + std::to_string(decoded));
    check(tour.wall_art().scale == 4 && tour.wall_art().appearances.size() == 15,
          "New Phlan loads with new wall art");
    check(tour.wall_art().appearances[0][6].rgba[0] == 1 &&
              tour.wall_art().appearances[0][6].rgba[2] == 3,
          "New Phlan's first appearance is the shipped set, not its original");
    check(RolfTourSession::load(directory, repository_encounters()).wall_art().scale == 1,
          "Without new art the game loads the original pieces");
    auto shown = RolfTourSession::load(directory, repository_encounters(), shipped);
    const auto with_new = shown.observe_view();
    shown.show_original_walls(true);
    const auto with_original = shown.observe_view();
    shown.show_original_walls(false);
    check(with_new.rgba != with_original.rgba && shown.observe_view().rgba == with_new.rgba,
          "The session switches between the new and the original walls at once");
}
} // namespace

int main()
{
    try
    {
        shipped_folder();
        decoded_when_first_shown();
        bad_pixels_found_when_shown();
        broken_folders();
        validate_again_before_decoding();
        whole_sets_in_priority_order();
        enlarged_cache_keys_and_eviction();
        shared_first_use();
        replacement_and_fallback();
        scaled_view();
        if (const auto directory =
                opengold::test::installed_game_folder(opengold::GoldBoxGame::pool_of_radiance);
            !directory.empty())
        {
            game_uses_new_art(directory);
        }
        std::cout << "Wall art replacement tests passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
