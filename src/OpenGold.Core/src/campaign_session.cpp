#include "dark_queen_campaign.h"
#include "opengold/campaign_session.h"
#include "opengold/buck_rogers_records.h"
#include "opengold/buck_rogers_ship_fight.h"
#include "opengold/death_knights_records.h"

#include "area_loading.h"
#include "memo.h"
#include "opengold/creature_catalog.h"
#include "opengold/game_traits.h"
#include "opengold/ecl_machine.h"
#include "opengold/map_catalog.h"
#include "opengold/por_sound.h"
#include "opengold/treasures_texts.h"
#include "opengold/vga_picture.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace opengold
{
namespace
{

using por::EclError;

constexpr std::uint8_t load_files = 0x21, load_pieces = 0x37;

// What Curse's scripts load, read from the scripts themselves: a script's
// number is the same on every disk, its disk is the ECLn.DAX that holds it,
// and its LOAD FILES and LOAD PIECES name maps and wall banks of that disk.
struct ScriptLoads
{
    unsigned disk{};
    std::vector<unsigned> maps;
    std::vector<std::array<unsigned, 3>> walls;
    // A LOAD FILES whose map is a cell's (Gateway's overland, script 21, loads
    // the map its cell 4C24h names).
    bool maps_by_cell{};
};

// The 256-color engine's LOAD FILES names a map (below 7Fh) and one wall set
// (FFh keeps the current one), which fills the view's first slot and empties
// the others; Treasures' LOAD WALL SETS names a map and the three slots' sets.
void add_vga_loads(const por::EclInstruction &i, ScriptLoads &script)
{
    constexpr unsigned keep_walls = 255, first_non_map = 0x7F;
    constexpr std::uint8_t load_wall_sets = 0x42;
    const bool loads_files = i.opcode == load_files && i.operands.size() == 2;
    const bool loads_wall_sets = i.opcode == load_wall_sets && i.operands.size() == 4;
    if (!loads_files && !loads_wall_sets)
    {
        return;
    }
    const auto &map = i.operands[0];
    if (map.tag != 0)
    {
        script.maps_by_cell = true;
    }
    else if (map.value < first_non_map)
    {
        script.maps.push_back(map.value);
    }
    const bool literal_walls = std::all_of(i.operands.begin() + 1, i.operands.end(),
                                           [](const auto &operand)
                                           {
                                               return operand.tag == 0;
                                           });
    if (!literal_walls || (loads_files && i.operands[1].value == keep_walls))
    {
        return;
    }
    script.walls.push_back(
        loads_files ? std::array<unsigned, 3>{i.operands[1].value, por::detail::no_wall_bank,
                                              por::detail::no_wall_bank}
                    : std::array<unsigned, 3>{i.operands[1].value, i.operands[2].value,
                                              i.operands[3].value});
}

// What one script loads, read from every instruction it can reach.
ScriptLoads read_loads(const por::EclProgram &program)
{
    ScriptLoads script;

    for (const auto &i : por::walk_reachable(program).instructions)
    {
        if (vga_engine(program.game()))
        {
            add_vga_loads(i, script);
            continue;
        }

        if (i.opcode == load_files && !i.operands.empty() && i.operands[0].tag != 0)
        {
            script.maps_by_cell = true;
        }

        const bool written = std::all_of(i.operands.begin(), i.operands.end(),
                                         [](const auto &operand)
                                         {
                                             return operand.tag == 0;
                                         });

        if (!written || i.operands.size() != 3)
        {
            continue;
        }

        const std::array<unsigned, 3> values{i.operands[0].value, i.operands[1].value,
                                             i.operands[2].value};

        if (i.opcode == load_files && values[0] != 255 && values[0] != 127)
        {
            script.maps.push_back(values[0]);
        }

        if (i.opcode == load_pieces && values[0] != 127)
        {
            script.walls.push_back(por::detail::load_pieces_banks(values));
        }
    }

    return script;
}

// Every load of a later game asks this of all its scripts, and the answer
// depends only on a script's game and bytes, so it is kept. A mend overrides
// what a script does without changing its bytes, so the scripts must be as
// their archives hold them: a mended one would share its original's answer.
// Room for every game's scripts at once, so that reading one game's in turn
// never evicts them all.
std::shared_ptr<const ScriptLoads> loads_of(const por::EclProgram &program)
{
    using Key = std::pair<GoldBoxGame, std::vector<std::uint8_t>>;
    static por::detail::Memo<Key, ScriptLoads> kept{1024};
    const Key key{program.game(), program.raw()};

    return kept.get(key,
                    [&]
                    {
                        return read_loads(program);
                    });
}

std::map<unsigned, ScriptLoads> script_loads(const por::EclCatalog &catalog, GoldBoxGame game)
{
    std::map<unsigned, ScriptLoads> loads;
    // Treasures' demonstration (script 4, which its original runs when the
    // title is left alone) loads the opening's map and the overland's; the
    // game's own scripts hold them.
    constexpr unsigned treasures_demonstration = 4;
    for (const auto &[id, program] : catalog.all())
    {
        auto &script = loads[id.record];
        script.disk = static_cast<unsigned>(std::stoul(id.archive.substr(3)));
        if (game == GoldBoxGame::treasures_of_the_savage_frontier &&
            id.record == treasures_demonstration)
        {
            continue;
        }

        const auto kept_loads = loads_of(*program);
        script.maps.insert(script.maps.end(), kept_loads->maps.begin(), kept_loads->maps.end());
        script.walls.insert(script.walls.end(), kept_loads->walls.begin(), kept_loads->walls.end());
        script.maps_by_cell |= kept_loads->maps_by_cell;
    }
    return loads;
}

// Where a release's ending (PROGRAM 8; its WinGame) keeps its lines: GAME.OVR's
// Pascal strings at a fixed place, four lines a screen. They are read from the
// player's copy, never stored here; another release yields none.
struct EndingStrings
{
    std::size_t release_size, offset, strings;
};

// Curse's ending, told when Tyranthraxus falls: six screens, its "Press any
// key" prompt among them.
constexpr EndingStrings curse_ending{272137, 0x265c6, 25};
// Gateway's, told when the statuettes are set in Ascore's altar: six screens,
// each ending with its "(More)" prompt.
constexpr EndingStrings gateway_ending{347622, 0x2cfa8, 24};

std::vector<std::string> read_ending(std::span<const std::uint8_t> overlay,
                                     const EndingStrings &release)
{
    constexpr std::size_t lines_a_screen = 4;
    constexpr std::string_view more = "(More)";
    if (overlay.size() != release.release_size)
    {
        return {};
    }
    std::vector<std::string> screens(1);
    std::size_t lines = 0;
    auto at = release.offset;
    for (std::size_t n = 0; n < release.strings; ++n)
    {
        const std::size_t length = overlay[at];
        if (length == 0 || at + 1 + length > overlay.size())
        {
            return {};
        }
        std::string line(overlay.begin() + static_cast<std::ptrdiff_t>(at) + 1,
                         overlay.begin() + static_cast<std::ptrdiff_t>(at + 1 + length));
        if (!std::all_of(line.begin(), line.end(),
                         [](char c)
                         {
                             return c >= ' ' && c <= '~';
                         }))
        {
            return {};
        }
        at += 1 + length;
        if (line.starts_with("Press any key"))
        {
            continue;
        }
        if (line.ends_with(more))
        {
            line.erase(line.find_last_not_of(' ', line.size() - more.size() - 1) + 1);
        }
        if (lines == lines_a_screen)
        {
            screens.emplace_back();
            lines = 0;
        }
        // Curse's lines end with the space that joins them; Gateway's do not,
        // and a word broken at a line's end is joined whole.
        auto &screen = screens.back();
        if (screen.ends_with('-'))
        {
            screen.pop_back();
        }
        else if (!screen.empty() && !screen.ends_with(' '))
        {
            screen += ' ';
        }
        screen += line;
        ++lines;
    }
    return screens;
}

// Fights out of doors (the script's 3D-area cell clear) are on open ground
// drawn with WILDCOM's 34 tiles, then RANDCOM's 6.
void add_wilderness_art(const std::filesystem::path &folder, por::PhlanResources &root,
                        GoldBoxGame game = GoldBoxGame::pool_of_radiance)
{
    const std::vector<std::pair<std::string, unsigned>> banks =
        game == GoldBoxGame::death_knights_of_krynn
            ? std::vector<std::pair<std::string, unsigned>>{{"WILDCOM.DAX", 38}}
            : std::vector<std::pair<std::string, unsigned>>{{"WILDCOM.DAX", 34},
                                                            {"RANDCOM.DAX", 6}};
    for (const auto &[name, frames] : banks)
    {
        const auto archive = por::detail::read_archive(por::detail::resolve_archive(folder, name));
        for (unsigned frame = 0; frame < frames; ++frame)
        {
            auto art = decode_ega_combat_icon(archive, 1, static_cast<std::uint8_t>(frame));
            if (!art)
            {
                throw EclError(std::string("Invalid wilderness battlefield tile in ") + name);
            }
            root.wilderness_art.push_back(std::move(art.image));
        }
    }
}

// The tiles an EGA title's indoor fight draws (combatst.pas,
// LoadCombatTileSet): DUNGCOM record 1's first 25, all of Secret's (it asks
// for 32, past the record's 30). Curse, Gateway and Champions also load
// RANDCOM's six into slots 34 to 39, which draw their rough floor; the slots
// between, which an indoor field never shows, are left clear. Death Knights
// draws its rough floor from slots 38 and 39, which it never loads.
std::vector<Image> ega_dungeon_art(const std::filesystem::path &folder, GoldBoxGame game)
{
    const auto frames_of = [&folder](const char *name, unsigned count, std::vector<Image> &art)
    {
        const auto archive = por::detail::read_archive(por::detail::resolve_archive(folder, name));
        for (unsigned frame = 0; frame < count; ++frame)
        {
            auto tile = decode_ega_combat_icon(archive, 1, static_cast<std::uint8_t>(frame));
            if (!tile)
            {
                throw EclError(std::string("Invalid dungeon battlefield tile in ") + name);
            }
            art.push_back(std::move(tile.image));
        }
    };
    std::vector<Image> art;
    frames_of("DUNGCOM.DAX", game == GoldBoxGame::secret_of_the_silver_blades ? 30 : 25, art);
    if (game == GoldBoxGame::curse_of_the_azure_bonds ||
        game == GoldBoxGame::gateway_to_the_savage_frontier ||
        game == GoldBoxGame::champions_of_krynn)
    {
        constexpr unsigned first_rough_floor_slot = 34;
        art.resize(first_rough_floor_slot,
                   Image{24, 24, 0, 0, std::vector<std::uint8_t>(24 * 24 * 4)});
        frames_of("RANDCOM.DAX", 6, art);
    }
    return art;
}

// Pools of Darkness's and Treasures' indoor tiles (combatst.pas,
// LoadCombatTileSet), by DUNGCOM record: each record's first 25, in the colors
// it sets. Pools draws the record numbered as the area's first wall set;
// Treasures the one its scripts name in cell 52h, else that one.
std::map<unsigned, std::vector<Image>> vga_dungeon_tile_sets(const por::detail::AreaFiles &files)
{
    std::map<unsigned, std::vector<Image>> tile_sets;
    for (const auto &record : files.archive("DUNGCOM.DAX").records)
    {
        const auto picture = decode_vga_picture(record.bytes);
        if (!picture || picture->frames.size() < 25)
        {
            throw EclError("Invalid dungeon battlefield tiles in DUNGCOM.DAX");
        }

        const auto colors = vga_color_table(picture->palette);
        auto &art = tile_sets[record.id];
        for (unsigned frame = 0; frame < 25; ++frame)
        {
            art.push_back(vga_rgba(picture->frames[frame], colors));
        }
    }
    return tile_sets;
}

// The tiles of an area whose first wall set is `first_wall_set`: none when
// DUNGCOM has no such record.
std::vector<Image> first_wall_set_art(const std::map<unsigned, std::vector<Image>> &tile_sets,
                                      unsigned first_wall_set)
{
    const auto found = tile_sets.find(first_wall_set);
    return found == tile_sets.end() ? std::vector<Image>{} : found->second;
}

void add_curse_wilderness(const std::filesystem::path &folder,
                          std::span<const std::uint8_t> start_image, por::PhlanResources &root)
{
    root.curse_wilderness = por::curse_wilderness(start_image);
    if (!root.curse_wilderness)
    {
        throw EclError("Curse's START.EXE has no wilderness battlefield tables");
    }
    add_wilderness_art(folder, root);
}

// Gateway's fights on its overland, from its GAME.EXE's terrain tables.
void add_gateway_wilderness(const std::filesystem::path &folder,
                            std::span<const std::uint8_t> game_image, por::PhlanResources &root)
{
    root.gateway_wilderness = por::gateway_wilderness(game_image);
    if (!root.gateway_wilderness)
    {
        throw EclError("Gateway's GAME.EXE has no wilderness battlefield tables");
    }
    add_wilderness_art(folder, root);
}

// Treasures' fights on its overland: its GAME.EXE's terrains, drawn with the
// 39 frames of WILDCOM record 0 in that picture's colors (its
// LoadCombatTileSet).
void add_treasures_wilderness(const por::detail::AreaFiles &files,
                              std::span<const std::uint8_t> game_image, por::PhlanResources &root)
{
    root.treasures_wilderness = por::treasures_wilderness(game_image);
    if (!root.treasures_wilderness)
    {
        throw EclError("Treasures' GAME.EXE has no wilderness battlefield tables");
    }
    constexpr unsigned tile_set = 0, tile_count = 39;
    const auto picture = decode_vga_picture(files.record("WILDCOM.DAX", tile_set));
    if (!picture || picture->frames.size() < tile_count)
    {
        throw EclError("Treasures' WILDCOM.DAX has no wilderness battlefield tiles");
    }
    const auto colors = vga_color_table(picture->palette);
    for (unsigned frame = 0; frame < tile_count; ++frame)
    {
        root.wilderness_art.push_back(vga_rgba(picture->frames[frame], colors));
    }
}

// Pools of Darkness's eleven stores, as its program lists them (its EclShop):
// each store's first and last slot, eleven of each, then the slots' item
// definitions. They are found in the player's GAME.EXE by their shape, the
// first store starting at slot 1 and each one after the last; FFh is a scroll
// made at random.
std::vector<std::vector<std::uint8_t>> darkness_stores(std::span<const std::uint8_t> game_image)
{
    constexpr std::size_t store_count = 11;
    for (std::size_t at = 0; at + 2 * store_count < game_image.size(); ++at)
    {
        const auto first = game_image.subspan(at, store_count);
        const auto last = game_image.subspan(at + store_count, store_count);
        bool shaped = first[0] == 1;
        for (std::size_t n = 0; shaped && n < store_count; ++n)
        {
            shaped = last[n] >= first[n] && (n + 1 == store_count || first[n + 1] == last[n] + 1);
        }
        const std::size_t slots = last[store_count - 1];
        const auto items_at = at + 2 * store_count;
        if (!shaped || items_at + slots > game_image.size())
        {
            continue;
        }
        std::vector<std::vector<std::uint8_t>> stores;
        for (std::size_t n = 0; n < store_count; ++n)
        {
            const auto from =
                game_image.begin() + static_cast<std::ptrdiff_t>(items_at + first[n] - 1);
            stores.emplace_back(from, from + (last[n] - first[n] + 1));
        }
        return stores;
    }
    return {};
}

// Treasures' sixteen stores (its EclShop): runs of item definitions, each
// ended by FFh, at a fixed place in the unpacked GAME.EXE of the release this
// engine reads, whose first store sells item 1 first. Item 0 sells nothing.
std::vector<std::vector<std::uint8_t>> treasures_stores(std::span<const std::uint8_t> game_image)
{
    constexpr std::size_t table = 0xC3E2, longest = 256, store_count = 16;
    constexpr std::uint8_t end_of_run = 0xFF;
    if (game_image.size() < table + longest || game_image[table] != 1)
    {
        return {};
    }
    std::vector<std::vector<std::uint8_t>> stores(1);
    for (std::size_t at = table; at < table + longest && stores.size() <= store_count; ++at)
    {
        if (game_image[at] == end_of_run)
        {
            stores.emplace_back();
            continue;
        }
        stores.back().push_back(game_image[at]);
    }
    stores.pop_back();
    return stores.size() == store_count ? stores : std::vector<std::vector<std::uint8_t>>{};
}

// Pools of Darkness's clerics in Manshoon's tower ask how many times the
// party has entered Zhentil Keep (ECL1:49) and add 2 to the answer's place
// (0 for "1") before comparing it with the count, so no true answer passes:
// the script adds 1, as "1", "2" and "MANY" (3) mean (ORIGINAL-RULES.md, Bugs).
void fix_darkness_scripts(por::PhlanResources &town)
{
    constexpr unsigned clerics_script = 49;
    constexpr std::uint16_t answer_to_count = 0x816A;
    const auto found = town.programs.find(clerics_script);
    if (found != town.programs.end())
    {
        const auto add = found->second->instruction(answer_to_count);
        constexpr std::uint16_t places_over = 2;
        if (por::ecl_opcode(add.opcode, GoldBoxGame::pools_of_darkness).name == "ADD" &&
            add.operands.at(0).value == places_over)
        {
            found->second = std::make_shared<const por::EclProgram>(
                found->second->with_operand_overrides({{answer_to_count, 0, 1}}));
        }
    }

    // The palace's wandering selector remembers eight groups in A9h. Once
    // all are used it mistakenly clears the index (9Eh), then rejects every
    // group forever. Clear the used mask instead, starting another cycle.
    constexpr std::uint16_t used_groups = 0xA9, group_index = 0x9E;
    constexpr std::uint16_t all_used = 0x8B6B, reset_groups = 0x8B72;
    const auto palace = town.programs.find(65);
    if (palace == town.programs.end())
    {
        return;
    }
    const auto compare = palace->second->instruction(all_used);
    const auto reset = palace->second->instruction(reset_groups);
    if (por::ecl_opcode(compare.opcode, GoldBoxGame::pools_of_darkness).name != "COMPARE" ||
        compare.operands.size() != 2 || compare.operands[0].tag != 1 ||
        compare.operands[0].value != used_groups || compare.operands[1].tag != 0 ||
        compare.operands[1].value != 255 ||
        por::ecl_opcode(reset.opcode, GoldBoxGame::pools_of_darkness).name != "SAVE" ||
        reset.operands.size() != 2 || reset.operands[0].tag != 0 || reset.operands[0].value != 0 ||
        reset.operands[1].tag != 1 || reset.operands[1].value != group_index)
    {
        return;
    }
    palace->second = std::make_shared<const por::EclProgram>(
        palace->second->with_operand_overrides({{reset_groups, 1, used_groups}}));
}

// Secret's mine level 2 (ECL2:49) tests two trapped chests' flags with an AND
// whose result goes back into the flag cell itself, 4C72h at 8869h and 4C73h
// at 88B1h, so walking into either room wipes the cell's other flags and the
// level's loot and staff pieces can be taken again. Every other such test
// writes the scratch cell 7F79h: these do too (ORIGINAL-RULES.md, Bugs).
void fix_secret_scripts(por::PhlanResources &town)
{
    constexpr unsigned mine_level_two = 49, mine_bank = 2;
    constexpr std::uint8_t result_operand = 2;
    constexpr std::uint16_t scratch = 0x7F79;

    struct WipedFlags
    {
        std::uint16_t address, mask, cell;
    };

    static constexpr std::array<WipedFlags, 2> tests{
        {{0x8869, 0x80, 0x4C72}, {0x88B1, 0x01, 0x4C73}}};
    const auto program = town.programs.find(mine_level_two);
    const auto bank = town.script_banks.find(mine_level_two);
    if (program == town.programs.end() || bank == town.script_banks.end() ||
        bank->second != mine_bank)
    {
        return;
    }
    std::vector<por::EclOperandOverride> fixes;
    for (const auto &test : tests)
    {
        const auto instruction = program->second->instruction(test.address);
        const auto &operands = instruction.operands;
        if (por::ecl_opcode(instruction.opcode, GoldBoxGame::secret_of_the_silver_blades).name ==
                "AND" &&
            operands.size() == 3 && operands[0].tag == 0 && operands[0].value == test.mask &&
            operands[1].tag == 1 && operands[1].value == test.cell && operands[2].tag == 1 &&
            operands[2].value == test.cell)
        {
            fixes.push_back({test.address, result_operand, scratch});
        }
    }
    program->second =
        std::make_shared<const por::EclProgram>(program->second->with_operand_overrides(fixes));
}

// Secret of the Silver Blades' mines and the Temple of Tyr below them
// (ECL2:49 to 52) are safe while the soul's cell (4CD9h) is 1, and the
// mayor's thanks set it to 255, so they turn dangerous again. Each of their
// checks reads OpenGoldBox's own cell in its place, which the session sets
// as the Options screen's Secret's mines say (show_mines_safety).
void point_secret_mines_at_their_safety(por::PhlanResources &town)
{
    struct SafetyCheck
    {
        unsigned script{};
        std::uint16_t address{};
    };

    static constexpr std::array<SafetyCheck, 10> checks{{{49, 0x8055},
                                                         {49, 0x8260},
                                                         {50, 0x8055},
                                                         {50, 0x8264},
                                                         {51, 0x833F},
                                                         {51, 0x85AF},
                                                         {51, 0x8628},
                                                         {52, 0x8282},
                                                         {52, 0x9473},
                                                         {52, 0x9AD0}}};
    for (const auto &check : checks)
    {
        const auto found = town.programs.find(check.script);
        if (found == town.programs.end())
        {
            continue;
        }
        const auto compare = found->second->instruction(check.address);
        if (por::ecl_opcode(compare.opcode, GoldBoxGame::secret_of_the_silver_blades).name !=
                "COMPARE" ||
            compare.operands.size() != 2 || compare.operands[0].tag != 0 ||
            compare.operands[0].value != 1 || compare.operands[1].tag != 1 ||
            compare.operands[1].value != por::secret_soul_cell.location)
        {
            continue;
        }
        found->second =
            std::make_shared<const por::EclProgram>(found->second->with_operand_overrides(
                {{check.address, 1, por::secret_mines_safe.location}}));
    }
}

// Gateway's script of `script`, when the player's game loads it from `disk`.
std::shared_ptr<const por::EclProgram> *gateway_script(por::PhlanResources &town, unsigned script,
                                                       unsigned disk)
{
    const auto program = town.programs.find(script);
    const auto bank = town.script_banks.find(script);
    if (program == town.programs.end() || bank == town.script_banks.end() || bank->second != disk)
    {
        return nullptr;
    }
    return &program->second;
}

// An operand a script command is expected to hold. An aggregate, so constants
// such as {1, roll} initialise it without the narrowing a std::pair's
// converting constructor makes MSVC report.
struct ExpectedOperand
{
    std::uint8_t tag;
    std::uint16_t value;
};

// Whether `instruction` is the command `name` with these operands' tags and values.
bool gateway_command_is(const por::EclInstruction &instruction, std::string_view name,
                        std::initializer_list<ExpectedOperand> operands)
{
    if (por::ecl_opcode(instruction.opcode, GoldBoxGame::gateway_to_the_savage_frontier).name !=
            name ||
        instruction.operands.size() != operands.size())
    {
        return false;
    }
    return std::ranges::equal(instruction.operands, operands,
                              [](const por::EclOperand &held, const ExpectedOperand &expected)
                              {
                                  return held.tag == expected.tag && held.value == expected.value;
                              });
}

// Ascore's trapped chest (ECL6:20) springs its trap on a roll of 0 to 100 at
// or under the disarming member's Open Locks (7CA6h), so the better the
// thief the likelier the trap. The comparison is turned round: the trap
// springs when the roll is at or above the skill (the user, 2026-12-02).
void mend_ascore_chest_trap(por::PhlanResources &town)
{
    constexpr std::uint16_t compared = 0x86B4, roll = 0x7F7F, open_locks = 0x7CA6;
    auto *const program = gateway_script(town, 20, 6);
    if (!program || !gateway_command_is((*program)->instruction(compared), "COMPARE",
                                        {{1, roll}, {1, open_locks}}))
    {
        return;
    }
    *program = std::make_shared<const por::EclProgram>(
        (*program)->with_operand_overrides({{compared, 0, open_locks}, {compared, 1, roll}}));
}

// Loudwater (ECL3:15) counts Vaalgamon's main force as 27 less the guards
// (4C3Eh) and patrols (4C3Fh) the party has beaten, and its manticores as 5
// less the patrols. Six patrols take both below 0, which wraps to a byte's
// 252 and 255, and his fight then holds some 55 manticores. Each count stops
// at 0 (the user, 2026-12-02).
void stop_loudwater_counts_at_zero(por::PhlanResources &town)
{
    constexpr std::uint16_t force_left = 0x9C57, manticores_left = 0x97D8,
                            manticores_after_flight = 0x998E;
    constexpr std::uint16_t scratch = 0x7F79, patrols_beaten = 0x4C3F;
    auto *const program = gateway_script(town, 15, 3);
    if (!program || !gateway_command_is((*program)->instruction(force_left), "SUBTRACT",
                                        {{1, scratch}, {0, 27}, {1, scratch}}))
    {
        return;
    }
    std::vector<std::uint16_t> floored{force_left};
    for (const auto address : {manticores_left, manticores_after_flight})
    {
        if (gateway_command_is((*program)->instruction(address), "SUBTRACT",
                               {{1, patrols_beaten}, {0, 5}, {1, scratch}}))
        {
            floored.push_back(address);
        }
    }
    *program = std::make_shared<const por::EclProgram>(
        (*program)->with_floored_subtractions(std::move(floored)));
}

// Purple Rocks' rest (ECL4:12 84FBh) shows "SCRAG ATTACK!" and loads the
// scrags (monster 69), then jumps past any COMBAT. It jumps to the COMBAT of
// the village's other scrag attack (8593h) instead, which goes on where the
// original went (the user, 2026-12-02).
void add_purple_rocks_scrag_fight(por::PhlanResources &town)
{
    constexpr std::uint16_t skip_fight = 0x852E, scrag_fight = 0x8593, after_fight = 0x85DA;
    auto *const program = gateway_script(town, 12, 4);
    if (!program ||
        !gateway_command_is((*program)->instruction(skip_fight), "GOTO", {{1, after_fight}}))
    {
        return;
    }
    const auto fight = (*program)->instruction(scrag_fight);
    if (!gateway_command_is(fight, "COMBAT", {}) ||
        !gateway_command_is((*program)->instruction(fight.next), "GOTO", {{1, after_fight}}))
    {
        return;
    }
    *program = std::make_shared<const por::EclProgram>(
        (*program)->with_operand_overrides({{skip_fight, 0, scrag_fight}}));
}

// The bytes of a Gateway item record (decode_items).
namespace gateway_item_byte
{
constexpr std::size_t type = 46, middle_word = 48, magic_bonus = 50, weight = 55, stack = 57,
                      value = 58;
} // namespace gateway_item_byte

using ItemBytes = std::array<std::uint8_t, 63>;

void write_item_word(ItemBytes &raw, std::size_t at, std::uint16_t value)
{
    raw[at] = static_cast<std::uint8_t>(value & 0xFF);
    raw[at + 1] = static_cast<std::uint8_t>(value >> 8);
}

// Bracers giving AC 4 have a bonus of 6, as the Kraken mage's Bracers AC 4.
void give_bracers_armor_class_four(ItemBytes &raw)
{
    raw[gateway_item_byte::magic_bonus] = 6;
}

// A stack of arrows +1 made one launcher +1 of `type`, named by the word of
// its type (the item words name the weapons by their type's number), of the
// plain launcher's weight and worth the game's +1 Composite Long Bow's 1000.
void make_arrows_a_launcher(ItemBytes &raw, std::uint8_t type, std::uint16_t weight)
{
    constexpr std::uint16_t plus_one_bow_value = 1000;
    raw[gateway_item_byte::type] = type;
    raw[gateway_item_byte::middle_word] = type;
    raw[gateway_item_byte::stack] = 0;
    write_item_word(raw, gateway_item_byte::weight, weight);
    write_item_word(raw, gateway_item_byte::value, plus_one_bow_value);
}

// The items of Gateway's TREASURE lists the user changed (docs/PROJECT-REFERENCE.md,
// 2026-12-02), in the lists of ITEMn.DAX that `resources` loaded, each
// checked against the player's record: Ascore's Zhentarim magic-user's AC 4
// Bracers (ITEM6 list 33) give AC 4, and the Garden Society man's gift in
// Neverwinter (ITEM3 list 16) and the tribute in Luskan's fortress (ITEM4
// list 22), 20 arrows +1 each, which OpenGoldBox's lack of ammunition took
// away, are a Long Bow +1 and a Light Crossbow +1.
void mend_gateway_items(const por::detail::AreaFiles &files, por::PhlanResources &resources)
{
    constexpr std::uint8_t arrow = 73, bracers = 77, long_bow = 43, light_crossbow = 46;
    constexpr std::uint16_t long_bow_weight = 100, light_crossbow_weight = 50;
    const auto mend =
        [&](unsigned disk, unsigned list, std::uint8_t type, int bonus, const auto &change)
    {
        const auto items = resources.treasure.find(list);
        if (resources.bank != disk || items == resources.treasure.end())
        {
            return;
        }
        for (auto &item : items->second)
        {
            if (item.stored.type != type || item.stored.magic_bonus != bonus)
            {
                continue;
            }
            auto raw = item.stored.raw;
            change(raw);
            auto mended = files.equipment_list(raw, "ITEM" + std::to_string(disk) + ".DAX").front();
            mended.index = item.index;
            item = std::move(mended);
            return;
        }
    };
    mend(6, 33, bracers, 4, give_bracers_armor_class_four);
    mend(3, 16, arrow, 1,
         [](ItemBytes &raw)
         {
             make_arrows_a_launcher(raw, long_bow, long_bow_weight);
         });
    mend(4, 22, arrow, 1,
         [](ItemBytes &raw)
         {
             make_arrows_a_launcher(raw, light_crossbow, light_crossbow_weight);
         });
}

// The departures from Gateway's scripts the user decided (docs/PROJECT-REFERENCE.md),
// each checked against the player's script. The records' bytes stay the
// original's, so a save holds none of them.
void mend_gateway_scripts(por::PhlanResources &town)
{
    mend_ascore_chest_trap(town);
    stop_loudwater_counts_at_zero(town);
    add_purple_rocks_scrag_fight(town);
}

// The whole map of each of Treasures' map items (special byte 10h), its effect
// byte the GEO record: a square is the automap's symbol of its walls, 1 north,
// 2 east, 4 south and 8 west (viewchar.pas, ShowItemMap).
void add_treasures_item_maps(const por::detail::AreaFiles &files, const VgaPicture &symbols,
                             const VgaColorTable &colors, por::PhlanResources &root)
{
    constexpr int shows_map = 0x10;
    constexpr unsigned wall_symbols = 16;
    std::vector<Image> squares;
    for (unsigned walls = 0; walls < wall_symbols; ++walls)
    {
        squares.push_back(vga_rgba(symbols.frames.at(walls), colors));
    }
    for (const auto &definition : root.item_definitions)
    {
        const auto &codes = definition.second.stored.effect_codes;
        if (codes[2] != shows_map || root.item_maps.contains(codes[1]))
        {
            continue;
        }
        const auto map = por::decode_geo_map(files.record("GEO1.DAX", codes[1]));
        if (!map)
        {
            throw EclError("Invalid item map " + std::to_string(codes[1]));
        }
        const unsigned size = squares.front().width;
        Image picture;
        picture.width = static_cast<std::uint16_t>(map->width * size);
        picture.height = static_cast<std::uint16_t>(map->height * size);
        picture.rgba = std::vector<std::uint8_t>(std::size_t{4} * picture.width * picture.height);
        for (unsigned y = 0; y < map->height; ++y)
        {
            for (unsigned x = 0; x < map->width; ++x)
            {
                const auto &walls = map->at(x, y).walls;
                std::size_t symbol = 0;
                for (std::size_t side = 0; side < walls.size(); ++side)
                {
                    symbol |= walls[side] != 0 ? std::size_t{1} << side : 0U;
                }
                por::detail::draw_over(picture, squares[symbol], x * size, y * size);
            }
        }
        root.item_maps.emplace(codes[1], std::move(picture));
    }
}

// Treasures' overland (docs/PROJECT-REFERENCE.md, The overland): each map's
// picture (OVER 51 to 57) in the colors of each record that only sets colors
// (1 to 4), which the cell 42h picks, and the party's arrow on it (the
// automap's symbols 16 to 19, north first).
void add_treasures_overland(const por::detail::AreaFiles &files, por::PhlanResources &root)
{
    std::map<unsigned, VgaPicture> pictures;
    for (const auto &record : files.archive("OVER.DAX").records)
    {
        auto picture = decode_vga_picture(record.bytes);
        if (!picture)
        {
            throw EclError("Invalid overland picture " + std::to_string(record.id));
        }
        pictures.emplace(record.id, std::move(*picture));
    }
    const auto colors_only = [](const VgaPicture &picture)
    {
        return picture.frames.empty() || picture.frames.front().width == 0;
    };
    for (const auto &[record, picture] : pictures)
    {
        if (colors_only(picture))
        {
            root.overland_colors.emplace(record, vga_color_table(picture.palette));
        }
        else
        {
            root.overland_pictures.emplace(record, por::PhlanResources::OverlandPicture{
                                                       picture.frames.front(), picture.cycle});
        }
    }
    constexpr unsigned automap_symbols = 202, first_arrow = 16;
    constexpr std::uint8_t see_through = 13;
    const auto symbols = decode_vga_picture(files.record("8X8D0.DAX", automap_symbols));
    if (!symbols || symbols->frames.size() < first_arrow + root.overland_arrows.size())
    {
        throw EclError("8X8D0.DAX has no party arrows");
    }
    const auto symbol_colors = vga_color_table(symbols->palette);
    for (std::size_t facing = 0; facing < root.overland_arrows.size(); ++facing)
    {
        root.overland_arrows[facing] =
            vga_rgba(symbols->frames[first_arrow + facing], symbol_colors, see_through);
    }
    add_treasures_item_maps(files, *symbols, symbol_colors, root);
    for (const auto &record : files.archive("LUCK.DAX").records)
    {
        if (auto text = treasures::decode_luck_text(record.bytes))
        {
            root.luck_texts.emplace(record.id, std::move(*text));
        }
    }
    // Its pictures, PIC1's before PIC1A's, and the records that only set
    // colors among them.
    for (const auto *name : {"PIC1.DAX", "PIC1A.DAX"})
    {
        for (const auto &record : files.archive(name).records)
        {
            if (const auto picture = decode_vga_picture(record.bytes);
                picture && colors_only(*picture))
            {
                root.picture_colors.emplace(record.id, picture->palette);
            }
            else if (auto animation = decode_vga_animation(record.bytes))
            {
                root.pic_records.emplace(record.id, std::move(*animation));
            }
        }
    }
}

// Every set of symbols in the files a disk's LOAD PIECES reads, the file
// without a disk number first, as the original looks there first.
void add_symbol_sets(const por::detail::AreaFiles &files, unsigned disk, por::PhlanResources &root)
{
    for (const auto &name : files.disk_archives("8X8D", disk))
    {
        if (!files.has_archive(name))
        {
            continue;
        }
        for (const auto &record : files.archive(name).records)
        {
            auto tiles = por::decode_wall_tiles(record.bytes);
            if (!tiles)
            {
                throw EclError("Invalid symbol set " + std::to_string(record.id) + " in " + name);
            }
            root.symbol_sets.emplace(record.id, std::move(*tiles));
        }
    }
    auto marks = por::decode_wall_tiles(files.record("8X8D1.DAX", por::gateway_marks));
    if (!marks)
    {
        throw EclError("Invalid symbol set " + std::to_string(por::gateway_marks) +
                       " in 8X8D1.DAX");
    }
    root.symbol_sets.emplace(por::gateway_marks, std::move(*marks));
}

// The Buck Rogers games' creatures, item templates and item types
// (docs/PROJECT-REFERENCE.md, "The census"): each MON0CHA record with the items
// of MON0ITM's record of its number, as LOAD MONSTER copies them
// (eclmenu.pas InitCreature), and the ITEMS rows its items name.
void add_buck_rogers_tables(const por::detail::AreaFiles &files, por::PhlanResources &root)
{
    const auto types = buck_rogers::decode_item_types(
        por::detail::read_archive(por::detail::resolve_archive(files.directory(), "ITEMS")));
    const auto templates = buck_rogers::decode_item_templates(files.record("ITEM0.DAX", 1));
    if (!types || !templates)
    {
        throw EclError("Invalid Buck Rogers ITEMS or ITEM0.DAX");
    }
    root.buck_rogers_item_types = *types;
    root.buck_rogers_templates = *templates;
    // The Maelstrom Rider (saveload.pas LoadShipData, its record 40 + 10).
    root.buck_rogers_party_ship = files.record("SHIPS.DAX", 50);
    if (!buck_rogers::decode_ship(root.buck_rogers_party_ship))
    {
        throw EclError("Invalid party ship in SHIPS.DAX");
    }
    // The solar map's backdrop and tiles (orbitmap.pas EnterOrbitMap,
    // LoadOrbitPictures), the tiles drawn through the key color.
    constexpr std::uint8_t tile_key_color = 13;
    const auto backdrop = decode_vga_picture(files.record("SHIPS.DAX", 128));
    const auto solar_tiles = decode_vga_picture(files.record("8X8D0.DAX", 1));
    if (!backdrop || backdrop->frames.size() != 1 || !solar_tiles)
    {
        throw EclError("Invalid solar map in SHIPS.DAX or 8X8D0.DAX");
    }
    root.solar_map_backdrop =
        vga_rgba(backdrop->frames.front(), vga_color_table(backdrop->palette));
    const auto tile_colors = vga_color_table(solar_tiles->palette);
    for (const auto &tile : solar_tiles->frames)
    {
        root.solar_map_tiles.push_back(vga_rgba(tile, tile_colors, tile_key_color));
    }
    root.buck_rogers_ship_fight_files = std::make_shared<const por::ShipFightFiles>(
        por::read_ship_fight_files(files.archive("SHIPS.DAX")));
    root.buck_rogers_team_icons =
        por::detail::read_archive(por::detail::resolve_archive(files.directory(), "CHARS.DAX"));
    for (unsigned disk = 1; disk <= 6; ++disk)
    {
        const auto name = files.disk_archive("CPIC", disk);
        if (files.has_archive(name))
        {
            root.buck_rogers_icons.emplace(
                disk,
                por::detail::read_archive(por::detail::resolve_archive(files.directory(), name)));
        }
    }
    // Each tile set is a picture of 24 by 24 tiles, record 1 (combatst.pas
    // LoadCombatTileSet).
    for (const auto *name : {"HITEK.DAX", "LOTEK.DAX", "MARSCOM.DAX", "VENUSCOM.DAX"})
    {
        const auto picture = decode_vga_picture(files.record(name, 1));
        if (!picture)
        {
            throw EclError(std::string("Invalid combat tile set ") + name);
        }
        const auto colors = vga_color_table(picture->palette);
        auto &tiles = root.buck_rogers_tile_sets[name];
        for (const auto &frame : picture->frames)
        {
            tiles.push_back(vga_rgba(frame, colors));
        }
    }
    const auto &item_lists = files.archive("MON0ITM.DAX").records;
    const auto &effect_lists = files.archive("MON0SPC.DAX").records;
    for (const auto &record : files.archive("MON0CHA.DAX").records)
    {
        auto creature = buck_rogers::decode_creature(record.bytes);
        if (!creature)
        {
            throw EclError("Invalid creature " + std::to_string(record.id) + " in MON0CHA.DAX");
        }
        por::PhlanResources::BuckRogersCreature ground{std::move(*creature), {}};
        const auto items = std::ranges::find(item_lists, record.id, &DaxRecord::id);
        if (items != item_lists.end() && !items->bytes.empty())
        {
            auto decoded = buck_rogers::decode_items(items->bytes);
            if (!decoded)
            {
                throw EclError("Invalid items " + std::to_string(record.id) + " in MON0ITM.DAX");
            }
            ground.items = std::move(*decoded);
        }
        const auto effects = std::ranges::find(effect_lists, record.id, &DaxRecord::id);
        if (effects != effect_lists.end())
        {
            auto decoded = original::decode_ground_effects(effects->bytes);
            if (!decoded)
            {
                throw EclError("Invalid effects " + std::to_string(record.id) + " in MON0SPC.DAX");
            }
            ground.effects = std::move(*decoded);
        }
        root.buck_rogers_creatures.emplace(record.id, std::move(ground));
    }
}

por::RolfTourSession load_later_campaign(const std::filesystem::path &folder, GoldBoxGame game)
{
    const auto &campaign = traits(game).later_campaign.value();
    const auto catalog = por::EclCatalog::load(folder, game);
    const auto disk = std::to_string(campaign.opening_disk);
    const auto opening =
        catalog.find({"ECL" + disk + ".DAX", static_cast<std::uint8_t>(campaign.opening_script)});
    if (!opening)
    {
        throw EclError(std::string(game_title(game)) + " needs ECL" + disk + ".DAX record " +
                       std::to_string(campaign.opening_script));
    }
    // The Buck Rogers games' ITEMS is their own (add_buck_rogers_tables).
    const bool buck_rogers = is_buck_rogers(game);
    const auto templates =
        buck_rogers
            ? std::optional<std::vector<por::ItemTemplate>>{std::vector<por::ItemTemplate>{}}
            : por::decode_item_templates(por::detail::read_archive(por::detail::resolve_archive(
                                             folder, item_types_file(game))),
                                         game);
    if (!templates)
    {
        throw EclError("Invalid item templates");
    }
    // The program holding the item words and the game's tables: START.EXE, or
    // the later games' GAME.EXE.
    const bool treasures = game == GoldBoxGame::treasures_of_the_savage_frontier;
    const auto program = item_words_program(game);
    const auto program_image = por::unpack_sound_executable(
        por::detail::read_archive(por::detail::resolve_archive(folder, program)));
    auto words = por::decode_item_words(program_image, game);
    if (!words)
    {
        throw EclError(std::string(program) + " has no item name table");
    }
    const auto item_words = *words;
    const por::detail::AreaFiles files(folder, *templates, std::move(*words), game);
    const auto maps = por::MapCatalog::load(folder);
    const auto creatures = buck_rogers ? std::shared_ptr<const por::CreatureCatalog>{}
                                       : std::make_shared<const por::CreatureCatalog>(
                                             por::CreatureCatalog::load(folder, game));
    // Every creature record of a disk, which its scripts' LOAD MONSTER and ADD
    // NPC name by number; these games fight them as their records (the
    // original rules), with no conversions. Secret's one file serves them all.
    const auto creature_disks = game_disks(game).monsters;
    const auto disk_creatures = [&creatures, &creature_disks](unsigned disk)
    {
        const auto bank = creature_disks.size() == 1 ? creature_disks.front() : disk;
        std::map<unsigned, por::Creature> found;
        if (!creatures)
        {
            return found;
        }
        for (const auto &[id, creature] : creatures->all())
        {
            if (id.bank == bank)
            {
                found.emplace(id.record, creature);
            }
        }
        return found;
    };
    // The root plays the scripts out of any map (Curse's wilderness, Secret's
    // opening), with their disk's creatures, encounter sprites, combat icons
    // and treasure.
    auto root = std::make_shared<por::PhlanResources>();
    const auto root_disk = std::to_string(campaign.root_disk);
    root->creatures = creatures;
    root->item_templates = *templates;
    root->item_words = item_words;
    root->bank = campaign.root_disk;
    root->opening_script = campaign.opening_script;
    root->encounter_creatures = disk_creatures(campaign.root_disk);
    root->map = por::GeoMap{};
    // Pools of Darkness's TREASURE and STORE name ITEM0's definitions: it has
    // no lists.
    if (vga_engine(game) || game == GoldBoxGame::death_knights_of_krynn)
    {
        constexpr auto definitions = "ITEM0.DAX";
        root->item_definitions =
            files.item_definitions(definitions, files.archive(definitions).records.at(0).id);
        root->stores = game == GoldBoxGame::death_knights_of_krynn
                           ? death_knights::decode_stores(program_image)
                                 .value_or(std::vector<std::vector<std::uint8_t>>{})
                       : treasures ? treasures_stores(program_image)
                                   : darkness_stores(program_image);
        if (root->stores.empty())
        {
            throw EclError(std::string(game_title(game)) + "'s GAME.EXE has no store lists");
        }
        if (vga_engine(game))
        {
            root->area_map_marker = por::detail::load_darkness_area_map_marker(files);
        }
    }
    else if (buck_rogers)
    {
        add_buck_rogers_tables(files, *root);
        root->buck_rogers_item_words = item_words;
    }
    else
    {
        root->treasure = files.item_lists("ITEM" + root_disk + ".DAX");
    }
    // Gateway has no sprite files.
    if (game != GoldBoxGame::gateway_to_the_savage_frontier)
    {
        root->sprite_archive = por::detail::read_archive(
            por::detail::resolve_archive(folder, files.disk_archive("SPRIT", campaign.root_disk)));
    }
    root->combat_archive = por::detail::read_archive(
        por::detail::resolve_archive(folder, files.disk_archive("CPIC", campaign.root_disk)));
    if (game == GoldBoxGame::curse_of_the_azure_bonds ||
        game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        root->closing_story = read_ending(
            por::detail::read_archive(por::detail::resolve_archive(folder, "GAME.OVR")),
            game == GoldBoxGame::curse_of_the_azure_bonds ? curse_ending : gateway_ending);
    }
    if (campaign.wilderness)
    {
        add_curse_wilderness(folder, program_image, *root);
    }
    if (game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        add_gateway_wilderness(folder, program_image, *root);
        mend_gateway_items(files, *root);
    }
    if (treasures)
    {
        add_treasures_wilderness(files, program_image, *root);
    }
    if (game == GoldBoxGame::champions_of_krynn || game == GoldBoxGame::death_knights_of_krynn)
    {
        root->gateway_wilderness = game == GoldBoxGame::death_knights_of_krynn
                                       ? por::death_knights_wilderness(program_image)
                                       : por::champions_wilderness(program_image);
        if (!root->gateway_wilderness)
        {
            throw EclError(std::string(game_title(game)) + " START.EXE has no wilderness tables");
        }
        add_wilderness_art(folder, *root, game);
        const bool death_knights = game == GoldBoxGame::death_knights_of_krynn;
        const auto *const marker_file = death_knights ? "8X8D1.DAX" : "CURSOR.DAX";
        auto marker = decode_ega_picture(files.record(marker_file, death_knights ? 204 : 1));
        if (!marker)
        {
            throw EclError(std::string(game_title(game)) + " " + marker_file +
                           " has no party marker");
        }

        auto rgba = marker.image.rgba.bytes();

        for (std::size_t at = 0; at < rgba.size(); at += 4)
        {
            const bool background =
                death_knights ? rgba[at] == 255 && rgba[at + 1] == 85 && rgba[at + 2] == 255
                              : rgba[at] == 0 && rgba[at + 1] == 0 && rgba[at + 2] == 0;
            if (background)
            {
                rgba[at + 3] = 0;
            }
        }

        marker.image.rgba = std::move(rgba);
        root->area_map_marker = std::move(marker.image);
        if (death_knights)
        {
            const auto sprites =
                por::detail::read_archive(por::detail::resolve_archive(folder, "SPRIT4.DAX"));
            for (const unsigned id : {2U, 64U, 66U, 70U})
            {
                std::array<Image, 3> frames;
                for (unsigned distance = 0; distance < frames.size(); ++distance)
                {
                    auto image = decode_ega_sprite(sprites, static_cast<std::uint8_t>(id),
                                                   static_cast<std::uint8_t>(distance));
                    if (!image && distance > 0)
                    {
                        frames[distance] = frames[distance - 1];
                    }
                    else if (image)
                    {
                        frames[distance] = std::move(image.image);
                    }
                    else
                    {
                        throw EclError("Invalid Death Knights shared sprite " + std::to_string(id));
                    }
                }
                root->shared_sprites.emplace(id, std::move(frames));
            }
        }
    }
    if (treasures)
    {
        add_treasures_overland(files, *root);
    }
    const auto loads = script_loads(catalog, game);
    for (const auto &[id, script_program] : catalog.all())
    {
        root->programs.emplace(id.record, script_program);
        root->script_banks.emplace(id.record, loads.at(id.record).disk);
    }
    if (game == GoldBoxGame::pools_of_darkness)
    {
        fix_darkness_scripts(*root);
    }
    if (game == GoldBoxGame::secret_of_the_silver_blades)
    {
        fix_secret_scripts(*root);
        point_secret_mines_at_their_safety(*root);
    }
    if (game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        mend_gateway_scripts(*root);
    }
    for (const auto &[script, load] : loads)
    {
        // Gateway's overland script (21) loads symbol sets of its disk alone
        // for the overland's map (view3d.pas LoadWallSet outside a dungeon).
        if (game == GoldBoxGame::gateway_to_the_savage_frontier && load.maps_by_cell)
        {
            add_symbol_sets(files, load.disk, *root);
        }
        for (const auto &walls : load.walls)
        {
            const auto key = std::make_pair(load.disk, walls);
            if (!root->wall_sets.contains(key))
            {
                root->wall_sets.emplace(
                    key,
                    vga_art(game)
                        ? por::detail::load_vga_wall_art(files, walls, buck_rogers ? load.disk : 1)
                        : por::detail::load_wall_art(files, load.disk, walls, {}).get());
            }
        }
    }
    // Every disk's pictures and animations, for every map; Gateway's files
    // without a disk number come first, as its original looks there first.
    std::vector<std::string> picture_files;
    if (game == GoldBoxGame::gateway_to_the_savage_frontier)
    {
        picture_files = {"PIC.DAX", "BIGPIC.DAX"};
    }
    if (game == GoldBoxGame::death_knights_of_krynn)
    {
        // Native Portrait.LoadAnimation explicitly routes Maya (96) here;
        // PIC2 contains another record with that number.
        picture_files.emplace_back("PIC5.DAX");
    }
    const unsigned last_picture_disk = traits(game).picture_disks;
    for (unsigned picture_disk = 1; picture_disk <= last_picture_disk; ++picture_disk)
    {
        for (const auto *family : {"PIC", "BIGPIC"})
        {
            picture_files.push_back(family + std::to_string(picture_disk) + ".DAX");
        }
    }
    // Treasures looks for a picture in PIC1, then PIC1A.
    if (treasures)
    {
        picture_files.emplace_back("PIC1A.DAX");
    }
    std::map<unsigned, Image> pictures;
    std::map<unsigned, std::vector<AnimationFrame>> animations;
    for (const auto &name : picture_files)
    {
        if (!std::filesystem::exists(folder / name))
        {
            continue;
        }
        files.pictures(name, pictures);
        files.animations(name, animations);
    }
    const bool vga_dungeon = game == GoldBoxGame::pools_of_darkness || treasures;
    const bool ega_dungeon = !vga_dungeon && !is_buck_rogers(game);
    const auto ega_art = ega_dungeon ? ega_dungeon_art(folder, game) : std::vector<Image>{};
    if (vga_dungeon)
    {
        root->dungeon_tile_sets = vga_dungeon_tile_sets(files);
    }
    // Each map once, held by the scripts that load it; its walls until a
    // script's LOAD PIECES replaces them are the first such script's.
    for (const auto &[map_id, map] : maps.all())
    {
        const auto map_disk = static_cast<unsigned>(std::stoul(map_id.archive.substr(3)));
        std::vector<unsigned> scripts;
        std::array<unsigned, 3> walls{por::detail::no_wall_bank, por::detail::no_wall_bank,
                                      por::detail::no_wall_bank};
        for (const auto &[script, load] : loads)
        {
            if (load.disk == map_disk &&
                std::find(load.maps.begin(), load.maps.end(), map_id.record) != load.maps.end())
            {
                if (scripts.empty() && !load.walls.empty())
                {
                    walls = load.walls.front();
                }
                scripts.push_back(script);
            }
        }
        // A map no script names is one a script of its disk loads by a cell
        // (Gateway's overland maps 21 to 26); its walls are the ones that
        // script's LOAD PIECES names as it runs.
        if (scripts.empty())
        {
            for (const auto &[script, load] : loads)
            {
                if (load.disk == map_disk && load.maps_by_cell)
                {
                    scripts.push_back(script);
                }
            }
        }
        if (scripts.empty())
        {
            continue;
        }
        // Curse's lower Pit uses NEW ECL 18 without LOAD FILES: it retains
        // script 17's geometry and walls (ECL3:17 8DC9h, ECL3:18 8039h).
        // Record the shared map so an ordinary lower-floor save can reload.
        if (game == GoldBoxGame::curse_of_the_azure_bonds && map_disk == 3 && map_id.record == 17)
        {
            scripts.push_back(18);
        }
        // Olive's NEW ECL 33 enters the Shrine without LOAD FILES as well;
        // LOAD PIECES changes its walls but retains Zhentil Keep's map 32.
        if (game == GoldBoxGame::curse_of_the_azure_bonds && map_disk == 4 && map_id.record == 32)
        {
            scripts.push_back(33);
        }
        // Secret's wheel lift loads map 48, then enters scripts 49/50
        // without LOAD FILES (ECL2:48 819Ah/81A8h, 826Eh).
        if (game == GoldBoxGame::secret_of_the_silver_blades && map_disk == 2 &&
            map_id.record == 48)
        {
            scripts.push_back(49);
            scripts.push_back(50);
        }
        // The derelict's upper decks keep map 32: ECL2:32's ladder
        // (8E7Eh) enters script 33, which has no LOAD FILES of its own.
        if (game == GoldBoxGame::countdown_to_doomsday && map_disk == 2 && map_id.record == 32)
        {
            scripts.push_back(33);
        }
        // The Losangelorg warren's staircase enters script 37 without
        // LOAD FILES (ECL1:33 820Ah/8297h); it keeps map 33 and its walls.
        if (game == GoldBoxGame::matrix_cubed && map_disk == 1 && map_id.record == 33)
        {
            scripts.push_back(37);
        }
        // The ruined museum's upper floor also keeps its previous
        // map (ECL1:34 836Fh enters 36, whose initialization has no load).
        if (game == GoldBoxGame::matrix_cubed && map_disk == 1 && map_id.record == 34)
        {
            scripts.push_back(36);
        }
        // PURGE's elevator enters its upper controller without LOAD FILES
        // (ECL1:81 87ADh); ECL1:84 keeps the loaded headquarters map 81.
        if (game == GoldBoxGame::matrix_cubed && map_disk == 1 && map_id.record == 81)
        {
            scripts.push_back(84);
        }
        // The living ship's north passage enters its bridge controller
        // (ECL1:97 8302h); ECL1:98 has no LOAD FILES and retains map 97.
        if (game == GoldBoxGame::matrix_cubed && map_disk == 1 && map_id.record == 97)
        {
            scripts.push_back(98);
        }
        // Kernen's gate enters Myrtani's stronghold without LOAD FILES
        // (ECL3:97 81C0h); script 98 retains Kernen's map and wall banks.
        if (game == GoldBoxGame::champions_of_krynn && map_disk == 3 && map_id.record == 97)
        {
            scripts.push_back(98);
        }
        const por::detail::AreaSource area{scripts.front(), map_disk, {}};
        const por::detail::DistrictMap geo{
            map_id.record, walls, {scripts.begin() + 1, scripts.end()}};
        auto district = por::detail::load_district(
            files, maps, area, geo, {},
            vga_dungeon ? first_wall_set_art(root->dungeon_tile_sets, walls[0]) : ega_art);
        if (game == GoldBoxGame::gateway_to_the_savage_frontier)
        {
            mend_gateway_items(files, *district);
        }
        district->encounter_creatures = disk_creatures(map_disk);
        // Pictures are numbered across the disks, so a map's script shows
        // other disks' too (map 21, on disk 3, shows disk 1's picture 80, and
        // the big pictures 120 to 123 are on disks 1, 2 and 6). Its own disk's
        // come first.
        district->pictures.insert(pictures.begin(), pictures.end());
        district->animations.insert(animations.begin(), animations.end());
        root->districts.emplace(map_id.record, std::move(district));
    }
    root->pictures = std::move(pictures);
    root->animations = std::move(animations);
    return por::RolfTourSession(por::GeoMap{}, opening, {}, 0, {}, std::move(root));
}

} // namespace

por::RolfTourSession load_campaign(const std::filesystem::path &folder, GoldBoxGame game,
                                   const CampaignData &data)
{
    switch (traits(game).loader)
    {
    case CampaignLoader::pool_of_radiance:
        if (!data.encounters)
        {
            throw std::invalid_argument("Pool of Radiance's campaign needs its encounter data");
        }
        return por::RolfTourSession::load(
            folder, *data.encounters,
            data.new_wall_art ? *data.new_wall_art : por::WallArtReplacements{}, data.monsters);
    case CampaignLoader::later:
        return load_later_campaign(folder, game);
    case CampaignLoader::dark_queen:
        return por::load_dark_queen_campaign(folder);
    case CampaignLoader::none:
        break;
    }
    throw std::invalid_argument(std::string(game_title(game)) + " cannot be played yet");
}

} // namespace opengold
